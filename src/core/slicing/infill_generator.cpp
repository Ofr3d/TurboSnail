#include "infill_generator.hpp"
#include "../../utils/logging.hpp"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail::slicing {

std::vector<geometry::Point2D> generate_gyroid_infill(
    const geometry::Polygon& boundary,
    double density,
    double layer_height,
    double z_offset
) {
    std::vector<geometry::Point2D> infill_lines;
    
    if (boundary.points.empty() || density <= 0.0) {
        return infill_lines;
    }
    
    // Calculate bounding box
    double min_x = boundary.points[0].x, max_x = boundary.points[0].x;
    double min_y = boundary.points[0].y, max_y = boundary.points[0].y;
    
    for (const auto& point : boundary.points) {
        min_x = std::min(min_x, point.x);
        max_x = std::max(max_x, point.x);
        min_y = std::min(min_y, point.y);
        max_y = std::max(max_y, point.y);
    }
    
    // Gyroid parameters
    double period = 4.0 / density;  // Adjust period based on density
    double resolution = 0.5;        // mm between sample points
    
    // Generate gyroid pattern
    for (double x = min_x; x <= max_x; x += resolution) {
        for (double y = min_y; y <= max_y; y += resolution) {
            // Gyroid equation: sin(x)*cos(y) + sin(y)*cos(z) + sin(z)*cos(x) = 0
            double gx = std::sin(2.0 * M_PI * x / period) * std::cos(2.0 * M_PI * y / period);
            double gy = std::sin(2.0 * M_PI * y / period) * std::cos(2.0 * M_PI * z_offset / period);
            double gz = std::sin(2.0 * M_PI * z_offset / period) * std::cos(2.0 * M_PI * x / period);
            
            double gyroid_value = gx + gy + gz;
            
            // Check if point should have material (gyroid surface)
            if (std::abs(gyroid_value) < 0.1 * density) {
                geometry::Point2D point(x, y);
                
                // Check if point is inside boundary polygon
                if (point_in_polygon(point, boundary)) {
                    infill_lines.push_back(point);
                }
            }
        }
    }
    
    return infill_lines;
}

std::vector<geometry::Point2D> generate_honeycomb_infill(
    const geometry::Polygon& boundary,
    double density,
    double layer_height
) {
    std::vector<geometry::Point2D> infill_lines;
    
    if (boundary.points.empty() || density <= 0.0) {
        return infill_lines;
    }
    
    // Calculate bounding box
    double min_x = boundary.points[0].x, max_x = boundary.points[0].x;
    double min_y = boundary.points[0].y, max_y = boundary.points[0].y;
    
    for (const auto& point : boundary.points) {
        min_x = std::min(min_x, point.x);
        max_x = std::max(max_x, point.x);
        min_y = std::min(min_y, point.y);
        max_y = std::max(max_y, point.y);
    }
    
    // Honeycomb parameters
    double hex_size = 3.0 / density;  // Hexagon size based on density
    double sqrt3 = std::sqrt(3.0);
    
    // Generate hexagonal grid
    for (double y = min_y; y <= max_y; y += hex_size * sqrt3 * 0.5) {
        double x_offset = (static_cast<int>(y / (hex_size * sqrt3 * 0.5)) % 2) * hex_size * 0.5;
        
        for (double x = min_x + x_offset; x <= max_x; x += hex_size) {
            // Generate hexagon at this position
            for (int i = 0; i < 6; ++i) {
                double angle1 = i * M_PI / 3.0;
                double angle2 = (i + 1) * M_PI / 3.0;
                
                geometry::Point2D p1(x + hex_size * 0.5 * std::cos(angle1), 
                                     y + hex_size * 0.5 * std::sin(angle1));
                geometry::Point2D p2(x + hex_size * 0.5 * std::cos(angle2), 
                                     y + hex_size * 0.5 * std::sin(angle2));
                
                // Check if line segment is inside boundary
                if (point_in_polygon(p1, boundary) && point_in_polygon(p2, boundary)) {
                    infill_lines.push_back(p1);
                    infill_lines.push_back(p2);
                }
            }
        }
    }
    
    return infill_lines;
}

bool point_in_polygon(const geometry::Point2D& point, const geometry::Polygon& polygon) {
    if (polygon.points.size() < 3) return false;
    
    bool inside = false;
    size_t j = polygon.points.size() - 1;
    
    for (size_t i = 0; i < polygon.points.size(); ++i) {
        if (((polygon.points[i].y > point.y) != (polygon.points[j].y > point.y)) &&
            (point.x < (polygon.points[j].x - polygon.points[i].x) * 
             (point.y - polygon.points[i].y) / (polygon.points[j].y - polygon.points[i].y) + polygon.points[i].x)) {
            inside = !inside;
        }
        j = i;
    }
    
    return inside;
}

// Legacy function for backward compatibility
void generate_infill() {
    utils::Logger::instance().debug("Advanced infill patterns available: gyroid, honeycomb");
}

}