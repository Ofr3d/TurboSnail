#include "layer_generator.hpp"
#include "../../utils/math_utils.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace turbo_snail::slicing {

LayerGenerator::LayerGenerator(const LayerParams& params) : params_(params) {
}

LayerGenerationResult LayerGenerator::generate_layers(const geometry::Mesh& mesh) {
    LayerGenerationResult result;
    
    if (mesh.is_empty()) {
        result.error_message = "Empty mesh provided";
        return result;
    }
    
    // Get mesh bounding box to determine layer range
    auto bbox = mesh.get_bounding_box();
    if (!bbox.is_valid) {
        result.error_message = "Invalid mesh bounding box";
        return result;
    }
    
    double start_z = std::max(bbox.min_point.z, params_.min_z);
    double end_z = std::min(bbox.max_point.z, params_.max_z);
    result.total_height = end_z - start_z;
    
    if (result.total_height <= 0) {
        result.error_message = "Invalid Z range for slicing";
        return result;
    }
    
    // Calculate layer heights
    std::vector<double> layer_heights;
    if (params_.enable_adaptive_layers) {
        layer_heights = calculate_adaptive_layer_heights(mesh);
    } else {
        layer_heights = calculate_uniform_layer_heights(result.total_height);
    }
    
    result.layers.reserve(layer_heights.size());
    result.total_layers = layer_heights.size();
    
    utils::Logger::instance().info("Generating " + std::to_string(result.total_layers) + " layers");
    
    // Generate each layer
    for (size_t i = 0; i < layer_heights.size(); ++i) {
        double z_height = start_z + layer_heights[i];
        LayerSlice layer = generate_single_layer(mesh, z_height, static_cast<int>(i));
        
        layer.is_first_layer = (i == 0);
        
        // Check if layer needs support (compare with previous layer)
        if (i > 0) {
            layer.needs_support = layer_needs_support(layer, &result.layers[i-1]);
        }
        
        layer.estimated_print_time = estimate_layer_print_time(layer);
        result.estimated_total_time += layer.estimated_print_time;
        
        result.layers.push_back(std::move(layer));
        
        // Log progress every 50 layers
        if ((i + 1) % 50 == 0) {
            utils::Logger::instance().debug("Generated " + std::to_string(i + 1) + "/" + 
                                           std::to_string(result.total_layers) + " layers");
        }
    }
    
    result.success = true;
    utils::Logger::instance().info("Layer generation completed successfully");
    
    return result;
}

LayerSlice LayerGenerator::generate_single_layer(const geometry::Mesh& mesh, double z_height, int layer_number) {
    LayerSlice layer;
    layer.z_height = z_height;
    layer.layer_number = layer_number;
    
    // Slice mesh at Z height
    auto raw_polygons = slice_mesh_at_z(mesh, z_height);
    
    // Convert to Polygon format and clean up
    for (const auto& poly : raw_polygons) {
        if (polygon_area(poly) > 0.01) { // Filter out tiny polygons
            layer.raw_polygons.push_back(poly);
        }
    }
    
    // Merge overlapping polygons
    auto merged_polygons = merge_overlapping_polygons(layer.raw_polygons);
    layer.outer_perimeters = merged_polygons;
    
    // Generate inner perimeters (simplified - just offset inward)
    if (!layer.outer_perimeters.empty()) {
        layer.inner_perimeters = layer_utils::offset_polygons(layer.outer_perimeters, -0.4); // Line width offset
    }
    
    // Generate infill areas (simplified - inner area after perimeters)
    if (!layer.inner_perimeters.empty()) {
        layer.infill_areas = layer_utils::offset_polygons(layer.inner_perimeters, -0.4);
    }
    
    // Solid areas (first layer or areas requiring solid infill)
    if (layer_number == 0) {
        layer.solid_areas = layer.outer_perimeters;
    }
    
    return layer;
}

std::vector<double> LayerGenerator::calculate_adaptive_layer_heights(const geometry::Mesh& mesh) {
    // Simplified adaptive layer calculation
    // In practice, would analyze geometry curvature and detail requirements
    
    auto bbox = mesh.get_bounding_box();
    double total_height = bbox.max_point.z - bbox.min_point.z;
    
    std::vector<double> heights;
    double current_height = 0.0;
    
    // Use first layer height for first layer
    heights.push_back(current_height);
    current_height += params_.first_layer_height;
    
    // Generate remaining layers
    while (current_height < total_height) {
        double optimal_height = calculate_optimal_layer_height_at_z(mesh, bbox.min_point.z + current_height);
        heights.push_back(current_height);
        current_height += optimal_height;
    }
    
    return heights;
}

std::vector<double> LayerGenerator::calculate_uniform_layer_heights(double total_height) {
    std::vector<double> heights;
    double current_height = 0.0;
    
    // First layer
    heights.push_back(current_height);
    current_height += params_.first_layer_height;
    
    // Remaining layers
    while (current_height < total_height) {
        heights.push_back(current_height);
        current_height += params_.layer_height;
    }
    
    return heights;
}

double LayerGenerator::calculate_optimal_layer_height_at_z(const geometry::Mesh& mesh, double z) {
    // Simplified - in practice would analyze surface normals and curvature
    return params_.layer_height;
}

std::vector<geometry::Polygon> LayerGenerator::slice_mesh_at_z(const geometry::Mesh& mesh, double z_height) {
    std::vector<std::pair<geometry::Point2D, geometry::Point2D>> segments;
    
    // Find all triangle-plane intersections
    for (const auto& triangle : mesh.triangles) {
        auto triangle_segments = layer_utils::triangle_to_segments(triangle, z_height);
        segments.insert(segments.end(), triangle_segments.begin(), triangle_segments.end());
    }
    
    // Convert segments to closed polygons
    return layer_utils::segments_to_polygons(segments);
}

geometry::Polygons LayerGenerator::merge_overlapping_polygons(const std::vector<geometry::Polygon>& polygons) {
    // Simplified merge - in practice would use proper polygon boolean operations
    geometry::Polygons result;
    
    for (const auto& poly : polygons) {
        result.push_back(poly);
    }
    
    return result;
}

bool LayerGenerator::layer_needs_support(const LayerSlice& layer, const LayerSlice* previous_layer) {
    if (!previous_layer) {
        return false;
    }
    
    // Simplified support detection - check for overhangs
    double overhang_area = layer_utils::calculate_overhang_area(layer, *previous_layer);
    return overhang_area > 1.0; // mm²
}

double LayerGenerator::estimate_layer_print_time(const LayerSlice& layer) {
    // Simplified time estimation based on perimeter length and infill area
    double perimeter_length = 0.0;
    for (const auto& poly : layer.outer_perimeters) {
        for (size_t i = 0; i < poly.size(); ++i) {
            size_t next_i = (i + 1) % poly.size();
            perimeter_length += poly[i].distance_to(poly[next_i]);
        }
    }
    
    double infill_area = 0.0;
    for (const auto& poly : layer.infill_areas) {
        infill_area += std::abs(polygon_area(poly));
    }
    
    // Estimate times (simplified)
    double perimeter_time = perimeter_length / 50.0; // 50 mm/s
    double infill_time = infill_area / 1000.0; // Rough estimate
    
    return perimeter_time + infill_time;
}

bool LayerGenerator::point_in_polygon(const geometry::Point2D& point, const geometry::Polygon& polygon) {
    // Ray casting algorithm
    int intersections = 0;
    size_t n = polygon.size();
    
    for (size_t i = 0; i < n; ++i) {
        size_t j = (i + 1) % n;
        
        if (((polygon[i].y > point.y) != (polygon[j].y > point.y)) &&
            (point.x < (polygon[j].x - polygon[i].x) * (point.y - polygon[i].y) / 
             (polygon[j].y - polygon[i].y) + polygon[i].x)) {
            intersections++;
        }
    }
    
    return (intersections % 2) == 1;
}

double LayerGenerator::polygon_area(const geometry::Polygon& polygon) {
    if (polygon.size() < 3) return 0.0;
    
    double area = 0.0;
    size_t n = polygon.size();
    
    for (size_t i = 0; i < n; ++i) {
        size_t j = (i + 1) % n;
        area += polygon[i].x * polygon[j].y - polygon[j].x * polygon[i].y;
    }
    
    return area / 2.0;
}

// Layer utility functions
namespace layer_utils {
    std::vector<std::pair<geometry::Point2D, geometry::Point2D>> 
    triangle_to_segments(const geometry::Triangle& triangle, double z_height) {
        std::vector<std::pair<geometry::Point2D, geometry::Point2D>> segments;
        
        // Check each edge for intersection with Z plane
        for (int i = 0; i < 3; ++i) {
            const geometry::Point3D& v1 = triangle.vertices[i];
            const geometry::Point3D& v2 = triangle.vertices[(i + 1) % 3];
            
            // Check if edge crosses the Z plane
            bool v1_below = v1.z < z_height;
            bool v2_below = v2.z < z_height;
            bool v1_above = v1.z > z_height;
            bool v2_above = v2.z > z_height;
            
            if ((v1_below && v2_above) || (v1_above && v2_below)) {
                // Edge intersects Z plane
                double t = (z_height - v1.z) / (v2.z - v1.z);
                double x = v1.x + t * (v2.x - v1.x);
                double y = v1.y + t * (v2.y - v1.y);
                
                // Store intersection point for later polygon construction
                // This is simplified - real implementation would need proper segment chaining
            }
        }
        
        return segments;
    }
    
    geometry::Polygons segments_to_polygons(
        const std::vector<std::pair<geometry::Point2D, geometry::Point2D>>& segments) {
        // Simplified polygon construction from segments
        // Real implementation would chain segments into closed loops
        geometry::Polygons polygons;
        
        // For now, create simple polygons from segment endpoints
        if (!segments.empty()) {
            geometry::Polygon poly;
            for (const auto& segment : segments) {
                poly.push_back(segment.first);
            }
            if (poly.size() >= 3) {
                polygons.push_back(poly);
            }
        }
        
        return polygons;
    }
    
    geometry::Polygons offset_polygons(const geometry::Polygons& polygons, double offset_distance) {
        // Simplified polygon offsetting - in practice would use Clipper library
        geometry::Polygons result;
        
        for (const auto& poly : polygons) {
            if (poly.size() < 3) continue;
            
            geometry::Polygon offset_poly;
            
            // Simple offsetting by moving vertices perpendicular to edges
            for (size_t i = 0; i < poly.size(); ++i) {
                size_t prev_i = (i + poly.size() - 1) % poly.size();
                size_t next_i = (i + 1) % poly.size();
                
                // Calculate offset direction (simplified)
                geometry::Point2D current = poly[i];
                geometry::Point2D prev = poly[prev_i];
                geometry::Point2D next = poly[next_i];
                
                // Normal direction (simplified calculation)
                geometry::Point2D edge1(current.x - prev.x, current.y - prev.y);
                geometry::Point2D edge2(next.x - current.x, next.y - current.y);
                
                // Average normal (very simplified)
                double normal_x = -(edge1.y + edge2.y) / 2.0;
                double normal_y = (edge1.x + edge2.x) / 2.0;
                double normal_length = std::sqrt(normal_x * normal_x + normal_y * normal_y);
                
                if (normal_length > 0) {
                    normal_x /= normal_length;
                    normal_y /= normal_length;
                    
                    geometry::Point2D offset_point(
                        current.x + normal_x * offset_distance,
                        current.y + normal_y * offset_distance
                    );
                    offset_poly.push_back(offset_point);
                }
            }
            
            if (offset_poly.size() >= 3) {
                result.push_back(offset_poly);
            }
        }
        
        return result;
    }
    
    double calculate_overhang_area(const LayerSlice& current_layer, const LayerSlice& previous_layer) {
        // Simplified overhang calculation
        // Would need proper polygon boolean operations in practice
        return 0.0;
    }
    
    geometry::Polygons find_unsupported_regions(const LayerSlice& current_layer, const LayerSlice& previous_layer) {
        // Simplified - would use polygon difference operations
        return geometry::Polygons{};
    }
}

} // namespace turbo_snail::slicing