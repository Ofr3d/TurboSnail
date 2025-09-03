#include "geometry_types.hpp"
#include <algorithm>
#include <limits>
#include <cmath>
#include <iterator>
#include <type_traits>

namespace turbo_snail {
namespace geometry {

Mesh::BoundingBox Mesh::get_bounding_box() const {
    BoundingBox bbox;
    
    if (triangles.empty()) {
        bbox.is_valid = false;
        return bbox;
    }
    
    // Initialize with first vertex
    const Point3D& first_vertex = triangles[0].vertices[0];
    bbox.min_point = first_vertex;
    bbox.max_point = first_vertex;
    
    // Find min/max for all vertices
    for (const auto& triangle : triangles) {
        for (const auto& vertex : triangle.vertices) {
            bbox.min_point.x = std::min(bbox.min_point.x, vertex.x);
            bbox.min_point.y = std::min(bbox.min_point.y, vertex.y);
            bbox.min_point.z = std::min(bbox.min_point.z, vertex.z);
            
            bbox.max_point.x = std::max(bbox.max_point.x, vertex.x);
            bbox.max_point.y = std::max(bbox.max_point.y, vertex.y);
            bbox.max_point.z = std::max(bbox.max_point.z, vertex.z);
        }
    }
    
    bbox.is_valid = true;
    return bbox;
}

void Mesh::translate(const Point3D& offset) {
    for (auto& triangle : triangles) {
        for (auto& vertex : triangle.vertices) {
            vertex = vertex + offset;
        }
    }
}

void Mesh::scale(double factor) {
    for (auto& triangle : triangles) {
        for (auto& vertex : triangle.vertices) {
            vertex = vertex * factor;
        }
        // Recalculate normal after scaling
        triangle.calculate_normal();
    }
}

void Mesh::rotate_z(double angle_radians) {
    double cos_a = std::cos(angle_radians);
    double sin_a = std::sin(angle_radians);
    
    for (auto& triangle : triangles) {
        for (auto& vertex : triangle.vertices) {
            double new_x = vertex.x * cos_a - vertex.y * sin_a;
            double new_y = vertex.x * sin_a + vertex.y * cos_a;
            vertex.x = new_x;
            vertex.y = new_y;
        }
        // Update compatibility interface
        triangle.v1 = triangle.vertices[0];
        triangle.v2 = triangle.vertices[1];
        triangle.v3 = triangle.vertices[2];
        // Recalculate normal after rotation
        triangle.calculate_normal();
    }
}

double Mesh::get_surface_area() const {
    double total_area = 0.0;
    
    for (const auto& triangle : triangles) {
        total_area += triangle.area();
    }
    
    return total_area;
}

void Mesh::apply_transformation(const Matrix3x3& transform) {
    for (auto& triangle : triangles) {
        for (auto& vertex : triangle.vertices) {
            // Apply transformation matrix to vertex
            double new_x = transform.m[0][0] * vertex.x + transform.m[0][1] * vertex.y + transform.m[0][2] * vertex.z;
            double new_y = transform.m[1][0] * vertex.x + transform.m[1][1] * vertex.y + transform.m[1][2] * vertex.z;
            double new_z = transform.m[2][0] * vertex.x + transform.m[2][1] * vertex.y + transform.m[2][2] * vertex.z;
            
            vertex.x = new_x;
            vertex.y = new_y;
            vertex.z = new_z;
        }
        // Update compatibility interface
        triangle.v1 = triangle.vertices[0];
        triangle.v2 = triangle.vertices[1];
        triangle.v3 = triangle.vertices[2];
        triangle.calculate_normal();
    }
}

} // namespace geometry
} // namespace turbo_snail