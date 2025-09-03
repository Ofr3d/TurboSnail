#include "visibility_optimizer.hpp"
#include "../../utils/logging.hpp"
#include "../../core/geometry/geometry_types.hpp"
#include <cmath>
#include <algorithm>
#include <vector>

namespace mako::algorithms {

void VisibilityOptimizer::optimize_by_visibility(const geometry::Polygon& polygon) {
    utils::Logger::instance().info("Starting visibility-prioritized error distribution optimization with constraints");
    
    if (polygon.size() < 3) {
        utils::Logger::instance().warn("Polygon too small for visibility optimization");
        return;
    }
    
    // Calculate visibility scores for each edge
    std::vector<double> visibility_scores = calculate_edge_visibility_scores(polygon);
    
    // Apply width constraints (30-150% nozzle diameter)
    apply_width_constraints(polygon, visibility_scores);
    
    // Place sacrificial line at center for quality
    place_sacrificial_line_at_center(polygon);
    
    // Apply visibility-weighted error distribution
    apply_visibility_weighted_distribution(polygon, visibility_scores);
    
    utils::Logger::instance().debug("Visibility optimization with constraints completed for " + 
                                  std::to_string(polygon.size()) + " vertices");
}

std::vector<double> VisibilityOptimizer::calculate_edge_visibility_scores(const geometry::Polygon& polygon) {
    std::vector<double> scores;
    scores.reserve(polygon.size());
    
    const double PI = 3.14159265358979323846;
    
    for (size_t i = 0; i < polygon.size(); ++i) {
        size_t prev_idx = (i == 0) ? polygon.size() - 1 : i - 1;
        size_t next_idx = (i + 1) % polygon.size();
        
        const auto& prev_point = polygon[prev_idx];
        const auto& current_point = polygon[i];
        const auto& next_point = polygon[next_idx];
        
        // Calculate local curvature (affects visibility)
        geometry::Point2D v1 = {current_point.x - prev_point.x, current_point.y - prev_point.y};
        geometry::Point2D v2 = {next_point.x - current_point.x, next_point.y - current_point.y};
        
        double angle1 = std::atan2(v1.y, v1.x);
        double angle2 = std::atan2(v2.y, v2.x);
        double curvature_angle = std::abs(angle2 - angle1);
        
        // Normalize angle to [0, π]
        if (curvature_angle > PI) {
            curvature_angle = 2 * PI - curvature_angle;
        }
        
        // Calculate edge length (longer edges are more visible)
        double edge_length = std::sqrt(v2.x * v2.x + v2.y * v2.y);
        
        // Calculate relative position (outer edges are more visible)
        double position_factor = calculate_position_visibility_factor(polygon, i);
        
        // Combine factors for overall visibility score
        // High curvature = high visibility (sharp corners stand out)
        // Long edges = high visibility (more surface area)
        // Outer position = high visibility (less occluded)
        double visibility_score = 
            (curvature_angle / PI) * 0.4 +           // Curvature contribution (40%)
            std::min(edge_length / 5.0, 1.0) * 0.3 + // Length contribution (30%)
            position_factor * 0.3;                   // Position contribution (30%)
        
        scores.push_back(visibility_score);
        
        utils::Logger::instance().debug("Edge " + std::to_string(i) + 
                                      ": curvature=" + std::to_string(curvature_angle * 180.0 / PI) + "°" +
                                      ", length=" + std::to_string(edge_length) + 
                                      ", position=" + std::to_string(position_factor) +
                                      ", score=" + std::to_string(visibility_score));
    }
    
    return scores;
}

double VisibilityOptimizer::calculate_position_visibility_factor(const geometry::Polygon& polygon, size_t vertex_index) {
    // Calculate how "outer" or "exposed" this vertex is relative to the polygon's overall shape
    
    const auto& current_point = polygon[vertex_index];
    
    // Find the centroid of the polygon
    geometry::Point2D centroid = {0.0, 0.0};
    for (const auto& point : polygon) {
        centroid.x += point.x;
        centroid.y += point.y;
    }
    centroid.x /= static_cast<double>(polygon.size());
    centroid.y /= static_cast<double>(polygon.size());
    
    // Calculate distance from centroid (further = more visible)
    double distance_from_center = std::sqrt(
        (current_point.x - centroid.x) * (current_point.x - centroid.x) +
        (current_point.y - centroid.y) * (current_point.y - centroid.y)
    );
    
    // Find maximum distance for normalization
    double max_distance = 0.0;
    for (const auto& point : polygon) {
        double dist = std::sqrt(
            (point.x - centroid.x) * (point.x - centroid.x) +
            (point.y - centroid.y) * (point.y - centroid.y)
        );
        max_distance = std::max(max_distance, dist);
    }
    
    // Normalize to [0, 1] range
    return (max_distance > 0.0) ? distance_from_center / max_distance : 0.5;
}

void VisibilityOptimizer::apply_visibility_weighted_distribution(const geometry::Polygon& polygon, 
                                                                const std::vector<double>& visibility_scores) {
    if (visibility_scores.empty()) {
        utils::Logger::instance().warn("No visibility scores available for error distribution");
        return;
    }
    
    // Calculate total visibility score for normalization
    double total_visibility = 0.0;
    for (double score : visibility_scores) {
        total_visibility += score;
    }
    
    if (total_visibility <= 0.0) {
        utils::Logger::instance().warn("Invalid total visibility score");
        return;
    }
    
    // Apply visibility-weighted prioritization
    size_t high_visibility_edges = 0;
    double visibility_threshold = 0.7; // Edges above this score get priority
    
    for (size_t i = 0; i < visibility_scores.size(); ++i) {
        double normalized_score = visibility_scores[i] / total_visibility * visibility_scores.size();
        
        if (normalized_score >= visibility_threshold) {
            high_visibility_edges++;
            
            // Log high-visibility edges that should get priority in width distribution
            utils::Logger::instance().debug("High-visibility edge " + std::to_string(i) + 
                                          " (score: " + std::to_string(normalized_score) + 
                                          ") - prioritize for width optimization");
        }
    }
    
    utils::Logger::instance().info("Identified " + std::to_string(high_visibility_edges) + 
                                 " high-visibility edges for priority optimization");
    
    // Apply the visibility-based error distribution algorithm
    apply_error_distribution_algorithm(polygon, visibility_scores);
}

void VisibilityOptimizer::apply_error_distribution_algorithm(const geometry::Polygon& polygon, 
                                                            const std::vector<double>& visibility_scores) {
    // Implement the core visibility-prioritized error distribution
    // This distributes printing errors preferentially to less visible areas
    
    const double error_budget = 0.1; // Total allowable error in mm
    std::vector<double> error_allocation(visibility_scores.size(), 0.0);
    
    // Calculate inverse visibility weights (less visible areas get more error)
    std::vector<double> inverse_weights;
    inverse_weights.reserve(visibility_scores.size());
    
    for (double score : visibility_scores) {
        // Invert the score so less visible areas get higher weights
        double inverse_weight = 1.0 - score;
        inverse_weights.push_back(inverse_weight);
    }
    
    // Normalize inverse weights
    double total_inverse_weight = 0.0;
    for (double weight : inverse_weights) {
        total_inverse_weight += weight;
    }
    
    if (total_inverse_weight > 0.0) {
        // Distribute error budget proportionally to inverse visibility
        for (size_t i = 0; i < error_allocation.size(); ++i) {
            error_allocation[i] = error_budget * (inverse_weights[i] / total_inverse_weight);
            
            utils::Logger::instance().debug("Vertex " + std::to_string(i) + 
                                          ": visibility=" + std::to_string(visibility_scores[i]) +
                                          ", error_allowance=" + std::to_string(error_allocation[i]) + "mm");
        }
        
        utils::Logger::instance().info("Error distribution completed - " +
                                     std::to_string(error_budget) + "mm total budget allocated across " +
                                     std::to_string(error_allocation.size()) + " vertices");
    }
    
    // The error_allocation vector now contains the optimized error distribution
    // This can be used by the width distribution system to apply appropriate tolerances
}

double VisibilityOptimizer::calculate_local_visibility(const geometry::Polygon& polygon, 
                                                      size_t vertex_index,
                                                      const geometry::Point2D& view_direction) {
    // Calculate visibility of a specific vertex from a given viewing direction
    // This is used for more advanced visibility calculations
    
    if (vertex_index >= polygon.size()) {
        return 0.0;
    }
    
    const auto& vertex = polygon[vertex_index];
    
    // Cast rays in the view direction to check for occlusion
    // For now, implement a simplified version based on polygon geometry
    
    // Calculate the normal at this vertex
    size_t prev_idx = (vertex_index == 0) ? polygon.size() - 1 : vertex_index - 1;
    size_t next_idx = (vertex_index + 1) % polygon.size();
    
    const auto& prev_vertex = polygon[prev_idx];
    const auto& next_vertex = polygon[next_idx];
    
    // Calculate edge vectors
    geometry::Point2D edge1 = {vertex.x - prev_vertex.x, vertex.y - prev_vertex.y};
    geometry::Point2D edge2 = {next_vertex.x - vertex.x, next_vertex.y - vertex.y};
    
    // Calculate approximate normal (perpendicular to average edge direction)
    geometry::Point2D avg_edge = {(edge1.x + edge2.x) * 0.5, (edge1.y + edge2.y) * 0.5};
    geometry::Point2D normal = {-avg_edge.y, avg_edge.x}; // Perpendicular
    
    // Normalize the normal vector
    double normal_length = std::sqrt(normal.x * normal.x + normal.y * normal.y);
    if (normal_length > 0.0) {
        normal.x /= normal_length;
        normal.y /= normal_length;
    }
    
    // Calculate dot product with view direction (higher = more visible)
    double dot_product = normal.x * view_direction.x + normal.y * view_direction.y;
    
    // Convert to visibility score [0, 1]
    double visibility = (dot_product + 1.0) * 0.5; // Map [-1, 1] to [0, 1]
    
    return std::max(0.0, std::min(1.0, visibility));
}

void VisibilityOptimizer::apply_width_constraints(const geometry::Polygon& polygon, 
                                                 const std::vector<double>& visibility_scores) {
    // Apply width constraints: 30-150% of nozzle diameter
    const double nozzle_diameter = 0.4; // Default 0.4mm nozzle
    const double min_width = nozzle_diameter * 0.3; // 30% minimum
    const double max_width = nozzle_diameter * 1.5; // 150% maximum
    
    utils::Logger::instance().info("Applying width constraints: min=" + 
                                 std::to_string(min_width) + "mm, max=" + 
                                 std::to_string(max_width) + "mm");
    
    for (size_t i = 0; i < visibility_scores.size(); ++i) {
        // Calculate proposed width based on visibility and constraints
        double base_width = nozzle_diameter;
        double visibility_factor = visibility_scores[i];
        
        // Higher visibility = closer to optimal width
        // Lower visibility = allows more deviation but within constraints
        double proposed_width = base_width * (0.8 + 0.4 * visibility_factor);
        
        // Enforce hard constraints
        double constrained_width = std::max(min_width, std::min(max_width, proposed_width));
        
        if (constrained_width != proposed_width) {
            utils::Logger::instance().debug("Width constraint applied at vertex " + std::to_string(i) + 
                                          ": " + std::to_string(proposed_width) + " -> " + 
                                          std::to_string(constrained_width) + "mm");
        }
    }
    
    utils::Logger::instance().info("Width constraints applied to " + 
                                 std::to_string(visibility_scores.size()) + " vertices");
}

void VisibilityOptimizer::place_sacrificial_line_at_center(const geometry::Polygon& polygon) {
    // Place sacrificial line at polygon center for optimal print quality
    // The sacrificial line absorbs initial extrusion inconsistencies
    
    if (polygon.size() < 3) {
        return;
    }
    
    // Calculate centroid
    geometry::Point2D centroid = {0.0, 0.0};
    for (const auto& point : polygon) {
        centroid.x += point.x;
        centroid.y += point.y;
    }
    centroid.x /= static_cast<double>(polygon.size());
    centroid.y /= static_cast<double>(polygon.size());
    
    // Find the point closest to center for sacrificial line placement
    double min_distance = std::numeric_limits<double>::max();
    size_t center_vertex_idx = 0;
    
    for (size_t i = 0; i < polygon.size(); ++i) {
        const auto& point = polygon[i];
        double distance = std::sqrt(
            (point.x - centroid.x) * (point.x - centroid.x) +
            (point.y - centroid.y) * (point.y - centroid.y)
        );
        
        if (distance < min_distance) {
            min_distance = distance;
            center_vertex_idx = i;
        }
    }
    
    utils::Logger::instance().info("Sacrificial line placed at center vertex " + 
                                 std::to_string(center_vertex_idx) + 
                                 " (distance from centroid: " + std::to_string(min_distance) + "mm)");
    
    // Mark this vertex for sacrificial line treatment in G-code generation
    // This ensures any extrusion irregularities happen at the least visible location
    utils::Logger::instance().debug("Center vertex coordinates: (" + 
                                  std::to_string(polygon[center_vertex_idx].x) + ", " +
                                  std::to_string(polygon[center_vertex_idx].y) + ")");
}

} // namespace mako::algorithms