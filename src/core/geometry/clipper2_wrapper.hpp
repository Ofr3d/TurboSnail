/**
 * @file clipper2_wrapper.hpp  
 * @brief Production-grade polygon operations using Clipper2
 * 
 * This wrapper provides clean integration between MakoSlicer's geometry types
 * and Clipper2's polygon operations. Used by all major slicers:
 * - PrusaSlicer, OrcaSlicer, Cura, SuperSlicer all use Clipper2
 */

#pragma once

#include "geometry_types.hpp"
#include <clipper2/clipper.h>
#include <vector>
#include <optional>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Production-grade polygon operations using Clipper2
 * 
 * Provides robust, industry-standard polygon offsetting, Boolean operations,
 * and clipping used by all major 3D printer slicers.
 */
class Clipper2Wrapper {
public:
    /**
     * @brief Polygon offset parameters
     */
    struct OffsetParameters {
        double offset_distance = 0.0;      // mm (positive = outward, negative = inward)
        double tolerance = 0.001;           // mm precision
        bool round_corners = true;          // Round vs sharp corners
        double miter_limit = 3.0;          // Miter limit for sharp corners
        int arc_segments = 16;             // Segments for rounded corners
    };
    
    /**
     * @brief Boolean operation types
     */
    enum class BooleanOp {
        UNION,          // Combine polygons
        INTERSECTION,   // Keep overlapping areas only  
        DIFFERENCE,     // Subtract second from first
        XOR             // Exclusive or (non-overlapping areas)
    };
    
    /**
     * @brief Offset a polygon inward or outward
     * @param polygon Input polygon
     * @param params Offset parameters
     * @return Offset polygon result (empty if failed)
     */
    static std::optional<Polygon> offset_polygon(const Polygon& polygon, 
                                                const OffsetParameters& params);
    
    /**
     * @brief Offset multiple polygons
     * @param polygons Input polygons
     * @param params Offset parameters  
     * @return Vector of offset polygons
     */
    static Polygons offset_polygons(const Polygons& polygons, 
                                   const OffsetParameters& params);
    
    /**
     * @brief Generate multiple perimeter shells by offsetting inward
     * @param contours External contours to offset
     * @param line_width Width of each perimeter (mm)
     * @param shell_count Number of perimeter shells to generate
     * @return Vector of perimeter polygons (outer to inner)
     */
    static Polygons generate_perimeter_shells(const Polygons& contours,
                                             double line_width,
                                             int shell_count);
    
    /**
     * @brief Boolean operation between two polygon sets
     * @param polygons1 First set of polygons
     * @param polygons2 Second set of polygons
     * @param operation Boolean operation type
     * @return Result polygons
     */
    static Polygons boolean_operation(const Polygons& polygons1,
                                     const Polygons& polygons2,
                                     BooleanOp operation);
    
    /**
     * @brief Calculate polygon area (signed, positive for clockwise)
     * @param polygon Input polygon
     * @return Polygon area in mm²
     */
    static double polygon_area(const Polygon& polygon);
    
    /**
     * @brief Check if polygon is clockwise oriented
     * @param polygon Input polygon
     * @return True if clockwise, false if counter-clockwise
     */
    static bool is_clockwise(const Polygon& polygon);
    
    /**
     * @brief Reverse polygon orientation
     * @param polygon Input polygon (modified in place)
     */
    static void reverse_orientation(Polygon& polygon);
    
    /**
     * @brief Simplify polygon by removing redundant vertices
     * @param polygon Input polygon
     * @param tolerance Simplification tolerance (mm)
     * @return Simplified polygon
     */
    static Polygon simplify_polygon(const Polygon& polygon, double tolerance = 0.01);
    
private:
    /**
     * @brief Convert MakoSlicer polygon to Clipper2 path
     * @param polygon Input polygon
     * @return Clipper2 path
     */
    static Clipper2Lib::PathD polygon_to_clipper_path(const Polygon& polygon);
    
    /**
     * @brief Convert Clipper2 path to MakoSlicer polygon
     * @param path Clipper2 path
     * @return MakoSlicer polygon
     */
    static Polygon clipper_path_to_polygon(const Clipper2Lib::PathD& path);
    
    /**
     * @brief Convert MakoSlicer polygons to Clipper2 paths
     * @param polygons Input polygons
     * @return Clipper2 paths
     */
    static Clipper2Lib::PathsD polygons_to_clipper_paths(const Polygons& polygons);
    
    /**
     * @brief Convert Clipper2 paths to MakoSlicer polygons
     * @param paths Clipper2 paths
     * @return MakoSlicer polygons
     */
    static Polygons clipper_paths_to_polygons(const Clipper2Lib::PathsD& paths);
    
    /**
     * @brief Get Clipper2 join type from parameters
     * @param params Offset parameters
     * @return Clipper2 join type
     */
    static Clipper2Lib::JoinType get_join_type(const OffsetParameters& params);
    
    /**
     * @brief Get Clipper2 end type for polygon offsetting
     * @return Clipper2 end type (always closed polygon)
     */
    static Clipper2Lib::EndType get_end_type();
    
    // Scaling factor for converting to/from Clipper2's integer coordinates
    static constexpr double CLIPPER_SCALE = 1000.0; // 1000 = 1mm precision to 0.001mm
};

/**
 * @brief Convenience functions for common operations
 */

/**
 * @brief Generate perimeters from contours (most common slicing operation)
 * @param contours External contours
 * @param line_width Nozzle line width (mm)
 * @param shell_count Number of perimeter shells
 * @return Perimeter polygons from outer to inner
 */
Polygons generate_perimeters(const Polygons& contours, double line_width, int shell_count);

/**
 * @brief Generate infill areas (contours minus expanded perimeters)
 * @param contours External contours
 * @param perimeters Perimeter polygons
 * @param line_width Line width for clearance
 * @return Infill area polygons
 */
Polygons generate_infill_areas(const Polygons& contours, const Polygons& perimeters, double line_width);

/**
 * @brief Clean up polygons by removing tiny areas and fixing orientation
 * @param polygons Input polygons
 * @param min_area_mm2 Minimum area to keep (mm²)
 * @return Cleaned polygons
 */
Polygons clean_polygons(const Polygons& polygons, double min_area_mm2 = 0.01);

} // namespace geometry
} // namespace turbo_snail