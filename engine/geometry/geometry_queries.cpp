/**
 * @file geometry_queries.cpp
 * @brief Implementation of advanced geometry queries and intersection algorithms
 */

#include "geometry_queries.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <array>

namespace turbo_snail {
namespace geometry {

// Ray-triangle intersection using Möller-Trumbore algorithm
RayTriangleIntersection GeometryQueries::ray_triangle_intersection(
    const Ray& ray, const Triangle& triangle, bool cull_backface) {

    RayTriangleIntersection result;
    result.intersects = false;

    const Point3D& v0 = triangle.vertices[0];
    const Point3D& v1 = triangle.vertices[1];
    const Point3D& v2 = triangle.vertices[2];

    Vector3D edge1 = v1 - v0;
    Vector3D edge2 = v2 - v0;

    Vector3D h = ray.direction.cross(edge2);
    double a = edge1.dot(h);

    // Check if ray is parallel to triangle
    if (std::abs(a) < 1e-10) {
        return result;
    }

    double f = 1.0 / a;
    Vector3D s = ray.origin - v0;
    double u = f * s.dot(h);

    // Check if intersection is outside triangle bounds
    if (u < 0.0 || u > 1.0) {
        return result;
    }

    Vector3D q = s.cross(edge1);
    double v = f * ray.direction.dot(q);

    if (v < 0.0 || u + v > 1.0) {
        return result;
    }

    // Calculate intersection distance
    double t = f * edge2.dot(q);

    // Check if intersection is in front of ray origin
    if (t > 1e-10) {
        // Optional backface culling
        if (cull_backface) {
            Vector3D normal = triangle.normal;
            if (ray.direction.dot(normal) > 0) {
                return result; // Back-facing triangle
            }
        }

        result.intersects = true;
        result.distance = t;
        result.intersection_point = ray.point_at(t);
        result.normal = triangle.normal;
        result.u = u;
        result.v = v;
    }

    return result;
}

// Ray-mesh intersection with BVH acceleration
RayMeshIntersection GeometryQueries::ray_mesh_intersection(
    const Ray& ray, const Mesh& mesh, const void* spatial_index, double max_distance) {

    RayMeshIntersection result;
    result.intersects = false;

    if (mesh.triangles.empty()) {
        return result;
    }

    // Use spatial index if available
    if (spatial_index) {
        // This would interface with the BVH system
        // For now, fall back to brute force
    }

    // Brute force intersection testing
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        RayTriangleIntersection tri_intersection =
            ray_triangle_intersection(ray, mesh.triangles[i]);

        if (tri_intersection.intersects && tri_intersection.distance <= max_distance) {
            result.all_intersections.push_back(tri_intersection);

            if (tri_intersection.distance < result.closest_distance) {
                result.closest_distance = tri_intersection.distance;
                result.closest_point = tri_intersection.intersection_point;
                result.closest_normal = tri_intersection.normal;
                result.closest_triangle_index = i;
                result.intersects = true;
            }
        }
    }

    return result;
}

// Ray-plane intersection
std::optional<double> GeometryQueries::ray_plane_intersection(
    const Ray& ray, const Plane& plane) {

    double denominator = ray.direction.dot(plane.normal);

    // Ray is parallel to plane
    if (std::abs(denominator) < 1e-10) {
        return std::nullopt;
    }

    double t = (plane.point - ray.origin).dot(plane.normal) / denominator;

    // Return only intersections in front of ray origin
    if (t > 1e-10) {
        return t;
    }

    return std::nullopt;
}

// Ray-sphere intersection
std::vector<double> GeometryQueries::ray_sphere_intersection(
    const Ray& ray, const Sphere& sphere) {

    std::vector<double> intersections;

    Vector3D oc = ray.origin - sphere.center;
    double a = ray.direction.dot(ray.direction);
    double b = 2.0 * oc.dot(ray.direction);
    double c = oc.dot(oc) - sphere.radius * sphere.radius;

    double discriminant = b * b - 4 * a * c;

    if (discriminant < 0) {
        return intersections; // No real intersections
    }

    double sqrt_discriminant = std::sqrt(discriminant);
    double t1 = (-b - sqrt_discriminant) / (2 * a);
    double t2 = (-b + sqrt_discriminant) / (2 * a);

    // Only include intersections in front of ray origin
    if (t1 > 1e-10) {
        intersections.push_back(t1);
    }
    if (t2 > 1e-10 && std::abs(t2 - t1) > 1e-10) {
        intersections.push_back(t2);
    }

    return intersections;
}

// Ray-AABB intersection
std::vector<double> GeometryQueries::ray_aabb_intersection(
    const Ray& ray, const BoundingBox& bbox) {

    std::vector<double> intersections;

    if (!bbox.is_valid) {
        return intersections;
    }

    double t_min = 0.0;
    double t_max = std::numeric_limits<double>::max();

    // Check each axis
    for (int i = 0; i < 3; ++i) {
        double origin = ray.origin[i];
        double direction = ray.direction[i];
        double min_bound = bbox.min_point[i];
        double max_bound = bbox.max_point[i];

        if (std::abs(direction) < 1e-10) {
            // Ray is parallel to this axis
            if (origin < min_bound || origin > max_bound) {
                return intersections; // No intersection
            }
        } else {
            double t1 = (min_bound - origin) / direction;
            double t2 = (max_bound - origin) / direction;

            if (t1 > t2) {
                std::swap(t1, t2);
            }

            t_min = std::max(t_min, t1);
            t_max = std::min(t_max, t2);

            if (t_min > t_max) {
                return intersections; // No intersection
            }
        }
    }

    // Only include intersections in front of ray origin
    if (t_min > 1e-10) {
        intersections.push_back(t_min);
    }
    if (t_max > 1e-10 && std::abs(t_max - t_min) > 1e-10) {
        intersections.push_back(t_max);
    }

    return intersections;
}

// Ray-OBB intersection (simplified implementation)
std::vector<double> GeometryQueries::ray_obb_intersection(
    const Ray& ray, const OBB& obb) {

    // Transform ray to OBB's local space and use AABB intersection
    // This is a simplified version - a full implementation would use separating axis theorem

    // For now, approximate using sphere bounding
    Sphere bounding_sphere(obb.center, obb.half_sizes.length());
    return ray_sphere_intersection(ray, bounding_sphere);
}

// Point-triangle distance
DistanceResult GeometryQueries::point_triangle_distance(
    const Point3D& point, const Triangle& triangle) {

    Point3D closest_point = closest_point_on_triangle(point, triangle);
    double distance = point.distance_to(closest_point);

    return DistanceResult(distance, point, closest_point, distance < 1e-10);
}

// Point-mesh distance
DistanceResult GeometryQueries::point_mesh_distance(
    const Point3D& point, const Mesh& mesh, const void* spatial_index) {

    DistanceResult result;
    result.distance = std::numeric_limits<double>::max();

    if (mesh.triangles.empty()) {
        return result;
    }

    // Use spatial index if available
    if (spatial_index) {
        // This would interface with the BVH system
        // For now, fall back to brute force
    }

    // Brute force distance calculation
    for (const auto& triangle : mesh.triangles) {
        DistanceResult tri_result = point_triangle_distance(point, triangle);
        if (tri_result.distance < result.distance) {
            result = tri_result;
        }
    }

    return result;
}

// Line segment-triangle intersection
bool GeometryQueries::line_segment_triangle_intersection(
    const Point3D& start, const Point3D& end, const Triangle& triangle) {

    Vector3D direction = (end - start).normalized();
    Ray ray(start, direction);

    RayTriangleIntersection intersection = ray_triangle_intersection(ray, triangle);

    if (!intersection.intersects) {
        return false;
    }

    // Check if intersection is within line segment bounds
    double segment_length = start.distance_to(end);
    return intersection.distance <= segment_length;
}

// Triangle-triangle intersection (simplified)
bool GeometryQueries::triangle_triangle_intersection(
    const Triangle& tri1, const Triangle& tri2) {

    // Check if any vertex of tri1 is inside tri2
    for (const auto& vertex : tri1.vertices) {
        if (point_in_triangle(vertex, tri2)) {
            return true;
        }
    }

    // Check if any vertex of tri2 is inside tri1
    for (const auto& vertex : tri2.vertices) {
        if (point_in_triangle(vertex, tri1)) {
            return true;
        }
    }

    // Check edge intersections
    for (int i = 0; i < 3; ++i) {
        Point3D edge1_start = tri1.vertices[i];
        Point3D edge1_end = tri1.vertices[(i + 1) % 3];

        for (int j = 0; j < 3; ++j) {
            Point3D edge2_start = tri2.vertices[j];
            Point3D edge2_end = tri2.vertices[(j + 1) % 3];

            if (line_segment_triangle_intersection(edge1_start, edge1_end, tri2) ||
                line_segment_triangle_intersection(edge2_start, edge2_end, tri1)) {
                return true;
            }
        }
    }

    return false;
}

// Sphere-mesh intersection
bool GeometryQueries::sphere_mesh_intersection(
    const Sphere& sphere, const Mesh& mesh, const void* spatial_index) {

    if (mesh.triangles.empty()) {
        return false;
    }

    // Quick check against mesh bounding box
    const BoundingBox& bbox = mesh.get_bounding_box();
    if (bbox.is_valid && !sphere_intersects_aabb(sphere, bbox)) {
        return false;
    }

    // Use spatial index if available
    if (spatial_index) {
        // This would interface with the BVH system
        // For now, fall back to brute force
    }

    // Check each triangle
    for (const auto& triangle : mesh.triangles) {
        DistanceResult dist = point_triangle_distance(sphere.center, triangle);
        if (dist.distance <= sphere.radius) {
            return true;
        }
    }

    return false;
}

// Proximity detection for vertices
ProximityResult GeometryQueries::find_proximal_vertices(
    const Point3D& point, const Mesh& mesh, double max_distance,
    const void* spatial_index) {

    ProximityResult result;
    result.query_point = point;
    result.min_distance = std::numeric_limits<double>::max();

    if (mesh.triangles.empty()) {
        return result;
    }

    // Check all vertices in the mesh
    for (const auto& triangle : mesh.triangles) {
        for (const auto& vertex : triangle.vertices) {
            double distance = point.distance_to(vertex);
            if (distance <= max_distance) {
                result.nearby_points.push_back(vertex);
                result.min_distance = std::min(result.min_distance, distance);
                result.in_proximity = true;
            }
        }
    }

    return result;
}

// Proximity detection for triangles
ProximityResult GeometryQueries::find_proximal_triangles(
    const Point3D& point, const Mesh& mesh, double max_distance,
    const void* spatial_index) {

    ProximityResult result;
    result.query_point = point;
    result.min_distance = std::numeric_limits<double>::max();

    if (mesh.triangles.empty()) {
        return result;
    }

    // Check each triangle
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        DistanceResult dist = point_triangle_distance(point, mesh.triangles[i]);
        if (dist.distance <= max_distance) {
            result.nearby_triangle_indices.push_back(i);
            result.min_distance = std::min(result.min_distance, dist.distance);
            result.in_proximity = true;
            result.closest_point_on_mesh = dist.closest_point2;
        }
    }

    return result;
}

// Point inside mesh test (ray casting algorithm)
bool GeometryQueries::point_inside_mesh(
    const Point3D& point, const Mesh& mesh, const void* spatial_index) {

    // Cast a ray in +X direction and count intersections
    Ray ray(point, Vector3D(1.0, 0.0, 0.0));
    RayMeshIntersection intersection = ray_mesh_intersection(ray, mesh, spatial_index);

    // Odd number of intersections = inside, even = outside
    return (intersection.all_intersections.size() % 2) == 1;
}

// Calculate mesh volume using divergence theorem
double GeometryQueries::calculate_mesh_volume(const Mesh& mesh) {
    double volume = 0.0;

    for (const auto& triangle : mesh.triangles) {
        const Point3D& v0 = triangle.vertices[0];
        const Point3D& v1 = triangle.vertices[1];
        const Point3D& v2 = triangle.vertices[2];

        // Volume contribution of this triangle
        double vol_contribution = v0.dot(v1.cross(v2)) / 6.0;
        volume += vol_contribution;
    }

    return std::abs(volume);
}

// Calculate mesh surface area
double GeometryQueries::calculate_mesh_surface_area(const Mesh& mesh) {
    double surface_area = 0.0;

    for (const auto& triangle : mesh.triangles) {
        surface_area += triangle.area();
    }

    return surface_area;
}

// Calculate mesh center of mass
Point3D GeometryQueries::calculate_mesh_center_of_mass(const Mesh& mesh) {
    Point3D center(0.0, 0.0, 0.0);
    double total_volume = 0.0;

    for (const auto& triangle : mesh.triangles) {
        const Point3D& v0 = triangle.vertices[0];
        const Point3D& v1 = triangle.vertices[1];
        const Point3D& v2 = triangle.vertices[2];

        double vol_contribution = std::abs(v0.dot(v1.cross(v2))) / 6.0;
        Point3D centroid = triangle.centroid();

        center.x += centroid.x * vol_contribution;
        center.y += centroid.y * vol_contribution;
        center.z += centroid.z * vol_contribution;

        total_volume += vol_contribution;
    }

    if (total_volume > 1e-10) {
        center.x /= total_volume;
        center.y /= total_volume;
        center.z /= total_volume;
    }

    return center;
}

// Helper: Check if point is inside triangle
bool GeometryQueries::point_in_triangle(const Point3D& point, const Triangle& triangle) {
    // Project point onto triangle plane
    Plane plane(triangle.vertices[0], triangle.normal);
    Point3D projected = plane.project(point);

    // Use barycentric coordinates
    Vector3D v0 = triangle.vertices[1] - triangle.vertices[0];
    Vector3D v1 = triangle.vertices[2] - triangle.vertices[0];
    Vector3D v2 = projected - triangle.vertices[0];

    double d00 = v0.dot(v0);
    double d01 = v0.dot(v1);
    double d11 = v1.dot(v1);
    double d20 = v2.dot(v0);
    double d21 = v2.dot(v1);

    double denom = d00 * d11 - d01 * d01;
    if (std::abs(denom) < 1e-10) {
        return false;
    }

    double v = (d11 * d20 - d01 * d21) / denom;
    double w = (d00 * d21 - d01 * d20) / denom;
    double u = 1.0 - v - w;

    return (v >= 0.0 && w >= 0.0 && u >= 0.0);
}

// Helper: Find closest point on triangle
Point3D GeometryQueries::closest_point_on_triangle(const Point3D& point, const Triangle& triangle) {
    // Project point onto triangle plane
    Plane plane(triangle.vertices[0], triangle.normal);
    Point3D projected = plane.project(point);

    if (point_in_triangle(projected, triangle)) {
        return projected;
    }

    // Find closest point on edges
    Point3D closest = triangle.vertices[0];
    double min_distance = point.distance_to(closest);

    for (int i = 0; i < 3; ++i) {
        Point3D edge_start = triangle.vertices[i];
        Point3D edge_end = triangle.vertices[(i + 1) % 3];

        Vector3D edge = edge_end - edge_start;
        double edge_length = edge.length();
        if (edge_length < 1e-10) {
            continue;
        }

        Vector3D edge_dir = edge.normalized();
        double t = (point - edge_start).dot(edge_dir);
        t = std::max(0.0, std::min(edge_length, t));

        Point3D edge_point = edge_start + edge_dir * t;
        double distance = point.distance_to(edge_point);

        if (distance < min_distance) {
            min_distance = distance;
            closest = edge_point;
        }
    }

    return closest;
}

// Helper: Calculate triangle normal
Vector3D GeometryQueries::calculate_triangle_normal(const Triangle& triangle) {
    Vector3D edge1 = triangle.vertices[1] - triangle.vertices[0];
    Vector3D edge2 = triangle.vertices[2] - triangle.vertices[0];
    return edge1.cross(edge2).normalized();
}

// Helper: Ray-AABB intersection test
bool GeometryQueries::ray_intersects_aabb(const Ray& ray, const BoundingBox& bbox) {
    auto intersections = ray_aabb_intersection(ray, bbox);
    return !intersections.empty();
}

// Helper: Sphere-AABB intersection test
bool GeometryQueries::sphere_intersects_aabb(const Sphere& sphere, const BoundingBox& bbox) {
    if (!bbox.is_valid) {
        return false;
    }

    // Find closest point on AABB to sphere center
    Point3D closest;
    closest.x = std::max(bbox.min_point.x, std::min(bbox.max_point.x, sphere.center.x));
    closest.y = std::max(bbox.min_point.y, std::min(bbox.max_point.y, sphere.center.y));
    closest.z = std::max(bbox.min_point.z, std::min(bbox.max_point.z, sphere.center.z));

    double distance = sphere.center.distance_to(closest);
    return distance <= sphere.radius;
}

// Helper: AABB-AABB intersection test
bool GeometryQueries::aabb_intersects_aabb(const BoundingBox& a, const BoundingBox& b) {
    if (!a.is_valid || !b.is_valid) {
        return false;
    }

    return (a.min_point.x <= b.max_point.x && a.max_point.x >= b.min_point.x) &&
           (a.min_point.y <= b.max_point.y && a.max_point.y >= b.min_point.y) &&
           (a.min_point.z <= b.max_point.z && a.max_point.z >= b.min_point.z);
}

// Helper: Signed distance to plane
double GeometryQueries::signed_distance_to_plane(const Point3D& point, const Plane& plane) {
    return (point - plane.point).dot(plane.normal);
}

// Helper: Segment-plane intersection
bool GeometryQueries::segment_intersects_plane(
    const Point3D& start, const Point3D& end, const Plane& plane, Point3D& intersection) {

    double d1 = signed_distance_to_plane(start, plane);
    double d2 = signed_distance_to_plane(end, plane);

    // Check if segment crosses plane
    if (d1 * d2 > 0) {
        return false; // Both points on same side of plane
    }

    if (std::abs(d1) < 1e-10) {
        intersection = start;
        return true;
    }

    if (std::abs(d2) < 1e-10) {
        intersection = end;
        return true;
    }

    // Calculate intersection point
    double t = d1 / (d1 - d2);
    intersection = start + (end - start) * t;
    return true;
}

// OBB from AABB and transformation
OBB OBB::from_aabb(const BoundingBox& aabb, const Matrix3x3& rotation) {
    if (!aabb.is_valid) {
        return OBB();
    }

    Point3D center = aabb.center();
    Vector3D half_sizes = aabb.size() * 0.5;

    return OBB(center,
              Vector3D(rotation.m[0][0], rotation.m[0][1], rotation.m[0][2]),
              Vector3D(rotation.m[1][0], rotation.m[1][1], rotation.m[1][2]),
              Vector3D(rotation.m[2][0], rotation.m[2][1], rotation.m[2][2]),
              half_sizes);
}

// Check if point is inside OBB
bool OBB::contains(const Point3D& p) const {
    Vector3D local = p - center;
    double x = local.dot(axes[0]);
    double y = local.dot(axes[1]);
    double z = local.dot(axes[2]);

    return std::abs(x) <= half_sizes.x &&
           std::abs(y) <= half_sizes.y &&
           std::abs(z) <= half_sizes.z;
}

// Check if OBB intersects with another OBB (simplified using separating axis theorem)
bool OBB::intersects(const OBB& other) const {
    // This is a simplified version - full implementation would use separating axis theorem
    // For now, use sphere approximation
    Sphere sphere1(center, half_sizes.length());
    Sphere sphere2(other.center, other.half_sizes.length());
    return sphere1.intersects(sphere2);
}

// Check if OBB intersects with sphere
bool OBB::intersects(const Sphere& sphere) const {
    // Find closest point on OBB to sphere center
    Vector3D local = sphere.center - center;
    double x = std::max(-half_sizes.x, std::min(half_sizes.x, local.dot(axes[0])));
    double y = std::max(-half_sizes.y, std::min(half_sizes.y, local.dot(axes[1])));
    double z = std::max(-half_sizes.z, std::min(half_sizes.z, local.dot(axes[2])));

    Point3D closest = center + axes[0] * x + axes[1] * y + axes[2] * z;
    double distance = sphere.center.distance_to(closest);

    return distance <= sphere.radius;
}

} // namespace geometry
} // namespace turbo_snail