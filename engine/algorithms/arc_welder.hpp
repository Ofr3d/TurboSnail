/**
 * @file arc_welder.hpp
 * @brief Industrial-grade arc welding algorithm for G2/G3 curved path generation
 *
 * This module implements sophisticated arc welding algorithms featuring:
 * - G2/G3 arc command generation for smooth curved paths
 * - Path optimization and smoothing algorithms
 * - Acceleration and deceleration control for curved motion
 * - Corner quality improvement through curved transitions
 * - Integration with existing toolpath generation systems
 * - Real-time arc calculation and validation
 */

#ifndef ARC_WELDER_HPP
#define ARC_WELDER_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <queue>
#include <cmath>

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Arc direction types
 */
enum class ArcDirection {
    CLOCKWISE = 0,        // G2 - Clockwise arc
    COUNTER_CLOCKWISE = 1  // G3 - Counter-clockwise arc
};

/**
 * @brief Arc plane types
 */
enum class ArcPlane {
    XY_PLANE = 0,          // Arc in XY plane (G17)
    XZ_PLANE = 1,          // Arc in XZ plane (G18)
    YZ_PLANE = 2           // Arc in YZ plane (G19)
};

/**
 * @brief Arc fitting strategies
 */
enum class FittingStrategy {
    TANGENT_ARC = 0,       // Fit arc tangent to path segments
    CURVATURE_BASED = 1,   // Fit based on local curvature
    ERROR_MINIMIZATION = 2, // Minimize fitting error
    HYBRID = 3             // Hybrid approach combining multiple strategies
};

/**
 * @brief Arc optimization modes
 */
enum class OptimizationMode {
    SMOOTHNESS = 0,        // Prioritize path smoothness
    ACCURACY = 1,          // Prioritize geometric accuracy
    SPEED = 2,             // Prioritize printing speed
    BALANCED = 3           // Balance between smoothness and accuracy
};

/**
 * @brief Arc segment representation
 */
struct ArcSegment {
    geometry::Point3D start;
    geometry::Point3D end;
    geometry::Point3D center;
    double radius;
    double start_angle;
    double end_angle;
    ArcDirection direction;
    ArcPlane plane;

    // Motion parameters
    double feed_rate;
    double entry_speed;
    double exit_speed;
    double acceleration;

    // Quality metrics
    double fitting_error;
    double smoothness_score;
    double length;

    ArcSegment() : radius(0.0), start_angle(0.0), end_angle(0.0),
                  direction(ArcDirection::CLOCKWISE), plane(ArcPlane::XY_PLANE),
                  feed_rate(0.0), entry_speed(0.0), exit_speed(0.0),
                  acceleration(0.0), fitting_error(0.0), smoothness_score(0.0),
                  length(0.0) {}
};

/**
 * @brief Path corner information for arc fitting
 */
struct PathCorner {
    geometry::Point3D position;
    geometry::Point3D incoming_direction;
    geometry::Point3D outgoing_direction;
    double corner_angle;
    double curvature;
    double required_smoothness;

    PathCorner() : corner_angle(0.0), curvature(0.0), required_smoothness(0.0) {}
};

/**
 * @brief Arc welding configuration
 */
struct ArcWeldConfig {
    // Basic configuration
    double max_arc_radius = 50.0;           // Maximum arc radius (mm)
    double min_arc_radius = 0.1;           // Minimum arc radius (mm)
    double arc_tolerance = 0.05;           // Arc fitting tolerance (mm)
    double corner_threshold = 15.0;         // Minimum corner angle for arc fitting (degrees)

    // Fitting parameters
    FittingStrategy fitting_strategy = FittingStrategy::HYBRID;
    OptimizationMode optimization_mode = OptimizationMode::BALANCED;
    ArcPlane default_plane = ArcPlane::XY_PLANE;

    // Motion control
    bool enable_adaptive_feedrate = true;   // Adapt feed rate for arcs
    double arc_feedrate_multiplier = 0.8;  // Feed rate multiplier for arcs (0.0-1.0)
    bool enable_acceleration_control = true; // Control acceleration through arcs
    double max_acceleration = 1000.0;      // Maximum acceleration (mm/s²)

    // Quality parameters
    bool enable_corner_smoothing = true;    // Smooth sharp corners with arcs
    double smoothing_factor = 0.3;          // Corner smoothing factor (0.0-1.0)
    bool enforce_continuity = true;        // Ensure C1 continuity between segments
    double continuity_tolerance = 0.01;    // Continuity tolerance (mm)

    // Advanced parameters
    bool enable_adaptive_tolerance = true;  // Adapt tolerance based on feature size
    double tolerance_scale_factor = 0.1;    // Tolerance scaling factor
    bool enable_arc_pruning = true;        // Remove unnecessary small arcs
    double min_arc_length = 0.5;           // Minimum arc length (mm)
    bool enable_arc_merging = true;        // Merge consecutive similar arcs

    // Performance settings
    bool use_gpu_acceleration = false;     // GPU acceleration for complex calculations
    bool use_parallel_processing = true;   // Multi-threaded arc fitting
    int max_threads = 4;                   // Maximum threads
    bool enable_caching = true;            // Cache arc calculations

    // Validation settings
    bool validate_arcs = true;             // Validate arc geometry
    bool check_self_intersection = true;   // Check for self-intersecting arcs
    double max_self_intersection_distance = 0.1; // Maximum allowed self-intersection (mm)

    ArcWeldConfig() = default;
};

/**
 * @brief Arc welding result
 */
struct ArcWeldResult {
    std::vector<ArcSegment> arc_segments;
    std::vector<geometry::PathSegment> optimized_path;

    // Statistics
    double total_path_length = 0.0;
    size_t arc_count = 0;
    size_t corner_count = 0;
    double generation_time_ms = 0.0;

    // Quality metrics
    double smoothness_improvement = 0.0;   // Improvement over linear path (0.0-1.0)
    double accuracy_score = 0.0;           // Geometric accuracy (0.0-1.0)
    double speed_efficiency = 0.0;         // Speed efficiency (0.0-1.0)
    double corner_quality_score = 0.0;      // Corner quality improvement (0.0-1.0)

    // Optimization metrics
    double path_length_reduction = 0.0;     // Path length reduction percentage
    double motion_smoothness = 0.0;         // Overall motion smoothness (0.0-1.0)
    double acceleration_efficiency = 0.0;  // Acceleration efficiency (0.0-1.0)

    ArcWeldResult() : total_path_length(0.0), arc_count(0), corner_count(0),
                     generation_time_ms(0.0), smoothness_improvement(0.0),
                     accuracy_score(0.0), speed_efficiency(0.0),
                     corner_quality_score(0.0), path_length_reduction(0.0),
                     motion_smoothness(0.0), acceleration_efficiency(0.0) {}
};

/**
 * @brief Industrial-grade arc welding algorithm
 *
 * This class implements sophisticated arc welding algorithms that convert
 * linear toolpaths into smooth curved paths using G2/G3 arc commands,
 * improving print quality and reducing print time.
 */
class ArcWelder {
public:
    explicit ArcWelder(const ArcWeldConfig& config = ArcWeldConfig());
    ~ArcWelder();

    // Main welding methods
    ArcWeldResult weld_arcs(
        const std::vector<geometry::PathSegment>& toolpath,
        const geometry::Layers& layers
    );

    ArcWeldResult weld_layer_arcs(
        const std::vector<geometry::PathSegment>& layer_toolpath,
        double layer_height,
        size_t layer_index
    );

    // Corner detection and analysis
    std::vector<PathCorner> detect_corners(
        const std::vector<geometry::PathSegment>& toolpath,
        double angle_threshold = 15.0
    );

    PathCorner analyze_corner(
        const geometry::Point3D& corner_point,
        const geometry::Point3D& incoming_direction,
        const geometry::Point3D& outgoing_direction
    );

    // Arc fitting methods
    ArcSegment fit_arc_to_corner(
        const PathCorner& corner,
        double smoothing_factor = 0.3
    );

    std::vector<ArcSegment> fit_arcs_to_path(
        const std::vector<geometry::PathSegment>& toolpath,
        FittingStrategy strategy = FittingStrategy::HYBRID
    );

    // Path optimization methods
    ArcWeldResult optimize_path_with_arcs(
        const std::vector<geometry::PathSegment>& original_path,
        OptimizationMode mode = OptimizationMode::BALANCED
    );

    std::vector<ArcSegment> merge_consecutive_arcs(
        const std::vector<ArcSegment>& arcs,
        double merge_tolerance = 0.1
    );

    std::vector<ArcSegment> prune_unnecessary_arcs(
        const std::vector<ArcSegment>& arcs,
        double min_length = 0.5
    );

    // G-code generation
    std::string generate_arc_gcode(const ArcSegment& arc) const;
    std::vector<std::string> generate_arc_gcode_batch(const std::vector<ArcSegment>& arcs) const;

    // Motion planning for arcs
    double calculate_arc_feedrate(
        const ArcSegment& arc,
        double base_feedrate,
        double max_acceleration
    );

    std::vector<double> calculate_arc_acceleration_profile(
        const ArcSegment& arc,
        double entry_speed,
        double exit_speed,
        double max_acceleration
    );

    // Quality assessment
    double calculate_fitting_error(
        const ArcSegment& arc,
        const geometry::Point3D& target_point
    );

    double calculate_smoothness_score(
        const std::vector<ArcSegment>& arcs,
        const std::vector<geometry::PathSegment>& original_path
    );

    double assess_corner_quality(
        const PathCorner& corner,
        const ArcSegment& fitted_arc
    );

    // Validation methods
    bool validate_arc_geometry(const ArcSegment& arc);
    bool check_path_continuity(const std::vector<ArcSegment>& arcs);
    bool verify_motion_constraints(const ArcSegment& arc, double max_acceleration);

    // Configuration and utility methods
    void set_config(const ArcWeldConfig& config);
    const ArcWeldConfig& get_config() const;
    void set_progress_callback(std::function<void(double)> callback);

    // Statistics and debugging
    void print_welding_report(const ArcWeldResult& result) const;
    std::string get_algorithm_stats() const;
    void enable_debug_mode(bool enable);

    // Export and analysis
    std::vector<ArcSegment> get_optimized_arcs() const;
    std::map<ArcDirection, size_t> get_arc_direction_stats() const;
    std::vector<double> get_smoothness_profile() const;

private:
    // Core arc fitting algorithms
    ArcSegment fit_tangent_arc(
        const PathCorner& corner,
        double smoothing_factor
    );

    ArcSegment fit_curvature_based_arc(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const geometry::Point3D& control_point
    );

    ArcSegment fit_error_minimizing_arc(
        const std::vector<geometry::Point3D>& points,
        double tolerance
    );

    // Arc calculation utilities
    geometry::Point3D calculate_arc_center(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const geometry::Point3D& tangent_point,
        ArcDirection direction
    );

    double calculate_arc_radius(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const geometry::Point3D& center
    );

    double calculate_arc_angles(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const geometry::Point3D& center,
        ArcDirection direction,
        double& start_angle,
        double& end_angle
    );

    // Path analysis algorithms
    std::vector<PathCorner> extract_path_corners(
        const std::vector<geometry::PathSegment>& toolpath
    );

    double calculate_local_curvature(
        const geometry::Point3D& point,
        const std::vector<geometry::Point3D>& neighborhood
    );

    // Optimization algorithms
    std::vector<ArcSegment> optimize_arc_sequence(
        const std::vector<ArcSegment>& raw_arcs,
        OptimizationMode mode
    );

    double calculate_optimal_smoothing_factor(
        const PathCorner& corner,
        double quality_requirement
    );

    // Motion planning algorithms
    double calculate_centripetal_acceleration(
        const ArcSegment& arc,
        double feed_rate
    );

    bool is_acceleration_feasible(
        const ArcSegment& arc,
        double feed_rate,
        double max_acceleration
    );

    // Quality assessment algorithms
    double assess_path_smoothness(
        const std::vector<ArcSegment>& arcs
    );

    double calculate_geometric_accuracy(
        const std::vector<ArcSegment>& arcs,
        const std::vector<geometry::PathSegment>& original_path
    );

    // Performance optimization
    void initialize_acceleration_structures();
    void cleanup_acceleration_structures();

    void process_arc_fitting_parallel(
        const std::vector<PathCorner>& corners,
        std::vector<ArcSegment>& results
    );

    // Progress and threading
    void update_progress(double progress);
    void process_welding_parallel(
        const std::vector<std::vector<geometry::PathSegment>>& path_segments,
        std::vector<ArcWeldResult>& results
    );

    // Member variables
    ArcWeldConfig config_;
    std::function<void(double)> progress_callback_;
    bool debug_mode_;

    // Performance tracking
    mutable struct {
        size_t arcs_generated = 0;
        size_t corners_detected = 0;
        size_t fitting_operations = 0;
        size_t optimization_passes = 0;
        double total_generation_time = 0.0;
        double fitting_time = 0.0;
        double optimization_time = 0.0;
        double validation_time = 0.0;
    } stats_;

    // Cache for repeated calculations
    std::unordered_map<std::string, ArcSegment> arc_cache_;
    std::vector<PathCorner> previous_corners_;

    // Spatial acceleration structures
    void* spatial_accelerator_ = nullptr;
    bool accelerator_initialized_ = false;

    // Arc validation structures
    struct ValidationContext {
        double max_radius_error;
        double max_positional_error;
        double max_continuity_error;
    } validation_context_;
};

// Factory functions for common configurations
ArcWeldConfig create_smooth_config();
ArcWeldConfig create_accuracy_config();
ArcWeldConfig create_speed_config();
ArcWeldConfig create_balanced_config();
ArcWeldConfig create_high_quality_config();

// Utility functions
double calculate_arc_length(const ArcSegment& arc);
geometry::Point3D point_on_arc(const ArcSegment& arc, double angle);
bool arcs_are_compatible(const ArcSegment& arc1, const ArcSegment& arc2, double tolerance);
double estimate_arc_time_saving(const ArcWeldResult& result, const std::vector<geometry::PathSegment>& original_path);
bool validate_arc_configuration(const ArcWeldConfig& config);

} // namespace algorithms
} // namespace turbo_snail

#endif // ARC_WELDER_HPP