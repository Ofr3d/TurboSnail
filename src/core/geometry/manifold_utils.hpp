#pragma once

#include "geometry_types.hpp"

namespace mako::geometry {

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
    // TODO: Integrate with Manifold library for robust operations
};

} // namespace mako::geometry