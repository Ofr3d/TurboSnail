#pragma once

#include "types.hpp"
#include <vector>

// MINIMAL MESH CONTAINER - Just essential data, no behavior
namespace turbo_snail {

struct Mesh {
    std::vector<Triangle> triangles;
    BoundingBox bounds;
    
    // LOGICAL: Only essential operations
    size_t triangle_count() const { return triangles.size(); }
    bool empty() const { return triangles.empty(); }
    
    void calculate_bounds() {
        if (triangles.empty()) {
            bounds.is_valid = false;
            return;
        }
        
        bounds.min_point = bounds.max_point = triangles[0].v1;
        for (const auto& tri : triangles) {
            update_bounds_with_point(tri.v1);
            update_bounds_with_point(tri.v2);
            update_bounds_with_point(tri.v3);
        }
        bounds.is_valid = true;
    }
    
private:
    void update_bounds_with_point(const Point3D& p) {
        if (p.x < bounds.min_point.x) bounds.min_point.x = p.x;
        if (p.y < bounds.min_point.y) bounds.min_point.y = p.y;
        if (p.z < bounds.min_point.z) bounds.min_point.z = p.z;
        if (p.x > bounds.max_point.x) bounds.max_point.x = p.x;
        if (p.y > bounds.max_point.y) bounds.max_point.y = p.y;
        if (p.z > bounds.max_point.z) bounds.max_point.z = p.z;
    }
};

} // namespace turbo_snail