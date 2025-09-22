/**
 * @file time_estimator.hpp
 * @brief Industrial-grade print time estimation with acceleration/deceleration modeling
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <chrono>
#include <functional>
#include <map>
#include <unordered_map>

#include "core/geometry/geometry_types.hpp"
#include "core/config/printer_profile.hpp"
#include "engine/config/print_config.hpp"

namespace turbo_snail {
namespace production {

/**
 * @brief Printer motion dynamics parameters
 */
struct MotionDynamics {
    // Acceleration (mm/s²)
    double print_acceleration = 1000.0;
    double travel_acceleration = 3000.0;
    double retract_acceleration = 1500.0;

    // Jerk (mm/s³) - for printers with jerk control
    double print_jerk = 10.0;
    double travel_jerk = 20.0;

    // Maximum speeds (mm/s)
    double max_print_speed = 100.0;
    double max_travel_speed = 200.0;
    double max_retract_speed = 50.0;

    // Minimum speeds (mm/s)
    double min_print_speed = 5.0;
    double min_travel_speed = 10.0;

    // Cornering behavior
    double cornering_factor = 0.2;  // 0-1, higher = faster corners
    bool pressure_advance = false;
    double pressure_advance_factor = 0.04;
};

/**
 * @brief Detailed time breakdown for print analysis
 */
struct TimeBreakdown {
    // Total times (seconds)
    double total_time = 0.0;
    double extrusion_time = 0.0;
    double travel_time = 0.0;
    double retraction_time = 0.0;

    // Layer-specific times
    std::vector<double> layer_times;
    std::vector<double> layer_extrusion_times;
    std::vector<double> layer_travel_times;

    // Operation-specific times
    double first_layer_time = 0.0;
    double perimeter_time = 0.0;
    double infill_time = 0.0;
    double support_time = 0.0;
    double skirt_time = 0.0;

    // Non-printing times
    double heating_time = 0.0;
    double cooling_time = 0.0;
    double homing_time = 5.0;  // Fixed time for homing sequence
    double cleaning_time = 10.0;  // Nozzle cleaning/purging

    // Acceleration/deceleration overhead
    double acceleration_overhead = 0.0;
    double corner_slowdown_time = 0.0;

    // Speed statistics
    double avg_print_speed = 0.0;
    double max_used_speed = 0.0;
    double min_used_speed = 0.0;

    // Layer statistics
    size_t fastest_layer = 0;
    size_t slowest_layer = 0;
    double fastest_layer_time = 0.0;
    double slowest_layer_time = 0.0;
};

/**
 * @brief Speed optimization profile
 */
struct SpeedProfile {
    std::string name;

    // Speed multipliers for different operations
    double perimeter_multiplier = 1.0;
    double infill_multiplier = 1.0;
    double support_multiplier = 1.0;
    double first_layer_multiplier = 0.5;
    double travel_multiplier = 1.0;

    // Quality vs speed tradeoff (0.0 = max quality, 1.0 = max speed)
    double quality_speed_tradeoff = 0.5;

    // Acceleration adjustments
    double acceleration_multiplier = 1.0;
    double jerk_multiplier = 1.0;

    // Cooling considerations
    bool minimum_layer_time_enabled = true;
    double minimum_layer_time = 5.0;
};

/**
 * @brief Industrial-grade print time estimator
 *
 * Features:
 * - Physics-based acceleration/deceleration modeling
 * - Jerk-limited motion planning
 * - Pressure advance compensation
 * - Layer-by-layer time analysis
 * - Speed optimization profiles
 * - Real-time estimation updates
 */
class TimeEstimator {
public:
    TimeEstimator();
    ~TimeEstimator() = default;

    /**
     * @brief Estimate print time with high accuracy
     * @param gcode G-code to analyze
     * @param printer_profile Printer configuration
     * @param motion_dynamics Printer motion parameters
     * @return Detailed time breakdown
     */
    TimeBreakdown estimate_time(const std::string& gcode,
                               const config::PrinterProfile& printer_profile,
                               const MotionDynamics& motion_dynamics = MotionDynamics());

    /**
     * @brief Estimate time from sliced contours (bypassing G-code generation)
     * @param layer_contours Sliced layer contours
     * @param layer_heights Layer Z-heights
     * @param print_settings Print configuration
     * @param printer_profile Printer configuration
     * @return Time estimation breakdown
     */
    TimeBreakdown estimate_from_contours(const std::vector<geometry::Polygons>& layer_contours,
                                        const std::vector<double>& layer_heights,
                                        const config::PrintConfig& print_settings,
                                        const config::PrinterProfile& printer_profile);

    /**
     * @brief Add speed optimization profile
     */
    void add_speed_profile(const SpeedProfile& profile);

    /**
     * @brief Get recommended speed profile based on requirements
     * @param quality_required Quality priority (0-1)
     * @param speed_required Speed priority (0-1)
     * @param material_sensitive Material considerations
     * @return Best matching speed profile
     */
    SpeedProfile get_optimal_profile(double quality_required = 0.5,
                                    double speed_required = 0.5,
                                    bool material_sensitive = true) const;

    /**
     * @brief Update estimation in real-time during printing
     * @param current_layer Current layer being printed
     * @param actual_layer_time Actual time taken for current layer
     * @param remaining_layers Estimate of remaining layers
     * @return Updated time breakdown
     */
    TimeBreakdown update_real_time_estimate(size_t current_layer,
                                            double actual_layer_time,
                                            size_t remaining_layers);

    /**
     * @brief Calculate time impact of setting changes
     * @param original_breakdown Original time estimation
     * @param setting_changes Map of setting changes
     * @return Estimated time difference
     */
    double calculate_setting_impact(const TimeBreakdown& original_breakdown,
                                   const std::map<std::string, double>& setting_changes);

    /**
     * @brief Set progress callback for long operations
     */
    void set_progress_callback(std::function<void(double)> callback);

    /**
     * @brief Enable/disable detailed logging
     */
    void enable_detailed_logging(bool enable) { detailed_logging_ = enable; }

    /**
     * @brief Get estimation accuracy statistics
     */
    struct AccuracyStats {
        double average_error_percent = 0.0;
        double max_error_percent = 0.0;
        size_t estimation_count = 0;
        std::vector<double> recent_errors;
    };

    AccuracyStats get_accuracy_stats() const { return accuracy_stats_; }

    /**
     * @brief Submit actual print time for accuracy improvement
     * @param estimated_time Originally estimated time
     * @param actual_time Actual print time
     * @param print_conditions Conditions during print
     */
    void submit_print_result(double estimated_time, double actual_time,
                            const std::map<std::string, std::string>& print_conditions = {});

private:
    std::map<std::string, SpeedProfile> speed_profiles_;
    std::function<void(double)> progress_callback_;
    bool detailed_logging_ = false;
    AccuracyStats accuracy_stats_;

    // Current estimation context
    TimeBreakdown current_breakdown_;
    config::PrinterProfile current_printer_;
    MotionDynamics current_dynamics_;

    // Internal analysis methods
    void analyze_gcode_moves(const std::string& gcode, TimeBreakdown& breakdown);
    void analyze_layer_timing(const std::vector<geometry::Polygons>& layer_contours,
                             const std::vector<double>& layer_heights,
                             const config::PrintConfig& settings,
                             TimeBreakdown& breakdown);

    // Physics-based time calculations
    double calculate_move_time_with_acceleration(const geometry::Point3D& from,
                                                const geometry::Point3D& to,
                                                double target_speed,
                                                const MotionDynamics& dynamics,
                                                bool is_extrusion = true);

    double calculate_jerk_limited_time(double distance, double max_speed,
                                     double acceleration, double jerk);

    double calculate_pressure_advance_time(double distance, double speed,
                                         double pressure_advance_factor);

    // Speed optimization
    void optimize_speeds_for_geometry(const std::vector<geometry::Polygons>& layer_contours,
                                    TimeBreakdown& breakdown);

    void apply_speed_profile(const SpeedProfile& profile, TimeBreakdown& breakdown);

    // Layer time analysis
    void analyze_layer_characteristics(const geometry::Polygons& contours,
                                      double layer_height,
                                      size_t layer_index,
                                      TimeBreakdown& breakdown);

    // Real-time estimation
    void update_accuracy_model(double estimated_time, double actual_time);
    double predict_adjustment_factor(const std::map<std::string, std::string>& conditions);

    // Utility methods
    void update_progress(double progress);
    void log_estimation_details(const TimeBreakdown& breakdown);

    // Motion planning helpers
    bool needs_acceleration_phase(double distance, double max_speed, double acceleration) const;
    bool needs_deceleration_phase(double distance, double max_speed, double acceleration) const;
    double calculate_acceleration_distance(double initial_speed, double final_speed, double acceleration) const;

    // Validation
    bool validate_gcode_for_analysis(const std::string& gcode, std::string& error) const;
    bool validate_motion_parameters(const MotionDynamics& dynamics, std::string& error) const;
};

/**
 * @brief Factory functions for common speed profiles
 */
namespace speed_profiles {
    SpeedProfile create_quality_profile();
    SpeedProfile create_speed_profile();
    SpeedProfile create_balanced_profile();
    SpeedProfile create_draft_profile();
    SpeedProfile create_material_sensitive_profile();
}

} // namespace production
} // namespace turbo_snail