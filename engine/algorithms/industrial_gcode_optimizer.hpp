/**
 * @file industrial_gcode_optimizer.hpp
 * @brief Industrial-grade G-code optimization with advanced algorithms
 *
 * This module implements professional G-code optimization algorithms including:
 * - Pressure advance compensation for extrusion accuracy
 * - Travel path minimization and optimization
 * - Retraction optimization for stringing reduction
 * - Geometry-based speed optimization
 * - Acceleration and jerk control
 * - Layer time consistency optimization
 */

#ifndef INDUSTRIAL_GCODE_OPTIMIZER_HPP
#define INDUSTRIAL_GCODE_OPTIMIZER_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <queue>
#include <unordered_map>

namespace turbo_snail {
namespace algorithms {

/**
 * @brief G-code command structure for optimization
 */
struct GCodeCommand {
    enum class Type {
        MOVE,           // G0/G1 movement
        EXTRUDE,        // Extrusion move
        TRAVEL,         // Non-extruding move
        RETRACT,        // Filament retraction
        DERETRACT,      // Filament deretraction
        TEMP_CHANGE,    // Temperature change
        FAN_CHANGE,     // Fan speed change
        SPEED_CHANGE,   // Speed change
        COMMENT,        // Comment
        OTHER           // Other G-code command
    };

    Type type;
    std::string raw_command;
    geometry::Point3D start_position;
    geometry::Point3D end_position;
    double feed_rate = 0.0;
    double extrusion_amount = 0.0;
    double estimated_time = 0.0;
    int layer_index = -1;
    bool is_critical_path = false;

    GCodeCommand() = default;
};

/**
 * @brief Pressure advance configuration
 */
struct PressureAdvanceConfig {
    double advance_factor = 0.05;         // Pressure advance factor
    double smoothing_factor = 0.1;        // Smoothing for pressure transitions
    double max_pressure = 1.5;            // Maximum pressure multiplier
    double min_extrusion_rate = 0.5;      // Minimum extrusion rate for PA (mm³/s)
    bool enable_extrusion_rate_comp = true; // Extrusion rate compensation
    bool enable_volumetric_comp = true;   // Volumetric flow compensation

    PressureAdvanceConfig() = default;
};

/**
 * @brief Travel optimization configuration
 */
struct TravelOptimizationConfig {
    bool enable_path_optimization = true;     // Enable travel path optimization
    double z_hop_height = 0.6;                // Z-hop height for travel moves (mm)
    double max_travel_distance = 150.0;       // Maximum travel distance without optimization (mm)
    bool avoid_printed_areas = true;          // Avoid collision with printed geometry
    bool coordinate_lift = true;              // Coordinate lifting for long travels
    double coordinate_lift_height = 2.0;     // Coordinate lifting height (mm)
    bool use_acceleration_profiles = true;   // Use acceleration profiles for travel
    double travel_acceleration = 3000.0;      // Travel acceleration (mm/s²)

    TravelOptimizationConfig() = default;
};

/**
 * @brief Retraction optimization configuration
 */
struct RetractionConfig {
    double retraction_distance = 1.0;          // Retraction distance (mm)
    double retraction_speed = 35.0;          // Retraction speed (mm/s)
    double deretraction_speed = 25.0;        // Deretraction speed (mm/s)
    double retraction_extra_prime = 0.1;      // Extra prime amount after deretraction (mm)
    double minimum_extrusion = 0.5;          // Minimum extrusion before considering retraction (mm)
    double minimum_travel = 2.0;              // Minimum travel distance for retraction (mm)
    bool enable_coast_retraction = true;      // Coast before retraction
    double coast_distance = 0.2;              // Coast distance (mm)
    bool enable_wipe = true;                  // Wipe nozzle after retraction
    double wipe_distance = 2.0;               // Wipe distance (mm)
    bool adaptive_retraction = true;          // Adaptive retraction based on material

    RetractionConfig() = default;
};

/**
 * @brief Speed optimization configuration
 */
struct SpeedOptimizationConfig {
    bool enable_geometry_adaptive = true;     // Speed adaptation based on geometry
    bool enable_corner_slowdown = true;       // Slow down at corners
    double corner_angle_threshold = 45.0;     // Corner angle threshold for slowdown (degrees)
    double corner_slowdown_factor = 0.5;      // Speed reduction factor at corners
    double minimum_speed_factor = 0.2;        // Minimum speed factor
    bool enable_acceleration_control = true;   // Acceleration and jerk control
    double max_acceleration = 1500.0;          // Maximum acceleration (mm/s²)
    double max_jerk = 8.0;                    // Maximum jerk (mm/s)
    bool enable_layer_time_optimization = true; // Layer time consistency
    double target_layer_time = 8.0;            // Target layer time (seconds)
    double min_layer_time = 4.0;               // Minimum layer time (seconds)

    SpeedOptimizationConfig() = default;
};

/**
 * @brief Industrial-grade G-code optimizer configuration
 */
struct IndustrialGCodeOptimizerConfig {
    PressureAdvanceConfig pressure_advance;
    TravelOptimizationConfig travel;
    RetractionConfig retraction;
    SpeedOptimizationConfig speed;

    // Quality settings
    bool enable_quality_optimization = true;  // Overall quality optimization
    bool validate_output = true;               // Validate optimized G-code
    bool preserve_comments = true;             // Preserve comments in output
    bool generate_optimization_report = true;  // Generate optimization report
    double tolerance = 0.01;                   // Position tolerance (mm)

    // Performance settings
    bool use_parallel_processing = true;       // Multi-threaded optimization
    int max_threads = 4;                        // Maximum threads
    bool cache_optimization_results = true;    // Cache optimization calculations

    IndustrialGCodeOptimizerConfig() = default;
};

/**
 * @brief Optimization metrics and results
 */
struct OptimizationResult {
    double original_estimated_time = 0.0;      // Original estimated print time (seconds)
    double optimized_estimated_time = 0.0;     // Optimized estimated print time (seconds)
    double time_saved = 0.0;                   // Time saved (seconds)
    double time_saved_percentage = 0.0;         // Time saved percentage
    double original_retraction_count = 0;      // Original retraction count
    double optimized_retraction_count = 0;      // Optimized retraction count
    double retraction_reduction = 0.0;          // Retraction reduction percentage
    double original_travel_distance = 0.0;     // Original travel distance (mm)
    double optimized_travel_distance = 0.0;    // Optimized travel distance (mm)
    double travel_distance_reduction = 0.0;    // Travel distance reduction percentage

    // Quality metrics
    double pressure_advance_quality = 0.0;      // Pressure advance effectiveness (0.0-1.0)
    double travel_optimization_quality = 0.0;   // Travel optimization effectiveness (0.0-1.0)
    double speed_optimization_quality = 0.0;   // Speed optimization effectiveness (0.0-1.0)
    double overall_quality_score = 0.0;         // Overall optimization quality (0.0-1.0)

    // Detailed statistics
    int pressure_advance_commands = 0;         // Number of PA commands added
    int travel_optimizations = 0;               // Number of travel optimizations
    int speed_adjustments = 0;                  // Number of speed adjustments
    int retraction_optimizations = 0;           // Number of retraction optimizations

    double optimization_time_ms = 0.0;          // Time spent optimizing (ms)

    OptimizationResult() : original_estimated_time(0.0), optimized_estimated_time(0.0),
                           time_saved(0.0), time_saved_percentage(0.0),
                           original_retraction_count(0.0), optimized_retraction_count(0.0),
                           retraction_reduction(0.0), original_travel_distance(0.0),
                           optimized_travel_distance(0.0), travel_distance_reduction(0.0),
                           pressure_advance_quality(0.0), travel_optimization_quality(0.0),
                           speed_optimization_quality(0.0), overall_quality_score(0.0),
                           pressure_advance_commands(0), travel_optimizations(0),
                           speed_adjustments(0), retraction_optimizations(0),
                           optimization_time_ms(0.0) {}
};

/**
 * @brief Industrial-grade G-code optimizer
 *
 * This class implements advanced G-code optimization algorithms that produce
 * professional-quality output with optimal print times and quality.
 */
class IndustrialGCodeOptimizer {
public:
    explicit IndustrialGCodeOptimizer(const IndustrialGCodeOptimizerConfig& config = IndustrialGCodeOptimizerConfig());
    ~IndustrialGCodeOptimizer();

    // Main optimization methods
    std::string optimize_gcode(
        const std::string& original_gcode,
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    OptimizationResult get_optimization_result() const;

    // Individual optimization components
    std::vector<GCodeCommand> apply_pressure_advance(
        const std::vector<GCodeCommand>& commands,
        const geometry::Mesh& mesh
    );

    std::vector<GCodeCommand> optimize_travel_paths(
        const std::vector<GCodeCommand>& commands,
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    std::vector<GCodeCommand> optimize_retractions(
        const std::vector<GCodeCommand>& commands,
        const geometry::Mesh& mesh
    );

    std::vector<GCodeCommand> optimize_speeds(
        const std::vector<GCodeCommand>& commands,
        const geometry::Mesh& mesh
    );

    // Analysis and validation methods
    double calculate_pressure_advance_quality(const std::vector<GCodeCommand>& commands) const;
    double calculate_travel_optimization_quality(const std::vector<GCodeCommand>& commands) const;
    double calculate_speed_optimization_quality(const std::vector<GCodeCommand>& commands) const;

    bool validate_optimized_gcode(const std::string& optimized_gcode) const;
    std::vector<std::string> get_optimization_warnings() const;

    // Configuration and utility methods
    void set_config(const IndustrialGCodeOptimizerConfig& config);
    const IndustrialGCodeOptimizerConfig& get_config() const;
    void set_progress_callback(std::function<void(double)> callback);

    // Statistics and debugging
    void print_optimization_report() const;
    std::string get_optimization_stats() const;
    void enable_debug_mode(bool enable);

private:
    // G-code parsing and generation
    std::vector<GCodeCommand> parse_gcode_commands(const std::string& gcode) const;
    std::string generate_gcode_from_commands(const std::vector<GCodeCommand>& commands) const;

    // Pressure advance algorithms
    double calculate_required_pressure_advance(
        const GCodeCommand& command,
        double extrusion_rate
    ) const;

    double calculate_extrusion_rate(
        const GCodeCommand& command,
        double nozzle_diameter,
        double filament_diameter
    ) const;

    std::vector<GCodeCommand> apply_pressure_advance_smoothing(
        const std::vector<GCodeCommand>& commands
    );

    // Travel optimization algorithms
    geometry::Point3D find_optimal_travel_path(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const geometry::Mesh& mesh,
        int current_layer
    );

    bool is_path_collision_free(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const geometry::Mesh& mesh,
        int current_layer
    ) const;

    std::vector<geometry::Point3D> find_optimal_travel_waypoints(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const geometry::Mesh& mesh,
        int current_layer
    );

    // Retraction optimization algorithms
    bool should_retract(
        const GCodeCommand& current_command,
        const GCodeCommand& next_command,
        const geometry::Mesh& mesh
    ) const;

    std::vector<GCodeCommand> optimize_retraction_timing(
        const std::vector<GCodeCommand>& commands
    );

    std::vector<GCodeCommand> apply_coast_retraction(
        const std::vector<GCodeCommand>& commands
    );

    // Speed optimization algorithms
    double calculate_optimal_speed(
        const GCodeCommand& command,
        const geometry::Mesh& mesh,
        const std::vector<GCodeCommand>& nearby_commands
    ) const;

    bool is_corner_move(
        const GCodeCommand& command,
        const std::vector<GCodeCommand>& nearby_commands
    ) const;

    double calculate_corner_slowdown_factor(
        const GCodeCommand& command,
        const std::vector<GCodeCommand>& nearby_commands
    ) const;

    std::vector<GCodeCommand> optimize_layer_times(
        const std::vector<GCodeCommand>& commands,
        const std::vector<double>& layer_heights
    );

    // Analysis and calculation methods
    double estimate_command_time(const GCodeCommand& command) const;
    double calculate_travel_distance(const std::vector<GCodeCommand>& commands) const;
    int count_retractions(const std::vector<GCodeCommand>& commands) const;

    // Collision detection and avoidance
    bool check_travel_collision(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const geometry::Mesh& mesh,
        int current_layer
    ) const;

    geometry::Point3D find_collision_free_point(
        const geometry::Point3D& start,
        const geometry::Point3D& target,
        const geometry::Mesh& mesh,
        int current_layer
    ) const;

    // Utility methods
    GCodeCommand::Type classify_command(const std::string& command) const;
    geometry::Point3D parse_position(const std::string& command) const;
    double parse_feed_rate(const std::string& command) const;
    double parse_extrusion_amount(const std::string& command) const;

    // Progress and threading
    void update_progress(double progress);
    void process_commands_parallel(
        const std::vector<GCodeCommand>& commands,
        std::vector<std::vector<GCodeCommand>>& results
    );

    // Member variables
    IndustrialGCodeOptimizerConfig config_;
    std::function<void(double)> progress_callback_;
    bool debug_mode_;
    OptimizationResult optimization_result_;

    // Performance tracking
    mutable struct {
        size_t commands_processed = 0;
        size_t pressure_advance_applied = 0;
        size_t travel_paths_optimized = 0;
        size_t retractions_optimized = 0;
        size_t speeds_adjusted = 0;
        double total_optimization_time = 0.0;
        double pressure_advance_time = 0.0;
        double travel_optimization_time = 0.0;
        double retraction_optimization_time = 0.0;
        double speed_optimization_time = 0.0;
    } stats_;

    // Mesh spatial index for collision detection
    std::unique_ptr<class GCodeSpatialIndex> spatial_index_;
};

// Factory functions for common configurations
IndustrialGCodeOptimizerConfig create_quality_optimizer_config();
IndustrialGCodeOptimizerConfig create_speed_optimizer_config();
IndustrialGCodeOptimizerConfig create_balanced_optimizer_config();
IndustrialGCodeOptimizerConfig create_precision_optimizer_config();

// Utility functions
double calculate_optimal_pressure_advance(double nozzle_diameter, double filament_diameter);
double estimate_print_time_reduction(const OptimizationResult& result);
bool validate_optimization_config(const IndustrialGCodeOptimizerConfig& config);

} // namespace algorithms
} // namespace turbo_snail

#endif // INDUSTRIAL_GCODE_OPTIMIZER_HPP