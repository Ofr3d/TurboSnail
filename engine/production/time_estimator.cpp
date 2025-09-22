/**
 * @file time_estimator.cpp
 * @brief Implementation of industrial-grade print time estimation
 */

#include "time_estimator.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <regex>
#include <numeric>
#include <iomanip>

#include "utils/logging.hpp"
#include "utils/error_handling.hpp"

namespace turbo_snail {
namespace production {

TimeEstimator::TimeEstimator() {
    // Initialize with default speed profiles
    speed_profiles_["quality"] = speed_profiles::create_quality_profile();
    speed_profiles_["speed"] = speed_profiles::create_speed_profile();
    speed_profiles_["balanced"] = speed_profiles::create_balanced_profile();
    speed_profiles_["draft"] = speed_profiles::create_draft_profile();
    speed_profiles_["material_sensitive"] = speed_profiles::create_material_sensitive_profile();
}

TimeBreakdown TimeEstimator::estimate_time(const std::string& gcode,
                                          const config::PrinterProfile& printer_profile,
                                          const MotionDynamics& motion_dynamics) {
    if (detailed_logging_) {
        auto& logger = utils::Logger::instance();
        logger.info("🕐 Starting time estimation for " + std::to_string(gcode.size()) + " bytes of G-code");
    }

    TimeBreakdown breakdown;

    // Validate inputs
    std::string validation_error;
    if (!validate_gcode_for_analysis(gcode, validation_error)) {
        auto error_info = utils::error_builders::slicing_error(
            "Time Estimation", "Invalid G-code: " + validation_error);
        utils::ErrorHandler::instance().report_error(error_info);
        return breakdown;
    }

    if (!validate_motion_parameters(motion_dynamics, validation_error)) {
        auto error_info = utils::error_builders::slicing_error(
            "Time Estimation", "Invalid motion parameters: " + validation_error);
        utils::ErrorHandler::instance().report_error(error_info);
        return breakdown;
    }

    current_printer_ = printer_profile;
    current_dynamics_ = motion_dynamics;

    // Analyze G-code moves with physics modeling
    analyze_gcode_moves(gcode, breakdown);

    // Add non-printing time components
    breakdown.heating_time = estimate_heating_time(printer_profile);
    breakdown.homing_time = 5.0;  // Standard homing sequence
    breakdown.cleaning_time = 10.0;  // Nozzle cleaning/purging

    // Calculate total time
    breakdown.total_time = breakdown.extrusion_time + breakdown.travel_time +
                         breakdown.retraction_time + breakdown.heating_time +
                         breakdown.homing_time + breakdown.cleaning_time;

    // Calculate statistics
    if (!breakdown.layer_times.empty()) {
        breakdown.fastest_layer_time = *std::min_element(breakdown.layer_times.begin(), breakdown.layer_times.end());
        breakdown.slowest_layer_time = *std::max_element(breakdown.layer_times.begin(), breakdown.layer_times.end());
        breakdown.fastest_layer = std::min_element(breakdown.layer_times.begin(), breakdown.layer_times.end()) - breakdown.layer_times.begin();
        breakdown.slowest_layer = std::max_element(breakdown.layer_times.begin(), breakdown.layer_times.end()) - breakdown.layer_times.begin();
    }

    if (detailed_logging_) {
        log_estimation_details(breakdown);
    }

    current_breakdown_ = breakdown;
    return breakdown;
}

TimeBreakdown TimeEstimator::estimate_from_contours(const std::vector<geometry::Polygons>& layer_contours,
                                                   const std::vector<double>& layer_heights,
                                                   const config::PrintConfig& print_settings,
                                                   const config::PrinterProfile& printer_profile) {
    if (detailed_logging_) {
        auto& logger = utils::Logger::instance();
        logger.info("🕐 Starting contour-based time estimation for " + std::to_string(layer_contours.size()) + " layers");
    }

    TimeBreakdown breakdown;

    // Initialize layer times vectors
    breakdown.layer_times.resize(layer_contours.size());
    breakdown.layer_extrusion_times.resize(layer_contours.size());
    breakdown.layer_travel_times.resize(layer_contours.size());

    current_printer_ = printer_profile;

    // Analyze each layer
    for (size_t i = 0; i < layer_contours.size(); ++i) {
        update_progress(static_cast<double>(i) / layer_contours.size());

        analyze_layer_characteristics(layer_contours[i], layer_heights[i], i, breakdown);
    }

    // Analyze overall timing
    analyze_layer_timing(layer_contours, layer_heights, print_settings, breakdown);

    // Add non-printing time components
    breakdown.heating_time = estimate_heating_time(printer_profile);
    breakdown.homing_time = 5.0;
    breakdown.cleaning_time = 10.0;

    // Calculate total time
    breakdown.total_time = std::accumulate(breakdown.layer_times.begin(), breakdown.layer_times.end(), 0.0) +
                         breakdown.heating_time + breakdown.homing_time + breakdown.cleaning_time;

    if (detailed_logging_) {
        log_estimation_details(breakdown);
    }

    return breakdown;
}

void TimeEstimator::analyze_gcode_moves(const std::string& gcode, TimeBreakdown& breakdown) {
    std::istringstream stream(gcode);
    std::string line;

    geometry::Point3D current_pos{0, 0, 0};
    geometry::Point3D target_pos{0, 0, 0};
    double current_speed = 0.0;
    bool extruding = false;
    size_t current_layer = 0;

    // Motion state tracking
    std::vector<geometry::Point3D> layer_moves;
    std::vector<double> layer_speeds;
    std::vector<bool> layer_extrusion_flags;

    while (std::getline(stream, line)) {
        // Skip comments and empty lines
        if (line.empty() || line[0] == ';') continue;

        // Parse G-code commands
        if (line.substr(0, 2) == "G1" || line.substr(0, 2) == "G0") {
            target_pos = current_pos;
            double feed_rate = current_speed;
            bool new_extruding = false;
            double extrusion_amount = 0.0;

            // Parse coordinates and extrusion
            std::regex coord_regex("([XYZEF])([+-]?\\d*\\.?\\d+)");
            std::sregex_iterator it(line.begin(), line.end(), coord_regex);
            std::sregex_iterator end;

            for (; it != end; ++it) {
                char axis = (*it)[1].str()[0];
                double value = std::stod((*it)[2].str());

                switch (axis) {
                    case 'X': target_pos.x = value; break;
                    case 'Y': target_pos.y = value; break;
                    case 'Z': target_pos.z = value; break;
                    case 'F': feed_rate = value / 60.0; break; // Convert mm/min to mm/s
                    case 'E':
                        extrusion_amount = value;
                        new_extruding = (extrusion_amount > current_pos.z); // Simplified extrusion detection
                        break;
                }
            }

            // Calculate move distance
            double distance = current_pos.distance_to(target_pos);

            if (distance > 0.001) {  // Only process significant moves
                // Calculate time using physics-based model
                double move_time = calculate_move_time_with_acceleration(
                    current_pos, target_pos, feed_rate, current_dynamics_, new_extruding);

                // Update timing breakdown
                if (new_extruding) {
                    breakdown.extrusion_time += move_time;
                    if (current_layer == 0) {
                        breakdown.first_layer_time += move_time;
                    }
                } else {
                    breakdown.travel_time += move_time;
                }

                // Track layer-specific timing
                if (current_layer < breakdown.layer_times.size()) {
                    breakdown.layer_times[current_layer] += move_time;
                    if (new_extruding) {
                        breakdown.layer_extrusion_times[current_layer] += move_time;
                    } else {
                        breakdown.layer_travel_times[current_layer] += move_time;
                    }
                }

                // Update statistics
                if (new_extruding) {
                    breakdown.avg_print_speed = (breakdown.avg_print_speed * breakdown.move_count + feed_rate) / (breakdown.move_count + 1);
                    breakdown.max_used_speed = std::max(breakdown.max_used_speed, feed_rate);
                    breakdown.min_used_speed = std::min(breakdown.min_used_speed, feed_rate);
                }

                breakdown.move_count++;

                current_pos = target_pos;
                current_speed = feed_rate;
                extruding = new_extruding;
            }
        } else if (line.substr(0, 3) == "M84") {  // Stepper off
            // Add time for motor disengagement
            breakdown.retraction_time += 0.5;
        } else if (line.substr(0, 3) == "G28") {  // Homing
            breakdown.homing_time += 5.0;
        } else if (line.substr(0, 3) == "M109") {  // Set nozzle temp and wait
            breakdown.heating_time += 30.0;  // Approximate heating time
        } else if (line.substr(0, 3) == "M190") {  // Set bed temp and wait
            breakdown.heating_time += 60.0;  // Approximate bed heating time
        }
    }
}

double TimeEstimator::calculate_move_time_with_acceleration(const geometry::Point3D& from,
                                                           const geometry::Point3D& to,
                                                           double target_speed,
                                                           const MotionDynamics& dynamics,
                                                           bool is_extrusion) {
    double distance = from.distance_to(to);
    if (distance < 0.001) return 0.0;

    // Select appropriate motion parameters
    double acceleration = is_extrusion ? dynamics.print_acceleration : dynamics.travel_acceleration;
    double max_speed = is_extrusion ? std::min(target_speed, dynamics.max_print_speed) : std::min(target_speed, dynamics.max_travel_speed);
    double jerk = is_extrusion ? dynamics.print_jerk : dynamics.travel_jerk;

    // Ensure minimum speed
    double min_speed = is_extrusion ? dynamics.min_print_speed : dynamics.min_travel_speed;
    max_speed = std::max(max_speed, min_speed);

    // Calculate using jerk-limited motion planning
    double move_time = calculate_jerk_limited_time(distance, max_speed, acceleration, jerk);

    // Add corner slowdown factor for sharp turns
    if (is_extrusion && dynamics.cornering_factor < 1.0) {
        move_time *= (1.0 + (1.0 - dynamics.cornering_factor) * 0.2);
    }

    // Add pressure advance compensation for extrusion moves
    if (is_extrusion && dynamics.pressure_advance) {
        double pressure_time = calculate_pressure_advance_time(distance, max_speed, dynamics.pressure_advance_factor);
        move_time += pressure_time;
    }

    return move_time;
}

double TimeEstimator::calculate_jerk_limited_time(double distance, double max_speed, double acceleration, double jerk) {
    if (distance <= 0.0) return 0.0;

    // Simplified trapezoidal velocity profile with jerk consideration
    double v_max = max_speed;
    double a_max = acceleration;
    double j_max = jerk;

    // Calculate maximum achievable speed considering distance constraints
    double distance_to_accel = v_max * v_max / (2 * a_max);

    if (distance <= 2 * distance_to_accel) {
        // Triangular profile - can't reach max speed
        v_max = std::sqrt(acceleration * distance / 2.0);
        distance_to_accel = distance / 2.0;
    }

    // Calculate time for each phase
    double accel_time = v_max / a_max;
    double const_time = (distance - 2 * distance_to_accel) / v_max;

    // Add jerk-related time adjustment (simplified)
    double jerk_factor = std::min(1.0, j_max / 100.0);  // Normalize jerk
    double jerk_adjustment = 1.0 + (1.0 - jerk_factor) * 0.1;

    return (2 * accel_time + const_time) * jerk_adjustment;
}

double TimeEstimator::calculate_pressure_advance_time(double distance, double speed, double pressure_advance_factor) {
    // Simplified pressure advance calculation
    // Pressure advance reduces pressure at start of extrusion and increases at end
    double pressure_distance = speed * pressure_advance_factor;
    double pressure_time = pressure_distance / speed;

    // Only apply to moves longer than pressure advance distance
    if (distance > pressure_distance) {
        return pressure_time * 2;  // Both start and end compensation
    }

    return 0.0;
}

void TimeEstimator::analyze_layer_timing(const std::vector<geometry::Polygons>& layer_contours,
                                       const std::vector<double>& layer_heights,
                                       const config::PrintConfig& settings,
                                       TimeBreakdown& breakdown) {
    // Apply speed optimization
    optimize_speeds_for_geometry(layer_contours, breakdown);

    // Calculate layer-specific statistics
    for (size_t i = 0; i < layer_contours.size(); ++i) {
        const auto& contours = layer_contours[i];

        // Estimate perimeter time
        double perimeter_length = 0.0;
        for (const auto& polygon : contours) {
            perimeter_length += polygon.perimeter();
        }

        double perimeter_time = perimeter_length / (settings.print_speed * 60);  // Convert to seconds
        breakdown.perimeter_time += perimeter_time;

        // Estimate infill time (simplified)
        if (i > 0) {  // Skip first layer for infill
            double bbox_area = calculate_bounding_box_area(contours);
            double infill_area = bbox_area * settings.infill_density;
            double infill_length = infill_area / settings.layer_height;  // Approximate
            double infill_time = infill_length / (settings.infill_speed * 60);
            breakdown.infill_time += infill_time;
        }

        // Layer cooling considerations
        if (breakdown.layer_times[i] < 5.0 && i > 2) {  // Very fast layer after initial ones
            breakdown.cooling_time += (5.0 - breakdown.layer_times[i]);  // Minimum cooling time
            breakdown.layer_times[i] = 5.0;  // Adjust to minimum layer time
        }
    }
}

void TimeEstimator::optimize_speeds_for_geometry(const std::vector<geometry::Polygons>& layer_contours,
                                               TimeBreakdown& breakdown) {
    // Apply optimal speed profile based on geometry analysis
    SpeedProfile optimal_profile = get_optimal_profile(0.7, 0.3);  // Quality-biased default
    apply_speed_profile(optimal_profile, breakdown);
}

void TimeEstimator::apply_speed_profile(const SpeedProfile& profile, TimeBreakdown& breakdown) {
    // Apply speed multipliers to different components
    breakdown.perimeter_time /= profile.perimeter_multiplier;
    breakdown.infill_time /= profile.infill_multiplier;
    breakdown.support_time /= profile.support_multiplier;
    breakdown.first_layer_time /= profile.first_layer_multiplier;

    // Adjust acceleration
    breakdown.acceleration_overhead *= (2.0 - profile.acceleration_multiplier);

    // Update total time
    breakdown.total_time = breakdown.extrusion_time + breakdown.travel_time +
                         breakdown.retraction_time + breakdown.heating_time +
                         breakdown.homing_time + breakdown.cleaning_time +
                         breakdown.cooling_time;
}

SpeedProfile TimeEstimator::get_optimal_profile(double quality_required, double speed_required, bool material_sensitive) const {
    if (material_sensitive) {
        return speed_profiles_.at("material_sensitive");
    } else if (quality_required > 0.7) {
        return speed_profiles_.at("quality");
    } else if (speed_required > 0.7) {
        return speed_profiles_.at("speed");
    } else {
        return speed_profiles_.at("balanced");
    }
}

TimeBreakdown TimeEstimator::update_real_time_estimate(size_t current_layer, double actual_layer_time, size_t remaining_layers) {
    if (current_layer >= current_breakdown_.layer_times.size()) {
        return current_breakdown_;
    }

    // Update accuracy tracking
    double estimated_time = current_breakdown_.layer_times[current_layer];
    double error_percent = std::abs(actual_layer_time - estimated_time) / estimated_time * 100.0;
    accuracy_stats_.recent_errors.push_back(error_percent);
    if (accuracy_stats_.recent_errors.size() > 10) {
        accuracy_stats_.recent_errors.erase(accuracy_stats_.recent_errors.begin());
    }

    // Calculate adjustment factor based on recent performance
    double adjustment_factor = 1.0;
    if (!accuracy_stats_.recent_errors.empty()) {
        double avg_error = std::accumulate(accuracy_stats_.recent_errors.begin(),
                                         accuracy_stats_.recent_errors.end(), 0.0) /
                          accuracy_stats_.recent_errors.size();
        adjustment_factor = 1.0 + (avg_error / 100.0);
    }

    // Update remaining time estimates
    double remaining_time = 0.0;
    for (size_t i = current_layer + 1; i < current_breakdown_.layer_times.size(); ++i) {
        remaining_time += current_breakdown_.layer_times[i] * adjustment_factor;
    }

    // Update breakdown
    TimeBreakdown updated = current_breakdown_;
    updated.total_time = remaining_time;
    updated.extrusion_time *= adjustment_factor;
    updated.travel_time *= adjustment_factor;

    return updated;
}

double TimeEstimator::calculate_setting_impact(const TimeBreakdown& original_breakdown,
                                              const std::map<std::string, double>& setting_changes) {
    double time_impact = 0.0;

    for (const auto& [setting, change] : setting_changes) {
        if (setting == "layer_height") {
            // Layer height affects total layers and time proportionally
            time_impact += original_breakdown.total_time * (change / 0.2) * 0.3;  // Assuming 0.2mm base
        } else if (setting == "print_speed") {
            // Speed changes have inverse effect on time
            time_impact += original_breakdown.extrusion_time * (-change / 50.0);  // Assuming 50mm/s base
        } else if (setting == "infill_density") {
            // Infill density affects infill time proportionally
            time_impact += original_breakdown.infill_time * change;
        }
    }

    return time_impact;
}

double TimeEstimator::estimate_heating_time(const config::PrinterProfile& printer_profile) {
    // Estimate heating time based on printer capabilities
    double nozzle_heating = printer_profile.max_nozzle_temp / 10.0;  // Approximate 10°C/second
    double bed_heating = printer_profile.max_bed_temp / 5.0;        // Approximate 5°C/second

    return std::max(nozzle_heating, bed_heating);
}

double TimeEstimator::calculate_bounding_box_area(const geometry::Polygons& contours) {
    if (contours.empty()) return 0.0;

    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::lowest();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::lowest();

    for (const auto& polygon : contours) {
        for (const auto& point : polygon.points) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }

    return (max_x - min_x) * (max_y - min_y);
}

void TimeEstimator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void TimeEstimator::log_estimation_details(const TimeBreakdown& breakdown) {
    auto& logger = utils::Logger::instance();
    logger.info("🕐 Time Estimation Results:");
    logger.info("   Total time: " + std::to_string(breakdown.total_time / 60.0) + " minutes");
    logger.info("   Extrusion: " + std::to_string(breakdown.extrusion_time / 60.0) + " min (" +
               std::to_string(breakdown.extrusion_time / breakdown.total_time * 100) + "%)");
    logger.info("   Travel: " + std::to_string(breakdown.travel_time / 60.0) + " min (" +
               std::to_string(breakdown.travel_time / breakdown.total_time * 100) + "%)");
    logger.info("   Heating: " + std::to_string(breakdown.heating_time / 60.0) + " min");
    logger.info("   Layers: " + std::to_string(breakdown.layer_times.size()));
    if (!breakdown.layer_times.empty()) {
        logger.info("   Fastest layer: " + std::to_string(breakdown.fastest_layer) +
                   " (" + std::to_string(breakdown.fastest_layer_time) + "s)");
        logger.info("   Slowest layer: " + std::to_string(breakdown.slowest_layer) +
                   " (" + std::to_string(breakdown.slowest_layer_time) + "s)");
    }
}

bool TimeEstimator::validate_gcode_for_analysis(const std::string& gcode, std::string& error) const {
    if (gcode.empty()) {
        error = "Empty G-code";
        return false;
    }

    // Basic validation - check for essential commands
    if (gcode.find("G1") == std::string::npos) {
        error = "No movement commands found";
        return false;
    }

    return true;
}

bool TimeEstimator::validate_motion_parameters(const MotionDynamics& dynamics, std::string& error) const {
    if (dynamics.print_acceleration <= 0) {
        error = "Print acceleration must be positive";
        return false;
    }
    if (dynamics.travel_acceleration <= 0) {
        error = "Travel acceleration must be positive";
        return false;
    }
    if (dynamics.max_print_speed <= 0) {
        error = "Max print speed must be positive";
        return false;
    }
    return true;
}

// Speed profile factory functions
namespace speed_profiles {

SpeedProfile create_quality_profile() {
    SpeedProfile profile;
    profile.name = "Quality";
    profile.perimeter_multiplier = 0.6;  // Slower perimeters for quality
    profile.infill_multiplier = 0.8;
    profile.support_multiplier = 0.7;
    profile.first_layer_multiplier = 0.4;
    profile.travel_multiplier = 1.0;
    profile.quality_speed_tradeoff = 0.1;  // Max quality
    profile.acceleration_multiplier = 0.8;
    profile.jerk_multiplier = 0.7;
    profile.minimum_layer_time_enabled = true;
    profile.minimum_layer_time = 8.0;
    return profile;
}

SpeedProfile create_speed_profile() {
    SpeedProfile profile;
    profile.name = "Speed";
    profile.perimeter_multiplier = 1.4;  // Faster perimeters
    profile.infill_multiplier = 1.6;
    profile.support_multiplier = 1.5;
    profile.first_layer_multiplier = 0.8;
    profile.travel_multiplier = 1.2;
    profile.quality_speed_tradeoff = 0.9;  // Max speed
    profile.acceleration_multiplier = 1.3;
    profile.jerk_multiplier = 1.5;
    profile.minimum_layer_time_enabled = false;
    profile.minimum_layer_time = 2.0;
    return profile;
}

SpeedProfile create_balanced_profile() {
    SpeedProfile profile;
    profile.name = "Balanced";
    profile.perimeter_multiplier = 1.0;
    profile.infill_multiplier = 1.1;
    profile.support_multiplier = 1.0;
    profile.first_layer_multiplier = 0.6;
    profile.travel_multiplier = 1.0;
    profile.quality_speed_tradeoff = 0.5;
    profile.acceleration_multiplier = 1.0;
    profile.jerk_multiplier = 1.0;
    profile.minimum_layer_time_enabled = true;
    profile.minimum_layer_time = 5.0;
    return profile;
}

SpeedProfile create_draft_profile() {
    SpeedProfile profile;
    profile.name = "Draft";
    profile.perimeter_multiplier = 1.8;
    profile.infill_multiplier = 2.0;
    profile.support_multiplier = 1.8;
    profile.first_layer_multiplier = 1.0;
    profile.travel_multiplier = 1.5;
    profile.quality_speed_tradeoff = 0.95;
    profile.acceleration_multiplier = 1.5;
    profile.jerk_multiplier = 2.0;
    profile.minimum_layer_time_enabled = false;
    profile.minimum_layer_time = 1.0;
    return profile;
}

SpeedProfile create_material_sensitive_profile() {
    SpeedProfile profile;
    profile.name = "Material Sensitive";
    profile.perimeter_multiplier = 0.8;  // Careful with perimeters
    profile.infill_multiplier = 1.2;     // Moderate infill
    profile.support_multiplier = 0.9;
    profile.first_layer_multiplier = 0.5;
    profile.travel_multiplier = 1.0;
    profile.quality_speed_tradeoff = 0.7;  // Quality-focused but efficient
    profile.acceleration_multiplier = 0.9;
    profile.jerk_multiplier = 0.8;
    profile.minimum_layer_time_enabled = true;
    profile.minimum_layer_time = 6.0;
    return profile;
}

} // namespace speed_profiles

} // namespace production
} // namespace turbo_snail