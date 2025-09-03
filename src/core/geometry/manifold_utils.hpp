#pragma once

#include "geometry_types.hpp"

namespace turbo_snail::geometry {

// Manifold operations utility class
class ManifoldUtils {
public:
    // Boolean operations
    static Mesh union_meshes(const Mesh& mesh_a, const Mesh& mesh_b);
    static Mesh difference_meshes(const Mesh& mesh_a, const Mesh& mesh_b);
    static Mesh intersection_meshes(const Mesh& mesh_a, const Mesh& mesh_b);
    
    // Mesh repair operations
    static bool make_manifold(Mesh& mesh);
    static bool close_holes(Mesh& mesh);
    static bool remove_self_intersections(Mesh& mesh);
    
    // Mesh validation
    static bool is_manifold(const Mesh& mesh);
    static bool is_orientable(const Mesh& mesh);
    static bool has_boundary(const Mesh& mesh);
    
private:
    // Helper functions
    static bool triangles_intersect_basic(const Triangle& tri1, const Triangle& tri2);
    static bool triangles_are_identical(const Triangle& tri1, const Triangle& tri2, double epsilon);
    static bool is_degenerate_triangle(const Triangle& tri, double epsilon);
    static std::string create_edge_key(const Point3D& v1, const Point3D& v2);
    
    // TODO: Integrate with Manifold library for robust operations
};

} // namespace turbo_snail::geometry