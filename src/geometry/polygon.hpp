#pragma once

#include <vector>

namespace mako {
namespace geometry {

struct Point {
    double x = 0.0;
    double y = 0.0;
    
    Point() = default;
    Point(double x_, double y_) : x(x_), y(y_) {}
};

struct Polygon {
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
};

} // namespace geometry
} // namespace mako