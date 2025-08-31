#pragma once

#include <vector>
#include <array>
#include <memory>
#include <cmath>

namespace mako {
namespace geometry {

// Basic 3D point
struct Point3D {
    double x, y, z;
    
    Point3D() : x(0), y(0), z(0) {}
    Point3D(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}
    
    Point3D operator+(const Point3D& other) const {
        return Point3D(x + other.x, y + other.y, z + other.z);
    }
    
    Point3D operator-(const Point3D& other) const {
        return Point3D(x - other.x, y - other.y, z - other.z);
    }
    
    Point3D operator*(double scalar) const {
        return Point3D(x * scalar, y * scalar, z * scalar);
    }
    
    double distance_to(const Point3D& other) const {
        double dx = x - other.x;
        double dy = y - other.y;
        double dz = z - other.z;
        return std::sqrt(dx*dx + dy*dy + dz*dz);
    }
    
    double length() const {
        return std::sqrt(x*x + y*y + z*z);
    }
    
    Point3D normalized() const {
        double len = length();
        if (len == 0) return Point3D(0, 0, 0);
        return Point3D(x/len, y/len, z/len);
    }
};

// 2D point for layer processing
struct Point2D {
    double x, y;
    
    Point2D() : x(0), y(0) {}
    Point2D(double x_, double y_) : x(x_), y(y_) {}
    
    Point2D operator+(const Point2D& other) const {
        return Point2D(x + other.x, y + other.y);
    }
    
    Point2D operator-(const Point2D& other) const {
        return Point2D(x - other.x, y - other.y);
    }
    
    double distance_to(const Point2D& other) const {
        double dx = x - other.x;
        double dy = y - other.y;
        return std::sqrt(dx*dx + dy*dy);
    }
};

// Triangle representation
struct Triangle {
    std::array<Point3D, 3> vertices;
    Point3D normal;
    
    Triangle() = default;
    Triangle(const Point3D& v0, const Point3D& v1, const Point3D& v2) 
        : vertices{v0, v1, v2} {
        calculate_normal();
    }
    
    void calculate_normal() {
        Point3D edge1 = vertices[1] - vertices[0];
        Point3D edge2 = vertices[2] - vertices[0];
        
        // Cross product
        normal.x = edge1.y * edge2.z - edge1.z * edge2.y;
        normal.y = edge1.z * edge2.x - edge1.x * edge2.z;
        normal.z = edge1.x * edge2.y - edge1.y * edge2.x;
        normal = normal.normalized();
    }
    
    Point3D centroid() const {
        return Point3D(
            (vertices[0].x + vertices[1].x + vertices[2].x) / 3.0,
            (vertices[0].y + vertices[1].y + vertices[2].y) / 3.0,
            (vertices[0].z + vertices[1].z + vertices[2].z) / 3.0
        );
    }
};

// Mesh representation
class Mesh {
public:
    std::vector<Triangle> triangles;
    
    // Bounding box
    struct BoundingBox {
        Point3D min_point, max_point;
        bool is_valid = false;
        
        Point3D size() const {
            return max_point - min_point;
        }
        
        Point3D center() const {
            return Point3D(
                (min_point.x + max_point.x) / 2.0,
                (min_point.y + max_point.y) / 2.0,
                (min_point.z + max_point.z) / 2.0
            );
        }
    };
    
    BoundingBox get_bounding_box() const;
    size_t triangle_count() const { return triangles.size(); }
    bool is_empty() const { return triangles.empty(); }
    
    // Transform mesh
    void translate(const Point3D& offset);
    void scale(double factor);
    void rotate_z(double angle_radians);
};

// Polygon for 2D operations
using Polygon = std::vector<Point2D>;
using Polygons = std::vector<Polygon>;

// Layer representation
struct Layer {
    double z_height;
    Polygons perimeters;
    Polygons infill_areas;
    Polygons support_areas;
    
    Layer(double z) : z_height(z) {}
};

using Layers = std::vector<Layer>;

// Print path segment
struct PathSegment {
    Point2D start, end;
    double width;
    double speed;
    bool is_travel_move;
    
    PathSegment(const Point2D& s, const Point2D& e, double w = 0.4, double sp = 60.0)
        : start(s), end(e), width(w), speed(sp), is_travel_move(false) {}
};

using ToolPath = std::vector<PathSegment>;

// Triangle mesh representation (compatible with existing codebase)
struct TriangleMesh {
    std::vector<Point3D> vertices;
    std::vector<Triangle> triangles;
    
    bool is_empty() const { return triangles.empty(); }
    size_t triangle_count() const { return triangles.size(); }
    size_t vertex_count() const { return vertices.size(); }
};

} // namespace geometry
} // namespace mako