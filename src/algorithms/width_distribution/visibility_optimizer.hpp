#pragma once

#include "../../core/geometry/geometry_types.hpp"
#include <vector>

namespace mako::algorithms {

// Visibility-based error distribution optimizer
class VisibilityOptimizer {
public:
    // Optimize width distribution based on visibility
    static void optimize_by_visibility(const geometry::Polygon& polygon);
    
    // Calculate visibility from a specific view direction
    static double calculate_local_visibility(const geometry::Polygon& polygon, 
                                            size_t vertex_index,
                                            const geometry::Point2D& view_direction);
    
private:
    // Calculate visibility scores for each edge in the polygon
    static std::vector<double> calculate_edge_visibility_scores(const geometry::Polygon& polygon);
    
    // Calculate how exposed/outer a vertex is relative to the polygon center
    static double calculate_position_visibility_factor(const geometry::Polygon& polygon, size_t vertex_index);
    
    // Apply width constraints (30-150% nozzle diameter limits)
    static void apply_width_constraints(const geometry::Polygon& polygon, 
                                       const std::vector<double>& visibility_scores);
    
    // Place sacrificial line at polygon center for optimal quality
    static void place_sacrificial_line_at_center(const geometry::Polygon& polygon);
    
    // Apply visibility-weighted error distribution
    static void apply_visibility_weighted_distribution(const geometry::Polygon& polygon, 
                                                      const std::vector<double>& visibility_scores);
    
    // Core visibility-prioritized error distribution algorithm
    static void apply_error_distribution_algorithm(const geometry::Polygon& polygon, 
                                                  const std::vector<double>& visibility_scores);
};

} // namespace mako::algorithms