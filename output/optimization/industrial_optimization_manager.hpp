/**
 * @file industrial_optimization_manager.hpp
 * @brief Main optimization manager that coordinates all industrial-grade optimizations
 */

#pragma once

#include "industrial_gcode_optimizer.hpp"
#include "motion_planning_optimizer.hpp"
#include "speed_optimizer.hpp"
#include <memory>
#include <string>

namespace turbo_snail {
namespace optimization {

/**
 * @brief Main optimization manager that coordinates all optimization systems
 */
class IndustrialOptimizationManager {
public:
    IndustrialOptimizationManager();
    ~IndustrialOptimizationManager() = default;

    /**
     * @brief Apply comprehensive industrial-grade optimization to G-code
     * @param gcode Input G-code string
     * @param settings G-code generation settings
     * @return Optimized G-code string
     */
    std::string optimize_gcode(const std::string& gcode, const GCodeSettings& settings);

    /**
     * @brief Get combined optimization statistics
     */
    const OptimizationStats& get_combined_stats() const { return combined_stats_; }

    /**
     * @brief Configure optimization parameters
     */
    void configure_motion_params(const MotionControlParams& params);
    void configure_speed_params(const SpeedOptimizationParams& params);
    void configure_quality_params(const QualityEnhancementParams& params);
    void configure_output_params(const OutputOptimizationParams& params);

    /**
     * @brief Enable/disable specific optimization stages
     */
    void enable_motion_optimization(bool enable) { enable_motion_ = enable; }
    void enable_speed_optimization(bool enable) { enable_speed_ = enable; }
    void enable_quality_optimization(bool enable) { enable_quality_ = enable; }
    void enable_output_optimization(bool enable) { enable_output_ = enable; }

    /**
     * @brief Set progress callback for optimization stages
     */
    void set_progress_callback(std::function<void(double, const std::string&)> callback);

private:
    // Optimization modules
    std::unique_ptr<MotionPlanningOptimizer> motion_optimizer_;
    std::unique_ptr<SpeedOptimizer> speed_optimizer_;
    std::unique_ptr<class QualityOptimizer> quality_optimizer_;
    std::unique_ptr<class OutputOptimizer> output_optimizer_;

    // Optimization parameters
    MotionControlParams motion_params_;
    SpeedOptimizationParams speed_params_;
    QualityEnhancementParams quality_params_;
    OutputOptimizationParams output_params_;

    // Configuration flags
    bool enable_motion_ = true;
    bool enable_speed_ = true;
    bool enable_quality_ = true;
    bool enable_output_ = true;

    // Combined statistics
    OptimizationStats combined_stats_;
    std::function<void(double, const std::string&)> progress_callback_;

    // Core optimization pipeline
    std::string apply_motion_optimization(const std::string& gcode);
    std::string apply_speed_optimization(const std::string& gcode);
    std::string apply_quality_optimization(const std::string& gcode);
    std::string apply_output_optimization(const std::string& gcode);

    // Utility methods
    void update_progress(double progress, const std::string& stage);
    void merge_statistics(const OptimizationStats& additional_stats);
    std::string add_optimization_header(const std::string& gcode) const;
};

/**
 * @brief Quality enhancement optimizer
 */
class QualityOptimizer {
public:
    QualityOptimizer(const QualityEnhancementParams& params);
    ~QualityOptimizer() = default;

    /**
     * @brief Apply quality enhancement optimizations
     * @param gcode Input G-code
     * @return Quality-enhanced G-code
     */
    std::string optimize_quality(const std::string& gcode);

    /**
     * @brief Get optimization statistics
     */
    const OptimizationStats& get_stats() const { return stats_; }

private:
    QualityEnhancementParams params_;
    OptimizationStats stats_;

    // Quality optimization methods
    std::string optimize_seams(const std::string& gcode);
    std::string optimize_perimeters(const std::string& gcode);
    std::string optimize_small_features(const std::string& gcode);
    std::string optimize_travel_paths(const std::string& gcode);
    std::string optimize_start_end_gcode(const std::string& gcode);
};

/**
 * @brief Output optimization system
 */
class OutputOptimizer {
public:
    OutputOptimizer(const OutputOptimizationParams& params);
    ~OutputOptimizer() = default;

    /**
     * @brief Apply output optimization
     * @param gcode Input G-code
     * @return Output-optimized G-code
     */
    std::string optimize_output(const std::string& gcode);

    /**
     * @brief Get optimization statistics
     */
    const OptimizationStats& get_stats() const { return stats_; }

private:
    OutputOptimizationParams params_;
    OptimizationStats stats_;

    // Output optimization methods
    std::string compress_gcode(const std::string& gcode);
    std::string fit_arcs(const std::string& gcode);
    std::string optimize_travel_moves(const std::string& gcode);
    std::string enhance_time_estimation(const std::string& gcode);
    std::string enhance_filament_calculation(const std::string& gcode);
    std::string add_metadata(const std::string& gcode);
};

} // namespace optimization
} // namespace turbo_snail