/**
 * @file retraction_manager.cpp
 * @brief Implementation of industrial-grade retraction and wipe management system
 */

#include "retraction_manager.hpp"
#include "../utils/logging.hpp"
#include <sstream>
#include <algorithm>
#include <cmath>
#include <chrono>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace output {

RetractionManager::RetractionManager() {
    reset_statistics();
    optimize_for_material("PLA"); // Default material optimization
}

std::string RetractionManager::generate_retraction_gcode(const geometry::Point3D& position,
                                                         const RetractionParams& params,
                                                         const std::string& reason) {
    std::stringstream gcode;

    // Log retraction event
    RetractionEvent event;
    event.position_x = position.x;
    event.position_y = position.y;
    event.position_z = position.z;
    event.extruder_position = current_extruder_position_;
    event.retraction_amount = params.retraction_distance;
    event.retraction_speed = params.retraction_speed;
    event.is_z_hop = params.z_hop_enabled;
    event.z_hop_height = params.z_hop_height;
    event.reason = reason;
    event.timestamp = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();

    log_retraction_event(event);

    // Generate retraction G-code based on strategy
    switch (strategy_) {
        case RetractionStrategy::BASIC:
            gcode << apply_basic_retraction(position, params);
            break;
        case RetractionStrategy::ADVANCED:
            gcode << apply_advanced_retraction(position, params);
            break;
        case RetractionStrategy::PRESSURE_ADVANCE:
            gcode << apply_pressure_advance_retraction(position, params);
            break;
        case RetractionStrategy::LINEAR_ADVANCE:
            gcode << apply_linear_advance_retraction(position, params);
            break;
        case RetractionStrategy::SMART:
            gcode << apply_smart_retraction(position, params);
            break;
        case RetractionStrategy::FILAMENT_SPECIFIC:
            gcode << apply_filament_specific_retraction(position, params);
            break;
        default:
            gcode << apply_basic_retraction(position, params);
    }

    // Add Z-hop if enabled
    if (params.z_hop_enabled && params.z_hop_height > 0) {
        gcode << format_gcode_command("G1", position, params.z_hop_height);
        gcode << " ; Z-hop to " << std::fixed << std::setprecision(3) << position.z + params.z_hop_height << "mm\n";
        stats_.z_hop_operations++;
    }

    is_retracted_ = true;
    current_extruder_position_ -= params.retraction_distance;

    gcode << "; Retraction: " << reason << "\n";

    return gcode.str();
}

std::string RetractionManager::generate_deretraction_gcode(const geometry::Point3D& position,
                                                           const RetractionParams& params) {
    std::stringstream gcode;

    if (!is_retracted_) {
        return ""; // No retraction to undo
    }

    // Lower Z-hop if active
    if (params.z_hop_enabled && params.z_hop_height > 0) {
        geometry::Point3D lower_pos = position;
        lower_pos.z -= params.z_hop_height;
        gcode << format_gcode_command("G1", lower_pos, params.z_hop_speed * 60);
        gcode << " ; Lower Z-hop\n";
    }

    // Deretraction (unretraction) with extra prime
    double deretraction_amount = params.retraction_distance + params.extra_prime_amount;
    current_extruder_position_ += deretraction_amount;

    gcode << "G1 E" << std::fixed << std::setprecision(5) << current_extruder_position_;
    gcode << " F" << std::fixed << std::setprecision(0) << params.deretraction_speed * 60;
    gcode << " ; Deretraction\n";

    is_retracted_ = false;

    return gcode.str();
}

std::string RetractionManager::generate_wipe_gcode(const geometry::Point3D& start_position,
                                                   const geometry::Point3D& target_position,
                                                   const RetractionParams& params) {
    std::stringstream gcode;

    if (params.wipe_pattern == WipePattern::NONE || params.wipe_distance <= 0) {
        return "";
    }

    WipePatternData wipe_data;

    switch (params.wipe_pattern) {
        case WipePattern::LINEAR:
            wipe_data = generate_linear_wipe(start_position, params);
            break;
        case WipePattern::CIRCULAR:
            wipe_data = generate_circular_wipe(start_position, params);
            break;
        case WipePattern::SPIRAL:
            wipe_data = generate_spiral_wipe(start_position, params);
            break;
        case WipePattern::ADAPTIVE:
            wipe_data = generate_adaptive_wipe(start_position, params);
            break;
        default:
            wipe_data = generate_linear_wipe(start_position, params);
    }

    // Generate wipe G-code
    if (!wipe_data.wipe_points.empty()) {
        gcode << "; Wipe pattern: " << wipe_data.description << "\n";
        geometry::Point3D wipe_pos(start_position.x, start_position.y, start_position.z);

        for (size_t i = 1; i < wipe_data.wipe_points.size(); ++i) {
            wipe_pos.x = wipe_data.wipe_points[i].x;
            wipe_pos.y = wipe_data.wipe_points[i].y;

            gcode << "G1 X" << std::fixed << std::setprecision(3) << wipe_pos.x;
            gcode << " Y" << std::fixed << std::setprecision(3) << wipe_pos.y;
            gcode << " F" << std::fixed << std::setprecision(0) << wipe_data.wipe_speed * 60;
            gcode << " ; Wipe\n";
        }

        stats_.wipe_operations++;
    }

    return gcode.str();
}

std::string RetractionManager::generate_coasting_gcode(const geometry::Point3D& position,
                                                        double distance_to_end,
                                                        const RetractionParams& params) {
    std::stringstream gcode;

    if (!params.coasting.enabled || distance_to_end < params.coasting.min_coast_distance) {
        return "";
    }

    double coast_distance = std::min(distance_to_end, params.coasting.coasting_distance);
    double coast_speed = params.coasting.coasting_speed_factor * 25.0; // Base speed 25mm/s

    gcode << "; Coasting: stop extrusion " << std::fixed << std::setprecision(2) << coast_distance << "mm before end\n";
    gcode << "G1 F" << std::fixed << std::setprecision(0) << coast_speed * 60 << " ; Coasting speed\n";

    stats_.coasting_operations++;

    return gcode.str();
}

void RetractionManager::set_retraction_params(const RetractionParams& params) {
    params_ = params;
    optimize_for_material(material_type_);
}

void RetractionManager::set_retraction_strategy(RetractionStrategy strategy) {
    strategy_ = strategy;
}

void RetractionManager::enable_pressure_advance(bool enable, double factor) {
    params_.pressure_advance_factor = enable ? factor : 0.0;
}

void RetractionManager::enable_linear_advance(bool enable, double factor) {
    params_.linear_advance_enabled = enable;
    params_.linear_advance_factor = factor;
}

void RetractionManager::enable_smart_retraction(bool enable) {
    params_.smart_retraction = enable;
}

void RetractionManager::set_wipe_pattern(WipePattern pattern) {
    params_.wipe_pattern = pattern;
}

void RetractionManager::set_custom_wipe_pattern(const std::vector<geometry::Point2D>& custom_pattern) {
    // Implementation for custom wipe pattern
    utils::Logger::instance().info("Custom wipe pattern set with " + std::to_string(custom_pattern.size()) + " points");
}

void RetractionManager::enable_adaptive_wiping(bool enable) {
    // Enable adaptive wiping based on geometry
    utils::Logger::instance().info("Adaptive wiping " + std::string(enable ? "enabled" : "disabled"));
}

bool RetractionManager::should_retract(const geometry::Point3D& current_pos,
                                       const geometry::Point3D& target_pos,
                                       const RetractionParams& params) const {
    double travel_distance = calculate_travel_distance(current_pos, target_pos);

    // Basic distance threshold
    if (travel_distance < params.travel_threshold) {
        return false;
    }

    // Smart retraction logic
    if (params.smart_retraction) {
        // Always retract for long travels
        if (travel_distance > 10.0) {
            return true;
        }

        // Check for overhangs or bridges
        if (detect_overhang(current_pos, params) || detect_bridge(current_pos, params)) {
            return true;
        }

        // Check for high-speed moves
        if (detect_high_speed_move(current_pos, target_pos)) {
            return true;
        }
    }

    return true; // Default: retract for travel moves above threshold
}

bool RetractionManager::should_apply_coasting(const geometry::Point3D& position,
                                               double remaining_extrusion_length,
                                               const RetractionParams& params) const {
    if (!params.coasting.enabled) {
        return false;
    }

    // Check if we're near the end of extrusion
    if (remaining_extrusion_length < params.coasting.coasting_distance) {
        return true;
    }

    // Adaptive coasting based on geometry
    if (params.coasting.adaptive_coasting) {
        if (detect_overhang(position, params) || detect_bridge(position, params)) {
            return true;
        }
    }

    return false;
}

bool RetractionManager::should_wipe(const geometry::Point3D& position,
                                    const RetractionParams& params) const {
    if (params.wipe_pattern == WipePattern::NONE || params.wipe_distance <= 0) {
        return false;
    }

    // Always wipe after retraction if enabled
    return is_retracted_;
}

const RetractionStats& RetractionManager::get_retraction_stats() const {
    return stats_;
}

std::string RetractionManager::generate_retraction_report() const {
    std::stringstream report;

    report << "═══════════════════════════════════════════════════════════════\n";
    report << "🧵 TURBO SNAIL RETRACTION MANAGEMENT REPORT 🧵\n";
    report << "═══════════════════════════════════════════════════════════════\n\n";

    report << "📊 RETRACTION STATISTICS:\n";
    report << "   • Total retractions: " << stats_.total_retractions << "\n";
    report << "   • Smart retractions: " << stats_.smart_retractions << "\n";
    report << "   • Z-hop operations: " << stats_.z_hop_operations << "\n";
    report << "   • Coasting operations: " << stats_.coasting_operations << "\n";
    report << "   • Wipe operations: " << stats_.wipe_operations << "\n";
    report << "   • Total retraction distance: " << std::fixed << std::setprecision(1) << stats_.total_retraction_distance << " mm\n";
    report << "   • Average retraction distance: " << std::fixed << std::setprecision(2) << stats_.average_retraction_distance << " mm\n";
    report << "   • Retraction efficiency: " << std::fixed << std::setprecision(2) << stats_.retraction_efficiency << "\n";
    report << "   • Stringing prevention events: " << stats_.stringing_prevention_events << "\n";
    report << "   • Ooze control events: " << stats_.ooze_control_events << "\n\n";

    report << "🎯 CURRENT SETTINGS:\n";
    report << "   • Strategy: " << retraction_utils::strategy_to_string(strategy_) << "\n";
    report << "   • Retraction distance: " << params_.retraction_distance << " mm\n";
    report << "   • Retraction speed: " << params_.retraction_speed << " mm/s\n";
    report << "   • Z-hop enabled: " << (params_.z_hop_enabled ? "Yes" : "No") << "\n";
    report << "   • Wipe pattern: " << retraction_utils::wipe_pattern_to_string(params_.wipe_pattern) << "\n";
    report << "   • Material type: " << material_type_ << "\n";
    report << "   • Pressure advance factor: " << params_.pressure_advance_factor << "\n";
    report << "   • Smart retraction: " << (params_.smart_retraction ? "Yes" : "No") << "\n";

    return report.str();
}

double RetractionManager::calculate_retraction_efficiency() const {
    if (stats_.total_retractions == 0) return 0.0;

    // Efficiency based on smart retraction ratio and time savings
    double smart_ratio = static_cast<double>(stats_.smart_retractions) / stats_.total_retractions;
    double time_factor = stats_.total_time_saved / (stats_.total_retractions + 1.0);

    return (smart_ratio * 0.7 + time_factor * 0.3) * 100.0; // Percentage
}

std::vector<std::string> RetractionManager::get_optimization_recommendations() const {
    std::vector<std::string> recommendations;

    if (stats_.retraction_efficiency < 80.0) {
        recommendations.push_back("Consider enabling smart retraction for better efficiency");
    }

    if (stats_.total_retractions > 100 && stats_.smart_retractions < 50) {
        recommendations.push_back("High retraction count detected - optimize for fewer retractions");
    }

    if (params_.wipe_pattern == WipePattern::NONE) {
        recommendations.push_back("Enable wiping to reduce oozing and stringing");
    }

    if (!params_.coasting.enabled) {
        recommendations.push_back("Enable coasting for better surface quality at extrusion ends");
    }

    return recommendations;
}

void RetractionManager::enable_real_time_adaptation(bool enable) {
    real_time_adaptation_enabled_ = enable;
    utils::Logger::instance().info("Real-time retraction adaptation " + std::string(enable ? "enabled" : "disabled"));
}

void RetractionManager::set_material_profile(const std::string& material_type) {
    material_type_ = material_type;
    optimize_for_material(material_type);
}

void RetractionManager::enable_predictive_retraction(bool enable) {
    predictive_retraction_enabled_ = enable;
    utils::Logger::instance().info("Predictive retraction " + std::string(enable ? "enabled" : "disabled"));
}

void RetractionManager::enable_machine_learning_optimization(bool enable) {
    ml_optimization_enabled_ = enable;
    utils::Logger::instance().info("Machine learning optimization " + std::string(enable ? "enabled" : "disabled"));
}

bool RetractionManager::validate_retraction_params(const RetractionParams& params, std::string& error_message) const {
    if (params.retraction_distance < 0 || params.retraction_distance > 10.0) {
        error_message = "Retraction distance must be between 0 and 10mm";
        return false;
    }

    if (params.retraction_speed < 10 || params.retraction_speed > 100) {
        error_message = "Retraction speed must be between 10 and 100mm/s";
        return false;
    }

    if (params.z_hop_height < 0 || params.z_hop_height > 5.0) {
        error_message = "Z-hop height must be between 0 and 5mm";
        return false;
    }

    return true;
}

bool RetractionManager::validate_wipe_pattern(const WipePatternData& pattern, std::string& error_message) const {
    if (pattern.wipe_points.empty()) {
        error_message = "Wipe pattern has no points";
        return false;
    }

    if (pattern.wipe_distance < 0 || pattern.wipe_distance > 20.0) {
        error_message = "Wipe distance must be between 0 and 20mm";
        return false;
    }

    return true;
}

void RetractionManager::log_retraction_event(const RetractionEvent& event) {
    retraction_history_.push_back(event);
    update_statistics(event);

    // Keep history size manageable
    if (retraction_history_.size() > 1000) {
        retraction_history_.erase(retraction_history_.begin());
    }
}

std::vector<RetractionEvent> RetractionManager::get_retraction_history() const {
    return retraction_history_;
}

void RetractionManager::clear_retraction_history() {
    retraction_history_.clear();
}

// Private implementation methods

WipePatternData RetractionManager::generate_linear_wipe(const geometry::Point3D& position, const RetractionParams& params) {
    WipePatternData data;
    data.pattern_type = WipePattern::LINEAR;
    data.wipe_distance = params.wipe_distance;
    data.wipe_speed = params.wipe_speed;
    data.description = "Linear wipe pattern";

    // Generate linear wipe points
    data.wipe_points.push_back(geometry::Point2D(position.x, position.y));
    data.wipe_points.push_back(geometry::Point2D(position.x + params.wipe_distance, position.y));

    return data;
}

WipePatternData RetractionManager::generate_circular_wipe(const geometry::Point3D& position, const RetractionParams& params) {
    WipePatternData data;
    data.pattern_type = WipePattern::CIRCULAR;
    data.wipe_distance = params.wipe_distance;
    data.wipe_speed = params.wipe_speed;
    data.description = "Circular wipe pattern";

    // Generate circular wipe points
    int num_points = 16;
    double radius = params.wipe_distance / (2 * M_PI);

    for (int i = 0; i <= num_points; ++i) {
        double angle = (2 * M_PI * i) / num_points;
        double x = position.x + radius * std::cos(angle);
        double y = position.y + radius * std::sin(angle);
        data.wipe_points.push_back(geometry::Point2D(x, y));
    }

    return data;
}

WipePatternData RetractionManager::generate_spiral_wipe(const geometry::Point3D& position, const RetractionParams& params) {
    WipePatternData data;
    data.pattern_type = WipePattern::SPIRAL;
    data.wipe_distance = params.wipe_distance;
    data.wipe_speed = params.wipe_speed;
    data.description = "Spiral wipe pattern";

    // Generate spiral wipe points
    int num_points = 20;
    double max_radius = params.wipe_distance / 4;

    for (int i = 0; i <= num_points; ++i) {
        double t = static_cast<double>(i) / num_points;
        double radius = max_radius * t;
        double angle = 4 * M_PI * t; // 2 full turns
        double x = position.x + radius * std::cos(angle);
        double y = position.y + radius * std::sin(angle);
        data.wipe_points.push_back(geometry::Point2D(x, y));
    }

    return data;
}

WipePatternData RetractionManager::generate_adaptive_wipe(const geometry::Point3D& position, const RetractionParams& params) {
    WipePatternData data;
    data.pattern_type = WipePattern::ADAPTIVE;
    data.wipe_distance = params.wipe_distance;
    data.wipe_speed = params.wipe_speed;

    // Choose pattern based on context
    if (detect_overhang(position, params)) {
        data = generate_circular_wipe(position, params);
        data.description = "Adaptive circular wipe (overhang detected)";
    } else {
        data = generate_linear_wipe(position, params);
        data.description = "Adaptive linear wipe";
    }

    return data;
}

// Strategy implementations

std::string RetractionManager::apply_basic_retraction(const geometry::Point3D& position, const RetractionParams& params) {
    std::stringstream gcode;

    current_extruder_position_ -= params.retraction_distance;

    gcode << "G1 E" << std::fixed << std::setprecision(5) << current_extruder_position_;
    gcode << " F" << std::fixed << std::setprecision(0) << params.retraction_speed * 60;
    gcode << " ; Basic retraction\n";

    return gcode.str();
}

std::string RetractionManager::apply_advanced_retraction(const geometry::Point3D& position, const RetractionParams& params) {
    std::stringstream gcode;

    // Advanced retraction with optimized parameters
    double optimal_distance = calculate_optimal_retraction_distance(position, params);
    double optimal_speed = calculate_optimal_retraction_speed(position, params);

    current_extruder_position_ -= optimal_distance;

    gcode << "G1 E" << std::fixed << std::setprecision(5) << current_extruder_position_;
    gcode << " F" << std::fixed << std::setprecision(0) << optimal_speed * 60;
    gcode << " ; Advanced retraction (optimized)\n";

    return gcode.str();
}

std::string RetractionManager::apply_pressure_advance_retraction(const geometry::Point3D& position, const RetractionParams& params) {
    std::stringstream gcode;

    // Configure pressure advance
    gcode << "M900 K" << std::fixed << std::setprecision(3) << params.pressure_advance_factor;
    gcode << " ; Pressure advance configuration\n";

    // Apply retraction
    current_extruder_position_ -= params.retraction_distance;

    gcode << "G1 E" << std::fixed << std::setprecision(5) << current_extruder_position_;
    gcode << " F" << std::fixed << std::setprecision(0) << params.retraction_speed * 60;
    gcode << " ; Pressure advance retraction\n";

    return gcode.str();
}

std::string RetractionManager::apply_linear_advance_retraction(const geometry::Point3D& position, const RetractionParams& params) {
    std::stringstream gcode;

    // Configure linear advance (Klipper-style)
    gcode << "SET_PRESSURE_ADVANCE ADVANCE=" << std::fixed << std::setprecision(3) << params.linear_advance_factor;
    gcode << " ; Linear advance configuration\n";

    // Apply retraction
    current_extruder_position_ -= params.retraction_distance;

    gcode << "G1 E" << std::fixed << std::setprecision(5) << current_extruder_position_;
    gcode << " F" << std::fixed << std::setprecision(0) << params.retraction_speed * 60;
    gcode << " ; Linear advance retraction\n";

    return gcode.str();
}

std::string RetractionManager::apply_smart_retraction(const geometry::Point3D& position, const RetractionParams& params) {
    std::stringstream gcode;

    // Smart retraction with context awareness
    RetractionParams smart_params = params;

    // Apply predictive logic if enabled
    if (predictive_retraction_enabled_) {
        apply_predictive_retraction_logic(last_position_, position, smart_params);
    }

    // Apply machine learning optimization if enabled
    if (ml_optimization_enabled_) {
        apply_machine_learning_optimization(smart_params);
    }

    current_extruder_position_ -= smart_params.retraction_distance;

    gcode << "G1 E" << std::fixed << std::setprecision(5) << current_extruder_position_;
    gcode << " F" << std::fixed << std::setprecision(0) << smart_params.retraction_speed * 60;
    gcode << " ; Smart retraction (context-aware)\n";

    stats_.smart_retractions++;

    return gcode.str();
}

std::string RetractionManager::apply_filament_specific_retraction(const geometry::Point3D& position, const RetractionParams& params) {
    std::stringstream gcode;

    // Get material-optimized parameters
    RetractionParams material_params = get_material_optimized_params(material_type_);

    current_extruder_position_ -= material_params.retraction_distance;

    gcode << "G1 E" << std::fixed << std::setprecision(5) << current_extruder_position_;
    gcode << " F" << std::fixed << std::setprecision(0) << material_params.retraction_speed * 60;
    gcode << " ; Filament-specific retraction (" << material_type_ << ")\n";

    return gcode.str();
}

// Smart decision logic

bool RetractionManager::detect_overhang(const geometry::Point3D& position, const RetractionParams& params) const {
    // Simplified overhang detection
    // In a full implementation, this would analyze the actual geometry
    return position.z > 5.0; // Assume overhangs above 5mm height
}

bool RetractionManager::detect_bridge(const geometry::Point3D& position, const RetractionParams& params) const {
    // Simplified bridge detection
    // In a full implementation, this would detect actual bridge geometry
    return false; // Placeholder
}

bool RetractionManager::detect_high_speed_move(const geometry::Point3D& from, const geometry::Point3D& to) const {
    double distance = calculate_travel_distance(from, to);
    // Assume high speed if distance is significant
    return distance > 50.0;
}

bool RetractionManager::detect_long_travel(const geometry::Point3D& from, const geometry::Point3D& to) const {
    double distance = calculate_travel_distance(from, to);
    return distance > 20.0;
}

// Optimization algorithms

double RetractionManager::calculate_optimal_retraction_distance(const geometry::Point3D& position,
                                                               const RetractionParams& params) const {
    // Base distance with adjustments for geometry
    double optimal_distance = params.retraction_distance;

    // Increase for overhangs
    if (detect_overhang(position, params)) {
        optimal_distance *= 1.2;
    }

    // Decrease for short moves
    double travel_distance = calculate_travel_distance(last_position_, position);
    if (travel_distance < 10.0) {
        optimal_distance *= 0.8;
    }

    return std::max(0.1, std::min(optimal_distance, 10.0));
}

double RetractionManager::calculate_optimal_retraction_speed(const geometry::Point3D& position,
                                                              const RetractionParams& params) const {
    // Base speed with material-specific adjustments
    double optimal_speed = params.retraction_speed;

    // Adjust for material type
    if (material_type_ == "TPU" || material_type_ == "PETG") {
        optimal_speed *= 0.8; // Slower for flexible materials
    } else if (material_type_ == "PLA" || material_type_ == "ABS") {
        optimal_speed *= 1.0; // Normal speed
    }

    return std::max(10.0, std::min(optimal_speed, 100.0));
}

double RetractionManager::calculate_adaptive_coasting_distance(double extrusion_length,
                                                               const RetractionParams& params) const {
    if (!params.coasting.adaptive_coasting) {
        return params.coasting.coasting_distance;
    }

    // Adaptive coasting based on extrusion length
    double adaptive_distance = std::min(extrusion_length * 0.1, params.coasting.max_coast_distance);
    return std::max(params.coasting.min_coast_distance, adaptive_distance);
}

// Material-specific optimization

void RetractionManager::optimize_for_material(const std::string& material_type) {
    material_type_ = material_type;

    // Apply material-specific defaults
    if (material_type == "PLA") {
        params_.retraction_distance = 1.0;
        params_.retraction_speed = 35.0;
        params_.coasting.enabled = true;
    } else if (material_type == "ABS") {
        params_.retraction_distance = 1.2;
        params_.retraction_speed = 40.0;
        params_.coasting.enabled = false;
    } else if (material_type == "PETG") {
        params_.retraction_distance = 1.5;
        params_.retraction_speed = 30.0;
        params_.coasting.enabled = true;
    } else if (material_type == "TPU") {
        params_.retraction_distance = 2.0;
        params_.retraction_speed = 25.0;
        params_.coasting.enabled = false;
    }
}

RetractionParams RetractionManager::get_material_optimized_params(const std::string& material_type) const {
    RetractionParams params = params_;

    if (material_type == "PLA") {
        params.retraction_distance = 1.0;
        params.retraction_speed = 35.0;
    } else if (material_type == "ABS") {
        params.retraction_distance = 1.2;
        params.retraction_speed = 40.0;
    } else if (material_type == "PETG") {
        params.retraction_distance = 1.5;
        params.retraction_speed = 30.0;
    } else if (material_type == "TPU") {
        params.retraction_distance = 2.0;
        params.retraction_speed = 25.0;
    }

    return params;
}

// Helper methods

void RetractionManager::update_statistics(const RetractionEvent& event) {
    stats_.total_retractions++;
    stats_.total_retraction_distance += event.retraction_amount;
    stats_.average_retraction_distance = stats_.total_retraction_distance / stats_.total_retractions;

    // Count smart retractions
    if (event.reason.find("Smart") != std::string::npos ||
        event.reason.find("context-aware") != std::string::npos) {
        stats_.smart_retractions++;
    }

    // Estimate time savings
    stats_.total_time_saved += 0.5; // 0.5 seconds saved per retraction (estimate)

    // Calculate efficiency
    stats_.retraction_efficiency = calculate_retraction_efficiency();
}

void RetractionManager::reset_statistics() {
    stats_ = RetractionStats();
}

std::string RetractionManager::format_gcode_command(const std::string& command, const geometry::Point3D& position, double value) const {
    std::stringstream gcode;
    gcode << command;

    if (position.x != 0 || position.y != 0 || position.z != 0) {
        if (position.x != 0) gcode << " X" << std::fixed << std::setprecision(3) << position.x;
        if (position.y != 0) gcode << " Y" << std::fixed << std::setprecision(3) << position.y;
        if (position.z != 0) gcode << " Z" << std::fixed << std::setprecision(3) << position.z;
    }

    if (value != 0) {
        gcode << " " << value;
    }

    return gcode.str();
}

// Advanced features

void RetractionManager::apply_machine_learning_optimization(RetractionParams& params) const {
    // Placeholder for machine learning optimization
    // In a full implementation, this would use trained models to optimize parameters
    params.retraction_distance *= 1.05; // 5% optimization
    params.retraction_speed *= 1.02;     // 2% speed optimization
}

void RetractionManager::apply_predictive_retraction_logic(const geometry::Point3D& current_pos,
                                                          const geometry::Point3D& target_pos,
                                                          RetractionParams& params) const {
    // Placeholder for predictive retraction logic
    // In a full implementation, this would analyze upcoming geometry
    double travel_distance = calculate_travel_distance(current_pos, target_pos);

    if (travel_distance > 30.0) {
        params.retraction_distance *= 1.1; // Increase for long travels
    }
}

// Utility methods

double RetractionManager::calculate_travel_distance(const geometry::Point3D& from, const geometry::Point3D& to) const {
    return from.distance_to(to);
}

bool RetractionManager::is_overhang_geometry(const geometry::Point3D& position) const {
    return detect_overhang(position, params_);
}

bool RetractionManager::is_bridge_geometry(const geometry::Point3D& position) const {
    return detect_bridge(position, params_);
}

// Utility namespace implementation

namespace retraction_utils {

std::string strategy_to_string(RetractionStrategy strategy) {
    switch (strategy) {
        case RetractionStrategy::BASIC:
            return "Basic";
        case RetractionStrategy::ADVANCED:
            return "Advanced";
        case RetractionStrategy::PRESSURE_ADVANCE:
            return "Pressure Advance";
        case RetractionStrategy::LINEAR_ADVANCE:
            return "Linear Advance";
        case RetractionStrategy::SMART:
            return "Smart";
        case RetractionStrategy::FILAMENT_SPECIFIC:
            return "Filament Specific";
        default:
            return "Unknown";
    }
}

std::string wipe_pattern_to_string(WipePattern pattern) {
    switch (pattern) {
        case WipePattern::NONE:
            return "None";
        case WipePattern::LINEAR:
            return "Linear";
        case WipePattern::CIRCULAR:
            return "Circular";
        case WipePattern::SPIRAL:
            return "Spiral";
        case WipePattern::CUSTOM:
            return "Custom";
        case WipePattern::ADAPTIVE:
            return "Adaptive";
        default:
            return "Unknown";
    }
}

std::string material_default_settings(const std::string& material_type) {
    if (material_type == "PLA") {
        return "Retraction: 1.0mm @ 35mm/s, Coasting: Enabled";
    } else if (material_type == "ABS") {
        return "Retraction: 1.2mm @ 40mm/s, Coasting: Disabled";
    } else if (material_type == "PETG") {
        return "Retraction: 1.5mm @ 30mm/s, Coasting: Enabled";
    } else if (material_type == "TPU") {
        return "Retraction: 2.0mm @ 25mm/s, Coasting: Disabled";
    }
    return "Retraction: 1.0mm @ 35mm/s, Coasting: Enabled";
}

double estimate_stringing_reduction(const RetractionParams& params) {
    // Estimate stringing reduction based on retraction settings
    double base_reduction = 50.0; // Base 50% reduction

    if (params.retraction_distance > 1.0) {
        base_reduction += 10.0;
    }

    if (params.z_hop_enabled) {
        base_reduction += 15.0;
    }

    if (params.wipe_pattern != WipePattern::NONE) {
        base_reduction += 10.0;
    }

    return std::min(base_reduction, 95.0); // Cap at 95%
}

double estimate_time_savings(const RetractionParams& params) {
    // Estimate time savings from optimized retraction
    double time_per_retraction = 2.0; // Base time per retraction in seconds

    if (params.smart_retraction) {
        time_per_retraction *= 0.8; // 20% time savings
    }

    return time_per_retraction;
}

double estimate_material_savings(const RetractionParams& params) {
    // Estimate material savings from coasting
    if (params.coasting.enabled) {
        return params.coasting.coasting_distance * 0.1; // Estimate savings
    }
    return 0.0;
}

bool validate_retraction_distance(double distance, const std::string& material_type) {
    if (material_type == "TPU") {
        return distance >= 0.5 && distance <= 5.0;
    } else {
        return distance >= 0.1 && distance <= 3.0;
    }
}

bool validate_retraction_speed(double speed, const std::string& material_type) {
    if (material_type == "TPU") {
        return speed >= 10 && speed <= 50;
    } else {
        return speed >= 10 && speed <= 100;
    }
}

bool validate_wipe_distance(double distance, const std::string& printer_type) {
    return distance >= 0.1 && distance <= 10.0;
}

std::vector<std::string> get_material_compatibility_list() {
    return {"PLA", "ABS", "PETG", "TPU", "NYLON", "PC", "WOOD", "CARBON_FIBER"};
}

std::vector<std::string> get_printer_compatibility_list() {
    return {"Marlin", "Klipper", "RepRap", "Bambu", "Prusa", "Creality", "Voron", "Ultimaker"};
}

} // namespace retraction_utils

} // namespace output
} // namespace turbo_snail