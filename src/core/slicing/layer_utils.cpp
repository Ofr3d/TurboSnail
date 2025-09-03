#include "layer_generator.hpp"
#include "../../utils/math_utils.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace turbo_snail::slicing::layer_utils {

std::vector<std::pair<geometry::Point2D, geometry::Point2D>> 
triangle_to_segments(const geometry::Triangle& triangle, double z_height) {
    std::vector<std::pair<geometry::Point2D, geometry::Point2D>> segments;
    
    const auto& v0 = triangle.vertices[0];
    const auto& v1 = triangle.vertices[1];
    const auto& v2 = triangle.vertices[2];
    
    // Check if triangle intersects the Z plane
    double min_z = std::min({v0.z, v1.z, v2.z});
    double max_z = std::max({v0.z, v1.z, v2.z});
    
    if (z_height < min_z || z_height > max_z) {
        return segments; // No intersection
    }
    
    // Find intersection points between triangle edges and the Z plane
    std::vector<geometry::Point2D> intersection_points;
    
    // Edge 0-1
    if ((v0.z <= z_height && v1.z >= z_height) || (v0.z >= z_height && v1.z <= z_height)) {
        if (std::abs(v1.z - v0.z) > 1e-10) { // Avoid division by zero
            double t = (z_height - v0.z) / (v1.z - v0.z);
            double x = v0.x + t * (v1.x - v0.x);
            double y = v0.y + t * (v1.y - v0.y);
            intersection_points.emplace_back(x, y);
        }
    }
    
    // Edge 1-2
    if ((v1.z <= z_height && v2.z >= z_height) || (v1.z >= z_height && v2.z <= z_height)) {
        if (std::abs(v2.z - v1.z) > 1e-10) {
            double t = (z_height - v1.z) / (v2.z - v1.z);
            double x = v1.x + t * (v2.x - v1.x);
            double y = v1.y + t * (v2.y - v1.y);
            intersection_points.emplace_back(x, y);
        }
    }
    
    // Edge 2-0
    if ((v2.z <= z_height && v0.z >= z_height) || (v2.z >= z_height && v0.z <= z_height)) {
        if (std::abs(v0.z - v2.z) > 1e-10) {
            double t = (z_height - v2.z) / (v0.z - v2.z);
            double x = v2.x + t * (v0.x - v2.x);
            double y = v2.y + t * (v0.y - v2.y);
            intersection_points.emplace_back(x, y);
        }
    }
    
    // Remove duplicate points (handle edge cases)
    std::vector<geometry::Point2D> unique_points;
    for (const auto& point : intersection_points) {
        bool is_duplicate = false;
        for (const auto& existing : unique_points) {
            double dx = point.x - existing.x;
            double dy = point.y - existing.y;
            if (std::sqrt(dx*dx + dy*dy) < 1e-10) {
                is_duplicate = true;
                break;
            }
        }
        if (!is_duplicate) {
            unique_points.push_back(point);
        }
    }
    
    // Create line segment if we have exactly 2 intersection points
    if (unique_points.size() == 2) {
        segments.emplace_back(unique_points[0], unique_points[1]);
    }
    
    return segments;
}

geometry::Polygons segments_to_polygons(
    const std::vector<std::pair<geometry::Point2D, geometry::Point2D>>& segments) {
    
    geometry::Polygons polygons;
    
    if (segments.empty()) {
        return polygons;
    }
    
    // Build adjacency graph from line segments
    std::map<geometry::Point2D, std::vector<geometry::Point2D>> adjacency;
    
    for (const auto& segment : segments) {
        const auto& p1 = segment.first;
        const auto& p2 = segment.second;
        
        // Add connections in both directions
        adjacency[p1].push_back(p2);
        adjacency[p2].push_back(p1);
    }
    
    // Find closed loops by traversing the graph
    std::set<geometry::Point2D> visited;
    
    for (const auto& start_point : adjacency) {
        if (visited.find(start_point.first) != visited.end()) {
            continue; // Already processed
        }
        
        // Start a new polygon from this point
        geometry::Polygon polygon;
        geometry::Point2D current = start_point.first;
        geometry::Point2D first = current;
        
        do {
            polygon.points.push_back(current);
            visited.insert(current);
            
            // Find next unvisited neighbor
            geometry::Point2D next;
            bool found_next = false;
            
            for (const auto& neighbor : adjacency[current]) {
                // Simple heuristic: prefer continuing in same direction
                if (visited.find(neighbor) == visited.end() || neighbor == first) {
                    next = neighbor;
                    found_next = true;
                    break;
                }
            }
            
            if (!found_next) {
                break; // Dead end or completed loop
            }
            
            current = next;
            
        } while (current != first && polygon.points.size() < 10000); // Prevent infinite loops
        
        // Only add valid polygons (at least 3 points and closed)
        if (polygon.points.size() >= 3) {
            polygons.push_back(polygon);
        }
    }
    
    return polygons;
}

geometry::Polygons polygon_union(const geometry::Polygons& polygons) {
    // Simplified implementation - would use Clipper2 for robust operations
    geometry::Polygons result = polygons;
    return result;
}

geometry::Polygons polygon_difference(const geometry::Polygons& a, const geometry::Polygons& b) {
    // Simplified implementation - would use Clipper2 for robust operations
    geometry::Polygons result = a;
    return result;
}

geometry::Polygons polygon_intersection(const geometry::Polygons& a, const geometry::Polygons& b) {
    // Simplified implementation - would use Clipper2 for robust operations
    geometry::Polygons result;
    return result;
}

geometry::Polygons offset_polygons(const geometry::Polygons& polygons, double offset_distance) {
    // Simplified polygon offsetting - would use Clipper2 for robust implementation
    geometry::Polygons result;
    
    for (const auto& poly : polygons) {
        if (poly.points.empty()) continue;
        
        geometry::Polygon offset_poly;
        
        // Simple approach: move each point inward/outward along its normal
        for (size_t i = 0; i < poly.points.size(); ++i) {
            const auto& p_prev = poly.points[(i - 1 + poly.points.size()) % poly.points.size()];
            const auto& p_curr = poly.points[i];
            const auto& p_next = poly.points[(i + 1) % poly.points.size()];
            
            // Calculate edge vectors
            geometry::Point2D v1(p_curr.x - p_prev.x, p_curr.y - p_prev.y);
            geometry::Point2D v2(p_next.x - p_curr.x, p_next.y - p_curr.y);
            
            // Normalize vectors
            double len1 = std::sqrt(v1.x * v1.x + v1.y * v1.y);
            double len2 = std::sqrt(v2.x * v2.x + v2.y * v2.y);
            
            if (len1 > 1e-10 && len2 > 1e-10) {
                v1.x /= len1; v1.y /= len1;
                v2.x /= len2; v2.y /= len2;
                
                // Calculate normal (average of perpendicular vectors)
                geometry::Point2D n1(-v1.y, v1.x);  // Perpendicular to v1
                geometry::Point2D n2(-v2.y, v2.x);  // Perpendicular to v2
                
                geometry::Point2D normal((n1.x + n2.x) * 0.5, (n1.y + n2.y) * 0.5);
                double normal_len = std::sqrt(normal.x * normal.x + normal.y * normal.y);
                
                if (normal_len > 1e-10) {
                    normal.x /= normal_len;
                    normal.y /= normal_len;
                    
                    // Offset point
                    geometry::Point2D offset_point(
                        p_curr.x + normal.x * offset_distance,
                        p_curr.y + normal.y * offset_distance
                    );
                    
                    offset_poly.points.push_back(offset_point);
                }
            }
        }
        
        if (!offset_poly.points.empty()) {
            result.push_back(offset_poly);
        }
    }
    
    return result;
}

double calculate_overhang_area(const LayerSlice& current_layer, const LayerSlice& previous_layer) {
    // Simplified - would use proper polygon boolean operations
    double unsupported_area = 0.0;
    
    // For now, just estimate based on polygon count difference
    if (current_layer.outer_perimeters.size() > previous_layer.outer_perimeters.size()) {
        unsupported_area = 1.0; // Indicates potential overhang
    }
    
    return unsupported_area;
}

geometry::Polygons find_unsupported_regions(const LayerSlice& current_layer, const LayerSlice& previous_layer) {
    // Simplified - would use polygon_difference for robust implementation
    geometry::Polygons unsupported;
    
    // For now, return empty - would implement actual boolean operations
    return unsupported;
}

} // namespace turbo_snail::slicing::layer_utils