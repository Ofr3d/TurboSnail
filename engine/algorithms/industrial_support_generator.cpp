/**
 * @file industrial_support_generator.cpp
 * @brief Implementation of industrial-grade support structure generation
 */

#include "industrial_support_generator.hpp"
#include "../geometry/geometry_types.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <random>
#include <thread>
#include <mutex>
#include <sstream>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace algorithms {

// Support spatial index for fast collision detection
class SupportSpatialIndex {
private:
    std::vector<geometry::Triangle> triangles_;
    std::vector<geometry::BoundingBox> triangle_bounds_;
    double voxel_size_ = 5.0; // 5mm voxels
    std::unordered_map<size_t, std::vector<size_t>> spatial_grid_;

public:
    void build(const geometry::Mesh& mesh) {
        triangles_ = mesh.triangles;
        triangle_bounds_.reserve(triangles_.size());

        // Calculate triangle bounding boxes
        for (const auto& triangle : triangles_) {
            geometry::BoundingBox bounds;
            bounds.min_point = triangle.vertices[0];
            bounds.max_point = triangle.vertices[0];

            for (int i = 1; i < 3; ++i) {
                bounds.min_point.x = std::min(bounds.min_point.x, triangle.vertices[i].x);
                bounds.min_point.y = std::min(bounds.min_point.y, triangle.vertices[i].y);
                bounds.min_point.z = std::min(bounds.min_point.z, triangle.vertices[i].z);
                bounds.max_point.x = std::max(bounds.max_point.x, triangle.vertices[i].x);
                bounds.max_point.y = std::max(bounds.max_point.y, triangle.vertices[i].y);
                bounds.max_point.z = std::max(bounds.max_point.z, triangle.vertices[i].z);
            }

            triangle_bounds_.push_back(bounds);
        }

        // Build spatial grid
        spatial_grid_.clear();
        for (size_t i = 0; i < triangles_.size(); ++i) {
            const auto& bounds = triangle_bounds_[i];

            // Calculate voxel indices for this triangle
            int min_x = static_cast<int>(std::floor(bounds.min_point.x / voxel_size_));
            int min_y = static_cast<int>(std::floor(bounds.min_point.y / voxel_size_));
            int min_z = static_cast<int>(std::floor(bounds.min_point.z / voxel_size_));
            int max_x = static_cast<int>(std::ceil(bounds.max_point.x / voxel_size_));
            int max_y = static_cast<int>(std::ceil(bounds.max_point.y / voxel_size_));
            int max_z = static_cast<int>(std::ceil(bounds.max_point.z / voxel_size_));

            for (int x = min_x; x <= max_x; ++x) {
                for (int y = min_y; y <= max_y; ++y) {
                    for (int z = min_z; z <= max_z; ++z) {
                        size_t voxel_key = static_cast<size_t>(x) << 40 |
                                          static_cast<size_t>(y) << 20 |
                                          static_cast<size_t>(z);
                        spatial_grid_[voxel_key].push_back(i);
                    }
                }
            }
        }
    }

    std::vector<size_t> find_triangles_in_sphere(
        const geometry::Point3D& center,
        double radius
    ) const {
        std::vector<size_t> results;
        std::unordered_set<size_t> seen;

        // Calculate affected voxels
        int min_x = static_cast<int>(std::floor((center.x - radius) / voxel_size_));
        int min_y = static_cast<int>(std::floor((center.y - radius) / voxel_size_));
        int min_z = static_cast<int>(std::floor((center.z - radius) / voxel_size_));
        int max_x = static_cast<int>(std::ceil((center.x + radius) / voxel_size_));
        int max_y = static_cast<int>(std::ceil((center.y + radius) / voxel_size_));
        int max_z = static_cast<int>(std::ceil((center.z + radius) / voxel_size_));

        for (int x = min_x; x <= max_x; ++x) {
            for (int y = min_y; y <= max_y; ++y) {
                for (int z = min_z; z <= max_z; ++z) {
                    size_t voxel_key = static_cast<size_t>(x) << 40 |
                                      static_cast<size_t>(y) << 20 |
                                      static_cast<size_t>(z);

                    auto it = spatial_grid_.find(voxel_key);
                    if (it != spatial_grid_.end()) {
                        for (size_t tri_idx : it->second) {
                            if (seen.insert(tri_idx).second) {
                                const auto& bounds = triangle_bounds_[tri_idx];
                                double dist = bounds.distance_to_point(center);
                                if (dist <= radius) {
                                    results.push_back(tri_idx);
                                }
                            }
                        }
                    }
                }
            }
        }

        return results;
    }

    bool check_collision(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        double radius
    ) const {
        // Simple sphere-swept line collision detection
        geometry::Point3D direction = (end - start).normalized();
        double length = (end - start).length();

        // Sample points along the line
        int num_samples = std::max(10, static_cast<int>(length / radius));

        for (int i = 0; i <= num_samples; ++i) {
            double t = static_cast<double>(i) / num_samples;
            geometry::Point3D point = start + direction * (length * t);

            auto nearby_triangles = find_triangles_in_sphere(point, radius);
            if (!nearby_triangles.empty()) {
                // Check actual collision with triangles
                for (size_t tri_idx : nearby_triangles) {
                    const auto& triangle = triangles_[tri_idx];
                    double dist = triangle.distance_to_point(point);
                    if (dist < radius) {
                        return true;
                    }
                }
            }
        }

        return false;
    }
};

IndustrialSupportGenerator::IndustrialSupportGenerator(const IndustrialSupportConfig& config)
    : config_(config), debug_mode_(false) {
    spatial_index_ = std::make_unique<SupportSpatialIndex>();
}

IndustrialSupportGenerator::~IndustrialSupportGenerator() = default;

IndustrialSupportStructure IndustrialSupportGenerator::generate_supports(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("support_generation");

    logger.info("🏗️ Generating industrial-grade support structures...");

    IndustrialSupportStructure result;

    // Build spatial index for fast collision detection
    spatial_index_->build(mesh);

    // 1. Detect overhang regions with advanced analysis
    auto overhangs = detect_overhangs(mesh, layer_heights);
    logger.info("📊 Found " + std::to_string(overhangs.size()) + " overhang regions requiring support");

    // 2. Generate support for each region based on pattern
    for (const auto& region : overhangs) {
        std::vector<IndustrialSupportElement> region_support;

        switch (config_.pattern) {
            case IndustrialSupportConfig::SupportPattern::TREE:
            case IndustrialSupportConfig::SupportPattern::VORONOI:
                region_support = generate_advanced_tree_support(region, mesh, layer_heights);
                break;
            case IndustrialSupportConfig::SupportPattern::ADAPTIVE:
            case IndustrialSupportConfig::SupportPattern::HYBRID:
                region_support = generate_organic_tree_support(
                    optimize_contact_points(region, mesh, 15),
                    mesh, layer_heights
                );
                break;
            default:
                // For grid/lines/zigzag patterns, convert to tree-like structure
                region_support = generate_advanced_tree_support(region, mesh, layer_heights);
                break;
        }

        result.elements.insert(result.elements.end(), region_support.begin(), region_support.end());
        result.supported_regions.push_back(region);
    }

    // 3. Generate interface layers
    if (config_.interface_layer_count > 0) {
        logger.info("🔗 Generating interface layers...");
        for (size_t i = 0; i < layer_heights.size(); ++i) {
            std::vector<geometry::LineSegment2D> layer_interfaces;

            for (const auto& region : overhangs) {
                auto interfaces = generate_interface_layers(region, layer_heights[i], config_);
                layer_interfaces.insert(layer_interfaces.end(), interfaces.begin(), interfaces.end());
            }

            result.layer_interfaces.push_back(layer_interfaces);
        }
    }

    // 4. Convert 3D support to 2D toolpaths
    result.layer_supports = generate_support_toolpaths(result, layer_heights);

    // 5. Calculate quality metrics
    result.structural_integrity_score = calculate_structural_integrity(result);
    result.removal_ease_score = calculate_removal_ease(result);
    result.material_efficiency_score = calculate_material_efficiency(result);

    // 6. Validate support structure
    if (config_.validate_support_integrity) {
        bool is_valid = validate_support_structure(result);
        if (!is_valid) {
            logger.warning("⚠️  Support structure validation failed - critical issues detected");
        }
    }

    // Calculate final statistics
    for (const auto& element : result.elements) {
        if (element.type == IndustrialSupportElement::Type::CONTACT_POINT) {
            result.num_contact_points++;
            result.total_contact_area += element.contact_area;
            if (element.is_visible_surface) {
                result.num_visible_contacts++;
            }
        }

        if (element.is_critical_support) {
            result.num_critical_supports++;
        }

        // Calculate volume (cylindrical approximation)
        double length = (element.end_point - element.start_point).length();
        double avg_diameter = (element.start_diameter + element.end_diameter) / 2.0;
        double volume = M_PI * (avg_diameter / 2.0) * (avg_diameter / 2.0) * length;
        result.total_volume += volume;
    }

    double generation_time = timer.end("support_generation") / 1000.0;
    result.generation_time_ms = generation_time * 1000.0;

    logger.info("✅ Industrial support generation completed in " + std::to_string(generation_time * 1000) + "ms");
    logger.info("📊 Generated " + std::to_string(result.elements.size()) + " support elements");
    logger.info("💧 Support volume: " + std::to_string(result.total_volume) + " mm³");
    logger.info("🎯 Contact points: " + std::to_string(result.num_contact_points) +
               " (" + std::to_string(result.num_visible_contacts) + " on visible surfaces)");
    logger.info("🏗️  Structural integrity: " + std::to_string(result.structural_integrity_score * 100) + "%");
    logger.info("🔧 Removal ease: " + std::to_string(result.removal_ease_score * 100) + "%");
    logger.info("♻️  Material efficiency: " + std::to_string(result.material_efficiency_score * 100) + "%");

    return result;
}

std::vector<IndustrialOverhangRegion> IndustrialSupportGenerator::detect_overhangs(
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) {
    utils::PerformanceTimer timer;
    timer.start("overhang_detection");

    std::vector<IndustrialOverhangRegion> regions;
    std::vector<size_t> overhang_triangles;

    // Find all triangles that are overhangs or bridges
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];

        if (is_overhang_triangle(triangle, config_.overhang_angle_threshold) ||
            is_bridge_triangle(triangle, config_.bridge_angle_threshold)) {
            overhang_triangles.push_back(i);
        }
    }

    if (overhang_triangles.empty()) {
        return regions;
    }

    // Group nearby overhang triangles into regions using spatial clustering
    std::unordered_set<size_t> processed;
    const double cluster_radius = std::sqrt(config_.min_supported_area);

    for (size_t seed_idx : overhang_triangles) {
        if (processed.count(seed_idx)) continue;

        IndustrialOverhangRegion region;
        std::queue<size_t> to_process;
        to_process.push(seed_idx);

        geometry::Point3D region_min(1e9, 1e9, 1e9);
        geometry::Point3D region_max(-1e9, -1e9, -1e9);
        geometry::Point3D centroid_sum(0, 0, 0);
        double total_area = 0.0;
        double max_angle = 0.0;
        double angle_sum = 0.0;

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

            // Calculate overhang angle
            double angle = calculate_triangle_overhang_angle(triangle);
            max_angle = std::max(max_angle, angle);
            angle_sum += angle;

            // Find neighboring triangles within clustering distance
            auto nearby_triangles = spatial_index_->find_triangles_in_sphere(tri_centroid, cluster_radius);
            for (size_t nearby_idx : nearby_triangles) {
                if (std::find(overhang_triangles.begin(), overhang_triangles.end(), nearby_idx) != overhang_triangles.end()) {
                    if (!processed.count(nearby_idx)) {
                        to_process.push(nearby_idx);
                    }
                }
            }
        }

        // Finalize region with advanced analysis
        region.bounding_box.min_point = region_min;
        region.bounding_box.max_point = region_max;
        region.bounding_box.is_valid = true;
        region.centroid = centroid_sum / total_area;
        region.area = total_area;
        region.max_angle = max_angle;
        region.avg_angle = angle_sum / region.triangle_indices.size();

        // Advanced region analysis
        region.is_critical = max_angle > config_.critical_overhang_angle;
        region.structural_stress = calculate_region_stress(region, mesh);
        region.accessibility_score = calculate_accessibility_score(region.centroid, mesh);
        region.is_enclosed = calculate_enclosure_score(region, mesh) > 0.7;

        // Analyze boundary and curvature
        analyze_region_boundary(region, mesh);

        // Only add regions that meet minimum size requirements
        if (region.area >= config_.min_supported_area) {
            regions.push_back(region);
        }
    }

    stats_.overhang_detection_time = timer.end("overhang_detection") / 1000.0;
    return regions;
}

std::vector<IndustrialSupportElement> IndustrialSupportGenerator::generate_advanced_tree_support(
    const IndustrialOverhangRegion& region,
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) {
    utils::PerformanceTimer timer;
    timer.start("tree_generation");

    std::vector<IndustrialSupportElement> elements;

    // 1. Generate optimized contact points
    auto contact_points = optimize_contact_points(region, mesh, config_.contact_point_diameter);
    stats_.contact_points_optimized += contact_points.size();

    // 2. Generate main support structures from contact points
    for (const auto& contact_point : contact_points) {
        auto branches = generate_tree_branches_recursive(
            contact_point,
            project_point_to_build_plate(contact_point),
            config_.tree_tip_diameter,
            0, // branch level
            mesh,
            layer_heights
        );

        elements.insert(elements.end(), branches.begin(), branches.end());
    }

    // 3. Add cross-bracing for stability if needed
    if (region.structural_stress > 0.5) {
        add_cross_bracing(elements, mesh, region);
    }

    stats_.tree_generation_time += timer.end("tree_generation") / 1000.0;
    stats_.supports_generated += elements.size();

    return elements;
}

std::vector<IndustrialSupportElement> IndustrialSupportGenerator::generate_tree_branches_recursive(
    const geometry::Point3D& current_point,
    const geometry::Point3D& target_point,
    double current_diameter,
    int current_level,
    const geometry::Mesh& mesh,
    const std::vector<double>& layer_heights
) {
    std::vector<IndustrialSupportElement> elements;

    // Stop recursion if we've reached maximum depth or minimum diameter
    if (current_level >= config_.tree_max_recursion_depth ||
        current_diameter < config_.tree_tip_diameter) {
        return elements;
    }

    // Calculate direction to target
    geometry::Point3D direction = (target_point - current_point);
    double remaining_distance = direction.length();

    if (remaining_distance < 1.0) { // Close enough to target
        return elements;
    }

    direction = direction.normalized();

    // Calculate step size based on diameter and level
    double step_size = std::min(current_diameter * 3.0, remaining_distance);
    geometry::Point3D next_point = current_point + direction * step_size;

    // Check for collisions and adjust path if necessary
    if (check_collision(current_point, next_point, current_diameter, mesh)) {
        next_point = find_collision_free_path(current_point, next_point, current_diameter, mesh);
        stats_.collisions_avoided++;
    }

    // Create branch element
    IndustrialSupportElement branch;
    branch.type = (current_level == 0) ? IndustrialSupportElement::Type::TRUNK :
                                      IndustrialSupportElement::Type::BRANCH;
    branch.start_point = current_point;
    branch.end_point = next_point;
    branch.start_diameter = current_diameter;
    branch.end_diameter = current_diameter * config_.tree_growth_rate;
    branch.branch_level = current_level;
    branch.layer_start = find_layer_index(current_point.z, layer_heights);
    branch.layer_end = find_layer_index(next_point.z, layer_heights);
    branch.structural_importance = 1.0 - (static_cast<double>(current_level) / config_.tree_max_recursion_depth);

    elements.push_back(branch);

    // Recursively generate sub-branches
    if (current_level < config_.tree_max_recursion_depth - 1) {
        // Create multiple branches for organic tree structure
        int num_branches = std::max(2, current_level / 2);

        for (int i = 0; i < num_branches; ++i) {
            // Calculate branching angle
            double branch_angle = (config_.tree_branch_angle * M_PI / 180.0) *
                                (1.0 + 0.3 * std::sin(current_level + i));

            // Create random branching direction
            geometry::Point3D branch_direction = direction;

            // Apply rotation for organic branching
            double rotation_angle = (2.0 * M_PI * i) / num_branches + current_level * 0.5;
            geometry::Point3D rotation_axis = direction.cross(geometry::Point3D(0, 0, 1)).normalized();
            if (rotation_axis.length() < 0.1) {
                rotation_axis = direction.cross(geometry::Point3D(1, 0, 0)).normalized();
            }

            // Rotate direction around axis (simplified rotation)
            branch_direction = branch_direction * std::cos(branch_angle) +
                              rotation_axis * std::sin(branch_angle);

            geometry::Point3D branch_target = next_point + branch_direction * step_size * 2.0;

            auto sub_branches = generate_tree_branches_recursive(
                next_point,
                branch_target,
                branch.end_diameter,
                current_level + 1,
                mesh,
                layer_heights
            );

            elements.insert(elements.end(), sub_branches.begin(), sub_branches.end());
        }
    }

    return elements;
}

std::vector<geometry::Point3D> IndustrialSupportGenerator::optimize_contact_points(
    const IndustrialOverhangRegion& region,
    const geometry::Mesh& mesh,
    int max_points
) {
    std::vector<geometry::Point3D> contact_points;

    // Generate candidate points based on triangle centroids
    std::vector<std::pair<geometry::Point3D, double>> candidates;

    for (size_t tri_idx : region.triangle_indices) {
        const auto& triangle = mesh.triangles[tri_idx];
        geometry::Point3D centroid = triangle.centroid();
        geometry::Point3D normal = triangle.get_normal();

        // Calculate contact quality score
        double score = calculate_contact_quality(centroid, normal, region, mesh);
        candidates.emplace_back(centroid, score);
    }

    // Sort candidates by quality (higher is better)
    std::sort(candidates.begin(), candidates.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    // Select best contact points with minimum spacing
    for (const auto& candidate : candidates) {
        if (contact_points.size() >= max_points) break;

        // Check minimum spacing constraint
        bool meets_spacing = true;
        for (const auto& existing : contact_points) {
            double distance = (candidate.first - existing).length();
            if (distance < config_.contact_point_spacing) {
                meets_spacing = false;
                break;
            }
        }

        if (meets_spacing) {
            contact_points.push_back(candidate.first);
        }
    }

    return contact_points;
}

std::vector<std::vector<geometry::LineSegment2D>> IndustrialSupportGenerator::generate_support_toolpaths(
    const IndustrialSupportStructure& support,
    const std::vector<double>& layer_heights
) {
    std::vector<std::vector<geometry::LineSegment2D>> toolpaths(layer_heights.size());

    for (const auto& element : support.elements) {
        if (element.type == IndustrialSupportElement::Type::CONTACT_POINT) continue;

        // Determine which layers this element spans
        int start_layer = element.layer_start;
        int end_layer = element.layer_end;

        // Clamp to valid layer range
        start_layer = std::max(0, start_layer);
        end_layer = std::min(static_cast<int>(layer_heights.size()) - 1, end_layer);

        // Generate toolpath for each layer this element spans
        for (int layer = start_layer; layer <= end_layer; ++layer) {
            double layer_z = layer_heights[layer];

            // Check if element intersects this layer
            if (layer_z >= element.start_point.z && layer_z <= element.end_point.z) {
                // Interpolate diameter at this layer
                double t = (layer_z - element.start_point.z) /
                          (element.end_point.z - element.start_point.z);
                double diameter = element.start_diameter +
                                 t * (element.end_diameter - element.start_diameter);

                // Generate circular cross-section
                auto circle_segments = generate_circle_segment(
                    element.start_point.x, element.start_point.y, diameter / 2.0
                );

                toolpaths[layer].insert(toolpaths[layer].end(),
                                      circle_segments.begin(), circle_segments.end());
            }
        }
    }

    return toolpaths;
}

// Private helper methods

bool IndustrialSupportGenerator::is_overhang_triangle(
    const geometry::Triangle& triangle,
    double threshold_angle
) const {
    geometry::Point3D normal = triangle.get_normal();
    double dot_product = normal.z; // Dot product with (0,0,1)
    double angle_rad = std::acos(std::clamp(std::abs(dot_product), 0.0, 1.0));
    double angle_deg = angle_rad * 180.0 / M_PI;

    return normal.z < 0 && angle_deg > (90.0 - threshold_angle);
}

bool IndustrialSupportGenerator::is_bridge_triangle(
    const geometry::Triangle& triangle,
    double bridge_threshold
) const {
    geometry::Point3D normal = triangle.get_normal();
    double dot_product = normal.z;
    double angle_rad = std::acos(std::clamp(std::abs(dot_product), 0.0, 1.0));
    double angle_deg = angle_rad * 180.0 / M_PI;

    // Bridge triangles are nearly horizontal but facing downward
    return std::abs(angle_deg - 90.0) < bridge_threshold && normal.z < 0;
}

double IndustrialSupportGenerator::calculate_triangle_overhang_angle(const geometry::Triangle& triangle) const {
    geometry::Point3D normal = triangle.get_normal();
    double dot_product = normal.z;
    double angle_rad = std::acos(std::clamp(std::abs(dot_product), 0.0, 1.0));
    return angle_rad * 180.0 / M_PI;
}

bool IndustrialSupportGenerator::check_collision(
    const geometry::Point3D& start,
    const geometry::Point3D& end,
    double diameter,
    const geometry::Mesh& mesh
) {
    return spatial_index_->check_collision(start, end, diameter + config_.tree_collision_offset);
}

geometry::Point3D IndustrialSupportGenerator::find_collision_free_path(
    const geometry::Point3D& start,
    const geometry::Point3D& target,
    double diameter,
    const geometry::Mesh& mesh
) {
    // Simple path finding: try different angles around the direct path
    geometry::Point3D direction = (target - start).normalized();

    // Try multiple angles to find collision-free path
    for (int attempt = 0; attempt < 8; ++attempt) {
        double angle_offset = (attempt * M_PI / 4.0);

        // Create rotation around Z-axis
        geometry::Point3D new_direction(
            direction.x * std::cos(angle_offset) - direction.y * std::sin(angle_offset),
            direction.x * std::sin(angle_offset) + direction.y * std::cos(angle_offset),
            direction.z
        );

        geometry::Point3D new_target = start + new_direction * (target - start).length();

        if (!check_collision(start, new_target, diameter, mesh)) {
            return new_target;
        }
    }

    // If no collision-free path found, return original target
    return target;
}

double IndustrialSupportGenerator::calculate_contact_quality(
    const geometry::Point3D& point,
    const geometry::Point3D& normal,
    const IndustrialOverhangRegion& region,
    const geometry::Mesh& mesh
) {
    double quality = 1.0;

    // Prefer points that are not on visible surfaces
    bool is_visible = is_surface_visible(point, normal, mesh);
    if (is_visible) {
        quality *= 0.3; // Heavily penalize visible surface contacts
    }

    // Prefer points with normal vectors that allow good contact
    double contact_angle = std::abs(normal.z);
    if (contact_angle < 0.25) { // Nearly vertical surface
        quality *= 0.5;
    }

    // Prefer points near the center of overhang regions
    double distance_from_center = (point - region.centroid).length();
    double max_distance = std::max(region.bounding_box.size().x, region.bounding_box.size().y) / 2.0;
    double center_factor = 1.0 - (distance_from_center / max_distance);
    quality *= (0.5 + 0.5 * center_factor);

    // Prefer points in high-stress areas
    double stress_factor = 1.0 + region.structural_stress * 0.5;
    quality *= stress_factor;

    return quality;
}

bool IndustrialSupportGenerator::is_surface_visible(
    const geometry::Point3D& point,
    const geometry::Point3D& normal,
    const geometry::Mesh& mesh
) {
    // Simple visibility test: cast rays upward and outward
    const int num_samples = 6;
    int visible_samples = 0;

    for (int i = 0; i < num_samples; ++i) {
        double angle = (2.0 * M_PI * i) / num_samples;
        geometry::Point3D test_direction(
            std::cos(angle) * 0.5,
            std::sin(angle) * 0.5,
            1.0 // Upward bias
        );
        test_direction = test_direction.normalized();

        geometry::Point3D test_point = point + normal * 0.1; // Offset from surface

        // Check if ray hits anything
        auto nearby_triangles = spatial_index_->find_triangles_in_sphere(test_point, 2.0);
        if (nearby_triangles.empty()) {
            visible_samples++;
        }
    }

    return visible_samples > (num_samples / 2);
}

std::vector<geometry::LineSegment2D> IndustrialSupportGenerator::generate_circle_segment(
    double center_x,
    double center_y,
    double radius
) {
    std::vector<geometry::LineSegment2D> segments;
    int num_segments = std::max(6, static_cast<int>(2 * M_PI * radius / 0.5));

    for (int i = 0; i < num_segments; ++i) {
        double angle1 = (2.0 * M_PI * i) / num_segments;
        double angle2 = (2.0 * M_PI * (i + 1)) / num_segments;

        geometry::LineSegment2D segment;
        segment.start = geometry::Point2D(
            center_x + radius * std::cos(angle1),
            center_y + radius * std::sin(angle1)
        );
        segment.end = geometry::Point2D(
            center_x + radius * std::cos(angle2),
            center_y + radius * std::sin(angle2)
        );

        segments.push_back(segment);
    }

    return segments;
}

int IndustrialSupportGenerator::find_layer_index(double z, const std::vector<double>& layer_heights) const {
    for (size_t i = 0; i < layer_heights.size(); ++i) {
        if (z <= layer_heights[i]) {
            return static_cast<int>(i);
        }
    }
    return static_cast<int>(layer_heights.size()) - 1;
}

geometry::Point3D IndustrialSupportGenerator::project_point_to_build_plate(const geometry::Point3D& point) const {
    return geometry::Point3D(point.x, point.y, 0.0);
}

double IndustrialSupportGenerator::calculate_structural_integrity(const IndustrialSupportStructure& support) {
    if (support.elements.empty()) return 0.0;

    double total_importance = 0.0;
    double weighted_integrity = 0.0;

    for (const auto& element : support.elements) {
        total_importance += element.structural_importance;

        // Calculate element integrity based on diameter and length
        double length = (element.end_point - element.start_point).length();
        double avg_diameter = (element.start_diameter + element.end_diameter) / 2.0;
        double aspect_ratio = length / avg_diameter;

        // Better integrity for lower aspect ratios and larger diameters
        double element_integrity = 1.0 / (1.0 + aspect_ratio / 10.0) *
                                  (avg_diameter / config_.tree_trunk_diameter);

        weighted_integrity += element.structural_importance * element_integrity;
    }

    return (total_importance > 0.0) ? weighted_integrity / total_importance : 0.0;
}

double IndustrialSupportGenerator::calculate_removal_ease(const IndustrialSupportStructure& support) {
    if (support.elements.empty()) return 1.0;

    double total_difficulty = 0.0;
    int element_count = 0;

    for (const auto& element : support.elements) {
        if (element.type == IndustrialSupportElement::Type::CONTACT_POINT) {
            // Contact points on visible surfaces are harder to remove
            double difficulty = element.is_visible_surface ? 0.8 : 0.2;
            total_difficulty += difficulty;
            element_count++;
        } else {
            // Smaller diameter supports are easier to remove
            double avg_diameter = (element.start_diameter + element.end_diameter) / 2.0;
            double difficulty = 1.0 - (avg_diameter / config_.tree_trunk_diameter);
            total_difficulty += difficulty * 0.5; // Less weight than contact points
            element_count++;
        }
    }

    double avg_difficulty = (element_count > 0) ? total_difficulty / element_count : 0.0;
    return 1.0 - std::min(1.0, avg_difficulty);
}

double IndustrialSupportGenerator::calculate_material_efficiency(const IndustrialSupportStructure& support) {
    // Compare actual volume to theoretical minimum volume
    double theoretical_min = support.total_contact_area *
                             std::max(support.supported_regions.begin()->bounding_box.max_point.z, 10.0);

    if (theoretical_min < 0.001) return 1.0;

    double efficiency = theoretical_min / support.total_volume;
    return std::min(1.0, efficiency);
}

bool IndustrialSupportGenerator::validate_support_structure(const IndustrialSupportStructure& support) {
    // Check for basic structural validity
    bool has_critical_support = false;
    bool has_contact_points = false;

    for (const auto& element : support.elements) {
        if (element.is_critical_support) has_critical_support = true;
        if (element.type == IndustrialSupportElement::Type::CONTACT_POINT) has_contact_points = true;
    }

    return has_contact_points &&
           support.structural_integrity_score > 0.3 &&
           support.elements.size() > 0;
}

// Additional helper methods for advanced region analysis

double IndustrialSupportGenerator::calculate_region_stress(
    const IndustrialOverhangRegion& region,
    const geometry::Mesh& mesh
) {
    // Simple stress calculation based on overhang angle and area
    double angle_factor = region.max_angle / 90.0; // Normalize to 0-1
    double area_factor = std::min(1.0, region.area / 100.0); // Normalize area
    double critical_factor = region.is_critical ? 1.5 : 1.0;

    return angle_factor * area_factor * critical_factor;
}

double IndustrialSupportGenerator::calculate_accessibility_score(
    const geometry::Point3D& point,
    const geometry::Mesh& mesh
) {
    // Simple accessibility based on nearby geometry
    auto nearby_triangles = spatial_index_->find_triangles_in_sphere(point, 5.0);
    double obstruction_score = nearby_triangles.size() / 10.0; // Normalize

    return std::max(0.0, 1.0 - obstruction_score);
}

double IndustrialSupportGenerator::calculate_enclosure_score(
    const IndustrialOverhangRegion& region,
    const geometry::Mesh& mesh
) {
    // Check if region is enclosed by other geometry
    int ray_hits = 0;
    const int num_rays = 8;

    for (int i = 0; i < num_rays; ++i) {
        double angle = (2.0 * M_PI * i) / num_rays;
        geometry::Point3D direction(std::cos(angle), std::sin(angle), 0.0);

        auto nearby_triangles = spatial_index_->find_triangles_in_sphere(
            region.centroid + direction * 10.0, 2.0
        );

        if (!nearby_triangles.empty()) {
            ray_hits++;
        }
    }

    return static_cast<double>(ray_hits) / num_rays;
}

void IndustrialSupportGenerator::analyze_region_boundary(
    IndustrialOverhangRegion& region,
    const geometry::Mesh& mesh
) {
    // Simplified boundary analysis - extract boundary edges
    std::unordered_map<std::pair<size_t, size_t>, int> edge_counts;

    for (size_t tri_idx : region.triangle_indices) {
        const auto& triangle = mesh.triangles[tri_idx];

        // Count edge occurrences (boundary edges appear once)
        for (int i = 0; i < 3; ++i) {
            size_t v1 = (i == 0) ? 0 : ((i == 1) ? 1 : 2);
            size_t v2 = (i == 0) ? 1 : ((i == 1) ? 2 : 0);

            auto edge = std::minmax(v1, v2);
            edge_counts[edge]++;
        }
    }

    // Extract boundary edges
    for (const auto& [edge, count] : edge_counts) {
        if (count == 1) { // Boundary edge
            const auto& triangle = mesh.triangles[region.triangle_indices[0]];
            region.boundary_points.push_back(triangle.vertices[edge.first]);
            region.boundary_points.push_back(triangle.vertices[edge.second]);
        }
    }
}

void IndustrialSupportGenerator::add_cross_bracing(
    std::vector<IndustrialSupportElement>& elements,
    const geometry::Mesh& mesh,
    const IndustrialOverhangRegion& region
) {
    // Simple cross-bracing: connect nearby vertical supports
    std::vector<IndustrialSupportElement*> vertical_elements;

    for (auto& element : elements) {
        if (element.type == IndustrialSupportElement::Type::TRUNK ||
            element.type == IndustrialSupportElement::Type::BRANCH) {
            vertical_elements.push_back(&element);
        }
    }

    // Add cross-braces between nearby vertical elements
    for (size_t i = 0; i < vertical_elements.size(); ++i) {
        for (size_t j = i + 1; j < vertical_elements.size(); ++j) {
            auto* elem1 = vertical_elements[i];
            auto* elem2 = vertical_elements[j];

            double distance = (elem1->start_point - elem2->start_point).length();

            if (distance < config_.tree_trunk_diameter * 3.0) {
                // Create cross-brace
                IndustrialSupportElement brace;
                brace.type = IndustrialSupportElement::Type::CROSS_BRACE;
                brace.start_point = elem1->start_point;
                brace.end_point = elem2->start_point;
                brace.start_diameter = config_.tree_tip_diameter * 0.5;
                brace.end_diameter = config_.tree_tip_diameter * 0.5;
                brace.structural_importance = 0.3;

                elements.push_back(brace);
            }
        }
    }
}

std::vector<geometry::LineSegment2D> IndustrialSupportGenerator::generate_interface_layers(
    const IndustrialOverhangRegion& region,
    double layer_z,
    const IndustrialSupportConfig& config
) {
    std::vector<geometry::LineSegment2D> interfaces;

    // Generate interface pattern based on configuration
    switch (config.interface_pattern) {
        case IndustrialSupportConfig::InterfacePattern::RECTANGULAR:
            interfaces = generate_grid_pattern(
                {region.bounding_box.to_polygon()},
                config.interface_pattern_spacing,
                0.0
            );
            break;
        case IndustrialSupportConfig::InterfacePattern::CONCENTRIC:
            interfaces = generate_concentric_pattern(
                {region.bounding_box.to_polygon()},
                config.interface_pattern_spacing
            );
            break;
        case IndustrialSupportConfig::InterfacePattern::LINES:
            interfaces = generate_grid_pattern(
                {region.bounding_box.to_polygon()},
                config.interface_pattern_spacing,
                45.0
            );
            break;
        default:
            interfaces = generate_grid_pattern(
                {region.bounding_box.to_polygon()},
                config.interface_pattern_spacing,
                0.0
            );
            break;
    }

    stats_.interfaces_generated += interfaces.size();
    return interfaces;
}

// Pattern generation methods
std::vector<geometry::LineSegment2D> IndustrialSupportGenerator::generate_grid_pattern(
    const geometry::Polygons& bounds,
    double spacing,
    double angle
) {
    std::vector<geometry::LineSegment2D> segments;

    if (bounds.empty()) return segments;

    // Simple grid generation within bounds
    const auto& bound = bounds[0]; // Use first polygon
    geometry::BoundingBox bbox = bound.get_bounds();

    // Generate horizontal lines
    for (double y = bbox.min_point.y; y <= bbox.max_point.y; y += spacing) {
        geometry::LineSegment2D segment;
        segment.start = geometry::Point2D(bbox.min_point.x, y);
        segment.end = geometry::Point2D(bbox.max_point.x, y);
        segments.push_back(segment);
    }

    // Generate vertical lines
    for (double x = bbox.min_point.x; x <= bbox.max_point.x; x += spacing) {
        geometry::LineSegment2D segment;
        segment.start = geometry::Point2D(x, bbox.min_point.y);
        segment.end = geometry::Point2D(x, bbox.max_point.y);
        segments.push_back(segment);
    }

    return segments;
}

std::vector<geometry::LineSegment2D> IndustrialSupportGenerator::generate_concentric_pattern(
    const geometry::Polygons& bounds,
    double spacing
) {
    std::vector<geometry::LineSegment2D> segments;

    if (bounds.empty()) return segments;

    const auto& bound = bounds[0];
    geometry::Point2D center = bound.centroid();

    // Generate concentric circles (simplified as polygon segments)
    for (double radius = spacing; radius < 50.0; radius += spacing) {
        int num_segments = std::max(8, static_cast<int>(2 * M_PI * radius / spacing));

        for (int i = 0; i < num_segments; ++i) {
            double angle1 = (2.0 * M_PI * i) / num_segments;
            double angle2 = (2.0 * M_PI * (i + 1)) / num_segments;

            geometry::LineSegment2D segment;
            segment.start = geometry::Point2D(
                center.x + radius * std::cos(angle1),
                center.y + radius * std::sin(angle1)
            );
            segment.end = geometry::Point2D(
                center.x + radius * std::cos(angle2),
                center.y + radius * std::sin(angle2)
            );

            segments.push_back(segment);
        }
    }

    return segments;
}

// Factory functions for common configurations
IndustrialSupportConfig create_lightweight_support_config() {
    IndustrialSupportConfig config;
    config.support_density = 10.0;
    config.tree_tip_diameter = 0.3;
    config.tree_branch_diameter = 0.8;
    config.tree_trunk_diameter = 2.0;
    config.interface_layer_count = 2;
    config.minimize_contact_points = true;
    config.avoid_visible_surfaces = true;
    config.enable_easy_removal = true;
    return config;
}

IndustrialSupportConfig create_strength_support_config() {
    IndustrialSupportConfig config;
    config.support_density = 25.0;
    config.tree_tip_diameter = 0.5;
    config.tree_branch_diameter = 1.5;
    config.tree_trunk_diameter = 4.0;
    config.interface_layer_count = 4;
    config.safety_margin = 1.5;
    config.enforce_minimum_support = true;
    config.pattern = IndustrialSupportConfig::SupportPattern::TREE;
    return config;
}

IndustrialSupportConfig create_balanced_support_config() {
    IndustrialSupportConfig config;
    config.support_density = 15.0;
    config.tree_tip_diameter = 0.4;
    config.tree_branch_diameter = 1.2;
    config.tree_trunk_diameter = 3.0;
    config.interface_layer_count = 3;
    config.minimize_contact_points = true;
    config.enable_easy_removal = true;
    config.safety_margin = 1.2;
    return config;
}

IndustrialSupportConfig create_easy_removal_support_config() {
    IndustrialSupportConfig config;
    config.support_density = 12.0;
    config.tree_tip_diameter = 0.3;
    config.tree_branch_diameter = 1.0;
    config.tree_trunk_diameter = 2.5;
    config.interface_layer_count = 2;
    config.minimize_contact_points = true;
    config.avoid_visible_surfaces = true;
    config.enable_easy_removal = true;
    config.contact_point_diameter = 0.2;
    config.removal_force_threshold = 3.0;
    return config;
}

IndustrialSupportConfig create_industrial_support_config() {
    IndustrialSupportConfig config;
    config.support_density = 20.0;
    config.tree_tip_diameter = 0.4;
    config.tree_branch_diameter = 1.2;
    config.tree_trunk_diameter = 3.0;
    config.interface_layer_count = 3;
    config.safety_margin = 1.3;
    config.enforce_minimum_support = true;
    config.validate_support_integrity = true;
    config.pattern = IndustrialSupportConfig::SupportPattern::ADAPTIVE;
    config.use_parallel_processing = true;
    config.max_threads = 8;
    return config;
}

// Additional utility functions
double calculate_support_failure_probability(const IndustrialSupportStructure& support) {
    return 1.0 - support.structural_integrity_score;
}

double estimate_support_print_time(const IndustrialSupportStructure& support, double print_speed) {
    // Estimate based on total length and cross-sectional area
    double total_length = 0.0;

    for (const auto& element : support.elements) {
        double length = (element.end_point - element.start_point).length();
        total_length += length;
    }

    // Very rough estimate: length / speed
    return total_length / print_speed;
}

// Configuration and utility methods
void IndustrialSupportGenerator::set_config(const IndustrialSupportConfig& config) {
    config_ = config;
}

const IndustrialSupportConfig& IndustrialSupportGenerator::get_config() const {
    return config_;
}

void IndustrialSupportGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void IndustrialSupportGenerator::print_generation_report(const IndustrialSupportStructure& support) const {
    auto& logger = utils::Logger::instance();

    logger.info("=== Industrial Support Generation Report ===");
    logger.info("Total elements: " + std::to_string(support.elements.size()));
    logger.info("Contact points: " + std::to_string(support.num_contact_points));
    logger.info("Support volume: " + std::to_string(support.total_volume) + " mm³");
    logger.info("Structural integrity: " + std::to_string(support.structural_integrity_score * 100) + "%");
    logger.info("Removal ease: " + std::to_string(support.removal_ease_score * 100) + "%");
    logger.info("Material efficiency: " + std::to_string(support.material_efficiency_score * 100) + "%");
    logger.info("Generation time: " + std::to_string(support.generation_time_ms) + "ms");
}

std::string IndustrialSupportGenerator::get_algorithm_stats() const {
    std::ostringstream stats;
    stats << "Support Generation Statistics:\n";
    stats << "  Supports generated: " << stats_.supports_generated << "\n";
    stats << "  Contact points optimized: " << stats_.contact_points_optimized << "\n";
    stats << "  Collisions avoided: " << stats_.collisions_avoided << "\n";
    stats << "  Interfaces generated: " << stats_.interfaces_generated << "\n";
    stats << "  Overhang detection time: " << stats_.overhang_detection_time << "ms\n";
    stats << "  Tree generation time: " << stats_.tree_generation_time << "ms\n";
    stats << "  Optimization time: " << stats_.optimization_time << "ms\n";
    stats << "  Total generation time: " << stats_.total_generation_time << "ms";
    return stats.str();
}

void IndustrialSupportGenerator::enable_debug_mode(bool enable) {
    debug_mode_ = enable;
}

void IndustrialSupportGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

} // namespace algorithms
} // namespace turbo_snail