/**
 * @file geometry_queries.hpp
 * @brief Advanced geometry queries and intersection algorithms for TurboSnail
 *
 * This module provides high-performance geometric intersection algorithms
 * essential for 3D slicing, collision detection, and spatial analysis.
 */

#pragma once

#include "geometry_types.hpp"
#include <vector>
#include <optional>
#include <variant>
#include <limits>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Ray representation for intersection testing
 */
struct Ray {
    Point3D origin;
    Vector3D direction;

    Ray() = default;
    Ray(const Point3D& origin, const Vector3D& direction)
        : origin(origin), direction(direction.normalized()) {}

    Point3D point_at(double t) const {
        return origin + direction * t;
    }
};

/**
 * @brief Ray-triangle intersection result
 */
struct RayTriangleIntersection {
    bool intersects = false;
    double distance = std::numeric_limits<double>::max();
    Point3D intersection_point;
    Vector3D normal;
    double u = 0.0;  // Barycentric coordinate u
    double v = 0.0;  // Barycentric coordinate v
    size_t triangle_index = 0;

    RayTriangleIntersection() = default;
    RayTriangleIntersection(bool hit, double dist, const Point3D& point,
                          const Vector3D& norm, double u_coord, double v_coord, size_t index)
        : intersects(hit), distance(dist), intersection_point(point), normal(norm),
          u(u_coord), v(v_coord), triangle_index(index) {}
};

/**
 * @brief Ray-mesh intersection result
 */
struct RayMeshIntersection {
    bool intersects = false;
    double closest_distance = std::numeric_limits<double>::max();
    Point3D closest_point;
    Vector3D closest_normal;
    size_t closest_triangle_index = 0;
    std::vector<RayTriangleIntersection> all_intersections;

    RayMeshIntersection() = default;
};

/**
 * @brief Plane representation
 */
struct Plane {
    Point3D point;
    Vector3D normal;

    Plane() = default;
    Plane(const Point3D& p, const Vector3D& n) : point(p), normal(n.normalized()) {}

    // Create plane from three points
    static Plane from_points(const Point3D& p1, const Point3D& p2, const Point3D& p3) {
        Vector3D edge1 = p2 - p1;
        Vector3D edge2 = p3 - p1;
        Vector3D norm = edge1.cross(edge2).normalized();
        return Plane(p1, norm);
    }

    // Distance from point to plane
    double distance_to(const Point3D& p) const {
        return (p - point).dot(normal);
    }

    // Project point onto plane
    Point3D project(const Point3D& p) const {
        return p - normal * distance_to(p);
    }
};

/**
 * @brief Sphere representation
 */
struct Sphere {
    Point3D center;
    double radius;

    Sphere() = default;
    Sphere(const Point3D& c, double r) : center(c), radius(r) {}

    bool contains(const Point3D& p) const {
        return center.distance_to(p) <= radius;
    }

    bool intersects(const Sphere& other) const {
        return center.distance_to(other.center) <= (radius + other.radius);
    }
};

/**
 * @brief Oriented Bounding Box (OBB)
 */
struct OBB {
    Point3D center;
    Vector3D axes[3];  // Orthogonal axes
    Vector3D half_sizes;  // Half-extents along each axis

    OBB() = default;
    OBB(const Point3D& c, const Vector3D& axis0, const Vector3D& axis1,
        const Vector3D& axis2, const Vector3D& hs)
        : center(c), half_sizes(hs) {
        axes[0] = axis0.normalized();
        axes[1] = axis1.normalized();
        axes[2] = axis2.normalized();
    }

    // Create OBB from AABB and transformation
    static OBB from_aabb(const BoundingBox& aabb, const Matrix3x3& rotation);

    // Check if point is inside OBB
    bool contains(const Point3D& p) const;

    // Check if OBB intersects with another OBB
    bool intersects(const OBB& other) const;

    // Check if OBB intersects with sphere
    bool intersects(const Sphere& sphere) const;
};

/**
 * @brief Distance calculation results
 */
struct DistanceResult {
    double distance = std::numeric_limits<double>::max();
    Point3D closest_point1;
    Point3D closest_point2;
    bool intersects = false;

    DistanceResult() = default;
    DistanceResult(double dist, const Point3D& p1, const Point3D& p2, bool hit)
        : distance(dist), closest_point1(p1), closest_point2(p2), intersects(hit) {}
};

/**
 * @brief Proximity detection results
 */
struct ProximityResult {
    bool in_proximity = false;
    double min_distance = std::numeric_limits<double>::max();
    std::vector<size_t> nearby_triangle_indices;
    std::vector<Point3D> nearby_points;
    Point3D closest_point_on_mesh;
    Point3D query_point;

    ProximityResult() = default;
};

/**
 * @brief Advanced geometry queries for intersection and proximity detection
 */
class GeometryQueries {
public:
    /**
     * @brief Ray-triangle intersection using Möller-Trumbore algorithm
     * @param ray The ray to test
     * @param triangle The triangle to test against
     * @param cull_backface Whether to cull back-facing triangles
     * @return Intersection result
     */
    static RayTriangleIntersection ray_triangle_intersection(
        const Ray& ray, const Triangle& triangle, bool cull_backface = false);

    /**
     * @brief Ray-mesh intersection with BVH acceleration
     * @param ray The ray to test
     * @param mesh The mesh to test against
     * @param spatial_index Optional spatial index for acceleration
     * @param max_distance Maximum intersection distance
     * @return Mesh intersection result
     */
    static RayMeshIntersection ray_mesh_intersection(
        const Ray& ray, const Mesh& mesh,
        const void* spatial_index = nullptr,
        double max_distance = std::numeric_limits<double>::max());

    /**
     * @brief Ray-plane intersection
     * @param ray The ray to test
     * @param plane The plane to test against
     * @return Distance to intersection or infinity if no intersection
     */
    static std::optional<double> ray_plane_intersection(
        const Ray& ray, const Plane& plane);

    /**
     * @brief Ray-sphere intersection
     * @param ray The ray to test
     * @param sphere The sphere to test against
     * @return Intersection distances (0, 1, or 2 values)
     */
    static std::vector<double> ray_sphere_intersection(
        const Ray& ray, const Sphere& sphere);

    /**
     * @brief Ray-AABB intersection
     * @param ray The ray to test
     * @param bbox The axis-aligned bounding box
     * @return Intersection distances or empty if no intersection
     */
    static std::vector<double> ray_aabb_intersection(
        const Ray& ray, const BoundingBox& bbox);

    /**
     * @brief Ray-OBB intersection
     * @param ray The ray to test
     * @param obb The oriented bounding box
     * @return Intersection distances or empty if no intersection
     */
    static std::vector<double> ray_obb_intersection(
        const Ray& ray, const OBB& obb);

    /**
     * @brief Point-triangle distance
     * @param point The query point
     * @param triangle The triangle
     * @return Distance result with closest points
     */
    static DistanceResult point_triangle_distance(
        const Point3D& point, const Triangle& triangle);

    /**
     * @brief Point-mesh distance
     * @param point The query point
     * @param mesh The mesh
     * @param spatial_index Optional spatial index for acceleration
     * @return Distance result
     */
    static DistanceResult point_mesh_distance(
        const Point3D& point, const Mesh& mesh,
        const void* spatial_index = nullptr);

    /**
     * @line Line segment-triangle intersection
     * @param start Line segment start point
     * @param end Line segment end point
     * @param triangle The triangle
     * @return True if intersects, false otherwise
     */
    static bool line_segment_triangle_intersection(
        const Point3D& start, const Point3D& end, const Triangle& triangle);

    /**
     * @brief Triangle-triangle intersection
     * @param tri1 First triangle
     * @param tri2 Second triangle
     * @return True if triangles intersect
     */
    static bool triangle_triangle_intersection(
        const Triangle& tri1, const Triangle& tri2);

    /**
     * @brief Sphere-mesh intersection
     * @param sphere The sphere
     * @param mesh The mesh
     * @param spatial_index Optional spatial index for acceleration
     * @return True if sphere intersects mesh
     */
    static bool sphere_mesh_intersection(
        const Sphere& sphere, const Mesh& mesh,
        const void* spatial_index = nullptr);

    /**
     * @brief Proximity detection for mesh vertices
     * @param point The query point
     * @param mesh The mesh
     * @param max_distance Maximum proximity distance
     * @param spatial_index Optional spatial index for acceleration
     * @return Proximity result
     */
    static ProximityResult find_proximal_vertices(
        const Point3D& point, const Mesh& mesh, double max_distance,
        const void* spatial_index = nullptr);

    /**
     * @brief Proximity detection for mesh triangles
     * @param point The query point
     * @param mesh The mesh
     * @param max_distance Maximum proximity distance
     * @param spatial_index Optional spatial index for acceleration
     * @return Proximity result
     */
    static ProximityResult find_proximal_triangles(
        const Point3D& point, const Mesh& mesh, double max_distance,
        const void* spatial_index = nullptr);

    /**
     * @brief Check if point is inside mesh (watertight mesh required)
     * @param point The point to test
     * @param mesh The mesh (must be watertight)
     * @param spatial_index Optional spatial index for acceleration
     * @return True if point is inside mesh
     */
    static bool point_inside_mesh(
        const Point3D& point, const Mesh& mesh,
        const void* spatial_index = nullptr);

    /**
     * @brief Calculate mesh volume using divergence theorem
     * @param mesh The mesh
     * @return Mesh volume (positive for closed meshes)
     */
    static double calculate_mesh_volume(const Mesh& mesh);

    /**
     * @brief Calculate mesh surface area
     * @param mesh The mesh
     * @return Total surface area
     */
    static double calculate_mesh_surface_area(const Mesh& mesh);

    /**
     * @brief Calculate mesh center of mass
     * @param mesh The mesh
     * @return Center of mass point
     */
    static Point3D calculate_mesh_center_of_mass(const Mesh& mesh);

private:
    // Helper methods
    static bool point_in_triangle(const Point3D& point, const Triangle& triangle);
    static Point3D closest_point_on_triangle(const Point3D& point, const Triangle& triangle);
    static Vector3D calculate_triangle_normal(const Triangle& triangle);

    // Bounding volume tests
    static bool ray_intersects_aabb(const Ray& ray, const BoundingBox& bbox);
    static bool sphere_intersects_aabb(const Sphere& sphere, const BoundingBox& bbox);
    static bool aabb_intersects_aabb(const BoundingBox& a, const BoundingBox& b);

    // Internal intersection utilities
    static double signed_distance_to_plane(const Point3D& point, const Plane& plane);
    static bool segment_intersects_plane(const Point3D& start, const Point3D& end,
                                        const Plane& plane, Point3D& intersection);
};

} // namespace geometry
} // namespace turbo_snail