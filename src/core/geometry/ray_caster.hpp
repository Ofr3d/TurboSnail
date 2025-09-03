#pragma once

#include "geometry_types.hpp"
#include <vector>

namespace turbo_snail::geometry {

// Ray for casting operations
struct Ray {
    Point3D origin;
    Point3D direction;
    
    Ray(const Point3D& o, const Point3D& d) : origin(o), direction(d.normalized()) {}
};

// Ray-triangle intersection result
struct RayIntersection {
    bool hit = false;
    double distance = 0.0;
    Point3D hit_point;
    size_t triangle_index = 0;
};

// Ray caster for visibility and overhang analysis
class RayCaster {
public:
    // Build acceleration structure from mesh
    void build_from_mesh(const Mesh& mesh);
    
    // Cast single ray
    RayIntersection cast_ray(const Ray& ray) const;
    
    // Cast multiple rays in hemisphere (for overhang detection)
    std::vector<RayIntersection> cast_hemisphere_rays(const Point3D& origin, 
                                                     const Point3D& normal, 
                                                     int ray_count = 16) const;
    
    // Visibility queries
    bool is_point_visible_from_direction(const Point3D& point, const Point3D& direction) const;
    double calculate_visibility_score(const Point3D& point, const Point3D& normal) const;
    
    // Overhang detection
    bool is_overhang_point(const Point3D& point, const Point3D& normal, double angle_threshold = 45.0) const;
    
private:
    std::vector<Triangle> triangles_;
    
    // BVH acceleration structure
    struct BVHNode {
        Mesh::BoundingBox bbox;
        bool is_leaf = false;
        size_t first_triangle = 0;
        size_t triangle_count = 0;
    };
    
    struct BVHTriangleInfo {
        size_t triangle_index;
        Mesh::BoundingBox bbox;
        Point3D centroid;
    };
    
    std::vector<BVHNode> bvh_nodes_;
    std::vector<size_t> bvh_triangles_;
    
    // BVH construction and traversal
    void build_bvh();
    void build_bvh_recursive(std::vector<BVHTriangleInfo>& triangles, size_t start, size_t end, BVHNode& node);
    
    RayIntersection intersect_triangle(const Ray& ray, const Triangle& triangle, size_t triangle_index) const;
};