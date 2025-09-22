#include "math_utils.hpp"

namespace turbo_snail::utils {

bool MathUtils::point_in_triangle_2d(double px, double py,
                                    double x1, double y1,
                                    double x2, double y2,
                                    double x3, double y3) {
    // Use barycentric coordinates
    double denom = (y2 - y3) * (x1 - x3) + (x3 - x2) * (y1 - y3);
    if (nearly_equal(denom, 0.0)) {
        return false; // Degenerate triangle
    }
    
    double a = ((y2 - y3) * (px - x3) + (x3 - x2) * (py - y3)) / denom;
    double b = ((y3 - y1) * (px - x3) + (x1 - x3) * (py - y3)) / denom;
    double c = 1 - a - b;
    
    return (a >= 0) && (b >= 0) && (c >= 0);
}

} // namespace turbo_snail::utils