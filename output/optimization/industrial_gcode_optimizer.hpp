/**
 * @file industrial_gcode_optimizer.hpp
 * @brief Industrial-grade G-code optimization system for TurboSnail
 *
 * This module provides advanced G-code optimization features including:
 * - Advanced motion planning with jerk/acceleration control
 * - Pressure advance compensation
 * - Seam hiding strategies
 * - Adaptive speed optimization
 * - Arc fitting for smoother curves
 * - Travel path optimization
 * - Industrial-quality output compression
 */

#pragma once

#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <cmath>

#include "../core/geometry/geometry_types.hpp"
#include "../core/config/printer_profile.hpp"

namespace turbo_snail {
namespace optimization {

// =================================================================
// ADVANCED MOTION PLANNING TYPES
// =================================================================

/**
 * @brief Motion control parameters for industrial-grade printing
 */
struct MotionControlParams {
    // Jerk control (mm/s³)
    double max_jerk_x = 10.0;
    double max_jerk_y = 10.0;
    double max_jerk_z = 1.0;
    double max_jerk_e = 5.0;

    // Acceleration control (mm/s²)
    double max_acceleration_x = 1000.0;
    double max_acceleration_y = 1000.0;
    double max_acceleration_z = 100.0;
    double max_acceleration_e = 1500.0;

    // Corner speed optimization
    double corner_speed_factor = 0.5;  // Speed reduction at corners (0-1)
    double minimum_corner_angle = 10.0; // Minimum angle to consider for slowdown
    double corner_slowdown_distance = 5.0; // Distance before corner to start slowing

    // Pressure advance (Klipper-style)
    bool enable_pressure_advance = true;
    double pressure_advance_factor = 0.05;  // Pressure advance factor
    double pressure_advance_smooth_time = 0.04; // Smoothing time in seconds

    // Z-hop optimization
    bool enable_z_hop = true;
    double z_hop_height = 0.4;          // Z-hop height in mm
    double z_hop_speed = 15.0;           // Z-hop speed in mm/s
    bool z_hop_only_when_retracted = true;  // Only Z-hop when retracted

    // Coasting and wiping
    bool enable_coasting = true;
    double coasting_distance = 0.2;      // Coast distance before stopping extrusion
    double wipe_distance = 1.0;          // Wipe distance after extrusion

    // Linear advance (Marlin-style)
    bool enable_linear_advance = false;
    double linear_advance_factor = 0.04;  // Linear advance factor
};

/**
 * @brief Speed optimization parameters
 */
struct SpeedOptimizationParams {
    // Adaptive speed based on geometry
    bool enable_adaptive_speed = true;
    double small_feature_threshold = 2.0;  // Features smaller than this get slower speeds
    double small_feature_speed_factor = 0.5;  // Speed factor for small features

    // Layer time consistency
    bool enable_layer_time_optimization = true;
    double minimum_layer_time = 5.0;       // Minimum layer time in seconds
    double maximum_layer_time = 120.0;     // Maximum layer time in seconds

    // Bridge and overhang optimization
    double bridge_speed_factor = 0.4;      // Speed factor for bridging
    double overhang_speed_factor = 0.6;    // Speed factor for overhangs
    double overhang_threshold = 45.0;      // Overhang angle threshold

    // Infill optimization
    double infill_speed_factor = 1.2;      // Speed factor for infill vs perimeters
    double solid_infill_speed_factor = 0.8; // Speed factor for solid infill
    double top_solid_infill_speed_factor = 0.6; // Speed factor for top solid layers

    // Travel optimization
    double travel_speed_factor = 1.5;      // Speed factor for travel moves
    double long_travel_speed_factor = 2.0; // Speed factor for long travel moves
    double long_travel_threshold = 50.0;  // Distance threshold for long travel
};

/**
 * @brief Quality enhancement parameters
 */
struct QualityEnhancementParams {
    // Seam hiding strategies
    enum class SeamStrategy {
        RANDOM,         // Random seam placement
        ALIGNED,        // Aligned seams between layers
        HIDDEN,         // Hide seams in concave areas
        REAR,           // Place seams at rear of model
        CUSTOM          // Custom seam placement
    };

    SeamStrategy seam_strategy = SeamStrategy::HIDDEN;
    double seam_tolerance = 2.0;           // Seam placement tolerance in mm

    // Outer perimeter optimization
    bool optimize_outer_perimeters = true;
    double outer_perimeter_speed_factor = 0.8;  // Slower speed for outer perimeters
    double outer_perimeter_overlap_factor = 1.0; // Overlap factor for outer perimeters

    // Small feature detection
    bool enable_small_feature_detection = true;
    double minimum_feature_size = 0.5;     // Minimum feature size in mm
    double small_feature_extrusion_factor = 1.2;  // Extra extrusion for small features

    // Travel path optimization
    bool optimize_travel_paths = true;
    bool enable_collision_avoidance = true;
    double collision_margin = 2.0;         // Safety margin for collision avoidance

    // Start/end G-code optimization
    bool optimize_start_end_gcode = true;
    std::string custom_start_gcode;
    std::string custom_end_gcode;
};

/**
 * @brief Output optimization parameters
 */
struct OutputOptimizationParams {
    // G-code compression
    bool enable_gcode_compression = true;
    bool remove_duplicate_coordinates = true;
    bool remove_redundant_commands = true;
    double coordinate_tolerance = 0.001;  // Tolerance for coordinate deduplication

    // Arc fitting
    bool enable_arc_fitting = true;
    double arc_fitting_tolerance = 0.01;  // Tolerance for arc fitting
    double minimum_arc_segments = 3;      // Minimum segments to form an arc
    double maximum_arc_segments = 36;     // Maximum segments for a single arc

    // Travel optimization
    bool enable_travel_optimization = true;
    bool use_spatial_indexing = true;
    double spatial_index_resolution = 1.0; // Resolution for spatial indexing

    // Print time estimation
    bool enable_advanced_time_estimation = true;
    bool use_acceleration_profiles = true;
    double acceleration_factor = 0.8;     // Factor for acceleration-based time estimation

    // Filament usage calculation
    bool enable_precise_filament_calculation = true;
    bool include_purge_in_calculation = true;
    bool include_wipe_in_calculation = true;

    // G-code comments and metadata
    bool include_detailed_comments = true;
    bool include_layer_statistics = true;
    bool include_performance_metrics = true;
};

// =================================================================
// OPTIMIZATION RESULT STRUCTURES
// =================================================================

/**
 * @brief Result of G-code optimization
 */
struct OptimizationResult {
    bool success = false;
    std::string error_message;

    // Statistics
    size_t original_lines = 0;
    size_t optimized_lines = 0;
    double compression_ratio = 0.0;

    // Performance improvements
    double estimated_time_reduction = 0.0;    // Time reduction in seconds
    double filament_usage_reduction = 0.0;    // Filament reduction in mm
    double quality_improvement_score = 0.0;   // Quality improvement (0-1)

    // Optimization metrics
    size_t arcs_created = 0;
    size_t redundant_commands_removed = 0;
    size_t travel_moves_optimized = 0;
    size_t corners_optimized = 0;
    size_t seams_optimized = 0;

    // Time tracking
    double optimization_time = 0.0;          // Time spent optimizing
    std::chrono::steady_clock::time_point completion_time;
};

/**
 * @brief Detailed optimization statistics
 */
struct OptimizationStats {
    // Motion optimization
    size_t jerk_optimized_moves = 0;
    size_t acceleration_optimized_moves = 0;
    size_t corner_optimized_moves = 0;
    size_t pressure_advance_moves = 0;

    // Speed optimization
    size_t adaptive_speed_adjustments = 0;
    size_t layer_time_optimizations = 0;
    size_t bridge_speed_adjustments = 0;
    size_t overhang_speed_adjustments = 0;

    // Quality enhancement
    size_t seam_optimizations = 0;
    size_t perimeter_optimizations = 0;
    size_t small_feature_optimizations = 0;
    size_t travel_optimizations = 0;

    // Output optimization
    size_t arcs_fitted = 0;
    size_t duplicate_commands_removed = 0;
    size_t coordinates_deduplicated = 0;
    size_t travel_paths_optimized = 0;

    // Totals
    double total_time_saved = 0.0;
    double total_filament_saved = 0.0;
    double total_quality_improvement = 0.0;
};

// =================================================================
// MAIN OPTIMIZER CLASS
// =================================================================

/**
 * @brief Industrial-grade G-code optimizer
 */
class IndustrialGCodeOptimizer {
public:
    IndustrialGCodeOptimizer();
    ~IndustrialGCodeOptimizer() = default;

    /**
     * @brief Optimize G-code with industrial-grade enhancements
     * @param gcode Input G-code string
     * @param printer_profile Printer configuration
     * @param motion_params Motion control parameters
     * @param speed_params Speed optimization parameters
     * @param quality_params Quality enhancement parameters
     * @param output_params Output optimization parameters
     * @param progress_callback Progress callback function
     * @return Optimization result
     */
    OptimizationResult optimize_gcode(
        const std::string& gcode,
        const config::PrinterProfile& printer_profile,
        const MotionControlParams& motion_params = MotionControlParams(),
        const SpeedOptimizationParams& speed_params = SpeedOptimizationParams(),
        const QualityEnhancementParams& quality_params = QualityEnhancementParams(),
        const OutputOptimizationParams& output_params = OutputOptimizationParams(),
        std::function<void(double)> progress_callback = nullptr
    );

    /**
     * @brief Get detailed optimization statistics
     */
    const OptimizationStats& get_statistics() const { return stats_; }

    /**
     * @brief Reset optimizer state
     */
    void reset();

    /**
     * @brief Set optimization parameters
     */
    void set_motion_params(const MotionControlParams& params) { motion_params_ = params; }
    void set_speed_params(const SpeedOptimizationParams& params) { speed_params_ = params; }
    void set_quality_params(const QualityEnhancementParams& params) { quality_params_ = params; }
    void set_output_params(const OutputOptimizationParams& params) { output_params_ = params; }

private:
    // Optimization parameters
    MotionControlParams motion_params_;
    SpeedOptimizationParams speed_params_;
    QualityEnhancementParams quality_params_;
    OutputOptimizationParams output_params_;

    // Statistics tracking
    OptimizationStats stats_;
    std::function<void(double)> progress_callback_;

    // Core optimization methods
    std::string optimize_motion_planning(const std::string& gcode);
    std::string optimize_speed_profile(const std::string& gcode);
    std::string enhance_quality(const std::string& gcode);
    std::string optimize_output(const std::string& gcode);

    // Motion planning optimization
    std::string optimize_jerk_control(const std::string& gcode);
    std::string optimize_acceleration_profile(const std::string& gcode);
    std::string optimize_corner_speeds(const std::string& gcode);
    std::string apply_pressure_advance(const std::string& gcode);
    std::string optimize_z_hops(const std::string& gcode);
    std::string apply_coasting_and_wiping(const std::string& gcode);
    std::string apply_linear_advance(const std::string& gcode);

    // Speed optimization
    std::string optimize_adaptive_speeds(const std::string& gcode);
    std::string optimize_layer_times(const std::string& gcode);
    std::string optimize_bridge_speeds(const std::string& gcode);
    std::string optimize_overhang_speeds(const std::string& gcode);
    std::string optimize_infill_speeds(const std::string& gcode);
    std::string optimize_travel_speeds(const std::string& gcode);

    // Quality enhancement
    std::string optimize_seams(const std::string& gcode);
    std::string optimize_perimeters(const std::string& gcode);
    std::string optimize_small_features(const std::string& gcode);
    std::string optimize_travel_paths(const std::string& gcode);
    std::string optimize_start_end_gcode(const std::string& gcode);

    // Output optimization
    std::string compress_gcode(const std::string& gcode);
    std::string fit_arcs(const std::string& gcode);
    std::string optimize_travel_moves(const std::string& gcode);
    std::string enhance_time_estimation(const std::string& gcode);
    std::string enhance_filament_calculation(const std::string& gcode);
    std::string add_metadata(const std::string& gcode);

    // Utility methods
    void update_progress(double progress, const std::string& stage);
    std::vector<std::string> parse_gcode_lines(const std::string& gcode);
    std::string serialize_gcode_lines(const std::vector<std::string>& lines);

    // Geometric calculations
    double calculate_corner_angle(const geometry::Point2D& p1,
                                 const geometry::Point2D& p2,
                                 const geometry::Point2D& p3);
    double calculate_optimal_corner_speed(double base_speed, double angle);
    bool is_small_feature(const geometry::Polygon& polygon, double threshold);
    geometry::Point2D find_optimal_seam_position(const geometry::Polygon& polygon,
                                                 QualityEnhancementParams::SeamStrategy strategy);

    // Arc fitting algorithms
    bool fit_arc_to_points(const std::vector<geometry::Point2D>& points,
                          geometry::Point2D& center,
                          double& radius,
                          double& start_angle,
                          double& end_angle);

    // Spatial indexing for collision avoidance
    class SpatialIndex;
    std::unique_ptr<SpatialIndex> create_spatial_index(const std::vector<geometry::Polygon>& obstacles);
    bool is_path_collision_free(const geometry::Point2D& start,
                               const geometry::Point2D& end,
                               const SpatialIndex& index);
};

// =================================================================
// HELPER CLASSES AND FUNCTIONS
// =================================================================

/**
 * @brief Arc representation for G2/G3 commands
 */
struct Arc {
    geometry::Point2D center;
    double radius;
    double start_angle;
    double end_angle;
    bool clockwise;

    Arc() : radius(0), start_angle(0), end_angle(0), clockwise(true) {}
    Arc(const geometry::Point2D& c, double r, double start, double end, bool cw)
        : center(c), radius(r), start_angle(start), end_angle(end), clockwise(cw) {}
};

/**
 * @brief Motion segment with enhanced properties
 */
struct MotionSegment {
    geometry::Point3D start;
    geometry::Point3D end;
    double feed_rate;
    double extrusion;
    bool is_extruding;
    bool is_travel;

    // Calculated properties
    double length;
    double time;
    double acceleration;
    double jerk;

    MotionSegment() : feed_rate(0), extrusion(0), is_extruding(false), is_travel(false),
                     length(0), time(0), acceleration(0), jerk(0) {}
};

/**
 * @brief Layer analysis data structure
 */
struct LayerAnalysis {
    size_t layer_index;
    double z_height;
    double estimated_time;
    double filament_usage;
    std::vector<MotionSegment> segments;
    std::vector<geometry::Polygon> obstacles;

    LayerAnalysis() : layer_index(0), z_height(0), estimated_time(0), filament_usage(0) {}
};

} // namespace optimization
} // namespace turbo_snail