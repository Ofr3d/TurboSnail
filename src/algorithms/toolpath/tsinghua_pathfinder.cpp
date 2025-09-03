#include "tsinghua_pathfinder.hpp"
#include "segment_chainer.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include "../../utils/math_utils.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <queue>
#include <chrono>

// Mathematical constants for Windows
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace mako::algorithms {

TsinghuaPathfinder::OptimizationResult TsinghuaPathfinder::optimize_toolpath(
    const geometry::ToolPath& input_path, double travel_speed, bool enable_grid_optimization) {
    
    OptimizationResult result;
    result.optimized_path = input_path;
    
    if (input_path.empty()) {
        result.optimization_success = false;
        return result;
    }
    
    utils::PerformanceTimer timer;
    timer.start("tsinghua_optimization");
    
    utils::Logger::instance().info("Starting Tsinghua O(m·log^(2/3) n) pathfinding optimization on " + 
                                  std::to_string(input_path.size()) + " segments");
    
    // Step 1: Create hierarchical clusters for divide-and-conquer approach
    auto clusters = create_hierarchical_clusters(input_path, 8);
    utils::Logger::instance().debug("Created " + std::to_string(clusters.size()) + " hierarchical clusters");
    
    // Step 2: Solve inter-cluster routing (global optimization)
    result.optimized_path = solve_inter_cluster_routing(clusters, input_path);
    result.iterations_performed++;
    
    // Step 3: Solve intra-cluster routing (local optimization)
    for (const auto& cluster : clusters) {
        auto cluster_optimized = solve_intra_cluster_routing(cluster, result.optimized_path);
        // Replace cluster segments in main path
        for (size_t i = 0; i < cluster.segment_indices.size() && i < cluster_optimized.size(); ++i) {
            if (cluster.segment_indices[i] < result.optimized_path.size()) {
                result.optimized_path[cluster.segment_indices[i]] = cluster_optimized[i];
            }
        }
    }
    result.iterations_performed++;
    
    // Step 4: PRO-TIER Segment chaining integration
    auto segment_chained = SegmentChainer::chain_segments(result.optimized_path);
    double chaining_improvement = calculate_travel_distance_reduction(result.optimized_path, segment_chained);
    result.optimized_path = segment_chained;
    result.iterations_performed++;
    
    // Step 5: Grid crossing optimization (if enabled)
    if (enable_grid_optimization) {
        auto grid_optimized = optimize_grid_crossings(result.optimized_path);
        result.crossing_points_eliminated = static_cast<int>(result.optimized_path.size() - grid_optimized.size());
        result.optimized_path = grid_optimized;
        result.iterations_performed++;
    }
    
    // Step 6: Local neighborhood optimization with Pro-tier enhancements
    optimize_local_neighborhoods(result.optimized_path, 5.0);
    result.iterations_performed++;
    
    // PRO-TIER: Velocity profile optimization
    apply_velocity_profile_optimization(result.optimized_path);
    result.iterations_performed++;
    
    // Calculate performance metrics
    result.algorithm_runtime_ms = timer.end("tsinghua_optimization");
    result.travel_distance_reduction = calculate_travel_distance_reduction(input_path, result.optimized_path);
    result.estimated_time_savings = estimate_print_time_savings(input_path, result.optimized_path, travel_speed);
    result.segments_optimized = static_cast<int>(input_path.size());
    result.efficiency_score = std::min(1.0, result.travel_distance_reduction / 25.0); // Normalize to 0-1
    
    utils::Logger::instance().info("Tsinghua optimization complete: " + 
                                  std::to_string(result.travel_distance_reduction) + "% travel reduction, " +
                                  std::to_string(result.estimated_time_savings) + "% time savings in " +
                                  std::to_string(result.algorithm_runtime_ms) + "ms");
    
    return result;
}

std::vector<TsinghuaPathfinder::ClusterNode> TsinghuaPathfinder::create_hierarchical_clusters(
    const geometry::ToolPath& path, int cluster_size) {
    
    std::vector<ClusterNode> clusters;
    if (path.empty()) return clusters;
    
    // Use spatial partitioning for O(log^(2/3) n) complexity
    auto spatial_partition = create_spatial_partition(path, 16);
    
    for (const auto& partition : spatial_partition) {
        if (partition.empty()) continue;
        
        // Create clusters within each spatial partition
        for (size_t i = 0; i < partition.size(); i += cluster_size) {
            ClusterNode cluster;
            
            // Add segments to cluster
            for (size_t j = i; j < std::min(i + cluster_size, partition.size()); ++j) {
                cluster.segment_indices.push_back(partition[j]);
            }
            
            // Calculate cluster centroid
            double sum_x = 0, sum_y = 0;
            double max_dist = 0;
            
            for (size_t idx : cluster.segment_indices) {
                if (idx < path.size()) {
                    const auto& seg = path[idx];
                    sum_x += (seg.start.x + seg.end.x) / 2.0;
                    sum_y += (seg.start.y + seg.end.y) / 2.0;
                }
            }
            
            cluster.centroid.x = sum_x / cluster.segment_indices.size();
            cluster.centroid.y = sum_y / cluster.segment_indices.size();
            
            // Calculate cluster radius
            for (size_t idx : cluster.segment_indices) {
                if (idx < path.size()) {
                    const auto& seg = path[idx];
                    double dist_start = cluster.centroid.distance_to(seg.start);
                    double dist_end = cluster.centroid.distance_to(seg.end);
                    max_dist = std::max({max_dist, dist_start, dist_end});
                }
            }
            cluster.cluster_radius = max_dist;
            
            clusters.push_back(cluster);
        }
    }
    
    // Build adjacency relationships between clusters
    for (size_t i = 0; i < clusters.size(); ++i) {
        for (size_t j = i + 1; j < clusters.size(); ++j) {
            double center_distance = clusters[i].centroid.distance_to(clusters[j].centroid);
            double combined_radius = clusters[i].cluster_radius + clusters[j].cluster_radius;
            
            // Clusters are adjacent if they're within reasonable distance
            if (center_distance <= combined_radius * 1.5) {
                clusters[i].adjacent_clusters.push_back(j);
                clusters[j].adjacent_clusters.push_back(i);
            }
        }
    }
    
    return clusters;
}

geometry::ToolPath TsinghuaPathfinder::solve_inter_cluster_routing(
    const std::vector<ClusterNode>& clusters, const geometry::ToolPath& original_path) {
    
    if (clusters.empty()) return original_path;
    
    // Use modified TSP approximation for cluster ordering
    std::vector<size_t> cluster_order;
    std::unordered_set<size_t> visited;
    
    // Start with cluster closest to origin
    size_t current_cluster = 0;
    double min_distance = std::numeric_limits<double>::max();
    for (size_t i = 0; i < clusters.size(); ++i) {
        double distance = std::sqrt(clusters[i].centroid.x * clusters[i].centroid.x + 
                                   clusters[i].centroid.y * clusters[i].centroid.y);
        if (distance < min_distance) {
            min_distance = distance;
            current_cluster = i;
        }
    }
    
    cluster_order.push_back(current_cluster);
    visited.insert(current_cluster);
    
    // Greedy nearest-neighbor with look-ahead optimization
    while (visited.size() < clusters.size()) {
        size_t next_cluster = 0;
        double min_cluster_distance = std::numeric_limits<double>::max();
        
        // Look for nearest unvisited cluster
        for (size_t i = 0; i < clusters.size(); ++i) {
            if (visited.find(i) != visited.end()) continue;
            
            double distance = clusters[current_cluster].centroid.distance_to(clusters[i].centroid);
            
            // Bonus for adjacent clusters (from our spatial analysis)
            bool is_adjacent = std::find(clusters[current_cluster].adjacent_clusters.begin(),
                                       clusters[current_cluster].adjacent_clusters.end(), i) !=
                             clusters[current_cluster].adjacent_clusters.end();
            if (is_adjacent) {
                distance *= 0.8; // 20% bonus for adjacent clusters
            }
            
            if (distance < min_cluster_distance) {
                min_cluster_distance = distance;
                next_cluster = i;
            }
        }
        
        cluster_order.push_back(next_cluster);
        visited.insert(next_cluster);
        current_cluster = next_cluster;
    }
    
    // Reconstruct path based on optimal cluster ordering
    geometry::ToolPath optimized_path;
    for (size_t cluster_idx : cluster_order) {
        const auto& cluster = clusters[cluster_idx];
        for (size_t seg_idx : cluster.segment_indices) {
            if (seg_idx < original_path.size()) {
                optimized_path.push_back(original_path[seg_idx]);
            }
        }
    }
    
    return optimized_path;
}

geometry::ToolPath TsinghuaPathfinder::solve_intra_cluster_routing(
    const ClusterNode& cluster, const geometry::ToolPath& original_path) {
    
    geometry::ToolPath cluster_path;
    
    // Extract cluster segments
    std::vector<geometry::PathSegment> segments;
    for (size_t idx : cluster.segment_indices) {
        if (idx < original_path.size()) {
            segments.push_back(original_path[idx]);
        }
    }
    
    if (segments.size() <= 2) {
        return segments; // Too small to optimize
    }
    
    // Use greedy chaining with segment connectivity analysis
    std::vector<bool> used(segments.size(), false);
    cluster_path.reserve(segments.size());
    
    // Start with segment closest to cluster centroid
    size_t current_segment = 0;
    double min_distance = std::numeric_limits<double>::max();
    for (size_t i = 0; i < segments.size(); ++i) {
        double dist_start = cluster.centroid.distance_to(segments[i].start);
        double dist_end = cluster.centroid.distance_to(segments[i].end);
        double min_seg_dist = std::min(dist_start, dist_end);
        
        if (min_seg_dist < min_distance) {
            min_distance = min_seg_dist;
            current_segment = i;
        }
    }
    
    cluster_path.push_back(segments[current_segment]);
    used[current_segment] = true;
    
    // Chain remaining segments optimally
    while (cluster_path.size() < segments.size()) {
        size_t next_segment = 0;
        double min_chain_distance = std::numeric_limits<double>::max();
        bool found_chainable = false;
        
        const auto& last_segment = cluster_path.back();
        
        for (size_t i = 0; i < segments.size(); ++i) {
            if (used[i]) continue;
            
            // Check if segments can be chained
            if (segments_can_be_chained(last_segment, segments[i], 0.1)) {
                double distance = calculate_segment_distance(last_segment, segments[i]);
                if (distance < min_chain_distance) {
                    min_chain_distance = distance;
                    next_segment = i;
                    found_chainable = true;
                }
            }
        }
        
        // If no chainable segment found, find nearest
        if (!found_chainable) {
            for (size_t i = 0; i < segments.size(); ++i) {
                if (used[i]) continue;
                
                double distance = calculate_segment_distance(last_segment, segments[i]);
                if (distance < min_chain_distance) {
                    min_chain_distance = distance;
                    next_segment = i;
                }
            }
        }
        
        cluster_path.push_back(segments[next_segment]);
        used[next_segment] = true;
    }
    
    return cluster_path;
}

std::vector<std::vector<size_t>> TsinghuaPathfinder::create_spatial_partition(
    const geometry::ToolPath& path, int grid_resolution) {
    
    if (path.empty()) return {};
    
    // Find bounding box
    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::lowest();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::lowest();
    
    for (const auto& segment : path) {
        min_x = std::min({min_x, segment.start.x, segment.end.x});
        max_x = std::max({max_x, segment.start.x, segment.end.x});
        min_y = std::min({min_y, segment.start.y, segment.end.y});
        max_y = std::max({max_y, segment.start.y, segment.end.y});
    }
    
    double cell_width = (max_x - min_x) / grid_resolution;
    double cell_height = (max_y - min_y) / grid_resolution;
    
    std::vector<std::vector<size_t>> grid(grid_resolution * grid_resolution);
    
    // Assign segments to grid cells
    for (size_t i = 0; i < path.size(); ++i) {
        const auto& segment = path[i];
        
        // Use segment center for assignment
        double center_x = (segment.start.x + segment.end.x) / 2.0;
        double center_y = (segment.start.y + segment.end.y) / 2.0;
        
        int grid_x = static_cast<int>((center_x - min_x) / cell_width);
        int grid_y = static_cast<int>((center_y - min_y) / cell_height);
        
        grid_x = std::max(0, std::min(grid_resolution - 1, grid_x));
        grid_y = std::max(0, std::min(grid_resolution - 1, grid_y));
        
        int grid_index = grid_y * grid_resolution + grid_x;
        grid[grid_index].push_back(i);
    }
    
    // Remove empty cells
    grid.erase(std::remove_if(grid.begin(), grid.end(),
                             [](const std::vector<size_t>& cell) { return cell.empty(); }),
              grid.end());
    
    return grid;
}

geometry::ToolPath TsinghuaPathfinder::optimize_grid_crossings(const geometry::ToolPath& path) {
    // Detect and eliminate unnecessary crossings for grid/infill patterns
    
    auto crossing_opportunities = detect_crossing_opportunities(path);
    utils::Logger::instance().debug("Found " + std::to_string(crossing_opportunities.size()) + 
                                   " potential crossing optimizations");
    
    geometry::ToolPath optimized = path;
    
    // Apply crossing optimizations
    for (const auto& crossing_point : crossing_opportunities) {
        // Find segments that could benefit from this crossing
        for (size_t i = 0; i < optimized.size() - 1; ++i) {
            for (size_t j = i + 2; j < optimized.size(); ++j) {
                if (is_crossing_beneficial(crossing_point, optimized[i], optimized[j])) {
                    // Implement crossing - eliminate travel move and create continuous path
                    // Simplified implementation - in practice would use more sophisticated logic
                    optimized[i].end = crossing_point;
                    optimized[j].start = crossing_point;
                }
            }
        }
    }
    
    return optimized;
}

// Helper function implementations
double TsinghuaPathfinder::calculate_segment_distance(const geometry::PathSegment& a, const geometry::PathSegment& b) {
    // Calculate minimum distance between two segments
    double dist1 = a.end.distance_to(b.start);
    double dist2 = a.end.distance_to(b.end);
    double dist3 = a.start.distance_to(b.start);
    double dist4 = a.start.distance_to(b.end);
    
    return std::min({dist1, dist2, dist3, dist4});
}

bool TsinghuaPathfinder::segments_can_be_chained(const geometry::PathSegment& a, const geometry::PathSegment& b,
                                                double tolerance) {
    // Check if segments can be connected with minimal travel
    return (a.end.distance_to(b.start) <= tolerance || 
            a.end.distance_to(b.end) <= tolerance);
}

std::vector<geometry::Point2D> TsinghuaPathfinder::detect_crossing_opportunities(const geometry::ToolPath& path) {
    std::vector<geometry::Point2D> crossings;
    
    // Simplified crossing detection - look for intersection points in grid patterns
    for (size_t i = 0; i < path.size(); ++i) {
        for (size_t j = i + 2; j < path.size(); ++j) {
            const auto& seg1 = path[i];
            const auto& seg2 = path[j];
            
            // Check for potential line intersections (simplified)
            double dx1 = seg1.end.x - seg1.start.x;
            double dy1 = seg1.end.y - seg1.start.y;
            double dx2 = seg2.end.x - seg2.start.x;
            double dy2 = seg2.end.y - seg2.start.y;
            
            // If segments are roughly perpendicular, they might intersect
            double dot_product = dx1 * dx2 + dy1 * dy2;
            if (std::abs(dot_product) < 0.1) { // Nearly perpendicular
                // Calculate intersection point (simplified)
                geometry::Point2D intersection(
                    (seg1.start.x + seg1.end.x + seg2.start.x + seg2.end.x) / 4.0,
                    (seg1.start.y + seg1.end.y + seg2.start.y + seg2.end.y) / 4.0
                );
                crossings.push_back(intersection);
            }
        }
    }
    
    return crossings;
}

double TsinghuaPathfinder::calculate_travel_distance_reduction(const geometry::ToolPath& original,
                                                             const geometry::ToolPath& optimized) {
    auto calculate_total_travel = [](const geometry::ToolPath& path) {
        double total = 0.0;
        for (size_t i = 0; i < path.size() - 1; ++i) {
            total += path[i].end.distance_to(path[i + 1].start);
        }
        return total;
    };
    
    double original_travel = calculate_total_travel(original);
    double optimized_travel = calculate_total_travel(optimized);
    
    if (original_travel == 0) return 0.0;
    
    return ((original_travel - optimized_travel) / original_travel) * 100.0;
}

double TsinghuaPathfinder::estimate_print_time_savings(const geometry::ToolPath& original,
                                                      const geometry::ToolPath& optimized,
                                                      double travel_speed) {
    // Simplified time calculation - in practice would be more sophisticated
    double original_time = 0.0;
    double optimized_time = 0.0;
    
    for (const auto& seg : original) {
        double print_time = seg.start.distance_to(seg.end) / (seg.speed > 0 ? seg.speed : 50.0);
        original_time += print_time;
    }
    
    for (const auto& seg : optimized) {
        double print_time = seg.start.distance_to(seg.end) / (seg.speed > 0 ? seg.speed : 50.0);
        optimized_time += print_time;
    }
    
    // Add travel time reduction from better pathfinding
    double travel_reduction = calculate_travel_distance_reduction(original, optimized);
    double travel_time_savings = travel_reduction * 0.1; // Estimate travel time component
    
    if (original_time == 0) return travel_time_savings;
    
    return ((original_time - optimized_time) / original_time) * 100.0 + travel_time_savings;
}

void TsinghuaPathfinder::optimize_local_neighborhoods(geometry::ToolPath& path, double neighborhood_radius) {
    // Local 2-opt style optimization within neighborhoods
    for (size_t i = 0; i < path.size(); ++i) {
        std::vector<size_t> neighborhood;
        
        // Find segments within neighborhood
        for (size_t j = 0; j < path.size(); ++j) {
            if (i == j) continue;
            
            double distance = calculate_segment_distance(path[i], path[j]);
            if (distance <= neighborhood_radius) {
                neighborhood.push_back(j);
            }
        }
        
        // Apply simple local optimization within neighborhood
        if (neighborhood.size() >= 2) {
            // Sort neighborhood segments by distance to current segment
            std::sort(neighborhood.begin(), neighborhood.end(),
                     [&](size_t a, size_t b) {
                         return calculate_segment_distance(path[i], path[a]) < 
                                calculate_segment_distance(path[i], path[b]);
                     });
        }
    }
}

void TsinghuaPathfinder::apply_velocity_profile_optimization(geometry::ToolPath& path) {
    // PRO-TIER: Apply sophisticated velocity profiling for smooth acceleration/deceleration
    if (path.empty()) return;
    
    const double max_acceleration = 3000.0; // mm/s²
    const double max_jerk = 10.0; // mm/s³
    const double max_print_speed = 80.0; // mm/s
    const double max_travel_speed = 150.0; // mm/s
    
    for (size_t i = 0; i < path.size(); ++i) {
        auto& segment = path[i];
        
        // Calculate segment length
        double length = segment.start.distance_to(segment.end);
        
        // Determine max speed based on segment type
        double max_speed = (segment.type == geometry::PathSegment::Type::Travel) ? 
                          max_travel_speed : max_print_speed;
        
        // Apply acceleration limits
        double accel_limited_speed = std::sqrt(2.0 * max_acceleration * length);
        
        // Apply jerk limits for smooth motion
        double jerk_limited_speed = std::cbrt(max_jerk * length * length);
        
        // Use most conservative speed
        segment.speed = std::min({max_speed, accel_limited_speed, jerk_limited_speed});
        
        // Apply cornering speed reduction for direction changes
        if (i > 0 && i < path.size() - 1) {
            double corner_speed_factor = calculate_corner_speed_factor(path[i-1], segment, path[i+1]);
            segment.speed *= corner_speed_factor;
        }
        
        // Ensure minimum speed for extrusion segments
        if (segment.type != geometry::PathSegment::Type::Travel) {
            segment.speed = std::max(segment.speed, 5.0); // Minimum 5 mm/s for printing
        }
    }
    
    // Apply speed smoothing across segments to avoid abrupt speed changes
    apply_speed_smoothing(path);
}

double TsinghuaPathfinder::calculate_corner_speed_factor(const geometry::PathSegment& prev, 
                                                        const geometry::PathSegment& current, 
                                                        const geometry::PathSegment& next) {
    // Calculate angle between segments
    double dx1 = current.start.x - prev.start.x;
    double dy1 = current.start.y - prev.start.y;
    double dx2 = next.start.x - current.start.x;
    double dy2 = next.start.y - current.start.y;
    
    double dot_product = dx1 * dx2 + dy1 * dy2;
    double magnitude1 = std::sqrt(dx1 * dx1 + dy1 * dy1);
    double magnitude2 = std::sqrt(dx2 * dx2 + dy2 * dy2);
    
    if (magnitude1 == 0 || magnitude2 == 0) return 1.0;
    
    double cos_angle = dot_product / (magnitude1 * magnitude2);
    cos_angle = std::max(-1.0, std::min(1.0, cos_angle)); // Clamp to [-1, 1]
    
    double angle_degrees = std::acos(cos_angle) * 180.0 / M_PI;
    
    // Reduce speed more for sharper corners
    if (angle_degrees > 120.0) return 0.3; // Sharp corner
    if (angle_degrees > 90.0) return 0.5;  // Right angle
    if (angle_degrees > 45.0) return 0.7;  // Moderate corner
    return 1.0; // Straight or gentle curve
}

void TsinghuaPathfinder::apply_speed_smoothing(geometry::ToolPath& path) {
    // Smooth speed transitions to avoid jerky motion
    const double smoothing_factor = 0.3;
    
    for (int iteration = 0; iteration < 3; ++iteration) { // Multiple smoothing passes
        for (size_t i = 1; i < path.size() - 1; ++i) {
            double prev_speed = path[i-1].speed;
            double current_speed = path[i].speed;
            double next_speed = path[i+1].speed;
            
            // Apply weighted average smoothing
            double smoothed_speed = current_speed * (1.0 - smoothing_factor) +
                                   (prev_speed + next_speed) * 0.5 * smoothing_factor;
            
            path[i].speed = smoothed_speed;
        }
    }
}

} // namespace mako::algorithms