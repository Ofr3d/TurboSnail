/**
 * @file industrial_optimization_manager.hpp
 * @brief Industrial-grade G-code optimization system for TurboSnail
 *
 * Provides advanced motion planning, speed optimization, quality enhancement,
 * and output optimization for production-quality G-code generation.
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace optimization {

/**
 * @brief Motion control parameters for advanced movement
 */
struct MotionControlParams {
    bool enable_pressure_advance = false;
    double pressure_advance_factor = 0.05;
    bool enable_z_hop = false;
    double z_hop_height = 0.4;
    bool enable_coasting = false;
    double coasting_distance = 0.2;
    bool enable_wiping = false;
    double wipe_distance = 1.0;
    double corner_speed_factor = 0.5;
    bool enable_linear_advance = false;
    double linear_advance_factor = 0.04;
    double minimum_travel_distance = 2.0;
    bool enable_arc_fitting = false;
    double arc_fitting_tolerance = 0.01;
};

/**
 * @brief Speed optimization parameters
 */
struct SpeedOptimizationParams {
    bool enable_adaptive_speed = true;
    double small_feature_threshold = 2.0;
    double small_feature_speed_factor = 0.5;
    bool enable_layer_time_optimization = true;
    double minimum_layer_time = 5.0;
    double bridge_speed_factor = 0.4;
    double overhang_speed_factor = 0.6;
    double infill_speed_factor = 1.2;
    double travel_speed_factor = 1.5;
    bool enable_acceleration_control = true;
    double max_acceleration_reduction = 0.3;
    bool enable_jerk_control = true;
    double jerk_reduction_factor = 0.5;
};

/**
 * @brief Quality enhancement parameters
 */
struct QualityEnhancementParams {
    enum class SeamStrategy {
        RANDOM,
        HIDDEN,
        REAR,
        CUSTOM
    };

    SeamStrategy seam_strategy = SeamStrategy::HIDDEN;
    bool optimize_outer_perimeters = true;
    double outer_perimeter_speed_factor = 0.8;
    bool enable_small_feature_detection = true;
    bool optimize_travel_paths = true;
    bool enable_collision_avoidance = true;
    double collision_margin = 1.0;
    bool enable_smart_retraction = true;
    double retraction_threshold = 1.0;
    bool enable_coordinated_motion = true;
    bool enable_surface_quality_enhancement = true;
    double surface_quality_factor = 1.2;
};

/**
 * @brief Output optimization parameters
 */
struct OutputOptimizationParams {
    bool enable_gcode_compression = true;
    bool remove_duplicate_coordinates = true;
    bool enable_arc_fitting = true;
    double arc_fitting_tolerance = 0.01;
    bool enable_travel_optimization = true;
    bool enable_advanced_time_estimation = true;
    bool include_detailed_comments = true;
    bool include_layer_statistics = true;
    bool enable_checksum_verification = false;
    bool enable_binary_output = false;
    bool enable_real_time_preview = false;
};

/**
 * @brief Optimization statistics
 */
struct OptimizationStats {
    size_t total_moves = 0;
    size_t retraction_count = 0;
    double total_time_saved = 0.0;
    double total_filament_saved = 0.0;
    size_t arcs_fitted = 0;
    size_t corners_optimized = 0;
    size_t redundant_commands_removed = 0;
    size_t travel_distance_saved = 0;
    double quality_improvement_score = 0.0;
    double speed_improvement_factor = 1.0;
    double memory_usage_reduction = 0.0;

    // Timing information
    double optimization_time = 0.0;
    double motion_planning_time = 0.0;
    double speed_optimization_time = 0.0;
    double quality_enhancement_time = 0.0;
    double output_processing_time = 0.0;
};

/**
 * @brief Industrial-grade optimization manager
 */
class IndustrialOptimizationManager {
public:
    IndustrialOptimizationManager();
    ~IndustrialOptimizationManager() = default;

    // Configuration methods
    void configure_motion_params(const MotionControlParams& params);
    void configure_speed_params(const SpeedOptimizationParams& params);
    void configure_quality_params(const QualityEnhancementParams& params);
    void configure_output_params(const OutputOptimizationParams& params);

    // Main optimization interface
    std::string optimize_gcode(const std::string& input_gcode, const output::GCodeSettings& settings);

    // Progress tracking
    void set_progress_callback(std::function<void(double, const std::string&)> callback);

    // Statistics and reporting
    const OptimizationStats& get_combined_stats() const;
    std::string generate_optimization_report() const;
    std::vector<std::string> get_optimization_warnings() const;

    // Validation and analysis
    bool validate_optimization_results(const std::string& optimized_gcode, std::string& error_message);
    double calculate_quality_score(const std::string& gcode) const;
    double calculate_efficiency_score(const std::string& gcode) const;

    // Advanced features
    void enable_real_time_optimization(bool enable);
    void set_quality_target(double target_score);
    void set_speed_target(double target_speed_factor);
    void enable_experimental_features(bool enable);

private:
    // Optimization parameters
    MotionControlParams motion_params_;
    SpeedOptimizationParams speed_params_;
    QualityEnhancementParams quality_params_;
    OutputOptimizationParams output_params_;

    // Statistics
    OptimizationStats stats_;

    // Progress callback
    std::function<void(double, const std::string&)> progress_callback_;

    // Optimization stages
    std::string apply_motion_planning(const std::string& gcode, const output::GCodeSettings& settings);
    std::string apply_speed_optimization(const std::string& gcode, const output::GCodeSettings& settings);
    std::string apply_quality_enhancement(const std::string& gcode, const output::GCodeSettings& settings);
    std::string apply_output_optimization(const std::string& gcode, const output::GCodeSettings& settings);

    // Helper methods
    void update_progress(double progress, const std::string& stage);
    void reset_statistics();
    void validate_parameters();

    // Motion planning algorithms
    std::string optimize_pressure_advance(const std::string& gcode);
    std::string optimize_z_hop_movement(const std::string& gcode);
    std::string optimize_coasting(const std::string& gcode);
    std::string optimize_wiping(const std::string& gcode);
    std::string fit_arcs_to_movements(const std::string& gcode);

    // Speed optimization algorithms
    std::string apply_adaptive_speed_control(const std::string& gcode);
    std::string optimize_layer_times(const std::string& gcode);
    std::string optimize_acceleration_profiles(const std::string& gcode);
    std::string optimize_jerk_control(const std::string& gcode);

    // Quality enhancement algorithms
    std::string optimize_seam_placement(const std::string& gcode);
    std::string optimize_outer_perimeter_quality(const std::string& gcode);
    std::string optimize_travel_paths(const std::string& gcode);
    std::string optimize_collision_avoidance(const std::string& gcode);

    // Output optimization algorithms
    std::string compress_gcode(const std::string& gcode);
    std::string remove_duplicate_commands(const std::string& gcode);
    std::string add_advanced_comments(const std::string& gcode);
    std::string generate_layer_statistics(const std::string& gcode);

    // Analysis and validation
    std::vector<std::string> analyze_gcode_quality(const std::string& gcode);
    std::vector<std::string> analyze_motion_efficiency(const std::string& gcode);
    std::vector<std::string> analyze_output_quality(const std::string& gcode);
};

/**
 * @brief Utility functions for optimization
 */
namespace optimization_utils {
    std::string format_optimization_stats(const OptimizationStats& stats);
    double calculate_time_savings(const std::string& original, const std::string& optimized);
    double calculate_filament_savings(const std::string& original, const std::string& optimized);
    size_t count_gcode_commands(const std::string& gcode, const std::string& command);

    bool validate_motion_params(const MotionControlParams& params, std::string& error);
    bool validate_speed_params(const SpeedOptimizationParams& params, std::string& error);
    bool validate_quality_params(const QualityEnhancementParams& params, std::string& error);
    bool validate_output_params(const OutputOptimizationParams& params, std::string& error);

    std::vector<std::string> get_optimization_recommendations(const OptimizationStats& stats);
}

} // namespace optimization
} // namespace turbo_snail