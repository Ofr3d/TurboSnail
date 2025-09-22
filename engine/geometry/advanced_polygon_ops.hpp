/**
 * @file advanced_polygon_ops.hpp
 * @brief Advanced polygon operations using Clipper2
 */

#pragma once

#include "../../engine/geometry/geometry_types.hpp"
#include <vector>

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Advanced polygon operations
 */
class AdvancedPolygonOps {
public:
    /**
     * @brief Offset polygon by given distance
     * @param polygon Input polygon
     * @param offset_distance Distance to offset (positive = expand, negative = shrink)
     * @return Offset polygon(s)
     */
    static std::vector<std::vector<geometry::Point2D>> offset_polygon(
        const std::vector<geometry::Point2D>& polygon,
        double offset_distance
    );
    
    /**
     * @brief Union multiple polygons
     * @param polygons Input polygons to union
     * @return Union result polygons
     */
    static std::vector<std::vector<geometry::Point2D>> union_polygons(
        const std::vector<std::vector<geometry::Point2D>>& polygons
    );
    
    /**
     * @brief Intersect two polygons
     * @param poly1 First polygon
     * @param poly2 Second polygon
     * @return Intersection result polygons
     */
    static std::vector<std::vector<geometry::Point2D>> intersect_polygons(
        const std::vector<geometry::Point2D>& poly1,
        const std::vector<geometry::Point2D>& poly2
    );
    
    /**
     * @brief Create variable-width perimeter
     * @param segments Input line segments
     * @param widths Width at each segment
     * @return Variable-width polygon
     */
    static std::vector<geometry::Point2D> create_variable_width_perimeter(
        const std::vector<geometry::LineSegment2D>& segments,
        const std::vector<double>& widths
    );

private:
    static constexpr double CLIPPER_SCALE = 1000.0; // Scale factor for integer conversion
};

} // namespace algorithms
} // namespace turbo_snail