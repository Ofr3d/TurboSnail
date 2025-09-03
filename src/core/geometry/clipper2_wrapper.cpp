/**
 * @file clipper2_wrapper.cpp
 * @brief Implementation of production-grade polygon operations using Clipper2
 */

#include "clipper2_wrapper.hpp"
#include <algorithm>
#include <cmath>

namespace turbo_snail {
namespace geometry {

std::optional<Polygon> Clipper2Wrapper::offset_polygon(const Polygon& polygon, 
                                                       const OffsetParameters& params) {
    if (polygon.size() < 3) return std::nullopt;
    
    try {
        // Convert to Clipper2 format
        Clipper2Lib::PathD path = polygon_to_clipper_path(polygon);
        Clipper2Lib::PathsD paths = {path};
        
        // Perform offset operation
        Clipper2Lib::PathsD result = Clipper2Lib::InflatePaths(
            paths,
            params.offset_distance * CLIPPER_SCALE,
            get_join_type(params),
            get_end_type(),
            params.miter_limit,
            params.arc_segments,
            params.tolerance * CLIPPER_SCALE
        );
        
        // Return first result polygon (if any)
        if (!result.empty() && !result[0].empty()) {
            return clipper_path_to_polygon(result[0]);
        }
        
        return std::nullopt;
        
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

Polygons Clipper2Wrapper::offset_polygons(const Polygons& polygons, 
                                          const OffsetParameters& params) {
    if (polygons.empty()) return Polygons{};
    
    try {
        // Convert to Clipper2 format
        Clipper2Lib::PathsD paths = polygons_to_clipper_paths(polygons);
        
        // Perform offset operation on all polygons
        Clipper2Lib::PathsD result = Clipper2Lib::InflatePaths(
            paths,
            params.offset_distance * CLIPPER_SCALE,
            get_join_type(params),
            get_end_type(),
            params.miter_limit,
            params.arc_segments,
            params.tolerance * CLIPPER_SCALE
        );
        
        // Convert back to MakoSlicer format
        return clipper_paths_to_polygons(result);
        
    } catch (const std::exception&) {
        return Polygons{};
    }
}

Polygons Clipper2Wrapper::generate_perimeter_shells(const Polygons& contours,
                                                    double line_width,
                                                    int shell_count) {
    Polygons all_perimeters;
    if (contours.empty() || shell_count <= 0) return all_perimeters;
    
    Polygons current_contours = contours;
    
    // Generate each perimeter shell by offsetting inward
    for (int shell = 0; shell < shell_count; shell++) {
        double offset_distance = -(shell * line_width); // Negative = inward
        
        OffsetParameters params;
        params.offset_distance = offset_distance;
        params.tolerance = 0.001; // 1 micron precision
        params.round_corners = true;
        params.arc_segments = 16;
        
        // Offset current contours inward
        Polygons shell_perimeters = offset_polygons(contours, params);
        
        // Add valid perimeters to result
        for (const auto& perimeter : shell_perimeters) {
            if (perimeter.size() >= 3 && std::abs(polygon_area(perimeter)) > 0.01) {
                all_perimeters.push_back(perimeter);
            }
        }
    }
    
    return all_perimeters;
}

Polygons Clipper2Wrapper::boolean_operation(const Polygons& polygons1,
                                            const Polygons& polygons2,
                                            BooleanOp operation) {
    if (polygons1.empty() && polygons2.empty()) return Polygons{};
    
    try {
        // Convert to Clipper2 format
        Clipper2Lib::PathsD paths1 = polygons_to_clipper_paths(polygons1);
        Clipper2Lib::PathsD paths2 = polygons_to_clipper_paths(polygons2);
        
        // Perform Boolean operation
        Clipper2Lib::ClipType clip_type;
        switch (operation) {
            case BooleanOp::UNION:        clip_type = Clipper2Lib::ClipType::Union; break;
            case BooleanOp::INTERSECTION: clip_type = Clipper2Lib::ClipType::Intersection; break;
            case BooleanOp::DIFFERENCE:   clip_type = Clipper2Lib::ClipType::Difference; break;
            case BooleanOp::XOR:          clip_type = Clipper2Lib::ClipType::Xor; break;
        }
        
        Clipper2Lib::PathsD result = Clipper2Lib::BooleanOp(
            clip_type,
            Clipper2Lib::FillRule::NonZero,
            paths1,
            paths2,
            2  // precision parameter
        );
        
        // Convert back to MakoSlicer format
        return clipper_paths_to_polygons(result);
        
    } catch (const std::exception&) {
        return Polygons{};
    }
}

double Clipper2Wrapper::polygon_area(const Polygon& polygon) {
    if (polygon.size() < 3) return 0.0;
    
    // Use Clipper2's robust area calculation
    Clipper2Lib::PathD path = polygon_to_clipper_path(polygon);
    return Clipper2Lib::Area(path) / (CLIPPER_SCALE * CLIPPER_SCALE);
}

bool Clipper2Wrapper::is_clockwise(const Polygon& polygon) {
    return polygon_area(polygon) > 0.0; // Clipper2 convention: positive area = clockwise
}

void Clipper2Wrapper::reverse_orientation(Polygon& polygon) {
    std::reverse(polygon.begin(), polygon.end());
}

Polygon Clipper2Wrapper::simplify_polygon(const Polygon& polygon, double tolerance) {
    if (polygon.size() < 3) return polygon;
    
    try {
        // Convert to Clipper2 format
        Clipper2Lib::PathD path = polygon_to_clipper_path(polygon);
        
        // Simplify using Clipper2's algorithm
        Clipper2Lib::PathD simplified = Clipper2Lib::SimplifyPath(
            path, 
            tolerance * CLIPPER_SCALE,
            false // not is_open_path
        );
        
        // Convert back to MakoSlicer format
        return clipper_path_to_polygon(simplified);
        
    } catch (const std::exception&) {
        return polygon; // Return original on error
    }
}

// Private conversion functions

Clipper2Lib::PathD Clipper2Wrapper::polygon_to_clipper_path(const Polygon& polygon) {
    Clipper2Lib::PathD path;
    path.reserve(polygon.size());
    
    for (const auto& point : polygon) {
        path.emplace_back(point.x * CLIPPER_SCALE, point.y * CLIPPER_SCALE);
    }
    
    return path;
}

Polygon Clipper2Wrapper::clipper_path_to_polygon(const Clipper2Lib::PathD& path) {
    Polygon polygon;
    polygon.reserve(path.size());
    
    for (const auto& point : path) {
        polygon.emplace_back(point.x / CLIPPER_SCALE, point.y / CLIPPER_SCALE);
    }
    
    return polygon;
}

Clipper2Lib::PathsD Clipper2Wrapper::polygons_to_clipper_paths(const Polygons& polygons) {
    Clipper2Lib::PathsD paths;
    paths.reserve(polygons.size());
    
    for (const auto& polygon : polygons) {
        if (polygon.size() >= 3) {
            paths.push_back(polygon_to_clipper_path(polygon));
        }
    }
    
    return paths;
}

Polygons Clipper2Wrapper::clipper_paths_to_polygons(const Clipper2Lib::PathsD& paths) {
    Polygons polygons;
    polygons.reserve(paths.size());
    
    for (const auto& path : paths) {
        if (path.size() >= 3) {
            polygons.push_back(clipper_path_to_polygon(path));
        }
    }
    
    return polygons;
}

Clipper2Lib::JoinType Clipper2Wrapper::get_join_type(const OffsetParameters& params) {
    if (params.round_corners) {
        return Clipper2Lib::JoinType::Round;
    } else {
        return Clipper2Lib::JoinType::Miter;
    }
}

Clipper2Lib::EndType Clipper2Wrapper::get_end_type() {
    return Clipper2Lib::EndType::Polygon; // Always closed polygons for slicing
}

// Convenience functions

Polygons generate_perimeters(const Polygons& contours, double line_width, int shell_count) {
    return Clipper2Wrapper::generate_perimeter_shells(contours, line_width, shell_count);
}

Polygons generate_infill_areas(const Polygons& contours, const Polygons& perimeters, double line_width) {
    // Calculate infill areas by subtracting expanded perimeters from contours
    
    // First, expand perimeters slightly for clearance
    Clipper2Wrapper::OffsetParameters expand_params;
    expand_params.offset_distance = line_width * 0.1; // 10% clearance
    expand_params.tolerance = 0.001;
    
    Polygons expanded_perimeters = Clipper2Wrapper::offset_polygons(perimeters, expand_params);
    
    // Subtract expanded perimeters from contours
    return Clipper2Wrapper::boolean_operation(
        contours, 
        expanded_perimeters, 
        Clipper2Wrapper::BooleanOp::DIFFERENCE
    );
}

Polygons clean_polygons(const Polygons& polygons, double min_area_mm2) {
    Polygons cleaned;
    cleaned.reserve(polygons.size());
    
    for (const auto& polygon : polygons) {
        if (polygon.size() >= 3) {
            double area = std::abs(Clipper2Wrapper::polygon_area(polygon));
            if (area >= min_area_mm2) {
                // Ensure consistent orientation (all clockwise for outer, counter-clockwise for holes)
                Polygon clean_polygon = polygon;
                if (!Clipper2Wrapper::is_clockwise(clean_polygon)) {
                    Clipper2Wrapper::reverse_orientation(clean_polygon);
                }
                cleaned.push_back(clean_polygon);
            }
        }
    }
    
    return cleaned;
}

} // namespace geometry
} // namespace turbo_snail