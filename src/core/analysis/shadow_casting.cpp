/**
 * @file shadow_casting.cpp
 * @brief Implementation of Shadow Casting Algorithm for Overhang Detection
 */

#include "shadow_casting.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <queue>

namespace turbo_snail {
namespace analysis {

// Constants
const double PI = 3.14159265358979323846;
const double DEG_TO_RAD = PI / 180.0;
const double RAD_TO_DEG = 180.0 / PI;

ShadowCaster::ShadowCaster() : current_mesh_(nullptr) {
    // Initialize with empty state
    total_rays_cast_ = 0;
    total_intersections_tested_ = 0;
    total_analysis_time_ = 0.0;
    cached_ray_count_ = 0;
}

ShadowCaster::~ShadowCaster() {
    // Cleanup handled by smart pointers
}

MeshOverhangAnalysis ShadowCaster::analyze_overhangs(const geometry::Mesh& mesh,
                                                    const ShadowCastingParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    MeshOverhangAnalysis result;
    current_mesh_ = &mesh;
    
    if (progress_callback_) {
        progress_callback_(0.0);
    }
    
    // Build acceleration structure for fast ray casting
    build_acceleration_structure(mesh);
    
    if (progress_callback_) {
        progress_callback_(0.1);
    }
    
    // Sample mesh surface points
    std::vector<geometry::Point3D> sample_points = sample_mesh_surface(mesh, params.surface_sampling);
    result.total_sample_points = static_cast<int>(sample_points.size());
    
    if (progress_callback_) {
        progress_callback_(0.2);
    }
    
    // Analyze each sample point
    for (size_t i = 0; i < sample_points.size(); ++i) {
        // Get surface normal (simplified - use nearest triangle normal)
        geometry::Point3D normal(0, 0, 1); // Placeholder - should calculate from nearest triangle
        
        OverhangResult point_result = analyze_point(sample_points[i], normal, params);
        
        if (point_result.needs_support) {
            result.overhang_points.push_back(point_result);
            result.overhangs_detected++;
            
            if (point_result.overhang_angle < params.critical_threshold) {
                result.critical_overhangs++;
            }
        }
        
        // Update progress
        if (progress_callback_ && i % 100 == 0) {
            double progress = 0.2 + 0.6 * (i / double(sample_points.size()));
            progress_callback_(progress);
        }
    }
    
    if (progress_callback_) {
        progress_callback_(0.8);
    }
    
    // Generate support positions
    result.support_positions = generate_support_positions(result, params);
    
    // Calculate statistics
    auto end_time = std::chrono::high_resolution_clock::now();
    result.analysis_time = std::chrono::duration<double>(end_time - start_time).count();
    result.rays_cast = total_rays_cast_;
    result.triangle_intersections = total_intersections_tested_;
    
    if (progress_callback_) {
        progress_callback_(1.0);
    }
    
    return result;
}

OverhangResult ShadowCaster::analyze_point(const geometry::Point3D& origin,
                                          const geometry::Point3D& normal,
                                          const ShadowCastingParameters& params) {
    OverhangResult result;
    result.position = origin;
    result.normal = normal;
    
    // Calculate overhang angle
    result.overhang_angle = calculate_overhang_angle(normal);
    
    // Quick check - if angle is shallow enough, no support needed
    if (result.overhang_angle > params.overhang_threshold) {
        result.needs_support = false;
        result.support_necessity = 0.0;
        return result;
    }
    
    // Generate hemisphere rays for visibility analysis
    std::vector<geometry::Point3D> rays = generate_hemisphere_rays(params.hemisphere_rays);
    
    int visible_rays = 0;
    geometry::Point3D support_direction(0, 0, -1); // Default downward
    double min_support_distance = params.max_support_distance;
    
    // Cast rays to analyze visibility
    for (const auto& ray_dir : rays) {
        // Transform ray to surface coordinate system
        geometry::Point3D world_ray = transform_ray_to_surface(ray_dir, normal);
        
        // Cast ray
        RaycastResult ray_result = cast_ray(origin, world_ray);
        total_rays_cast_++;
        
        if (!ray_result.hit || ray_result.distance > params.ray_length) {
            visible_rays++;
        } else {
            // This direction is blocked - good candidate for support
            if (ray_result.distance < min_support_distance && world_ray.z < -0.1) {
                min_support_distance = ray_result.distance;
                support_direction = world_ray;
            }
        }
    }
    
    // Calculate visibility ratio
    result.visible_directions = visible_rays;
    result.visibility_ratio = visible_rays / double(params.hemisphere_rays);
    
    // Calculate support necessity
    result.support_necessity = calculate_support_necessity(
        result.overhang_angle, result.visibility_ratio, params);
    
    // Determine if support is needed
    result.needs_support = (result.overhang_angle <= params.overhang_threshold) &&
                          (result.support_necessity > 0.3);
    
    // Set support direction and distance
    result.support_direction = support_direction.normalized();
    result.support_distance = std::min(min_support_distance, params.max_support_distance);
    
    return result;
}

void ShadowCaster::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

std::vector<geometry::Point3D> ShadowCaster::generate_support_positions(
    const MeshOverhangAnalysis& analysis_result,
    const ShadowCastingParameters& params) {
    
    std::vector<geometry::Point3D> support_positions;
    
    for (const auto& overhang : analysis_result.overhang_points) {
        if (overhang.needs_support && overhang.support_distance >= params.min_support_distance) {
            // Calculate support position
            geometry::Point3D support_pos = overhang.position + 
                (overhang.support_direction * overhang.support_distance);
            
            support_positions.push_back(support_pos);
        }
    }
    
    // Remove duplicate support positions (cluster nearby positions)
    const double cluster_distance = 2.0; // mm
    std::vector<geometry::Point3D> clustered_positions;
    
    for (const auto& pos : support_positions) {
        bool is_duplicate = false;
        
        for (const auto& existing : clustered_positions) {
            if (pos.distance_to(existing) < cluster_distance) {
                is_duplicate = true;
                break;
            }
        }
        
        if (!is_duplicate) {
            clustered_positions.push_back(pos);
        }
    }
    
    return clustered_positions;
}

void ShadowCaster::build_acceleration_structure(const geometry::Mesh& mesh) {
    // Simple bounding box tree implementation
    acceleration_tree_ = std::make_unique<AccelerationNode>();
    
    // Calculate mesh bounding box
    if (mesh.triangles.empty()) {
        return;
    }
    
    geometry::Point3D min_bound = mesh.triangles[0].vertices[0];
    geometry::Point3D max_bound = mesh.triangles[0].vertices[0];
    
    // Find bounding box of all triangles
    for (const auto& triangle : mesh.triangles) {
        for (const auto& vertex : triangle.vertices) {
            min_bound.x = std::min(min_bound.x, vertex.x);
            min_bound.y = std::min(min_bound.y, vertex.y);
            min_bound.z = std::min(min_bound.z, vertex.z);
            max_bound.x = std::max(max_bound.x, vertex.x);
            max_bound.y = std::max(max_bound.y, vertex.y);
            max_bound.z = std::max(max_bound.z, vertex.z);
        }
    }
    
    acceleration_tree_->min_bound = min_bound;
    acceleration_tree_->max_bound = max_bound;
    
    // Add all triangle indices to root node
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        acceleration_tree_->triangle_indices.push_back(static_cast<int>(i));
    }
}

RaycastResult ShadowCaster::cast_ray(const geometry::Point3D& origin, 
                                    const geometry::Point3D& direction) {
    RaycastResult result;
    
    if (!current_mesh_ || current_mesh_->triangles.empty()) {
        return result;
    }
    
    double closest_distance = std::numeric_limits<double>::max();
    int closest_triangle = -1;
    geometry::Point3D closest_point;
    
    // Simple ray-triangle intersection for all triangles
    for (size_t i = 0; i < current_mesh_->triangles.size(); ++i) {
        const auto& triangle = current_mesh_->triangles[i];
        total_intersections_tested_++;
        
        // Möller-Trumbore ray-triangle intersection algorithm (simplified)
        const auto& v0 = triangle.vertices[0];
        const auto& v1 = triangle.vertices[1];
        const auto& v2 = triangle.vertices[2];
        
        geometry::Point3D edge1 = v1 - v0;
        geometry::Point3D edge2 = v2 - v0;
        geometry::Point3D h = direction.cross(edge2);
        double a = edge1.dot(h);
        
        if (std::abs(a) < 1e-8) {
            continue; // Ray is parallel to triangle
        }
        
        double f = 1.0 / a;
        geometry::Point3D s = origin - v0;
        double u = f * s.dot(h);
        
        if (u < 0.0 || u > 1.0) {
            continue;
        }
        
        geometry::Point3D q = s.cross(edge1);
        double v = f * direction.dot(q);
        
        if (v < 0.0 || u + v > 1.0) {
            continue;
        }
        
        double t = f * edge2.dot(q);
        
        if (t > 1e-8 && t < closest_distance) {
            closest_distance = t;
            closest_triangle = static_cast<int>(i);
            closest_point = origin + direction * t;
        }
    }
    
    if (closest_triangle != -1) {
        result.hit = true;
        result.hit_point = closest_point;
        result.distance = closest_distance;
        result.triangle_id = closest_triangle;
        result.hit_normal = current_mesh_->triangles[closest_triangle].normal;
    }
    
    return result;
}

std::vector<geometry::Point3D> ShadowCaster::generate_hemisphere_rays(int ray_count) {
    if (cached_ray_count_ == ray_count && !cached_hemisphere_rays_.empty()) {
        return cached_hemisphere_rays_;
    }
    
    std::vector<geometry::Point3D> rays;
    rays.reserve(ray_count);
    
    // Generate uniform distribution on hemisphere using spherical coordinates
    for (int i = 0; i < ray_count; ++i) {
        double theta = 2.0 * PI * i / ray_count; // Azimuth angle
        double phi = std::acos(std::sqrt(double(i) / ray_count)); // Polar angle (0 to π/2)
        
        double x = std::sin(phi) * std::cos(theta);
        double y = std::sin(phi) * std::sin(theta);
        double z = std::cos(phi);
        
        rays.emplace_back(x, y, z);
    }
    
    // Cache for reuse
    cached_hemisphere_rays_ = rays;
    cached_ray_count_ = ray_count;
    
    return rays;
}

geometry::Point3D ShadowCaster::transform_ray_to_surface(const geometry::Point3D& ray,
                                                        const geometry::Point3D& normal) {
    // Simple implementation - assumes normal is close to Z-up
    // In a full implementation, would build proper transformation matrix
    
    if (std::abs(normal.z - 1.0) < 0.1) {
        // Surface is nearly horizontal, use ray as-is
        return ray;
    }
    
    // For angled surfaces, rotate ray to align with surface normal
    // This is a simplified rotation - full implementation would use quaternions
    return geometry::Point3D(ray.x, ray.y, ray.z * normal.z);
}

std::vector<geometry::Point3D> ShadowCaster::sample_mesh_surface(const geometry::Mesh& mesh,
                                                                double sampling_distance) {
    std::vector<geometry::Point3D> sample_points;
    
    for (const auto& triangle : mesh.triangles) {
        auto triangle_samples = sample_triangle_surface(triangle, sampling_distance);
        sample_points.insert(sample_points.end(), triangle_samples.begin(), triangle_samples.end());
    }
    
    return sample_points;
}

std::vector<geometry::Point3D> ShadowCaster::sample_triangle_surface(const geometry::Triangle& triangle,
                                                                    double sampling_distance) {
    std::vector<geometry::Point3D> sample_points;
    
    // Simple sampling - add triangle centroid and vertices
    sample_points.push_back(triangle.centroid());
    sample_points.push_back(triangle.vertices[0]);
    sample_points.push_back(triangle.vertices[1]);
    sample_points.push_back(triangle.vertices[2]);
    
    // For dense sampling, would subdivide triangle based on sampling_distance
    
    return sample_points;
}

double ShadowCaster::calculate_overhang_angle(const geometry::Point3D& surface_normal) {
    // Calculate angle from vertical (Z-up)
    geometry::Point3D up(0, 0, 1);
    double dot_product = surface_normal.dot(up);
    
    // Clamp to valid range
    dot_product = std::max(-1.0, std::min(1.0, dot_product));
    
    double angle_rad = std::acos(dot_product);
    return angle_rad * RAD_TO_DEG;
}

double ShadowCaster::calculate_support_necessity(double overhang_angle, 
                                                double visibility_ratio,
                                                const ShadowCastingParameters& params) {
    // Support necessity increases as:
    // 1. Overhang angle decreases (more horizontal)
    // 2. Visibility ratio increases (less support from below)
    
    double angle_factor = 1.0 - (overhang_angle / params.overhang_threshold);
    double visibility_factor = visibility_ratio;
    
    // Combine factors with weighted average
    double necessity = 0.7 * angle_factor + 0.3 * visibility_factor;
    
    return std::max(0.0, std::min(1.0, necessity));
}

geometry::Point3D ShadowCaster::find_best_support_direction(const OverhangResult& overhang) {
    // Simple implementation - prefer straight down
    return geometry::Point3D(0, 0, -1);
}

// Helper function implementations
std::vector<geometry::Point3D> detect_overhangs(const geometry::Mesh& mesh,
                                               double overhang_threshold) {
    ShadowCaster caster;
    ShadowCastingParameters params;
    params.overhang_threshold = overhang_threshold;
    
    MeshOverhangAnalysis analysis = caster.analyze_overhangs(mesh, params);
    
    std::vector<geometry::Point3D> overhang_points;
    for (const auto& result : analysis.overhang_points) {
        overhang_points.push_back(result.position);
    }
    
    return overhang_points;
}

double calculate_overhang_angle(const geometry::Point3D& surface_normal) {
    geometry::Point3D up(0, 0, 1);
    double dot_product = surface_normal.dot(up);
    dot_product = std::max(-1.0, std::min(1.0, dot_product));
    double angle_rad = std::acos(dot_product);
    return angle_rad * RAD_TO_DEG;
}

} // namespace analysis
} // namespace turbo_snail