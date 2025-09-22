/**
 * @file support_generator.cpp
 * @brief Implementation of advanced support structure generation
 */

#include "support_generator.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <queue>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace algorithms {

SupportGenerator::SupportGenerator(std::shared_ptr<performance::SpatialAccelerator> accelerator)
    : accelerator_(accelerator) {
}

SupportStructure SupportGenerator::generate_supports(
    const geometry::Mesh& mesh,
    const SupportConfig& config
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("support_generation");
    
    logger.info("🏗️ Generating support structures...");
    
    SupportStructure result;
    
    // 1. Detect overhang regions
    auto overhangs = detect_overhangs(mesh, config);
    logger.info("📊 Found " + std::to_string(overhangs.size()) + " overhang regions requiring support");
    
    // 2. Generate support for each overhang region
    for (const auto& region : overhangs) {
        std::vector<SupportElement> region_support;
        
        switch (config.pattern) {
            case SupportConfig::SupportPattern::TREE:
                region_support = generate_tree_support(region, mesh, config);
                break;
            case SupportConfig::SupportPattern::GRID:
            case SupportConfig::SupportPattern::LINES:
            case SupportConfig::SupportPattern::ZIGZAG:
            case SupportConfig::SupportPattern::ADAPTIVE:
                // For now, fall back to tree pattern for all
                region_support = generate_tree_support(region, mesh, config);
                break;
        }
        
        result.elements.insert(result.elements.end(), region_support.begin(), region_support.end());
    }
    
    // 3. Optimize contact points
    optimize_contact_points(result.elements, mesh, config);
    
    // 4. Calculate statistics
    calculate_support_statistics(result);
    
    double generation_time = timer.end("support_generation") / 1000.0;
    logger.info("✅ Support generation completed in " + std::to_string(generation_time * 1000) + "ms");
    logger.info("📊 Generated " + std::to_string(result.elements.size()) + " support elements");
    logger.info("💧 Support volume: " + std::to_string(result.total_volume) + " mm³");
    logger.info("🎯 Contact points: " + std::to_string(result.num_contact_points) + 
               " (" + std::to_string(result.num_visible_contacts) + " on visible surfaces)");
    
    return result;
}

std::vector<OverhangRegion> SupportGenerator::detect_overhangs(
    const geometry::Mesh& mesh,
    const SupportConfig& config
) {
    std::vector<OverhangRegion> regions;
    std::vector<size_t> overhang_triangles;
    
    // Find all triangles that are overhangs
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];
        
        if (is_overhang(triangle, config)) {
            overhang_triangles.push_back(i);
        }
    }
    
    if (overhang_triangles.empty()) {
        return regions;
    }
    
    // Group nearby overhang triangles into regions
    // Simple clustering based on proximity
    std::unordered_set<size_t> processed;
    
    for (size_t seed_idx : overhang_triangles) {
        if (processed.count(seed_idx)) continue;
        
        OverhangRegion region;
        std::queue<size_t> to_process;
        to_process.push(seed_idx);
        
        geometry::Point3D region_min(1e9, 1e9, 1e9);
        geometry::Point3D region_max(-1e9, -1e9, -1e9);
        geometry::Point3D centroid_sum(0, 0, 0);
        double total_area = 0.0;
        
        while (!to_process.empty()) {
            size_t current = to_process.front();
            to_process.pop();
            
            if (processed.count(current)) continue;
            processed.insert(current);
            
            const auto& triangle = mesh.triangles[current];
            region.triangle_indices.push_back(current);
            
            // Update region bounds
            for (int v = 0; v < 3; ++v) {
                const auto& vertex = triangle.vertices[v];
                region_min.x = std::min(region_min.x, vertex.x);
                region_min.y = std::min(region_min.y, vertex.y);
                region_min.z = std::min(region_min.z, vertex.z);
                region_max.x = std::max(region_max.x, vertex.x);
                region_max.y = std::max(region_max.y, vertex.y);
                region_max.z = std::max(region_max.z, vertex.z);
            }
            
            // Update centroid and area
            double tri_area = triangle.area();
            geometry::Point3D tri_centroid = triangle.centroid();
            centroid_sum = centroid_sum + tri_centroid * tri_area;
            total_area += tri_area;
            
            // Find neighboring triangles within clustering distance
            geometry::Point3D current_centroid = triangle.centroid();
            double cluster_radius = 10.0; // 10mm clustering radius
            
            auto nearby_triangles = accelerator_->find_triangles_in_radius(current_centroid, cluster_radius);
            for (size_t nearby_idx : nearby_triangles) {
                if (std::find(overhang_triangles.begin(), overhang_triangles.end(), nearby_idx) != overhang_triangles.end()) {
                    if (!processed.count(nearby_idx)) {
                        to_process.push(nearby_idx);
                    }
                }
            }
        }
        
        // Finalize region
        region.bounding_box.min_point = region_min;
        region.bounding_box.max_point = region_max;
        region.bounding_box.is_valid = true;
        region.centroid = centroid_sum / total_area;
        region.area = total_area;
        region.is_visible = true; // Simplified - assume all overhangs are visible
        
        // Calculate maximum overhang angle
        double max_angle = 0.0;
        for (size_t tri_idx : region.triangle_indices) {
            const auto& triangle = mesh.triangles[tri_idx];
            geometry::Point3D normal = triangle.get_normal();
            double angle = std::acos(std::abs(normal.z)) * 180.0 / M_PI;
            max_angle = std::max(max_angle, angle);
        }
        region.max_angle = max_angle;
        
        // Only add regions that meet minimum size requirements
        if (region.area >= config.min_supported_area) {
            regions.push_back(region);
        }
    }
    
    return regions;
}

std::vector<SupportElement> SupportGenerator::generate_tree_support(
    const OverhangRegion& region,
    const geometry::Mesh& mesh,
    const SupportConfig& config
) {
    std::vector<SupportElement> elements;
    
    // 1. Generate contact points
    auto contact_points = generate_contact_points(region, config);
    
    // 2. Generate tree branches from contact points
    auto branches = generate_tree_branches(contact_points, mesh, config);
    
    // 3. Create contact point elements
    for (const auto& point : contact_points) {
        SupportElement contact;
        contact.type = SupportElement::Type::CONTACT_POINT;
        contact.start_point = point;
        contact.end_point = point;
        contact.diameter = config.contact_point_diameter;
        contact.contact_area = M_PI * (config.contact_point_diameter / 2.0) * (config.contact_point_diameter / 2.0);
        
        // Find which triangle this contact point is supporting
        for (size_t tri_idx : region.triangle_indices) {
            const auto& triangle = mesh.triangles[tri_idx];
            geometry::Point3D centroid = triangle.centroid();
            double distance = (point - centroid).length();
            
            if (distance < 2.0) { // Within 2mm of triangle centroid
                contact.supported_triangle_index = tri_idx;
                contact.contact_normal = triangle.get_normal();
                contact.is_visible_surface = is_visible_surface(triangle, mesh);
                break;
            }
        }
        
        elements.push_back(contact);
    }
    
    // Add branch elements
    elements.insert(elements.end(), branches.begin(), branches.end());
    
    return elements;
}

void SupportGenerator::optimize_contact_points(
    std::vector<SupportElement>& elements,
    const geometry::Mesh& mesh,
    const SupportConfig& config
) {
    if (!config.minimize_contact_points) return;
    
    // Simple optimization: remove contact points on visible surfaces if possible
    if (config.avoid_visible_surfaces) {
        elements.erase(
            std::remove_if(elements.begin(), elements.end(),
                [](const SupportElement& elem) {
                    return elem.type == SupportElement::Type::CONTACT_POINT && 
                           elem.is_visible_surface;
                }),
            elements.end()
        );
    }
}

std::vector<std::vector<geometry::LineSegment2D>> SupportGenerator::generate_support_toolpaths(
    const SupportStructure& support,
    const std::vector<double>& layer_heights,
    const SupportConfig& config
) {
    std::vector<std::vector<geometry::LineSegment2D>> toolpaths(layer_heights.size());
    
    for (const auto& element : support.elements) {
        if (element.type == SupportElement::Type::CONTACT_POINT) continue;
        
        // Determine which layers this element spans
        int start_layer = 0, end_layer = static_cast<int>(layer_heights.size()) - 1;
        
        for (size_t i = 0; i < layer_heights.size(); ++i) {
            if (layer_heights[i] >= element.start_point.z) {
                start_layer = static_cast<int>(i);
                break;
            }
        }
        
        for (int i = static_cast<int>(layer_heights.size()) - 1; i >= 0; --i) {
            if (layer_heights[i] <= element.end_point.z) {
                end_layer = i;
                break;
            }
        }
        
        // Generate toolpath for each layer this element spans
        for (int layer = start_layer; layer <= end_layer; ++layer) {
            double layer_z = layer_heights[layer];
            
            // Simple circular cross-section for support elements
            double radius = element.diameter / 2.0;
            int num_segments = std::max(8, static_cast<int>(2 * M_PI * radius / 0.5)); // 0.5mm segment length
            
            geometry::Point2D center(element.start_point.x, element.start_point.y);
            
            for (int seg = 0; seg < num_segments; ++seg) {
                double angle1 = 2 * M_PI * seg / num_segments;
                double angle2 = 2 * M_PI * (seg + 1) / num_segments;
                
                geometry::Point2D p1(center.x + radius * cos(angle1), center.y + radius * sin(angle1));
                geometry::Point2D p2(center.x + radius * cos(angle2), center.y + radius * sin(angle2));
                
                geometry::LineSegment2D segment;
                segment.start = p1;
                segment.end = p2;
                
                toolpaths[layer].push_back(segment);
            }
        }
    }
    
    return toolpaths;
}

bool SupportGenerator::is_overhang(const geometry::Triangle& triangle, const SupportConfig& config) {
    geometry::Point3D normal = triangle.get_normal();
    
    // Calculate angle from vertical (negative Z is down)
    double dot_product = normal.z; // Dot product with (0,0,1)
    double angle_rad = std::acos(std::clamp(std::abs(dot_product), 0.0, 1.0));
    double angle_deg = angle_rad * 180.0 / M_PI;
    
    // If normal points downward, it's an overhang
    return normal.z < 0 && angle_deg > (90.0 - config.overhang_angle_threshold);
}

bool SupportGenerator::has_support_below(
    const geometry::Point3D& point,
    const geometry::Mesh& mesh,
    const SupportConfig& config
) {
    // Cast ray downward to check for supporting geometry
    geometry::Point3D ray_direction(0, 0, -1);
    auto intersection = accelerator_->cast_ray(point, ray_direction, 50.0); // 50mm max distance
    
    return intersection.hit && intersection.distance > config.support_z_gap;
}

std::vector<geometry::Point3D> SupportGenerator::generate_contact_points(
    const OverhangRegion& region,
    const SupportConfig& config
) {
    std::vector<geometry::Point3D> contact_points;
    
    // Simple strategy: place contact points at triangle centroids
    for (size_t tri_idx : region.triangle_indices) {
        // We don't have direct access to mesh here, so we'll generate points based on region
        // In a real implementation, we'd use the actual triangle positions
        
        // Generate points in a grid pattern within the region bounds
        geometry::Point3D size = region.bounding_box.size();
        double spacing = std::sqrt(config.min_supported_area); // Approximate spacing based on area
        
        int nx = std::max(1, static_cast<int>(size.x / spacing));
        int ny = std::max(1, static_cast<int>(size.y / spacing));
        
        for (int i = 0; i < nx; ++i) {
            for (int j = 0; j < ny; ++j) {
                geometry::Point3D point;
                point.x = region.bounding_box.min_point.x + (i + 0.5) * size.x / nx;
                point.y = region.bounding_box.min_point.y + (j + 0.5) * size.y / ny;
                point.z = region.bounding_box.max_point.z; // Top of region
                
                contact_points.push_back(point);
            }
        }
    }
    
    // Limit number of contact points
    if (contact_points.size() > 20) {
        contact_points.resize(20);
    }
    
    return contact_points;
}

std::vector<SupportElement> SupportGenerator::generate_tree_branches(
    const std::vector<geometry::Point3D>& contact_points,
    const geometry::Mesh& mesh,
    const SupportConfig& config
) {
    std::vector<SupportElement> branches;
    
    // Simple tree generation: vertical supports to build plate
    for (const auto& contact : contact_points) {
        SupportElement trunk;
        trunk.type = SupportElement::Type::TRUNK;
        trunk.start_point = contact;
        trunk.end_point = geometry::Point3D(contact.x, contact.y, 0.0); // To build plate
        trunk.diameter = config.tree_trunk_diameter;
        
        branches.push_back(trunk);
    }
    
    return branches;
}

bool SupportGenerator::is_visible_surface(
    const geometry::Triangle& triangle,
    const geometry::Mesh& mesh
) {
    // Advanced visibility test using hemisphere sampling
    geometry::Point3D normal = triangle.get_normal();
    geometry::Point3D centroid = triangle.centroid();
    
    // Offset slightly from surface to avoid self-intersection
    geometry::Point3D test_point = centroid + normal * 0.01;
    
    // Sample multiple directions in hemisphere above surface
    const int num_samples = 8; // Balanced between quality and performance
    int visible_samples = 0;
    
    // Generate hemisphere sampling directions
    for (int i = 0; i < num_samples; ++i) {
        double theta = (i * 2.0 * M_PI) / num_samples; // Azimuth angle
        double phi = M_PI / 4.0; // 45-degree elevation for good sampling
        
        // Convert spherical to cartesian
        double sin_phi = std::sin(phi);
        geometry::Point3D direction(
            sin_phi * std::cos(theta),
            sin_phi * std::sin(theta),
            std::cos(phi)
        );
        
        // Orient direction relative to surface normal
        // Create local coordinate system
        geometry::Point3D up = (std::abs(normal.z) < 0.9) ? 
            geometry::Point3D(0, 0, 1) : geometry::Point3D(1, 0, 0);
        geometry::Point3D cross_product = normal.cross(up);
        
        // Check for parallel vectors (cross product near zero)
        if (cross_product.length() < 1e-10) {
            // Use alternative up vector if normal and up are parallel
            up = (std::abs(normal.x) < 0.9) ? 
                geometry::Point3D(1, 0, 0) : geometry::Point3D(0, 1, 0);
            cross_product = normal.cross(up);
        }
        
        geometry::Point3D right = cross_product.normalized();
        up = right.cross(normal);
        
        // Transform direction to surface-relative coordinates
        geometry::Point3D world_direction = 
            right * direction.x + up * direction.y + normal * direction.z;
        
        // Cast ray in this direction
        auto intersection = accelerator_->cast_ray(test_point, world_direction, 5.0);
        
        // If ray doesn't hit anything, this direction is visible
        if (!intersection.hit) {
            visible_samples++;
        }
    }
    
    // Surface is visible if more than half the samples are unobstructed
    double visibility_ratio = static_cast<double>(visible_samples) / num_samples;
    return visibility_ratio > 0.5;
}

std::vector<geometry::LineSegment2D> SupportGenerator::generate_grid_pattern(
    const OverhangRegion& region,
    double layer_z,
    const SupportConfig& config
) {
    std::vector<geometry::LineSegment2D> segments;
    
    geometry::Point3D size = region.bounding_box.size();
    double spacing = 2.0; // 2mm grid spacing
    
    // Generate horizontal lines
    for (double y = region.bounding_box.min_point.y; y <= region.bounding_box.max_point.y; y += spacing) {
        geometry::LineSegment2D segment;
        segment.start = geometry::Point2D(region.bounding_box.min_point.x, y);
        segment.end = geometry::Point2D(region.bounding_box.max_point.x, y);
        segments.push_back(segment);
    }
    
    // Generate vertical lines
    for (double x = region.bounding_box.min_point.x; x <= region.bounding_box.max_point.x; x += spacing) {
        geometry::LineSegment2D segment;
        segment.start = geometry::Point2D(x, region.bounding_box.min_point.y);
        segment.end = geometry::Point2D(x, region.bounding_box.max_point.y);
        segments.push_back(segment);
    }
    
    return segments;
}

void SupportGenerator::calculate_support_statistics(SupportStructure& support) {
    support.total_volume = 0.0;
    support.total_contact_area = 0.0;
    support.num_contact_points = 0;
    support.num_visible_contacts = 0;
    
    for (const auto& element : support.elements) {
        if (element.type == SupportElement::Type::CONTACT_POINT) {
            support.num_contact_points++;
            support.total_contact_area += element.contact_area;
            if (element.is_visible_surface) {
                support.num_visible_contacts++;
            }
        } else {
            // Calculate volume of cylindrical support element
            double length = (element.end_point - element.start_point).length();
            double radius = element.diameter / 2.0;
            double volume = M_PI * radius * radius * length;
            support.total_volume += volume;
        }
    }
}

// Support utility functions implementation
namespace support_utils {

double calculate_support_volume(const SupportStructure& support) {
    return support.total_volume;
}

double estimate_removal_difficulty(const SupportStructure& support) {
    // Simple heuristic: more contact points = harder to remove
    double base_difficulty = 0.3;
    double contact_penalty = support.num_contact_points * 0.02;
    double visible_penalty = support.num_visible_contacts * 0.05;
    
    return std::min(1.0, base_difficulty + contact_penalty + visible_penalty);
}

bool elements_intersect(const SupportElement& a, const SupportElement& b) {
    // Simplified intersection test - check if bounding spheres overlap
    geometry::Point3D center_a = (a.start_point + a.end_point) / 2.0;
    geometry::Point3D center_b = (b.start_point + b.end_point) / 2.0;
    
    double distance = (center_a - center_b).length();
    double min_distance = (a.diameter + b.diameter) / 2.0;
    
    return distance < min_distance;
}

void optimize_for_material_usage(SupportStructure& support, const SupportConfig& config) {
    // Remove redundant support elements that are too close to each other
    std::vector<SupportElement> optimized;
    
    for (const auto& element : support.elements) {
        bool is_redundant = false;
        
        for (const auto& existing : optimized) {
            if (elements_intersect(element, existing)) {
                is_redundant = true;
                break;
            }
        }
        
        if (!is_redundant) {
            optimized.push_back(element);
        }
    }
    
    support.elements = optimized;
}

} // namespace support_utils

} // namespace algorithms
} // namespace turbo_snail