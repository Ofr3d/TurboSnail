/**
 * @file travel_path_optimizer.hpp
 * @brief Advanced travel path optimization with collision avoidance
 *
 * Implements intelligent travel path planning for minimal oozing, stringing,
 * and collision-free movement between print sections.
 */

#pragma once

#include "../engine/geometry/geometry_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace output {

/**
 * @brief Travel path optimization strategies
 */
enum class TravelOptimizationStrategy {
    NEAREST_NEIGHBOR,     // Simple nearest-neighbor approach
    GREEDY_OPTIMAL,       // Greedy algorithm with look-ahead
    SIMULATED_ANNEALING,  // Advanced optimization with simulated annealing
    COLLISION_AWARE,      // Collision-avoiding paths
    LAYER_AWARE          // Layer-specific optimization
};

/**
 * @brief Collision detection parameters
 */
struct CollisionParams {
    double nozzle_radius = 0.2;          // Nozzle radius for collision detection
    double safety_margin = 0.5;          // Additional safety margin
    bool detect_printed_geometry = true;  // Check against printed geometry
    bool detect_build_plate = true;       // Check build plate boundaries
    bool detect_z_travel = true;          // Check Z-axis travel safety
    bool enable_dynamic_clearance = true; // Dynamic clearance based on speed
};

/**
 * @brief Travel path segment with optimization data
 */
struct OptimizedPathSegment {
    geometry::Point3D start;
    geometry::Point3D end;
    double estimated_time = 0.0;
    double distance = 0.0;
    bool is_z_hop = false;
    bool is_collision_free = true;
    double optimization_score = 0.0;
    std::string optimization_reason;
};

/**
 * @brief Travel optimization statistics
 */
struct TravelOptimizationStats {
    size_t total_paths_optimized = 0;
    double total_distance_saved = 0.0;
    double total_time_saved = 0.0;
    size_t collision_avoidance_events = 0;
    size_t z_hop_operations = 0;
    double average_path_efficiency = 0.0;
    size_t complex_paths_resolved = 0;
    double collision_detection_time = 0.0;
    double path_optimization_time = 0.0;
};

/**
 * @brief Advanced travel path optimizer
 */
class TravelPathOptimizer {
public:
    TravelPathOptimizer();
    ~TravelPathOptimizer() = default;

    // Main optimization interface
    std::vector<OptimizedPathSegment> optimize_travel_paths(
        const std::vector<geometry::Point3D>& waypoints,
        const geometry::Point3D& current_position,
        const config::PrinterProfile& printer_profile,
        TravelOptimizationStrategy strategy = TravelOptimizationStrategy::COLLISION_AWARE);

    // Configuration methods
    void set_collision_params(const CollisionParams& params);
    void set_optimization_strategy(TravelOptimizationStrategy strategy);
    void enable_z_hop(bool enable, double z_hop_height = 0.4);
    void set_safety_margin(double margin);
    void enable_progress_tracking(bool enable);

    // Progress tracking
    void set_progress_callback(std::function<void(double, const std::string&)> callback);

    // Statistics and analysis
    const TravelOptimizationStats& get_optimization_stats() const;
    std::string generate_optimization_report() const;
    double calculate_path_efficiency(const std::vector<OptimizedPathSegment>& paths) const;

    // Advanced features
    void enable_real_time_optimization(bool enable);
    void set_quality_priority(bool prioritize_quality);
    void set_speed_priority(bool prioritize_speed);
    void enable_adaptive_clearance(bool enable);

    // Validation and testing
    bool validate_optimized_paths(const std::vector<OptimizedPathSegment>& paths,
                                const config::PrinterProfile& printer_profile,
                                std::string& error_message) const;

    // Collision detection interface
    bool check_path_collision(const geometry::Point3D& start,
                             const geometry::Point3D& end,
                             const config::PrinterProfile& printer_profile) const;

    std::vector<geometry::Point3D> find_collision_free_path(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const config::PrinterProfile& printer_profile) const;

private:
    // Configuration
    CollisionParams collision_params_;
    TravelOptimizationStrategy strategy_;
    bool z_hop_enabled_ = true;
    double z_hop_height_ = 0.4;
    bool prioritize_quality_ = true;
    bool prioritize_speed_ = false;
    bool adaptive_clearance_enabled_ = false;

    // Statistics
    TravelOptimizationStats stats_;

    // Progress callback
    std::function<void(double, const std::string&)> progress_callback_;

    // Optimization algorithms
    std::vector<OptimizedPathSegment> apply_nearest_neighbor(
        const std::vector<geometry::Point3D>& waypoints,
        const geometry::Point3D& current_position);

    std::vector<OptimizedPathSegment> apply_greedy_optimal(
        const std::vector<geometry::Point3D>& waypoints,
        const geometry::Point3D& current_position);

    std::vector<OptimizedPathSegment> apply_simulated_annealing(
        const std::vector<geometry::Point3D>& waypoints,
        const geometry::Point3D& current_position);

    std::vector<OptimizedPathSegment> apply_collision_aware(
        const std::vector<geometry::Point3D>& waypoints,
        const geometry::Point3D& current_position,
        const config::PrinterProfile& printer_profile);

    std::vector<OptimizedPathSegment> apply_layer_aware(
        const std::vector<geometry::Point3D>& waypoints,
        const geometry::Point3D& current_position);

    // Collision detection algorithms
    bool check_nozzle_collision(const geometry::Point3D& position,
                               const config::PrinterProfile& printer_profile) const;

    bool check_build_plate_collision(const geometry::Point3D& position,
                                    const config::PrinterProfile& printer_profile) const;

    bool check_printed_geometry_collision(const geometry::Point3D& position,
                                        const geometry::Point3D& previous_position) const;

    // Path planning utilities
    double calculate_path_cost(const geometry::Point3D& start,
                              const geometry::Point3D& end,
                              const config::PrinterProfile& printer_profile) const;

    geometry::Point3D find_safe_waypoint(const geometry::Point3D& start,
                                        const geometry::Point3D& end,
                                        const config::PrinterProfile& printer_profile) const;

    std::vector<geometry::Point3D> generate_waypoint_candidates(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const config::PrinterProfile& printer_profile) const;

    // Z-hop management
    bool should_apply_z_hop(const geometry::Point3D& start,
                           const geometry::Point3D& end,
                           const config::PrinterProfile& printer_profile) const;

    double calculate_optimal_z_hop(const geometry::Point3D& start,
                                   const geometry::Point3D& end,
                                   const config::PrinterProfile& printer_profile) const;

    // Helper methods
    void update_progress(double progress, const std::string& stage);
    void reset_statistics();
    double estimate_travel_time(const geometry::Point3D& start,
                               const geometry::Point3D& end,
                               const config::PrinterProfile& printer_profile) const;

    geometry::Point3D project_to_safe_bounds(const geometry::Point3D& point,
                                             const config::PrinterProfile& printer_profile) const;

    // Advanced path planning
    std::vector<geometry::Point3D> find_optimal_path_around_obstacles(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const config::PrinterProfile& printer_profile) const;

    std::vector<geometry::Point3D> apply_visibility_graph(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        const std::vector<geometry::Point3D>& obstacles) const;

    // Real-time optimization
    std::vector<OptimizedPathSegment> optimize_in_real_time(
        const std::vector<geometry::Point3D>& waypoints,
        const geometry::Point3D& current_position);
};

/**
 * @brief Utility functions for travel path optimization
 */
namespace travel_utils {
    std::string strategy_to_string(TravelOptimizationStrategy strategy);
    double calculate_path_distance(const std::vector<geometry::Point3D>& path);
    bool is_path_within_bounds(const std::vector<geometry::Point3D>& path,
                              const config::PrinterProfile& printer_profile);
    std::vector<geometry::Point3D> simplify_path(const std::vector<geometry::Point3D>& path,
                                               double tolerance = 0.1);
    geometry::Point3D find_centroid(const std::vector<geometry::Point3D>& points);
    double calculate_path_smoothness(const std::vector<geometry::Point3D>& path);
}

} // namespace output
} // namespace turbo_snail