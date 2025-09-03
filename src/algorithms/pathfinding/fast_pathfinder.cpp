#include "fast_pathfinder.hpp"
#include <chrono>
#include <cmath>

namespace mako {
namespace pathfinding {

FastPathfinder::OptimizationResult FastPathfinder::optimize_path(
    const std::vector<geometry::Point2D>& input_points) {
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    OptimizationResult result;
    result.nodes_explored = 0;
    result.path_segments_reduced = 0;
    
    if (input_points.size() <= 2) {
        result.optimized_path = input_points;
        result.optimization_time_ms = 0.0;
        result.distance_reduction_percent = 0.0;
        return result;
    }
    
    // Calculate original distance
    double original_distance = calculate_path_distance(input_points);
    
    // Phase 1: Jump Point Optimization (simplified JPS+)
    auto jump_optimized = apply_jump_point_optimization(input_points);
    result.nodes_explored += static_cast<int>(input_points.size());
    
    // Phase 2: Line-of-sight pruning  
    auto final_path = apply_line_of_sight_pruning(jump_optimized);
    
    // Calculate results
    double optimized_distance = calculate_path_distance(final_path);
    result.optimized_path = final_path;
    result.path_segments_reduced = static_cast<int>(input_points.size() - final_path.size());
    result.distance_reduction_percent = ((original_distance - optimized_distance) / original_distance) * 100.0;
    
    auto end_time = std::chrono::high_resolution_clock::now();
    result.optimization_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
    
    return result;
}

std::vector<geometry::Point2D> FastPathfinder::apply_jump_point_optimization(
    const std::vector<geometry::Point2D>& points) {
    
    if (points.size() <= 2) return points;
    
    std::vector<geometry::Point2D> optimized;
    optimized.reserve(points.size());
    optimized.push_back(points[0]); // Always keep start
    
    // Simplified jump point detection
    for (size_t i = 1; i < points.size() - 1; ++i) {
        const auto& prev = optimized.back();
        const auto& curr = points[i];
        const auto& next = points[i + 1];
        
        // Calculate direction changes (simplified forced neighbor detection)
        double dx1 = curr.x - prev.x;
        double dy1 = curr.y - prev.y;
        double dx2 = next.x - curr.x;
        double dy2 = next.y - curr.y;
        
        // Normalize directions
        double len1 = std::sqrt(dx1*dx1 + dy1*dy1);
        double len2 = std::sqrt(dx2*dx2 + dy2*dy2);
        
        if (len1 > 0.001 && len2 > 0.001) {
            dx1 /= len1; dy1 /= len1;
            dx2 /= len2; dy2 /= len2;
            
            // MAXIMUM QUALITY: Ultra-precise direction change detection (2 degree threshold)
            double dot_product = dx1*dx2 + dy1*dy2;
            if (dot_product < 0.9994) { // ~2 degree change threshold for maximum quality
                optimized.push_back(curr);
            }
        }
    }
    
    optimized.push_back(points.back()); // Always keep end
    return optimized;
}

std::vector<geometry::Point2D> FastPathfinder::apply_line_of_sight_pruning(
    const std::vector<geometry::Point2D>& points) {
    
    if (points.size() <= 2) return points;
    
    std::vector<geometry::Point2D> pruned;
    pruned.push_back(points[0]); // Always keep start
    
    size_t current_anchor = 0;
    
    for (size_t i = 2; i < points.size(); ++i) {
        // Check if we can skip points[i-1] by going directly from anchor to points[i]
        const auto& anchor = points[current_anchor];
        const auto& target = points[i];
        
        double distance = std::sqrt(
            std::pow(target.x - anchor.x, 2) + 
            std::pow(target.y - anchor.y, 2)
        );
        
        // MAXIMUM QUALITY: Strict line-of-sight threshold for ultra-precise paths
        if (distance > 5.0) { // 5mm threshold for maximum quality (was 10mm)
            pruned.push_back(points[i-1]);
            current_anchor = pruned.size() - 1;
        }
    }
    
    pruned.push_back(points.back()); // Always keep end
    return pruned;
}

double FastPathfinder::calculate_path_distance(const std::vector<geometry::Point2D>& points) {
    if (points.size() <= 1) return 0.0;
    
    double total_distance = 0.0;
    for (size_t i = 1; i < points.size(); ++i) {
        double dx = points[i].x - points[i-1].x;
        double dy = points[i].y - points[i-1].y;
        total_distance += std::sqrt(dx*dx + dy*dy);
    }
    return total_distance;
}

} // namespace pathfinding
} // namespace mako