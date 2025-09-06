#pragma once

#include <cmath>
#include <vector>
#include <algorithm>

namespace turbo_snail::utils {

constexpr double PI = 3.14159265358979323846;
constexpr double EPSILON = 1e-9;

// Mathematical utility functions
class MathUtils {
public:
    // Angle conversions
    static double degrees_to_radians(double degrees) {
        return degrees * PI / 180.0;
    }
    
    static double radians_to_degrees(double radians) {
        return radians * 180.0 / PI;
    }
    
    // Floating point comparison
    static bool nearly_equal(double a, double b, double epsilon = EPSILON) {
        return std::abs(a - b) < epsilon;
    }
    
    // Clamp value between min and max
    template<typename T>
    static T clamp(const T& value, const T& min_val, const T& max_val) {
        return std::max(min_val, std::min(value, max_val));
    }
    
    // Linear interpolation
    static double lerp(double a, double b, double t) {
        return a + t * (b - a);
    }
    
    // Map value from one range to another
    static double map_range(double value, double from_min, double from_max, 
                           double to_min, double to_max) {
        double from_range = from_max - from_min;
        if (std::abs(from_range) < 1e-15) {
            // If input range is zero, return middle of output range
            return (to_min + to_max) * 0.5;
        }
        double ratio = (value - from_min) / from_range;
        return to_min + ratio * (to_max - to_min);
    }
    
    // Square function (more readable than value * value)
    template<typename T>
    static T square(const T& value) {
        return value * value;
    }
    
    // Distance between two points in 2D
    static double distance_2d(double x1, double y1, double x2, double y2) {
        return std::sqrt(square(x2 - x1) + square(y2 - y1));
    }
    
    // Distance between two points in 3D
    static double distance_3d(double x1, double y1, double z1, 
                             double x2, double y2, double z2) {
        return std::sqrt(square(x2 - x1) + square(y2 - y1) + square(z2 - z1));
    }
    
    // Check if point is inside triangle (2D)
    static bool point_in_triangle_2d(double px, double py,
                                    double x1, double y1,
                                    double x2, double y2,
                                    double x3, double y3);
    
    // Calculate triangle area (2D)
    static double triangle_area_2d(double x1, double y1,
                                  double x2, double y2,
                                  double x3, double y3) {
        return std::abs((x1*(y2-y3) + x2*(y3-y1) + x3*(y1-y2)) / 2.0);
    }
    
    // Cross product of two 2D vectors
    static double cross_product_2d(double ax, double ay, double bx, double by) {
        return ax * by - ay * bx;
    }
    
    // Dot product of two 2D vectors
    static double dot_product_2d(double ax, double ay, double bx, double by) {
        return ax * bx + ay * by;
    }
    
    // Normalize angle to [0, 2*PI)
    static double normalize_angle(double angle) {
        while (angle < 0) angle += 2 * PI;
        while (angle >= 2 * PI) angle -= 2 * PI;
        return angle;
    }
};

} // namespace turbo_snail::utils