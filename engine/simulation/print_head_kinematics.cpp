/**
 * @file print_head_kinematics.cpp
 * @brief Implementation of advanced print head kinematics
 * @author TurboSnail Production Team
 * @date September 2025
 */

#include "print_head_kinematics.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <sstream>
#include <fstream>

namespace turbo_snail {
namespace simulation {

PrintHeadKinematics::PrintHeadKinematics() {
    kinematics_type_ = KinematicsType::CARTESIAN;
    motion_planning_ = MotionPlanning::S_CURVE;
    current_time_ = 0.0;
    current_segment_ = 0;
    simulation_running_ = false;
    simulation_paused_ = false;
    debug_mode_ = false;
}

PrintHeadKinematics::~PrintHeadKinematics() {
    StopSimulation();
}

bool PrintHeadKinematics::Initialize(const PrintHeadConfig& config,
                                     const config::PrinterProfile& printer_profile,
                                     const config::PrintConfig& print_config) {
    // Validate configuration
    if (!ValidateKinematicsConfig()) {
        return false;
    }

    config_ = config;
    printer_profile_ = printer_profile;
    print_config_ = print_config;

    // Initialize thermal state
    thermal_state_.nozzle_temperature = config_.pressure_advance_enabled ? 200.0 : 25.0;
    thermal_state_.heater_block_temperature = 25.0;
    thermal_state_.ambient_temperature = 25.0;
    thermal_state_.thermal_time_constant = config_.thermal_mass / (config_.heat_capacity * 0.1); // Simplified

    // Initialize pressure advance state
    pressure_advance_state_.current_pressure = 101325.0; // 1 atm
    pressure_advance_state_.target_pressure = 101325.0;

    // Reset state
    current_position_ = geometry::Point3D{0.0, 0.0, 0.0};
    current_velocity_ = geometry::Point3D{0.0, 0.0, 0.0};
    current_acceleration_ = geometry::Point3D{0.0, 0.0, 0.0};
    current_jerk_ = geometry::Point3D{0.0, 0.0, 0.0};

    // Initialize performance metrics
    last_performance_update_ = std::chrono::steady_clock::now();

    return true;
}

bool PrintHeadKinematics::PlanMotion(const std::vector<geometry::Point3D>& path_points,
                                     const std::vector<double>& feed_rates,
                                     const std::vector<bool>& extrusion_flags) {
    // Validate inputs
    if (!ValidatePathPoints(path_points)) {
        return false;
    }

    if (path_points.size() != feed_rates.size() || path_points.size() != extrusion_flags.size()) {
        LogDebugMessage("Path points, feed rates, and extrusion flags must have the same size");
        return false;
    }

    // Clear existing motion plan
    waypoints_.clear();
    segments_.clear();

    // Create waypoints from path points
    auto start_time = std::chrono::high_resolution_clock::now();

    for (size_t i = 0; i < path_points.size(); ++i) {
        Waypoint wp;
        wp.position = path_points[i];
        wp.feed_rate = feed_rates[i];
        wp.is_extruding = extrusion_flags[i];
        wp.is_travel_move = !extrusion_flags[i];
        wp.gcode_line_index = i;

        if (i == 0) {
            wp.time = 0.0;
            wp.velocity = geometry::Point3D{0.0, 0.0, 0.0};
            wp.acceleration = geometry::Point3D{0.0, 0.0, 0.0};
        } else {
            wp.time = waypoints_.back().time;
            // Velocity and acceleration will be calculated during motion planning
        }

        waypoints_.push_back(wp);
    }

    // Plan motion based on selected algorithm
    bool success = false;
    switch (motion_planning_) {
        case MotionPlanning::TRAPEZOIDAL:
            success = PlanTrapezoidalMotion(path_points, feed_rates, extrusion_flags);
            break;
        case MotionPlanning::S_CURVE:
            success = PlanSCurveMotion(path_points, feed_rates, extrusion_flags);
            break;
        case MotionPlanning::JERK_LIMITED:
            success = PlanJerkLimitedMotion(path_points, feed_rates, extrusion_flags);
            break;
        case MotionPlanning::MINIMUM_JERK:
            success = PlanMinimumJerkMotion(path_points, feed_rates, extrusion_flags);
            break;
        default:
            success = PlanSCurveMotion(path_points, feed_rates, extrusion_flags);
            break;
    }

    // Update performance metrics
    auto end_time = std::chrono::high_resolution_clock::now();
    performance_metrics_.motion_planning_time =
        std::chrono::duration<double, std::milli>(end_time - start_time).count();
    performance_metrics_.segments_processed = path_points.size();

    if (success) {
        AssessMotionQuality();
    }

    return success;
}

bool PrintHeadKinematics::PlanOptimalMotion(const std::vector<geometry::Point3D>& path_points,
                                            const std::vector<double>& feed_rates,
                                            const std::vector<bool>& extrusion_flags,
                                            MotionPlanning algorithm) {
    // Temporarily change motion planning algorithm
    MotionPlanning original_algorithm = motion_planning_;
    motion_planning_ = algorithm;

    bool success = PlanMotion(path_points, feed_rates, extrusion_flags);

    // Restore original algorithm
    motion_planning_ = original_algorithm;

    return success;
}

void PrintHeadKinematics::StartSimulation() {
    if (segments_.empty()) {
        LogDebugMessage("Cannot start simulation - no motion plan available");
        return;
    }

    simulation_running_ = true;
    simulation_paused_ = false;
    simulation_start_time_ = std::chrono::steady_clock::now();
    current_time_ = 0.0;
    current_segment_ = 0;

    LogDebugMessage("Motion simulation started");
}

void PrintHeadKinematics::StopSimulation() {
    simulation_running_ = false;
    simulation_paused_ = false;
    LogDebugMessage("Motion simulation stopped");
}

void PrintHeadKinematics::ResetSimulation() {
    StopSimulation();
    current_time_ = 0.0;
    current_segment_ = 0;
    current_position_ = geometry::Point3D{0.0, 0.0, 0.0};
    current_velocity_ = geometry::Point3D{0.0, 0.0, 0.0};
    current_acceleration_ = geometry::Point3D{0.0, 0.0, 0.0};
    current_jerk_ = geometry::Point3D{0.0, 0.0, 0.0};
    current_extrusion_ = 0.0;

    // Reset thermal and pressure advance states
    thermal_state_.nozzle_temperature = 200.0;
    thermal_state_.heater_block_temperature = 25.0;
    pressure_advance_state_.current_pressure = 101325.0;
    pressure_advance_state_.target_pressure = 101325.0;
}

void PrintHeadKinematics::SetSimulationTime(double time) {
    current_time_ = std::max(0.0, time);

    // Find the current segment
    for (size_t i = 0; i < segments_.size(); ++i) {
        if (current_time_ <= segments_[i].start.time + segments_[i].duration) {
            current_segment_ = i;
            break;
        }
    }

    UpdateCurrentState(current_time_);
}

geometry::Point3D PrintHeadKinematics::GetPosition(double time) const {
    if (segments_.empty()) {
        return geometry::Point3D{0.0, 0.0, 0.0};
    }

    // Find segment containing the requested time
    for (const auto& segment : segments_) {
        if (time >= segment.start.time && time <= segment.end.time) {
            double t = (time - segment.start.time) / segment.duration;
            t = std::clamp(t, 0.0, 1.0);

            // Use S-curve interpolation if available
            if (!segment.coefficients.empty()) {
                double position_ratio = CalculateTimeForSCurve(segment.coefficients, t);
                return InterpolatePosition(segment.start, segment.end, position_ratio);
            } else {
                // Linear interpolation as fallback
                return InterpolatePosition(segment.start, segment.end, t);
            }
        }
    }

    // Return last position if time is beyond simulation
    if (!segments_.empty()) {
        return segments_.back().end.position;
    }

    return geometry::Point3D{0.0, 0.0, 0.0};
}

geometry::Point3D PrintHeadKinematics::GetVelocity(double time) const {
    if (segments_.empty()) {
        return geometry::Point3D{0.0, 0.0, 0.0};
    }

    // Find segment containing the requested time
    for (const auto& segment : segments_) {
        if (time >= segment.start.time && time <= segment.end.time) {
            double t = (time - segment.start.time) / segment.duration;
            t = std::clamp(t, 0.0, 1.0);

            return InterpolateVelocity(segment.start, segment.end, t);
        }
    }

    return geometry::Point3D{0.0, 0.0, 0.0};
}

geometry::Point3D PrintHeadKinematics::GetAcceleration(double time) const {
    if (segments_.empty()) {
        return geometry::Point3D{0.0, 0.0, 0.0};
    }

    // Find segment containing the requested time
    for (const auto& segment : segments_) {
        if (time >= segment.start.time && time <= segment.end.time) {
            double t = (time - segment.start.time) / segment.duration;
            t = std::clamp(t, 0.0, 1.0);

            return InterpolateAcceleration(segment.start, segment.end, t);
        }
    }

    return geometry::Point3D{0.0, 0.0, 0.0};
}

geometry::Point3D PrintHeadKinematics::GetJerk(double time) const {
    // Jerk calculation requires numerical differentiation of acceleration
    const double dt = 0.001; // 1ms time step

    geometry::Point3D accel_before = GetAcceleration(time - dt);
    geometry::Point3D accel_after = GetAcceleration(time + dt);

    return geometry::Point3D{
        (accel_after.x - accel_before.x) / (2.0 * dt),
        (accel_after.y - accel_before.y) / (2.0 * dt),
        (accel_after.z - accel_before.z) / (2.0 * dt)
    };
}

double PrintHeadKinematics::GetExtrusionAmount(double time) const {
    double total_extrusion = 0.0;

    for (const auto& segment : segments_) {
        if (time >= segment.start.time) {
            if (time <= segment.end.time) {
                // Partial segment
                double t = (time - segment.start.time) / segment.duration;
                t = std::clamp(t, 0.0, 1.0);
                total_extrusion += segment.start.extrusion_amount +
                                 (segment.end.extrusion_amount - segment.start.extrusion_amount) * t;
                break;
            } else {
                // Complete segment
                total_extrusion += segment.end.extrusion_amount;
            }
        }
    }

    return total_extrusion;
}

double PrintHeadKinematics::GetFeedRate(double time) const {
    geometry::Point3D velocity = GetVelocity(time);
    return std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);
}

bool PrintHeadKinematics::IsExtruding(double time) const {
    for (const auto& segment : segments_) {
        if (time >= segment.start.time && time <= segment.end.time) {
            return segment.start.is_extruding || segment.end.is_extruding;
        }
    }
    return false;
}

PrintHeadKinematics::MotionQualityMetrics PrintHeadKinematics::AnalyzeMotionQuality() const {
    MotionQualityMetrics metrics;

    if (segments_.empty()) {
        return metrics;
    }

    // Calculate basic metrics
    metrics.total_time = 0.0;
    metrics.total_distance = 0.0;
    metrics.max_velocity = 0.0;
    metrics.max_acceleration = 0.0;
    metrics.max_jerk = 0.0;

    for (const auto& segment : segments_) {
        metrics.total_time += segment.duration;
        metrics.total_distance += segment.distance;
        metrics.max_velocity = std::max(metrics.max_velocity, segment.max_velocity);
        metrics.max_acceleration = std::max(metrics.max_acceleration, segment.max_acceleration);
        metrics.max_jerk = std::max(metrics.max_jerk, segment.max_jerk);
    }

    metrics.average_velocity = metrics.total_distance / metrics.total_time;

    // Calculate vibration metrics
    std::vector<double> jerk_samples;
    for (double t = 0.0; t <= metrics.total_time; t += 0.001) {
        geometry::Point3D jerk = GetJerk(t);
        double jerk_magnitude = std::sqrt(jerk.x * jerk.x + jerk.y * jerk.y + jerk.z * jerk.z);
        jerk_samples.push_back(jerk_magnitude);
    }

    // Calculate RMS vibration
    double sum_squared = 0.0;
    for (double jerk : jerk_samples) {
        sum_squared += jerk * jerk;
    }
    metrics.vibration_rms = std::sqrt(sum_squared / jerk_samples.size());

    // Calculate quality score based on various factors
    double velocity_score = std::min(1.0, metrics.max_velocity / config_.max_velocity_x);
    double acceleration_score = std::min(1.0, metrics.max_acceleration / config_.max_acceleration_x);
    double jerk_score = std::max(0.0, 1.0 - metrics.max_jerk / config_.max_jerk_x);
    double vibration_score = std::max(0.0, 1.0 - metrics.vibration_rms / 1000.0);

    metrics.quality_score = (velocity_score + acceleration_score + jerk_score + vibration_score) / 4.0;

    return metrics;
}

PrintHeadKinematics::MotionQualityMetrics PrintHeadKinematics::AnalyzeSegmentQuality(size_t segment_index) const {
    MotionQualityMetrics metrics;

    if (segment_index >= segments_.size()) {
        return metrics;
    }

    const auto& segment = segments_[segment_index];

    metrics.total_time = segment.duration;
    metrics.total_distance = segment.distance;
    metrics.max_velocity = segment.max_velocity;
    metrics.max_acceleration = segment.max_acceleration;
    metrics.max_jerk = segment.max_jerk;
    metrics.average_velocity = segment.distance / segment.duration;

    // Calculate segment-specific vibration
    std::vector<double> jerk_samples;
    for (double t = 0.0; t <= segment.duration; t += 0.001) {
        double time = segment.start.time + t;
        geometry::Point3D jerk = GetJerk(time);
        double jerk_magnitude = std::sqrt(jerk.x * jerk.x + jerk.y * jerk.y + jerk.z * jerk.z);
        jerk_samples.push_back(jerk_magnitude);
    }

    // Calculate RMS vibration for segment
    double sum_squared = 0.0;
    for (double jerk : jerk_samples) {
        sum_squared += jerk * jerk;
    }
    metrics.vibration_rms = std::sqrt(sum_squared / jerk_samples.size());

    // Calculate segment quality score
    double velocity_score = std::min(1.0, segment.max_velocity / config_.max_velocity_x);
    double acceleration_score = std::min(1.0, segment.max_acceleration / config_.max_acceleration_x);
    double jerk_score = std::max(0.0, 1.0 - segment.max_jerk / config_.max_jerk_x);
    double vibration_score = std::max(0.0, 1.0 - metrics.vibration_rms / 1000.0);

    metrics.quality_score = (velocity_score + acceleration_score + jerk_score + vibration_score) / 4.0;

    return metrics;
}

PrintHeadKinematics::VibrationAnalysis PrintHeadKinematics::AnalyzeVibrations() const {
    VibrationAnalysis analysis;

    if (segments_.empty()) {
        return analysis;
    }

    // Sample jerk throughout the motion
    std::vector<double> jerk_samples;
    std::vector<double> time_samples;

    double total_time = 0.0;
    for (const auto& segment : segments_) {
        total_time += segment.duration;
    }

    for (double t = 0.0; t <= total_time; t += 0.0001) { // 0.1ms sampling
        geometry::Point3D jerk = GetJerk(t);
        double jerk_magnitude = std::sqrt(jerk.x * jerk.x + jerk.y * jerk.y + jerk.z * jerk.z);
        jerk_samples.push_back(jerk_magnitude);
        time_samples.push_back(t);
    }

    analysis.time_domain_signal = jerk_samples;

    // Calculate basic statistics
    double sum = 0.0;
    double sum_squared = 0.0;
    analysis.max_amplitude = 0.0;

    for (double jerk : jerk_samples) {
        sum += jerk;
        sum_squared += jerk * jerk;
        analysis.max_amplitude = std::max(analysis.max_amplitude, std::abs(jerk));
    }

    double mean = sum / jerk_samples.size();
    analysis.rms_vibration = std::sqrt(sum_squared / jerk_samples.size() - mean * mean);

    // Simple frequency analysis (peak detection)
    std::vector<double> frequency_spectrum(jerk_samples.size() / 2);
    for (size_t i = 0; i < frequency_spectrum.size(); ++i) {
        double magnitude = 0.0;
        for (size_t j = 0; j < jerk_samples.size(); ++j) {
            double phase = 2.0 * M_PI * i * j / jerk_samples.size();
            magnitude += jerk_samples[j] * std::cos(phase);
        }
        frequency_spectrum[i] = std::abs(magnitude) / jerk_samples.size();
    }

    analysis.frequency_spectrum = frequency_spectrum;

    // Find dominant frequency
    auto max_it = std::max_element(frequency_spectrum.begin(), frequency_spectrum.end());
    size_t max_index = std::distance(frequency_spectrum.begin(), max_it);
    analysis.resonance_frequency = static_cast<double>(max_index) / (2.0 * (total_time / jerk_samples.size()));

    // Estimate damping ratio from peak width
    size_t half_max_index = max_index;
    double half_max_value = *max_it / 2.0;

    while (half_max_index > 0 && frequency_spectrum[half_max_index - 1] > half_max_value) {
        half_max_index--;
    }

    double bandwidth = static_cast<double>(max_index - half_max_index) / (2.0 * (total_time / jerk_samples.size()));
    analysis.damping_ratio = bandwidth / (2.0 * analysis.resonance_frequency);

    return analysis;
}

PrintHeadKinematics::VibrationAnalysis PrintHeadKinematics::AnalyzeSegmentVibrations(size_t segment_index) const {
    VibrationAnalysis analysis;

    if (segment_index >= segments_.size()) {
        return analysis;
    }

    const auto& segment = segments_[segment_index];

    // Sample jerk throughout the segment
    std::vector<double> jerk_samples;
    std::vector<double> time_samples;

    for (double t = 0.0; t <= segment.duration; t += 0.0001) {
        double time = segment.start.time + t;
        geometry::Point3D jerk = GetJerk(time);
        double jerk_magnitude = std::sqrt(jerk.x * jerk.x + jerk.y * jerk.y + jerk.z * jerk.z);
        jerk_samples.push_back(jerk_magnitude);
        time_samples.push_back(time);
    }

    analysis.time_domain_signal = jerk_samples;

    // Calculate segment-specific statistics
    double sum = 0.0;
    double sum_squared = 0.0;
    analysis.max_amplitude = 0.0;

    for (double jerk : jerk_samples) {
        sum += jerk;
        sum_squared += jerk * jerk;
        analysis.max_amplitude = std::max(analysis.max_amplitude, std::abs(jerk));
    }

    double mean = sum / jerk_samples.size();
    analysis.rms_vibration = std::sqrt(sum_squared / jerk_samples.size() - mean * mean);

    return analysis;
}

void PrintHeadKinematics::SimulateThermalDynamics(double time_step) {
    // Simplified thermal model
    const double ambient_temp = thermal_state_.ambient_temperature;
    const double heat_loss_coefficient = 0.1; // W/K
    const double heater_power = config_.pressure_advance_enabled ? 30.0 : 0.0; // W

    // Heat loss
    double heat_loss = heat_loss_coefficient * (thermal_state_.nozzle_temperature - ambient_temp);

    // Net heat change
    double net_heat = heater_power - heat_loss;

    // Temperature change
    double temp_change = net_heat * time_step / config_.thermal_mass;

    // Update temperature
    thermal_state_.nozzle_temperature += temp_change;
    thermal_state_.heat_loss_rate = heat_loss;
    thermal_state_.power_input = heater_power;

    // Store temperature history
    thermal_state_.temperature_history.push_back(thermal_state_.nozzle_temperature);
    if (thermal_state_.temperature_history.size() > 1000) {
        thermal_state_.temperature_history.erase(thermal_state_.temperature_history.begin());
    }
}

PrintHeadKinematics::ThermalState PrintHeadKinematics::GetThermalState() const {
    return thermal_state_;
}

void PrintHeadKinematics::SimulatePressureAdvance(double target_velocity, double time_step) {
    if (!config_.pressure_advance_enabled) {
        return;
    }

    // Simplified pressure advance model
    double target_pressure = 101325.0 + config_.pressure_advance_factor * target_velocity;

    // Pressure error
    pressure_advance_state_.pressure_error = target_pressure - pressure_advance_state_.current_pressure;

    // Pressure adjustment (first-order response)
    double pressure_adjustment = pressure_advance_state_.pressure_error / config_.pressure_advance_smooth_time;
    pressure_advance_state_.current_pressure += pressure_adjustment * time_step;

    // Update target pressure
    pressure_advance_state_.target_pressure = target_pressure;

    // Filament compensation
    double pressure_ratio = pressure_advance_state_.current_pressure / 101325.0;
    pressure_advance_state_.compensated_extrusion = target_velocity * pressure_ratio * time_step;

    // Store pressure history
    pressure_advance_state_.pressure_history.push_back(pressure_advance_state_.current_pressure);
    if (pressure_advance_state_.pressure_history.size() > 1000) {
        pressure_advance_state_.pressure_history.erase(pressure_advance_state_.pressure_history.begin());
    }
}

PrintHeadKinematics::PressureAdvanceState PrintHeadKinematics::GetPressureAdvanceState() const {
    return pressure_advance_state_;
}

PrintHeadKinematics::CornerProfile PrintHeadKinematics::AnalyzeCorner(size_t waypoint_index) const {
    CornerProfile profile;

    if (waypoint_index < 1 || waypoint_index >= waypoints_.size() - 1) {
        return profile;
    }

    const auto& prev_wp = waypoints_[waypoint_index - 1];
    const auto& curr_wp = waypoints_[waypoint_index];
    const auto& next_wp = waypoints_[waypoint_index + 1];

    profile.entry_position = prev_wp.position;
    profile.exit_position = next_wp.position;
    profile.corner_position = curr_wp.position;

    // Calculate corner angle
    geometry::Point3D v1(prev_wp.position.x - curr_wp.position.x,
                        prev_wp.position.y - curr_wp.position.y,
                        prev_wp.position.z - curr_wp.position.z);
    geometry::Point3D v2(next_wp.position.x - curr_wp.position.x,
                        next_wp.position.y - curr_wp.position.y,
                        next_wp.position.z - curr_wp.position.z);

    double v1_mag = std::sqrt(v1.x * v1.x + v1.y * v1.y + v1.z * v1.z);
    double v2_mag = std::sqrt(v2.x * v2.x + v2.y * v2.y + v2.z * v2.z);

    if (v1_mag > 0.0 && v2_mag > 0.0) {
        double dot_product = (v1.x * v2.x + v1.y * v2.y + v1.z * v2.z) / (v1_mag * v2_mag);
        dot_product = std::clamp(dot_product, -1.0, 1.0);
        profile.corner_angle = std::acos(dot_product);
    }

    // Estimate corner radius based on velocities and acceleration limits
    profile.entry_velocity = prev_wp.feed_rate;
    profile.exit_velocity = next_wp.feed_rate;
    profile.corner_radius = (profile.entry_velocity * profile.entry_velocity) / (2.0 * config_.max_acceleration_x);

    // Calculate cornering velocity
    double corner_factor = std::cos(profile.corner_angle / 2.0);
    profile.cornering_velocity = std::min(profile.entry_velocity, profile.exit_velocity) * corner_factor;

    // Estimate cornering time
    profile.cornering_time = profile.corner_radius / profile.cornering_velocity;

    // Estimate cornering error
    profile.cornering_error = profile.corner_radius * (1.0 - corner_factor);

    return profile;
}

std::vector<PrintHeadKinematics::CornerProfile> PrintHeadKinematics::AnalyzeAllCorners() const {
    std::vector<CornerProfile> corners;

    for (size_t i = 1; i < waypoints_.size() - 1; ++i) {
        CornerProfile profile = AnalyzeCorner(i);
        if (profile.corner_angle < M_PI * 0.9) { // Only sharp corners
            corners.push_back(profile);
        }
    }

    return corners;
}

bool PrintHeadKinematics::OptimizePathForSpeed() {
    if (segments_.empty()) {
        return false;
    }

    // Optimize velocity profile for maximum speed while respecting constraints
    for (auto& segment : segments_) {
        // Increase velocity if possible
        double optimal_velocity = std::min({
            segment.max_velocity,
            config_.max_velocity_x,
            config_.max_velocity_y,
            config_.max_velocity_z
        });

        // Apply safety factor
        optimal_velocity *= 0.9;

        // Update segment velocity
        segment.max_velocity = optimal_velocity;

        // Recalculate duration
        if (segment.distance > 0.0) {
            segment.duration = segment.distance / optimal_velocity;
        }
    }

    return true;
}

bool PrintHeadKinematics::OptimizePathForAccuracy() {
    if (segments_.empty()) {
        return false;
    }

    // Optimize for accuracy by reducing speeds and accelerations
    for (auto& segment : segments_) {
        // Reduce velocity for better accuracy
        double accuracy_velocity = segment.max_velocity * 0.7;

        // Reduce acceleration for smoother motion
        double accuracy_acceleration = segment.max_acceleration * 0.8;

        // Apply conservative jerk limits
        double accuracy_jerk = segment.max_jerk * 0.6;

        // Update segment parameters
        segment.max_velocity = accuracy_velocity;
        segment.max_acceleration = accuracy_acceleration;
        segment.max_jerk = accuracy_jerk;

        // Recalculate duration with conservative acceleration
        double accel_time = accuracy_velocity / accuracy_acceleration;
        double accel_distance = 0.5 * accuracy_acceleration * accel_time * accel_time;

        if (segment.distance > 2.0 * accel_distance) {
            // Constant velocity phase exists
            double const_distance = segment.distance - 2.0 * accel_distance;
            double const_time = const_distance / accuracy_velocity;
            segment.duration = 2.0 * accel_time + const_time;
        } else {
            // Triangular velocity profile
            segment.duration = 2.0 * std::sqrt(segment.distance / accuracy_acceleration);
        }
    }

    return true;
}

bool PrintHeadKinematics::OptimizePathForSmoothness() {
    if (segments_.empty()) {
        return false;
    }

    // Optimize for smoothness by ensuring velocity continuity
    for (size_t i = 1; i < segments_.size() - 1; ++i) {
        auto& prev_segment = segments_[i - 1];
        auto& curr_segment = segments_[i];
        auto& next_segment = segments_[i + 1];

        // Ensure velocity continuity at segment boundaries
        double continuity_velocity = std::min({
            prev_segment.max_velocity,
            curr_segment.max_velocity,
            next_segment.max_velocity
        });

        // Apply continuity constraint
        prev_segment.max_velocity = continuity_velocity;
        curr_segment.max_velocity = continuity_velocity;
        next_segment.max_velocity = continuity_velocity;

        // Smooth acceleration transitions
        double smooth_acceleration = std::min({
            prev_segment.max_acceleration,
            curr_segment.max_acceleration,
            next_segment.max_acceleration
        }) * 0.9;

        prev_segment.max_acceleration = smooth_acceleration;
        curr_segment.max_acceleration = smooth_acceleration;
        next_segment.max_acceleration = smooth_acceleration;
    }

    return true;
}

bool PrintHeadKinematics::OptimizePathForEnergy() {
    if (segments_.empty()) {
        return false;
    }

    // Optimize for energy efficiency by minimizing acceleration and jerk
    for (auto& segment : segments_) {
        // Use optimal acceleration for energy efficiency
        double optimal_acceleration = config_.max_acceleration_x * 0.6;
        double optimal_jerk = config_.max_jerk_x * 0.5;

        // Calculate optimal velocity considering energy efficiency
        double energy_velocity = std::min(segment.max_velocity,
                                       std::sqrt(2.0 * optimal_acceleration * segment.distance));

        // Update segment parameters
        segment.max_velocity = energy_velocity;
        segment.max_acceleration = optimal_acceleration;
        segment.max_jerk = optimal_jerk;

        // Recalculate duration
        if (segment.distance > 0.0) {
            segment.duration = segment.distance / energy_velocity;
        }
    }

    return true;
}

void PrintHeadKinematics::SetPrintHeadConfig(const PrintHeadConfig& config) {
    config_ = config;
}

void PrintHeadKinematics::SetKinematicsType(KinematicsType type) {
    kinematics_type_ = type;
}

void PrintHeadKinematics::SetMotionPlanning(MotionPlanning algorithm) {
    motion_planning_ = algorithm;
}

void PrintHeadKinematics::EnablePressureAdvance(bool enable) {
    config_.pressure_advance_enabled = enable;
}

geometry::Point3D PrintHeadKinematics::InverseKinematics(const geometry::Point3D& cartesian_position) const {
    switch (kinematics_type_) {
        case KinematicsType::CARTESIAN:
            return cartesian_position;
        case KinematicsType::COREXY:
            return CalculateCoreXYKinematics(cartesian_position);
        case KinematicsType::DELTA:
            return CalculateDeltaKinematics(cartesian_position);
        default:
            return cartesian_position;
    }
}

geometry::Point3D PrintHeadKinematics::ForwardKinematics(const geometry::Point3D& motor_positions) const {
    switch (kinematics_type_) {
        case KinematicsType::CARTESIAN:
            return motor_positions;
        case KinematicsType::COREXY:
            return CalculateCartesianKinematics(motor_positions);
        case KinematicsType::DELTA:
            return CalculateCartesianKinematics(motor_positions);
        default:
            return motor_positions;
    }
}

std::vector<double> PrintHeadKinematics::CalculateMotorPositions(const geometry::Point3D& cartesian_position) const {
    geometry::Point3D motor_pos = InverseKinematics(cartesian_position);
    return {motor_pos.x, motor_pos.y, motor_pos.z};
}

PrintHeadKinematics::CollisionAvoidanceResult PrintHeadKinematics::CheckCollisions(const geometry::Point3D& position) const {
    CollisionAvoidanceResult result;

    // Check build volume boundaries
    if (position.x < 0 || position.x > printer_profile_.build_volume_x ||
        position.y < 0 || position.y > printer_profile_.build_volume_y ||
        position.z < 0 || position.z > printer_profile_.build_volume_z) {
        result.collision_detected = true;
        result.collision_point = position;
        result.avoidance_strategy = "Clamp to build volume";
        result.avoidance_position = geometry::Point3D{
            std::clamp(position.x, 0.0, printer_profile_.build_volume_x),
            std::clamp(position.y, 0.0, printer_profile_.build_volume_y),
            std::clamp(position.z, 0.0, printer_profile_.build_volume_z)
        };
    }

    // Check self-collision (simplified)
    if (CheckSelfCollision(position)) {
        result.collision_detected = true;
        result.collision_point = position;
        result.avoidance_strategy = "Retract to safe position";
        result.avoidance_position = geometry::Point3D{position.x, position.y, position.z + 5.0};
    }

    return result;
}

PrintHeadKinematics::CollisionAvoidanceResult PrintHeadKinematics::PlanCollisionAvoidance(const geometry::Point3D& target, const geometry::Point3D& obstacle) {
    CollisionAvoidanceResult result;

    // Calculate avoidance path
    geometry::Point3D avoidance_vector = {
        target.x - obstacle.x,
        target.y - obstacle.y,
        target.z - obstacle.z
    };

    double distance = std::sqrt(avoidance_vector.x * avoidance_vector.x +
                               avoidance_vector.y * avoidance_vector.y +
                               avoidance_vector.z * avoidance_vector.z);

    if (distance > 0.0) {
        // Normalize and scale
        double safety_distance = 10.0; // mm
        avoidance_vector.x = (avoidance_vector.x / distance) * safety_distance;
        avoidance_vector.y = (avoidance_vector.y / distance) * safety_distance;
        avoidance_vector.z = (avoidance_vector.z / distance) * safety_distance;

        result.avoidance_position = geometry::Point3D{
            obstacle.x + avoidance_vector.x,
            obstacle.y + avoidance_vector.y,
            obstacle.z + avoidance_vector.z
        };

        result.avoidance_strategy = "Vector avoidance";
        result.avoidance_time = distance / config_.max_velocity_x;
    }

    return result;
}

bool PrintHeadKinematics::CalibrateMotionParameters() {
    bool success = true;

    success &= CalibrateAcceleration();
    success &= CalibrateJerkLimits();
    success &= CalibratePressureAdvance();
    success &= CalibrateThermalParameters();

    return success;
}

bool PrintHeadKinematics::CalibrateAcceleration() {
    // Simplified acceleration calibration
    // In practice, this would involve actual printer testing
    config_.max_acceleration_x *= 0.9;
    config_.max_acceleration_y *= 0.9;
    config_.max_acceleration_z *= 0.9;

    return true;
}

bool PrintHeadKinematics::CalibrateJerkLimits() {
    // Simplified jerk calibration
    config_.max_jerk_x *= 0.8;
    config_.max_jerk_y *= 0.8;
    config_.max_jerk_z *= 0.8;

    return true;
}

bool PrintHeadKinematics::CalibratePressureAdvance() {
    if (!config_.pressure_advance_enabled) {
        return true;
    }

    // Simplified pressure advance calibration
    config_.pressure_advance_factor *= 0.95;
    config_.pressure_advance_smooth_time *= 1.05;

    return true;
}

bool PrintHeadKinematics::CalibrateThermalParameters() {
    // Simplified thermal calibration
    config_.thermal_mass *= 1.02;
    config_.heat_capacity *= 0.98;

    return true;
}

PrintHeadKinematics::PerformanceMetrics PrintHeadKinematics::GetPerformanceMetrics() const {
    return performance_metrics_;
}

std::vector<geometry::Point3D> PrintHeadKinematics::GetSimulatedPath() const {
    std::vector<geometry::Point3D> path;

    if (segments_.empty()) {
        return path;
    }

    // Sample positions along the path
    double total_time = 0.0;
    for (const auto& segment : segments_) {
        total_time += segment.duration;
    }

    for (double t = 0.0; t <= total_time; t += 0.01) {
        path.push_back(GetPosition(t));
    }

    return path;
}

std::vector<geometry::Point3D> PrintHeadKinematics::GetVelocityVectorField() const {
    std::vector<geometry::Point3D> velocity_field;

    if (segments_.empty()) {
        return velocity_field;
    }

    // Sample velocities along the path
    double total_time = 0.0;
    for (const auto& segment : segments_) {
        total_time += segment.duration;
    }

    for (double t = 0.0; t <= total_time; t += 0.1) {
        velocity_field.push_back(GetVelocity(t));
    }

    return velocity_field;
}

std::vector<geometry::Point3D> PrintHeadKinematics::GetAccelerationVectorField() const {
    std::vector<geometry::Point3D> acceleration_field;

    if (segments_.empty()) {
        return acceleration_field;
    }

    // Sample accelerations along the path
    double total_time = 0.0;
    for (const auto& segment : segments_) {
        total_time += segment.duration;
    }

    for (double t = 0.0; t <= total_time; t += 0.1) {
        acceleration_field.push_back(GetAcceleration(t));
    }

    return acceleration_field;
}

std::vector<geometry::Point3D> PrintHeadKinematics::GetVibrationDisplacement() const {
    std::vector<geometry::Point3D> vibration_displacement;

    if (segments_.empty()) {
        return vibration_displacement;
    }

    // Calculate vibration displacement from jerk
    double total_time = 0.0;
    for (const auto& segment : segments_) {
        total_time += segment.duration;
    }

    for (double t = 0.0; t <= total_time; t += 0.001) {
        geometry::Point3D jerk = GetJerk(t);
        geometry::Point3D displacement = {
            jerk.x * 0.0001,  // Simplified displacement calculation
            jerk.y * 0.0001,
            jerk.z * 0.0001
        };
        vibration_displacement.push_back(displacement);
    }

    return vibration_displacement;
}

void PrintHeadKinematics::EnableDebugMode(bool enable) {
    debug_mode_ = enable;
}

void PrintHeadKinematics::SetDebugOutputCallback(std::function<void(const std::string&)> callback) {
    debug_callback_ = callback;
}

void PrintHeadKinematics::SetMotionCompleteCallback(std::function<void()> callback) {
    motion_complete_callback_ = callback;
}

void PrintHeadKinematics::SetWaypointReachedCallback(std::function<void(const Waypoint&)> callback) {
    waypoint_reached_callback_ = callback;
}

void PrintHeadKinematics::SetQualityAlertCallback(std::function<void(const std::string&, double)> callback) {
    quality_alert_callback_ = callback;
}

// Private implementation methods
bool PrintHeadKinematics::PlanTrapezoidalMotion(const std::vector<geometry::Point3D>& path_points,
                                                const std::vector<double>& feed_rates,
                                                const std::vector<bool>& extrusion_flags) {
    segments_.clear();

    for (size_t i = 1; i < path_points.size(); ++i) {
        MotionSegment segment;
        segment.start = waypoints_[i - 1];
        segment.end = waypoints_[i];

        // Calculate distance
        segment.distance = CalculateDistance(segment.start.position, segment.end.position);

        // Calculate velocity limits
        segment.max_velocity = std::min(feed_rates[i], config_.max_velocity_x);
        segment.max_velocity = std::min(segment.max_velocity, config_.max_velocity_y);
        segment.max_velocity = std::min(segment.max_velocity, config_.max_velocity_z);

        // Calculate acceleration limits
        segment.max_acceleration = config_.max_acceleration_x;
        segment.max_jerk = config_.max_jerk_x;

        // Calculate extrusion amount
        segment.end.extrusion_amount = segment.start.extrusion_amount;
        if (extrusion_flags[i]) {
            double extrusion_per_mm = 0.1; // Simplified extrusion calculation
            segment.end.extrusion_amount += segment.distance * extrusion_per_mm;
        }

        // Calculate duration using trapezoidal profile
        double accel_time = segment.max_velocity / segment.max_acceleration;
        double accel_distance = 0.5 * segment.max_acceleration * accel_time * accel_time;

        if (segment.distance > 2.0 * accel_distance) {
            // Trapezoidal profile with constant velocity phase
            double const_distance = segment.distance - 2.0 * accel_distance;
            double const_time = const_distance / segment.max_velocity;
            segment.duration = 2.0 * accel_time + const_time;
        } else {
            // Triangular profile
            segment.duration = 2.0 * std::sqrt(segment.distance / segment.max_acceleration);
            segment.max_velocity = segment.max_acceleration * segment.duration / 2.0;
        }

        segment.end.time = segment.start.time + segment.duration;

        segments_.push_back(segment);
    }

    return true;
}

bool PrintHeadKinematics::PlanSCurveMotion(const std::vector<geometry::Point3D>& path_points,
                                            const std::vector<double>& feed_rates,
                                            const std::vector<bool>& extrusion_flags) {
    segments_.clear();

    for (size_t i = 1; i < path_points.size(); ++i) {
        MotionSegment segment;
        segment.start = waypoints_[i - 1];
        segment.end = waypoints_[i];

        // Calculate distance
        segment.distance = CalculateDistance(segment.start.position, segment.end.position);

        // Calculate velocity limits
        segment.max_velocity = std::min(feed_rates[i], config_.max_velocity_x);
        segment.max_velocity = std::min(segment.max_velocity, config_.max_velocity_y);
        segment.max_velocity = std::min(segment.max_velocity, config_.max_velocity_z);

        // Calculate acceleration and jerk limits
        segment.max_acceleration = config_.max_acceleration_x;
        segment.max_jerk = config_.max_jerk_x;

        // Calculate extrusion amount
        segment.end.extrusion_amount = segment.start.extrusion_amount;
        if (extrusion_flags[i]) {
            double extrusion_per_mm = 0.1;
            segment.end.extrusion_amount += segment.distance * extrusion_per_mm;
        }

        // Calculate S-curve coefficients
        segment.coefficients = CalculateSCurveCoefficients(
            segment.distance,
            segment.start.feed_rate,
            segment.end.feed_rate,
            segment.max_velocity,
            segment.max_acceleration,
            segment.max_jerk
        );

        // Estimate duration from S-curve
        segment.duration = segment.distance / segment.max_velocity * 1.2; // Approximate

        segment.end.time = segment.start.time + segment.duration;

        segments_.push_back(segment);
    }

    return true;
}

bool PrintHeadKinematics::PlanJerkLimitedMotion(const std::vector<geometry::Point3D>& path_points,
                                                const std::vector<double>& feed_rates,
                                                const std::vector<bool>& extrusion_flags) {
    // Simplified jerk-limited motion planning
    return PlanSCurveMotion(path_points, feed_rates, extrusion_flags);
}

bool PrintHeadKinematics::PlanMinimumJerkMotion(const std::vector<geometry::Point3D>& path_points,
                                                const std::vector<double>& feed_rates,
                                                const std::vector<bool>& extrusion_flags) {
    segments_.clear();

    for (size_t i = 1; i < path_points.size(); ++i) {
        MotionSegment segment;
        segment.start = waypoints_[i - 1];
        segment.end = waypoints_[i];

        // Calculate distance
        segment.distance = CalculateDistance(segment.start.position, segment.end.position);

        // Use minimum jerk trajectory
        segment.duration = 1.0; // Fixed duration for minimum jerk
        segment.max_velocity = segment.distance / segment.duration;
        segment.max_acceleration = 4.0 * segment.distance / (segment.duration * segment.duration);
        segment.max_jerk = 8.0 * segment.distance / (segment.duration * segment.duration * segment.duration);

        // Calculate minimum jerk coefficients
        segment.coefficients = CalculateMinimumJerkCoefficients(
            segment.distance,
            segment.duration,
            segment.start.position,
            segment.end.position
        );

        // Calculate extrusion amount
        segment.end.extrusion_amount = segment.start.extrusion_amount;
        if (extrusion_flags[i]) {
            double extrusion_per_mm = 0.1;
            segment.end.extrusion_amount += segment.distance * extrusion_per_mm;
        }

        segment.end.time = segment.start.time + segment.duration;

        segments_.push_back(segment);
    }

    return true;
}

std::vector<double> PrintHeadKinematics::CalculateSCurveCoefficients(double distance, double start_vel, double end_vel,
                                                                     double max_vel, double max_acc, double max_jerk) {
    std::vector<double> coefficients(7, 0.0); // 7th order polynomial

    // Simplified S-curve coefficient calculation
    double avg_vel = (start_vel + end_vel) / 2.0;
    double vel_change = end_vel - start_vel;

    coefficients[0] = start_vel;
    coefficients[1] = max_acc;
    coefficients[2] = max_jerk;
    coefficients[3] = -6.0 * max_jerk / (distance * distance * distance);
    coefficients[4] = 0.0;
    coefficients[5] = 0.0;
    coefficients[6] = 0.0;

    return coefficients;
}

std::vector<double> PrintHeadKinematics::CalculateMinimumJerkCoefficients(double distance, double duration,
                                                                        const geometry::Point3D& start_pos,
                                                                        const geometry::Point3D& end_pos) {
    std::vector<double> coefficients(6, 0.0); // 5th order polynomial for minimum jerk

    // Minimum jerk trajectory coefficients
    double T = duration;
    double d = distance;

    coefficients[0] = 0.0;
    coefficients[1] = 0.0;
    coefficients[2] = 0.0;
    coefficients[3] = 10.0 * d / (T * T * T);
    coefficients[4] = -15.0 * d / (T * T * T * T);
    coefficients[5] = 6.0 * d / (T * T * T * T * T);

    return coefficients;
}

void PrintHeadKinematics::SimulateMotionSegment(const MotionSegment& segment, double time) {
    // Simulate motion within a segment
    double segment_time = time - segment.start.time;
    double t = std::clamp(segment_time / segment.duration, 0.0, 1.0);

    // Update position
    current_position_ = GetPosition(time);

    // Update velocity
    current_velocity_ = GetVelocity(time);

    // Update acceleration
    current_acceleration_ = GetAcceleration(time);

    // Update jerk
    current_jerk_ = GetJerk(time);

    // Update extrusion
    current_extrusion_ = GetExtrusionAmount(time);

    // Simulate thermal effects
    SimulateThermalDynamics(0.001); // 1ms time step

    // Simulate pressure advance
    double feed_rate = GetFeedRate(time);
    SimulatePressureAdvance(feed_rate, 0.001);

    // Simulate vibrations
    SimulateVibrations(0.001);
}

void PrintHeadKinematics::UpdateCurrentState(double time) {
    if (segments_.empty()) {
        return;
    }

    // Find current segment
    for (size_t i = 0; i < segments_.size(); ++i) {
        if (time >= segments_[i].start.time && time <= segments_[i].end.time) {
            current_segment_ = i;
            SimulateMotionSegment(segments_[i], time);
            break;
        }
    }

    // Check if simulation is complete
    if (time >= segments_.back().end.time && motion_complete_callback_) {
        motion_complete_callback_();
    }
}

void PrintHeadKinematics::SimulateVibrations(double time_step) {
    // Simplified vibration simulation
    // In practice, this would involve solving differential equations

    double vibration_amplitude = 0.001; // 1mm base amplitude
    double vibration_frequency = 50.0;  // 50 Hz typical frequency

    // Calculate vibration displacement
    double vibration_displacement = vibration_amplitude *
                                   std::sin(2.0 * M_PI * vibration_frequency * current_time_);

    // Apply vibration to current position (simplified)
    current_position_.x += vibration_displacement * 0.1;
    current_position_.y += vibration_displacement * 0.1;
}

void PrintHeadKinematics::SimulateThermalEffects(double time_step) {
    // Simplified thermal expansion simulation
    double thermal_expansion_coeff = 1.2e-5; // 1/°C for steel
    double temp_diff = thermal_state_.nozzle_temperature - 20.0; // Reference temp 20°C

    double expansion_factor = 1.0 + thermal_expansion_coeff * temp_diff;

    // Apply thermal expansion to position (simplified)
    current_position_.x *= expansion_factor;
    current_position_.y *= expansion_factor;
}

geometry::Point3D PrintHeadKinematics::CalculateCartesianKinematics(const geometry::Point3D& motor_positions) const {
    return motor_positions;
}

geometry::Point3D PrintHeadKinematics::CalculateCoreXYKinematics(const geometry::Point3D& motor_positions) const {
    // CoreXY kinematics transformation
    double x = (motor_positions.x + motor_positions.y) / 2.0;
    double y = (motor_positions.x - motor_positions.y) / 2.0;
    double z = motor_positions.z;

    return geometry::Point3D{x, y, z};
}

geometry::Point3D PrintHeadKinematics::CalculateDeltaKinematics(const geometry::Point3D& motor_positions) const {
    // Simplified delta kinematics (requires more complex calculations)
    return geometry::Point3D{motor_positions.x, motor_positions.y, motor_positions.z};
}

void PrintHeadKinematics::AssessMotionQuality() {
    quality_metrics_ = AnalyzeMotionQuality();
    DetectQualityIssues();
    CalculateAccuracyMetrics();
    CalculateVibrationMetrics();
}

void PrintHeadKinematics::DetectQualityIssues() {
    // Detect quality issues based on motion analysis
    if (quality_metrics_.max_velocity > config_.max_velocity_x * 0.95) {
        TriggerQualityAlert("High velocity detected", 0.8);
    }

    if (quality_metrics_.max_acceleration > config_.max_acceleration_x * 0.9) {
        TriggerQualityAlert("High acceleration detected", 0.7);
    }

    if (quality_metrics_.vibration_rms > 100.0) {
        TriggerQualityAlert("High vibration levels detected", 0.9);
    }

    if (quality_metrics_.cornering_error > 0.1) {
        TriggerQualityAlert("Cornering error detected", 0.6);
    }
}

void PrintHeadKinematics::CalculateAccuracyMetrics() {
    // Simplified accuracy calculation
    double velocity_error = std::abs(quality_metrics_.max_velocity - config_.max_velocity_x) / config_.max_velocity_x;
    double acceleration_error = std::abs(quality_metrics_.max_acceleration - config_.max_acceleration_x) / config_.max_acceleration_x;
    double jerk_error = std::abs(quality_metrics_.max_jerk - config_.max_jerk_x) / config_.max_jerk_x;

    quality_metrics_.accuracy_score = 1.0 - (velocity_error + acceleration_error + jerk_error) / 3.0;
    quality_metrics_.accuracy_score = std::max(0.0, quality_metrics_.accuracy_score);
}

void PrintHeadKinematics::CalculateVibrationMetrics() {
    // Calculate vibration metrics from quality analysis
    vibration_analysis_ = AnalyzeVibrations();
}

bool PrintHeadKinematics::CheckSelfCollision(const geometry::Point3D& position) const {
    // Simplified self-collision check
    // In practice, this would involve checking against printer geometry
    return false;
}

bool PrintHeadKinematics::CheckBuildVolumeCollision(const geometry::Point3D& position) const {
    return position.x < 0 || position.x > printer_profile_.build_volume_x ||
           position.y < 0 || position.y > printer_profile_.build_volume_y ||
           position.z < 0 || position.z > printer_profile_.build_volume_z;
}

bool PrintHeadKinematics::CheckPrintCollision(const geometry::Point3D& position) const {
    // Simplified print collision check
    // In practice, this would involve checking against printed geometry
    return false;
}

bool PrintHeadKinematics::OptimizeVelocityProfile() {
    if (segments_.empty()) {
        return false;
    }

    // Optimize velocity profile for smoothness and efficiency
    for (size_t i = 1; i < segments_.size() - 1; ++i) {
        auto& prev_segment = segments_[i - 1];
        auto& curr_segment = segments_[i];
        auto& next_segment = segments_[i + 1];

        // Ensure velocity continuity
        double continuity_velocity = std::min({
            prev_segment.max_velocity,
            curr_segment.max_velocity,
            next_segment.max_velocity
        }) * 0.9;

        prev_segment.max_velocity = continuity_velocity;
        curr_segment.max_velocity = continuity_velocity;
        next_segment.max_velocity = continuity_velocity;
    }

    return true;
}

bool PrintHeadKinematics::OptimizeAccelerationProfile() {
    if (segments_.empty()) {
        return false;
    }

    // Optimize acceleration profile for smoothness
    double optimal_acceleration = config_.max_acceleration_x * 0.8;

    for (auto& segment : segments_) {
        segment.max_acceleration = optimal_acceleration;
    }

    return true;
}

bool PrintHeadKinematics::OptimizeCornerHandling() {
    // Optimize corner handling for better quality
    auto corners = AnalyzeAllCorners();

    for (const auto& corner : corners) {
        // Find segments connected to this corner
        for (auto& segment : segments_) {
            // Apply corner velocity limits
            if (corner.cornering_velocity < segment.max_velocity) {
                segment.max_velocity = corner.cornering_velocity;
            }
        }
    }

    return true;
}

bool PrintHeadKinematics::OptimizeForVibration() {
    if (segments_.empty()) {
        return false;
    }

    // Optimize motion to minimize vibrations
    for (auto& segment : segments_) {
        // Reduce jerk to minimize vibrations
        segment.max_jerk = config_.max_jerk_x * 0.6;

        // Smooth acceleration profile
        segment.max_acceleration = config_.max_acceleration_x * 0.8;

        // Adjust velocity for smoother motion
        segment.max_velocity = std::min(segment.max_velocity, 50.0);
    }

    return true;
}

// Utility methods
double PrintHeadKinematics::CalculateDistance(const geometry::Point3D& p1, const geometry::Point3D& p2) const {
    double dx = p2.x - p1.x;
    double dy = p2.y - p1.y;
    double dz = p2.z - p1.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

double PrintHeadKinematics::CalculateAngle(const geometry::Point3D& v1, const geometry::Point3D& v2) const {
    double dot = v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
    double mag1 = std::sqrt(v1.x * v1.x + v1.y * v1.y + v1.z * v1.z);
    double mag2 = std::sqrt(v2.x * v2.x + v2.y * v2.y + v2.z * v2.z);

    if (mag1 > 0.0 && mag2 > 0.0) {
        double cos_angle = dot / (mag1 * mag2);
        cos_angle = std::clamp(cos_angle, -1.0, 1.0);
        return std::acos(cos_angle);
    }

    return 0.0;
}

double PrintHeadKinematics::CalculateCurvature(const geometry::Point3D& p1, const geometry::Point3D& p2, const geometry::Point3D& p3) const {
    // Calculate curvature using three points
    geometry::Point3D v1 = {p2.x - p1.x, p2.y - p1.y, p2.z - p1.z};
    geometry::Point3D v2 = {p3.x - p2.x, p3.y - p2.y, p3.z - p2.z};

    double cross_x = v1.y * v2.z - v1.z * v2.y;
    double cross_y = v1.z * v2.x - v1.x * v2.z;
    double cross_z = v1.x * v2.y - v1.y * v2.x;

    double cross_mag = std::sqrt(cross_x * cross_x + cross_y * cross_y + cross_z * cross_z);
    double v1_mag = std::sqrt(v1.x * v1.x + v1.y * v1.y + v1.z * v1.z);
    double v2_mag = std::sqrt(v2.x * v2.x + v2.y * v2.y + v2.z * v2.z);

    if (v1_mag > 0.0 && v2_mag > 0.0) {
        return cross_mag / (v1_mag * v2_mag);
    }

    return 0.0;
}

double PrintHeadKinematics::CalculateTimeForSCurve(const std::vector<double>& coefficients, double position) const {
    // Simplified time calculation for S-curve
    if (coefficients.size() >= 3) {
        return position / coefficients[0]; // Linear approximation
    }
    return position;
}

geometry::Point3D PrintHeadKinematics::InterpolatePosition(const Waypoint& start, const Waypoint& end, double t) const {
    return geometry::Point3D{
        start.position.x + (end.position.x - start.position.x) * t,
        start.position.y + (end.position.y - start.position.y) * t,
        start.position.z + (end.position.z - start.position.z) * t
    };
}

geometry::Point3D PrintHeadKinematics::InterpolateVelocity(const Waypoint& start, const Waypoint& end, double t) const {
    return geometry::Point3D{
        start.velocity.x + (end.velocity.x - start.velocity.x) * t,
        start.velocity.y + (end.velocity.y - start.velocity.y) * t,
        start.velocity.z + (end.velocity.z - start.velocity.z) * t
    };
}

geometry::Point3D PrintHeadKinematics::InterpolateAcceleration(const Waypoint& start, const Waypoint& end, double t) const {
    return geometry::Point3D{
        start.acceleration.x + (end.acceleration.x - start.acceleration.x) * t,
        start.acceleration.y + (end.acceleration.y - start.acceleration.y) * t,
        start.acceleration.z + (end.acceleration.z - start.acceleration.z) * t
    };
}

void PrintHeadKinematics::UpdatePerformanceMetrics() {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration<double>(now - last_performance_update_).count();

    if (elapsed > 1.0) { // Update every second
        performance_metrics_.cpu_usage = 50.0; // Simplified CPU usage
        performance_metrics_.memory_usage = segments_.size() * sizeof(MotionSegment) / (1024.0 * 1024.0);
        performance_metrics_.max_lookahead_time = 0.1; // Simplified
        last_performance_update_ = now;
    }
}

void PrintHeadKinematics::LogDebugMessage(const std::string& message) const {
    if (debug_mode_ && debug_callback_) {
        debug_callback_(message);
    }
}

void PrintHeadKinematics::TriggerQualityAlert(const std::string& alert, double severity) {
    if (quality_alert_callback_) {
        quality_alert_callback_(alert, severity);
    }
}

bool PrintHeadKinematics::ValidateMotionPlan() const {
    if (segments_.empty()) {
        return false;
    }

    // Check for time continuity
    for (size_t i = 1; i < segments_.size(); ++i) {
        if (std::abs(segments_[i].start.time - segments_[i-1].end.time) > 0.001) {
            return false;
        }
    }

    // Check for position continuity
    for (size_t i = 1; i < segments_.size(); ++i) {
        double distance = CalculateDistance(segments_[i].start.position, segments_[i-1].end.position);
        if (distance > 0.001) {
            return false;
        }
    }

    return true;
}

bool PrintHeadKinematics::ValidateKinematicsConfig() const {
    if (config_.mass <= 0.0) {
        LogDebugMessage("Invalid print head mass");
        return false;
    }

    if (config_.max_velocity_x <= 0.0 || config_.max_velocity_y <= 0.0 || config_.max_velocity_z <= 0.0) {
        LogDebugMessage("Invalid velocity limits");
        return false;
    }

    if (config_.max_acceleration_x <= 0.0 || config_.max_acceleration_y <= 0.0 || config_.max_acceleration_z <= 0.0) {
        LogDebugMessage("Invalid acceleration limits");
        return false;
    }

    return true;
}

bool PrintHeadKinematics::ValidatePathPoints(const std::vector<geometry::Point3D>& points) const {
    if (points.size() < 2) {
        LogDebugMessage("Path must contain at least 2 points");
        return false;
    }

    // Check for invalid points
    for (const auto& point : points) {
        if (std::isnan(point.x) || std::isnan(point.y) || std::isnan(point.z)) {
            LogDebugMessage("Path contains NaN values");
            return false;
        }
    }

    return true;
}

} // namespace simulation
} // namespace turbo_snail