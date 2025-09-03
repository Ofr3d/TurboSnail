#include "ray_caster.hpp"
#include "../../utils/math_utils.hpp"
#include <cmath>
#include <iterator>
#include <type_traits>

namespace turbo_snail {
namespace geometry {

void RayCaster::build_from_mesh(const Mesh& mesh) {
    triangles_ = mesh.triangles;
    // Build simple spatial acceleration structure (basic BVH)
    build_bvh();
}

RayIntersection RayCaster::cast_ray(const Ray& ray) const {
    RayIntersection closest_hit;
    closest_hit.distance = std::numeric_limits<double>::max();
    
    for (size_t i = 0; i < triangles_.size(); ++i) {
        RayIntersection hit = intersect_triangle(ray, triangles_[i], i);
        if (hit.hit && hit.distance < closest_hit.distance) {
            closest_hit = hit;
        }
    }
    
    return closest_hit;
}

std::vector<RayIntersection> RayCaster::cast_hemisphere_rays(const Point3D& origin, 
                                                           const Point3D& normal, 
                                                           int ray_count) const {
    std::vector<RayIntersection> results;
    results.reserve(ray_count);
    
    // Generate rays in hemisphere around normal
    for (int i = 0; i < ray_count; ++i) {
        // Simple hemisphere sampling (could be improved with better distribution)
        double theta = 2.0 * utils::MathUtils::PI * i / ray_count;
        double phi = std::acos(std::sqrt((i + 1.0) / ray_count)); // Uniform distribution
        
        // Convert spherical to cartesian
        Point3D direction(
            std::sin(phi) * std::cos(theta),
            std::sin(phi) * std::sin(theta),
            std::cos(phi)
        );
        
        // Orient around normal (simplified - assumes normal is Z-up)
        // In practice would need proper rotation matrix
        
        Ray ray(origin, direction);
        results.push_back(cast_ray(ray));
    }
    
    return results;
}

bool RayCaster::is_point_visible_from_direction(const Point3D& point, const Point3D& direction) const {
    Ray ray(point + direction * 0.001, direction); // Small offset to avoid self-intersection
    RayIntersection hit = cast_ray(ray);
    return !hit.hit; // Visible if no intersection
}

double RayCaster::calculate_visibility_score(const Point3D& point, const Point3D& normal) const {
    auto hemisphere_hits = cast_hemisphere_rays(point, normal, 16);
    
    int visible_rays = 0;
    for (const auto& hit : hemisphere_hits) {
        if (!hit.hit) {
            visible_rays++;
        }
    }
    
    return static_cast<double>(visible_rays) / hemisphere_hits.size();
}

bool RayCaster::is_overhang_point(const Point3D& point, const Point3D& normal, double angle_threshold) const {
    Point3D up_vector(0, 0, 1);
    double angle = std::acos(normal.x * up_vector.x + normal.y * up_vector.y + normal.z * up_vector.z);
    double angle_degrees = angle * 180.0 / utils::MathUtils::PI;
    
    return angle_degrees > angle_threshold;
}

RayIntersection RayCaster::intersect_triangle(const Ray& ray, const Triangle& triangle, size_t triangle_index) const {
    RayIntersection result;
    
    // Möller-Trumbore ray-triangle intersection algorithm
    const Point3D& v0 = triangle.vertices[0];
    const Point3D& v1 = triangle.vertices[1];
    const Point3D& v2 = triangle.vertices[2];
    
    Point3D edge1 = v1 - v0;
    Point3D edge2 = v2 - v0;
    
    // Cross product of ray direction and edge2
    Point3D h;
    h.x = ray.direction.y * edge2.z - ray.direction.z * edge2.y;
    h.y = ray.direction.z * edge2.x - ray.direction.x * edge2.z;
    h.z = ray.direction.x * edge2.y - ray.direction.y * edge2.x;
    
    double a = edge1.x * h.x + edge1.y * h.y + edge1.z * h.z;
    
    if (std::abs(a) < 1e-8) {
        return result; // Ray is parallel to triangle
    }
    
    double f = 1.0 / a;
    Point3D s = ray.origin - v0;
    double u = f * (s.x * h.x + s.y * h.y + s.z * h.z);
    
    if (u < 0.0 || u > 1.0) {
        return result;
    }
    
    Point3D q;
    q.x = s.y * edge1.z - s.z * edge1.y;
    q.y = s.z * edge1.x - s.x * edge1.z;
    q.z = s.x * edge1.y - s.y * edge1.x;
    
    double v = f * (ray.direction.x * q.x + ray.direction.y * q.y + ray.direction.z * q.z);
    
    if (v < 0.0 || u + v > 1.0) {
        return result;
    }
    
    double t = f * (edge2.x * q.x + edge2.y * q.y + edge2.z * q.z);
    
    if (t > 1e-8) { // Ray intersection
        result.hit = true;
        result.distance = t;
        result.triangle_index = triangle_index;
        result.hit_point = ray.origin + ray.direction * t;
    }
    
    return result;
}

void RayCaster::build_bvh() {
    // Simple BVH construction - for production, would use proper SAH-based construction
    bvh_nodes_.clear();
    bvh_triangles_.clear();
    
    if (triangles_.empty()) return;
    
    // Create triangle info for BVH construction
    std::vector<BVHTriangleInfo> triangle_info;
    triangle_info.reserve(triangles_.size());
    
    for (size_t i = 0; i < triangles_.size(); ++i) {
        const Triangle& tri = triangles_[i];
        BVHTriangleInfo info;
        info.triangle_index = i;
        
        // Calculate bounding box
        info.bbox.min_point = tri.vertices[0];
        info.bbox.max_point = tri.vertices[0];
        
        for (int j = 1; j < 3; ++j) {
            const Point3D& v = tri.vertices[j];
            info.bbox.min_point.x = std::min(info.bbox.min_point.x, v.x);
            info.bbox.min_point.y = std::min(info.bbox.min_point.y, v.y);
            info.bbox.min_point.z = std::min(info.bbox.min_point.z, v.z);
            info.bbox.max_point.x = std::max(info.bbox.max_point.x, v.x);
            info.bbox.max_point.y = std::max(info.bbox.max_point.y, v.y);
            info.bbox.max_point.z = std::max(info.bbox.max_point.z, v.z);
        }
        
        // Calculate centroid for sorting
        info.centroid.x = (info.bbox.min_point.x + info.bbox.max_point.x) * 0.5;
        info.centroid.y = (info.bbox.min_point.y + info.bbox.max_point.y) * 0.5;
        info.centroid.z = (info.bbox.min_point.z + info.bbox.max_point.z) * 0.5;
        
        triangle_info.push_back(info);
    }
    
    // Build BVH recursively (simplified - just 2 levels for now)
    BVHNode root;
    build_bvh_recursive(triangle_info, 0, triangle_info.size(), root);
    bvh_nodes_.push_back(root);
}

void RayCaster::build_bvh_recursive(std::vector<BVHTriangleInfo>& triangles, 
                                   size_t start, size_t end, BVHNode& node) {
    // Calculate bounding box for this node
    if (start >= end) return;
    
    node.bbox = triangles[start].bbox;
    for (size_t i = start + 1; i < end; ++i) {
        // Expand bounding box
        const auto& bbox = triangles[i].bbox;
        node.bbox.min_point.x = std::min(node.bbox.min_point.x, bbox.min_point.x);
        node.bbox.min_point.y = std::min(node.bbox.min_point.y, bbox.min_point.y);
        node.bbox.min_point.z = std::min(node.bbox.min_point.z, bbox.min_point.z);
        node.bbox.max_point.x = std::max(node.bbox.max_point.x, bbox.max_point.x);
        node.bbox.max_point.y = std::max(node.bbox.max_point.y, bbox.max_point.y);
        node.bbox.max_point.z = std::max(node.bbox.max_point.z, bbox.max_point.z);
    }
    
    size_t count = end - start;
    if (count <= 4) {  // Leaf node threshold
        node.is_leaf = true;
        node.first_triangle = bvh_triangles_.size();
        node.triangle_count = count;
        
        for (size_t i = start; i < end; ++i) {
            bvh_triangles_.push_back(triangles[i].triangle_index);
        }
    } else {
        // Split along longest axis
        node.is_leaf = false;
        
        Point3D extent;
        extent.x = node.bbox.max_point.x - node.bbox.min_point.x;
        extent.y = node.bbox.max_point.y - node.bbox.min_point.y;
        extent.z = node.bbox.max_point.z - node.bbox.min_point.z;
        
        int split_axis = 0;
        if (extent.y > extent.x) split_axis = 1;
        if (extent.z > (split_axis == 0 ? extent.x : extent.y)) split_axis = 2;
        
        // Simple median split
        size_t mid = (start + end) / 2;
        std::nth_element(triangles.begin() + start, triangles.begin() + mid, 
                        triangles.begin() + end,
                        [split_axis](const BVHTriangleInfo& a, const BVHTriangleInfo& b) {
                            return (split_axis == 0 ? a.centroid.x : 
                                   split_axis == 1 ? a.centroid.y : a.centroid.z) <
                                   (split_axis == 0 ? b.centroid.x :
                                   split_axis == 1 ? b.centroid.y : b.centroid.z);
                        });
        
        // For simplicity, just mark as internal node - full implementation would recurse
        node.first_triangle = start;
        node.triangle_count = count;
    }
}

} // namespace geometry
} // namespace turbo_snail