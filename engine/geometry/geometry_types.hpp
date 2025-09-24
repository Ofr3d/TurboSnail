#pragma once

#include <vector>
#include <array>
#include <memory>
#include <cmath>
#include <stdexcept>

namespace turbo_snail {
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
    
    Point3D operator/(double scalar) const {
        if (std::abs(scalar) < 1e-15) {
            throw std::runtime_error("Division by zero in Point3D operator/");
        }
        return Point3D(x / scalar, y / scalar, z / scalar);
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
        if (len < 1e-15) return Point3D(0, 0, 0);
        return Point3D(x/len, y/len, z/len);
    }
    
    // Cross product
    Point3D cross(const Point3D& other) const {
        return Point3D(
            y * other.z - z * other.y,
            z * other.x - x * other.z,
            x * other.y - y * other.x
        );
    }
    
    // Dot product
    double dot(const Point3D& other) const {
        return x * other.x + y * other.y + z * other.z;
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
    
    Point2D operator*(double scalar) const {
        return Point2D(x * scalar, y * scalar);
    }
    
    Point2D operator/(double scalar) const {
        if (std::abs(scalar) < 1e-15) {
            throw std::runtime_error("Division by zero in Point2D operator/");
        }
        return Point2D(x / scalar, y / scalar);
    }
    
    double distance_to(const Point2D& other) const {
        double dx = x - other.x;
        double dy = y - other.y;
        return std::sqrt(dx*dx + dy*dy);
    }
    
    double length() const {
        return std::sqrt(x*x + y*y);
    }
    
    double length_squared() const {
        return x*x + y*y;
    }
    
    Point2D normalized() const {
        double len = length();
        if (len < 1e-10) return Point2D(0, 0);
        return Point2D(x / len, y / len);
    }
    
    double dot(const Point2D& other) const {
        return x * other.x + y * other.y;
    }
    
    // Comparison operators for map/set usage
    bool operator<(const Point2D& other) const {
        if (x < other.x - 1e-10) return true;
        if (x > other.x + 1e-10) return false;
        return y < other.y - 1e-10;
    }
    
    bool operator==(const Point2D& other) const {
        return std::abs(x - other.x) < 1e-10 && std::abs(y - other.y) < 1e-10;
    }
};

// Vector2D typedef for compatibility with Pro-tier adaptive infill
using Vector2D = Point2D;

// Vector3D typedef for spatial indexing and mathematical operations
using Vector3D = Point3D;

// 3x3 Matrix for transformations
struct Matrix3x3 {
    std::array<std::array<double, 3>, 3> m;
    
    Matrix3x3() {
        // Identity matrix
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                m[i][j] = (i == j) ? 1.0 : 0.0;
            }
        }
    }
    
    static Matrix3x3 identity() {
        return Matrix3x3();
    }
    
    static Matrix3x3 rotation_x(double angle) {
        Matrix3x3 result;
        double c = std::cos(angle);
        double s = std::sin(angle);
        result.m[1][1] = c; result.m[1][2] = -s;
        result.m[2][1] = s; result.m[2][2] = c;
        return result;
    }
    
    static Matrix3x3 rotation_y(double angle) {
        Matrix3x3 result;
        double c = std::cos(angle);
        double s = std::sin(angle);
        result.m[0][0] = c;  result.m[0][2] = s;
        result.m[2][0] = -s; result.m[2][2] = c;
        return result;
    }
    
    static Matrix3x3 rotation_z(double angle) {
        Matrix3x3 result;
        double c = std::cos(angle);
        double s = std::sin(angle);
        result.m[0][0] = c; result.m[0][1] = -s;
        result.m[1][0] = s; result.m[1][1] = c;
        return result;
    }
    
    static Matrix3x3 rotation_around_axis(const Point3D& axis, double angle) {
        // Simplified for now - proper Rodrigues' formula would go here
        return rotation_z(angle);
    }
    
    // Matrix multiplication operator
    Matrix3x3 operator*(const Matrix3x3& other) const {
        Matrix3x3 result;
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                result.m[i][j] = 0;
                for (int k = 0; k < 3; ++k) {
                    result.m[i][j] += m[i][k] * other.m[k][j];
                }
            }
        }
        return result;
    }
};

// Triangle representation
struct Triangle {
    std::array<Point3D, 3> vertices;
    Point3D normal;
    
    // Alternative constructor interface for compatibility  
    Point3D v1, v2, v3;
    
    Triangle() = default;
    Triangle(const Point3D& v0, const Point3D& v1, const Point3D& v2) 
        : vertices{v0, v1, v2}, v1(v0), v2(v1), v3(v2) {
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
    
    Point3D get_normal() const {
        return normal;
    }
    
    double area() const {
        Point3D edge1 = vertices[1] - vertices[0];
        Point3D edge2 = vertices[2] - vertices[0];
        // |a × b| / 2
        Point3D cross;
        cross.x = edge1.y * edge2.z - edge1.z * edge2.y;
        cross.y = edge1.z * edge2.x - edge1.x * edge2.z;
        cross.z = edge1.x * edge2.y - edge1.y * edge2.x;
        return cross.length() * 0.5;
    }
    
    Point3D centroid() const {
        return Point3D(
            (vertices[0].x + vertices[1].x + vertices[2].x) / 3.0,
            (vertices[0].y + vertices[1].y + vertices[2].y) / 3.0,
            (vertices[0].z + vertices[1].z + vertices[2].z) / 3.0
        );
    }
};

// Standalone bounding box structure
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
    size_t triangle_count() const { return triangles.size(); }
    bool is_empty() const { return triangles.empty(); }
    
    // Transform mesh
    void translate(const Point3D& offset);
    void scale(double factor);
    void rotate_z(double angle_radians);
    void apply_transformation(const Matrix3x3& transform);
    
    // Additional methods needed by turbo_snail
    double get_surface_area() const;
    std::vector<Point3D> vertices; // For compatibility

    // Methods for 3D viewer compatibility
    void calculate_normals() {
        for (auto& triangle : triangles) {
            triangle.calculate_normal();
        }
    }

    void calculate_bounding_box() {
        if (triangles.empty()) {
            bounding_box_.is_valid = false;
            return;
        }

        bounding_box_.min_point = triangles[0].vertices[0];
        bounding_box_.max_point = triangles[0].vertices[0];
        bounding_box_.is_valid = true;

        for (const auto& triangle : triangles) {
            for (const auto& vertex : triangle.vertices) {
                bounding_box_.min_point.x = std::min(bounding_box_.min_point.x, vertex.x);
                bounding_box_.min_point.y = std::min(bounding_box_.min_point.y, vertex.y);
                bounding_box_.min_point.z = std::min(bounding_box_.min_point.z, vertex.z);
                bounding_box_.max_point.x = std::max(bounding_box_.max_point.x, vertex.x);
                bounding_box_.max_point.y = std::max(bounding_box_.max_point.y, vertex.y);
                bounding_box_.max_point.z = std::max(bounding_box_.max_point.z, vertex.z);
            }
        }
    }

    const BoundingBox& get_bounding_box() const {
        return bounding_box_;
    }

private:
    BoundingBox bounding_box_;
};

// 2D Line segment for slicing operations
struct LineSegment2D {
    Point2D start, end;
    
    LineSegment2D() = default;
    LineSegment2D(const Point2D& s, const Point2D& e) : start(s), end(e) {}
    
    double length() const {
        return start.distance_to(end);
    }
    
    Point2D midpoint() const {
        return Point2D((start.x + end.x) * 0.5, (start.y + end.y) * 0.5);
    }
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

// ToolPath types for slicing
enum class ToolPathType {
    PERIMETER,
    INFILL,
    SUPPORT,
    TRAVEL,
    CUSTOM,
    SPIRAL
};

// Enhanced ToolPath structure
struct ToolPath {
    std::vector<Point2D> points;
    ToolPathType type = ToolPathType::PERIMETER;
    double speed = 50.0;
    double width = 0.4;
    double layer_height = 0.2;
    int layer_index = 0;

    ToolPath() = default;
    ToolPath(ToolPathType t, double s = 50.0, double w = 0.4) : type(t), speed(s), width(w) {}
};

// Triangle mesh representation (compatible with existing codebase)
struct TriangleMesh {
    std::vector<Point3D> vertices;
    std::vector<Triangle> triangles;

    bool is_empty() const { return triangles.empty(); }
    size_t triangle_count() const { return triangles.size(); }
    size_t vertex_count() const { return vertices.size(); }
};

// Slice intersection result structure
struct SliceIntersectionResult {
    std::vector<Polygon> extracted_contours;
    double z_height = 0.0;
    bool success = false;

    SliceIntersectionResult() = default;
    SliceIntersectionResult(const std::vector<Polygon>& contours, double z)
        : extracted_contours(contours), z_height(z), success(true) {}
};

// Intersection parameters structure
struct IntersectionParameters {
    double z_height = 0.0;
    bool use_spatial_acceleration = false;
    bool parallel_processing = false;
    int max_threads = 1;
    double tolerance = 1e-6;
};

// Layer toolpath structure
struct LayerToolpath {
    std::vector<ToolPathSegment> segments;
    double z_height = 0.0;
    double layer_height = 0.2;
    int layer_index = 0;

    LayerToolpath() = default;
    LayerToolpath(double z, double height, int index)
        : z_height(z), layer_height(height), layer_index(index) {}
};

// Toolpath segment structure
struct ToolPathSegment {
    Point2D start, end;
    ToolPathType type = ToolPathType::PERIMETER;
    double width = 0.4;
    double height = 0.2;
    double speed = 50.0;
    int layer_index = 0;

    ToolPathSegment() = default;
    ToolPathSegment(const Point2D& s, const Point2D& e, ToolPathType t, double w, double h, double sp)
        : start(s), end(e), type(t), width(w), height(h), speed(sp) {}
};

} // namespace geometry
} // namespace turbo_snail