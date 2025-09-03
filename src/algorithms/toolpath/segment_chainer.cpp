#include "segment_chainer.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include "../../utils/math_utils.hpp"
#include <algorithm>
#include <unordered_set>
#include <queue>
#include <vector>

namespace mako::algorithms {

geometry::ToolPath SegmentChainer::chain_segments(const geometry::ToolPath& segments) {
    if (segments.empty()) {
        return segments;
    }
    
    utils::PerformanceTimer timer;
    timer.start("pro_segment_chaining");
    
    utils::Logger::instance().info("PRO-TIER: Advanced segment chaining on " + 
                                  std::to_string(segments.size()) + " segments");
    
    // PRO-TIER Enhancement 1: Multi-layer segment fusion
    auto layer_fused_segments = perform_layer_fusion(segments);
    
    // PRO-TIER Enhancement 2: Continuous path generation
    auto continuous_paths = generate_continuous_paths(layer_fused_segments);
    
    // PRO-TIER Enhancement 3: Printer kinematic optimization
    auto kinematic_optimized = apply_kinematic_optimization(continuous_paths);
    
    // Calculate performance improvement
    double original_travel = calculate_total_travel_distance(segments);
    double optimized_travel = calculate_total_travel_distance(kinematic_optimized);
    double improvement = ((original_travel - optimized_travel) / original_travel) * 100.0;
    
    double processing_time = timer.end("pro_segment_chaining");
    
    utils::Logger::instance().info("PRO-TIER segment chaining complete: " + 
                                  std::to_string(improvement) + "% travel reduction in " +
                                  std::to_string(processing_time) + "ms");
    
    return kinematic_optimized;
}

geometry::ToolPath SegmentChainer::perform_layer_fusion(const geometry::ToolPath& segments) {
    // PRO-TIER: Identify segments that can be merged across layers for continuous printing
    geometry::ToolPath fused_segments;
    fused_segments.reserve(segments.size());
    
    std::vector<bool> processed(segments.size(), false);
    
    for (size_t i = 0; i < segments.size(); ++i) {
        if (processed[i]) continue;
        
        geometry::PathSegment current_segment = segments[i];
        processed[i] = true;
        
        // Look for mergeable segments in adjacent layers
        for (size_t j = i + 1; j < segments.size(); ++j) {
            if (processed[j]) continue;
            
            // Check if segments can be fused (same Z-level or continuous vertical path)
            if (can_fuse_segments(current_segment, segments[j])) {
                current_segment = merge_segments(current_segment, segments[j]);
                processed[j] = true;
                break; // One fusion per iteration for stability
            }
        }
        
        fused_segments.push_back(current_segment);
    }
    
    utils::Logger::instance().debug("Layer fusion: " + std::to_string(segments.size()) + 
                                   " -> " + std::to_string(fused_segments.size()) + " segments");
    
    return fused_segments;
}

geometry::ToolPath SegmentChainer::generate_continuous_paths(const geometry::ToolPath& segments) {
    // PRO-TIER: Advanced continuous path generation using graph algorithms
    if (segments.size() < 2) return segments;
    
    geometry::ToolPath continuous_paths;
    std::vector<bool> used(segments.size(), false);
    
    // Build connectivity graph
    auto connectivity_matrix = build_connectivity_matrix(segments);
    
    // Find optimal starting point (closest to printer origin)
    size_t start_segment = find_optimal_start_point(segments);
    
    // Chain segments using modified TSP with connectivity weights
    std::vector<size_t> chain_order = solve_segment_chaining_tsp(segments, connectivity_matrix, start_segment);
    
    // Generate continuous paths from chain order
    for (size_t segment_idx : chain_order) {
        if (segment_idx < segments.size()) {
            continuous_paths.push_back(segments[segment_idx]);
        }
    }
    
    // Apply path smoothing
    apply_path_smoothing(continuous_paths);
    
    return continuous_paths;
}

geometry::ToolPath SegmentChainer::apply_kinematic_optimization(const geometry::ToolPath& segments) {
    // PRO-TIER: Optimize for printer kinematics (acceleration/deceleration zones)
    geometry::ToolPath optimized = segments;
    
    for (size_t i = 0; i < optimized.size(); ++i) {
        auto& segment = optimized[i];
        
        // Calculate optimal speeds based on printer kinematics
        double max_acceleration = 3000.0; // mm/s²
        double max_speed = (segment.type == geometry::PathSegment::Type::Travel) ? 150.0 : 50.0;
        
        // Apply velocity profiling for smooth acceleration
        segment.speed = calculate_optimal_speed(segment, max_acceleration, max_speed);
        
        // Add deceleration zones near direction changes
        if (i > 0 && i < optimized.size() - 1) {
            double direction_change = calculate_direction_change(optimized[i-1], segment, optimized[i+1]);
            if (direction_change > 45.0) { // Significant direction change
                segment.speed *= 0.8; // Reduce speed for corner
            }
        }
    }
    
    return optimized;
}

// Helper functions implementation
bool SegmentChainer::can_fuse_segments(const geometry::PathSegment& a, const geometry::PathSegment& b) {
    // Check if segments are on same layer or can be connected vertically
    const double z_tolerance = 0.2; // 0.2mm layer height tolerance
    const double connection_tolerance = 2.0; // 2mm connection distance
    
    bool same_layer = std::abs(a.start.z - b.start.z) < z_tolerance;
    bool can_connect = (a.end.distance_to(b.start) < connection_tolerance) ||
                      (a.start.distance_to(b.end) < connection_tolerance);
    
    return same_layer && can_connect;
}

geometry::PathSegment SegmentChainer::merge_segments(const geometry::PathSegment& a, const geometry::PathSegment& b) {
    geometry::PathSegment merged = a;
    
    // Extend segment to include second segment
    if (a.end.distance_to(b.start) < a.start.distance_to(b.end)) {
        merged.end = b.end;
    } else {
        merged.start = b.start;
    }
    
    // Combine properties
    merged.speed = std::min(a.speed, b.speed); // Use conservative speed
    merged.extrusion_rate = (a.extrusion_rate + b.extrusion_rate) / 2.0;
    
    return merged;
}

std::vector<std::vector<double>> SegmentChainer::build_connectivity_matrix(const geometry::ToolPath& segments) {
    size_t n = segments.size();
    std::vector<std::vector<double>> matrix(n, std::vector<double>(n, std::numeric_limits<double>::max()));
    
    // Initialize diagonal to 0
    for (size_t i = 0; i < n; ++i) {
        matrix[i][i] = 0.0;
    }
    
    // Calculate connectivity weights
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
            double distance = calculate_segment_connection_cost(segments[i], segments[j]);
            matrix[i][j] = distance;
            matrix[j][i] = distance;
        }
    }
    
    return matrix;
}

size_t SegmentChainer::find_optimal_start_point(const geometry::ToolPath& segments) {
    // Find segment closest to printer origin (0, 0, 0)
    size_t best_start = 0;
    double min_distance = std::numeric_limits<double>::max();
    
    for (size_t i = 0; i < segments.size(); ++i) {
        double distance = std::sqrt(segments[i].start.x * segments[i].start.x + 
                                   segments[i].start.y * segments[i].start.y +
                                   segments[i].start.z * segments[i].start.z);
        if (distance < min_distance) {
            min_distance = distance;
            best_start = i;
        }
    }
    
    return best_start;
}

std::vector<size_t> SegmentChainer::solve_segment_chaining_tsp(
    const geometry::ToolPath& segments,
    const std::vector<std::vector<double>>& connectivity_matrix,
    size_t start_point
) {
    // Modified TSP solver with connectivity optimization
    std::vector<size_t> chain_order;
    std::unordered_set<size_t> visited;
    
    size_t current = start_point;
    chain_order.push_back(current);
    visited.insert(current);
    
    while (visited.size() < segments.size()) {
        size_t next_segment = 0;
        double min_cost = std::numeric_limits<double>::max();
        
        for (size_t i = 0; i < segments.size(); ++i) {
            if (visited.find(i) != visited.end()) continue;
            
            double base_cost = connectivity_matrix[current][i];
            
            // Apply connectivity bonuses
            double connectivity_bonus = 0.0;
            if (segments_are_chainable(segments[current], segments[i])) {
                connectivity_bonus = -base_cost * 0.3; // 30% bonus for chainable segments
            }
            
            double total_cost = base_cost + connectivity_bonus;
            
            if (total_cost < min_cost) {
                min_cost = total_cost;
                next_segment = i;
            }
        }
        
        chain_order.push_back(next_segment);
        visited.insert(next_segment);
        current = next_segment;
    }
    
    return chain_order;
}

void SegmentChainer::apply_path_smoothing(geometry::ToolPath& segments) {
    // Apply Bezier curve smoothing to path transitions
    for (size_t i = 1; i < segments.size(); ++i) {
        auto& prev_segment = segments[i-1];
        auto& current_segment = segments[i];
        
        // Check if segments need smoothing (sharp direction changes)
        if (calculate_path_curvature(prev_segment, current_segment) > 0.5) {
            apply_bezier_smoothing(prev_segment, current_segment);
        }
    }
}

double SegmentChainer::calculate_segment_connection_cost(const geometry::PathSegment& a, const geometry::PathSegment& b) {
    // Calculate cost including distance and compatibility factors
    double distance_cost = a.end.distance_to(b.start);
    
    // Add penalty for layer changes
    if (std::abs(a.start.z - b.start.z) > 0.1) {
        distance_cost *= 1.5; // 50% penalty for layer changes
    }
    
    // Add penalty for different segment types
    if (a.type != b.type) {
        distance_cost *= 1.2; // 20% penalty for type changes
    }
    
    return distance_cost;
}

bool SegmentChainer::segments_are_chainable(const geometry::PathSegment& a, const geometry::PathSegment& b) {
    const double chain_tolerance = 0.1; // 0.1mm tolerance for chaining
    return a.end.distance_to(b.start) <= chain_tolerance;
}

double SegmentChainer::calculate_optimal_speed(const geometry::PathSegment& segment, double max_acceleration, double max_speed) {
    double segment_length = segment.start.distance_to(segment.end);
    
    // Calculate speed based on segment length and acceleration limits
    double accel_limited_speed = std::sqrt(max_acceleration * segment_length);
    
    return std::min(max_speed, accel_limited_speed);
}

double SegmentChainer::calculate_direction_change(const geometry::PathSegment& prev, const geometry::PathSegment& current, const geometry::PathSegment& next) {
    // Calculate angle between consecutive segments
    double dx1 = current.start.x - prev.start.x;
    double dy1 = current.start.y - prev.start.y;
    double dx2 = next.start.x - current.start.x;
    double dy2 = next.start.y - current.start.y;
    
    double angle1 = std::atan2(dy1, dx1);
    double angle2 = std::atan2(dy2, dx2);
    
    double angle_diff = std::abs(angle2 - angle1) * 180.0 / M_PI;
    return std::min(angle_diff, 360.0 - angle_diff);
}

double SegmentChainer::calculate_path_curvature(const geometry::PathSegment& a, const geometry::PathSegment& b) {
    // Simple curvature calculation based on direction change
    return calculate_direction_change(a, b, a) / 180.0; // Normalize to 0-1
}

void SegmentChainer::apply_bezier_smoothing(geometry::PathSegment& a, geometry::PathSegment& b) {
    // Apply simple smoothing by adjusting connection points
    double smoothing_factor = 0.1; // 10% smoothing
    
    geometry::Point3D smoothed_connection(
        a.end.x * (1.0 - smoothing_factor) + b.start.x * smoothing_factor,
        a.end.y * (1.0 - smoothing_factor) + b.start.y * smoothing_factor,
        a.end.z * (1.0 - smoothing_factor) + b.start.z * smoothing_factor
    );
    
    a.end = smoothed_connection;
    b.start = smoothed_connection;
}

double SegmentChainer::calculate_total_travel_distance(const geometry::ToolPath& segments) {
    double total_travel = 0.0;
    for (size_t i = 0; i < segments.size() - 1; ++i) {
        total_travel += segments[i].end.distance_to(segments[i + 1].start);
    }
    return total_travel;
}

} // namespace mako::algorithms