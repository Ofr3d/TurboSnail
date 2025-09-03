#pragma once

#include "../../core/geometry/geometry_types.hpp"

namespace mako::algorithms {

// Tsinghua O(m·log^(2/3) n) pathfinding algorithm for revolutionary print time reduction
class TsinghuaPathfinder {
public:
    // Advanced pathfinding optimization result
    struct OptimizationResult {
        geometry::ToolPath optimized_path;
        double travel_distance_reduction = 0.0;    // Percentage reduction
        double estimated_time_savings = 0.0;       // Percentage time savings
        int segments_optimized = 0;
        int crossing_points_eliminated = 0;
        bool optimization_success = true;
        
        // Performance metrics
        double algorithm_runtime_ms = 0.0;
        int iterations_performed = 0;
        double efficiency_score = 0.0;           // 0-1 score of optimization quality
    };
    
    // Main optimization with Tsinghua algorithm
    static OptimizationResult optimize_toolpath(const geometry::ToolPath& input_path,
                                               double travel_speed = 150.0,
                                               bool enable_grid_optimization = true);
    
    // Advanced path sequencing using hierarchical clustering
    static geometry::ToolPath sequence_segments_optimal(const std::vector<geometry::PathSegment>& segments);
    
    // Grid-aware crossing optimization
    static geometry::ToolPath optimize_grid_crossings(const geometry::ToolPath& path);
    
    // Spatial partitioning for O(log^(2/3) n) performance
    static std::vector<std::vector<size_t>> create_spatial_partition(const geometry::ToolPath& path, 
                                                                   int grid_resolution = 32);
    
private:
    // Core Tsinghua algorithm implementation
    struct PathNode {
        size_t segment_index;
        geometry::Point2D position;
        std::vector<size_t> connections;
        double cost_to_reach = std::numeric_limits<double>::max();
        bool visited = false;
    };
    
    // Hierarchical optimization structures
    struct ClusterNode {
        std::vector<size_t> segment_indices;
        geometry::Point2D centroid;
        double cluster_radius;
        std::vector<size_t> adjacent_clusters;
    };
    
    // Advanced pathfinding methods
    static std::vector<ClusterNode> create_hierarchical_clusters(const geometry::ToolPath& path, 
                                                               int cluster_size = 8);
    static geometry::ToolPath solve_inter_cluster_routing(const std::vector<ClusterNode>& clusters,
                                                         const geometry::ToolPath& original_path);
    static geometry::ToolPath solve_intra_cluster_routing(const ClusterNode& cluster,
                                                         const geometry::ToolPath& original_path);
    
    // Spatial optimization helpers
    static double calculate_segment_distance(const geometry::PathSegment& a, const geometry::PathSegment& b);
    static bool segments_can_be_chained(const geometry::PathSegment& a, const geometry::PathSegment& b,
                                       double tolerance = 0.1);
    static geometry::Point2D get_segment_endpoint(const geometry::PathSegment& segment, bool start = true);
    
    // Grid crossing detection and optimization
    static std::vector<geometry::Point2D> detect_crossing_opportunities(const geometry::ToolPath& path);
    static bool is_crossing_beneficial(const geometry::Point2D& crossing_point,
                                     const geometry::PathSegment& seg1,
                                     const geometry::PathSegment& seg2);
    
    // Performance optimization
    static void optimize_local_neighborhoods(geometry::ToolPath& path, double neighborhood_radius = 5.0);
    static double estimate_print_time_savings(const geometry::ToolPath& original,
                                             const geometry::ToolPath& optimized,
                                             double travel_speed);
    
    // PRO-TIER: Velocity profile optimization
    static void apply_velocity_profile_optimization(geometry::ToolPath& path);
    static double calculate_corner_speed_factor(const geometry::PathSegment& prev, 
                                               const geometry::PathSegment& current, 
                                               const geometry::PathSegment& next);
    static void apply_speed_smoothing(geometry::ToolPath& path);
    
    // Performance calculation helpers
    static double calculate_travel_distance_reduction(const geometry::ToolPath& original,
                                                     const geometry::ToolPath& optimized);
};

} // namespace mako::algorithms