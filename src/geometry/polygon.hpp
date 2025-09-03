#pragma once

#include <vector>
#include <cmath>
#include <algorithm>

namespace mako {
namespace geometry {

struct Point {
    double x = 0.0;
    double y = 0.0;
    
    Point() = default;
    Point(double x_, double y_) : x(x_), y(y_) {}
};

struct SimplePolygon {
    std::vector<Point> points;
    
    double area() const {
        if (points.size() < 3) return 0.0;
        
        double area = 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            size_t j = (i + 1) % points.size();
            area += points[i].x * points[j].y;
            area -= points[j].x * points[i].y;
        }
        return std::abs(area) / 2.0;
    }
    
    double perimeter() const {
        if (points.size() < 2) return 0.0;
        
        double perimeter = 0.0;
        for (size_t i = 0; i < points.size(); ++i) {
            size_t j = (i + 1) % points.size();
            double dx = points[j].x - points[i].x;
            double dy = points[j].y - points[i].y;
            perimeter += std::sqrt(dx * dx + dy * dy);
        }
        return perimeter;
    }
    
    bool contains(const Point& point) const {
        if (points.size() < 3) return false;
        
        bool inside = false;
        for (size_t i = 0, j = points.size() - 1; i < points.size(); j = i++) {
            if (((points[i].y > point.y) != (points[j].y > point.y)) &&
                (point.x < (points[j].x - points[i].x) * (point.y - points[i].y) / (points[j].y - points[i].y) + points[i].x)) {
                inside = !inside;
            }
        }
        return inside;
    }
    
    // Polygon offsetting - create inward/outward offset
    SimplePolygon offset(double distance) const {
        SimplePolygon result;
        if (points.size() < 3) return result;
        
        // Calculate offset for each vertex using bisector method
        for (size_t i = 0; i < points.size(); ++i) {
            size_t prev = (i == 0) ? points.size() - 1 : i - 1;
            size_t next = (i + 1) % points.size();
            
            // Calculate edge vectors
            Point edge1 = {points[i].x - points[prev].x, points[i].y - points[prev].y};
            Point edge2 = {points[next].x - points[i].x, points[next].y - points[i].y};
            
            // Normalize edge vectors
            double len1 = std::sqrt(edge1.x * edge1.x + edge1.y * edge1.y);
            double len2 = std::sqrt(edge2.x * edge2.x + edge2.y * edge2.y);
            
            if (len1 > 1e-10) { edge1.x /= len1; edge1.y /= len1; }
            if (len2 > 1e-10) { edge2.x /= len2; edge2.y /= len2; }
            
            // Calculate perpendicular vectors (normals)
            Point normal1 = {-edge1.y, edge1.x};
            Point normal2 = {-edge2.y, edge2.x};
            
            // Calculate bisector
            Point bisector = {normal1.x + normal2.x, normal1.y + normal2.y};
            double bisector_len = std::sqrt(bisector.x * bisector.x + bisector.y * bisector.y);
            
            if (bisector_len > 1e-10) {
                bisector.x /= bisector_len;
                bisector.y /= bisector_len;
                
                // Calculate offset distance (adjust for angle)
                double dot = normal1.x * normal2.x + normal1.y * normal2.y;
                double angle_factor = std::max(0.5, std::sqrt((1.0 + dot) / 2.0));
                double actual_distance = distance / angle_factor;
                
                // Apply offset
                Point offset_point = {
                    points[i].x + bisector.x * actual_distance,
                    points[i].y + bisector.y * actual_distance
                };
                result.points.push_back(offset_point);
            } else {
                // Fallback for degenerate cases
                result.points.push_back(points[i]);
            }
        }
        
        return result;
    }
    
    // Generate multiple offset contours for perimeters
    std::vector<SimplePolygon> generate_perimeters(double line_width, int perimeter_count) const {
        std::vector<SimplePolygon> perimeters;
        
        SimplePolygon current = *this;
        for (int i = 0; i < perimeter_count; ++i) {
            if (current.points.size() < 3) break;
            
            // Add current contour
            perimeters.push_back(current);
            
            // Generate next inward offset
            current = current.offset(-line_width);
            
            // Check if polygon became too small
            if (current.area() < line_width * line_width) break;
        }
        
        return perimeters;
    }
};

} // namespace geometry
} // namespace mako