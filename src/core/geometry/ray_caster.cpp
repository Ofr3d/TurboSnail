#include "ray_caster.hpp"
#include "../../utils/math_utils.hpp"
#include <cmath>
#include <iterator>
#include <type_traits>

namespace mako {
namespace geometry {

void RayCaster::build_from_mesh(const Mesh& mesh) {
    triangles_ = mesh.triangles;
    // TODO: Build acceleration structure (BVH, octree)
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

} // namespace geometry
} // namespace mako