/**
 * @file advanced_polygon_ops.cpp
 * @brief Implementation of advanced polygon operations
 */

#include "advanced_polygon_ops.hpp"
#include "../../utils/logging.hpp"

#ifdef HAVE_CLIPPER2
#include <clipper2/clipper.h>
#endif

namespace turbo_snail {
namespace algorithms {

std::vector<std::vector<geometry::Point2D>> AdvancedPolygonOps::offset_polygon(
    const std::vector<geometry::Point2D>& polygon,
    double offset_distance
) {
    std::vector<std::vector<geometry::Point2D>> result;
    
#ifdef HAVE_CLIPPER2
    try {
        // Convert to Clipper2 format
        Clipper2Lib::PathD path;
        for (const auto& pt : polygon) {
            path.push_back({pt.x, pt.y});
        }
        
        // Perform offset
        Clipper2Lib::PathsD solution = Clipper2Lib::InflatePaths(
            {path}, offset_distance, Clipper2Lib::JoinType::Round, Clipper2Lib::EndType::Polygon
        );
        
        // Convert back
        for (const auto& sol_path : solution) {
            std::vector<geometry::Point2D> offset_poly;
            for (const auto& pt : sol_path) {
                offset_poly.push_back(geometry::Point2D(pt.x, pt.y));
            }
            if (offset_poly.size() >= 3) {
                result.push_back(offset_poly);
            }
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Clipper2 offset failed: " + std::string(e.what()));
        // Fall back to simple method
    }
#endif
    
    // Simple fallback implementation
    if (result.empty() && polygon.size() >= 3) {
        std::vector<geometry::Point2D> simple_offset;
        
        // Simple geometric offset (naive approach)
        for (size_t i = 0; i < polygon.size(); i++) {
            size_t prev = (i == 0) ? polygon.size() - 1 : i - 1;
            size_t next = (i + 1) % polygon.size();
            
            // Calculate normal vector
            geometry::Point2D edge1 = polygon[i] - polygon[prev];
            geometry::Point2D edge2 = polygon[next] - polygon[i];
            
            // Simple average normal
            geometry::Point2D normal(-edge1.y, edge1.x);
            double len = std::sqrt(normal.x * normal.x + normal.y * normal.y);
            if (len > 0.001) {
                normal.x /= len;
                normal.y /= len;
                
                geometry::Point2D offset_pt = polygon[i] + normal * offset_distance;
                simple_offset.push_back(offset_pt);
            }
        }
        
        if (simple_offset.size() >= 3) {
            result.push_back(simple_offset);
        }
    }
    
    return result;
}

std::vector<std::vector<geometry::Point2D>> AdvancedPolygonOps::union_polygons(
    const std::vector<std::vector<geometry::Point2D>>& polygons
) {
    std::vector<std::vector<geometry::Point2D>> result;
    
    if (polygons.empty()) return result;
    if (polygons.size() == 1) return polygons;
    
#ifdef HAVE_CLIPPER2
    try {
        Clipper2Lib::PathsD subjects;
        
        // Convert all polygons
        for (const auto& poly : polygons) {
            Clipper2Lib::PathD path;
            for (const auto& pt : poly) {
                path.push_back({pt.x, pt.y});
            }
            subjects.push_back(path);
        }
        
        // Perform union
        Clipper2Lib::PathsD solution = Clipper2Lib::Union(subjects, Clipper2Lib::FillRule::NonZero);
        
        // Convert back
        for (const auto& sol_path : solution) {
            std::vector<geometry::Point2D> union_poly;
            for (const auto& pt : sol_path) {
                union_poly.push_back(geometry::Point2D(pt.x, pt.y));
            }
            if (union_poly.size() >= 3) {
                result.push_back(union_poly);
            }
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Clipper2 union failed: " + std::string(e.what()));
    }
#endif
    
    // Simple fallback - just return largest polygon
    if (result.empty()) {
        size_t largest_idx = 0;
        size_t largest_size = 0;
        
        for (size_t i = 0; i < polygons.size(); i++) {
            if (polygons[i].size() > largest_size) {
                largest_size = polygons[i].size();
                largest_idx = i;
            }
        }
        
        result.push_back(polygons[largest_idx]);
    }
    
    return result;
}

std::vector<std::vector<geometry::Point2D>> AdvancedPolygonOps::intersect_polygons(
    const std::vector<geometry::Point2D>& poly1,
    const std::vector<geometry::Point2D>& poly2
) {
    std::vector<std::vector<geometry::Point2D>> result;
    
#ifdef HAVE_CLIPPER2
    try {
        // Convert to Clipper2 format
        Clipper2Lib::PathD subject, clip;
        
        for (const auto& pt : poly1) {
            subject.push_back({pt.x, pt.y});
        }
        for (const auto& pt : poly2) {
            clip.push_back({pt.x, pt.y});
        }
        
        // Perform intersection
        Clipper2Lib::PathsD solution = Clipper2Lib::Intersect({subject}, {clip}, Clipper2Lib::FillRule::NonZero);
        
        // Convert back
        for (const auto& sol_path : solution) {
            std::vector<geometry::Point2D> intersect_poly;
            for (const auto& pt : sol_path) {
                intersect_poly.push_back(geometry::Point2D(pt.x, pt.y));
            }
            if (intersect_poly.size() >= 3) {
                result.push_back(intersect_poly);
            }
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Clipper2 intersection failed: " + std::string(e.what()));
    }
#endif
    
    return result;
}

std::vector<geometry::Point2D> AdvancedPolygonOps::create_variable_width_perimeter(
    const std::vector<geometry::LineSegment2D>& segments,
    const std::vector<double>& widths
) {
    std::vector<geometry::Point2D> result;
    
    if (segments.size() != widths.size() || segments.empty()) {
        return result;
    }
    
    // Create variable-width path
    for (size_t i = 0; i < segments.size(); i++) {
        const auto& seg = segments[i];
        double width = widths[i];
        
        // Calculate perpendicular vector
        geometry::Point2D dir = seg.end - seg.start;
        double len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        
        if (len > 0.001) {
            dir.x /= len;
            dir.y /= len;
            
            geometry::Point2D perp(-dir.y, dir.x);
            perp = perp * (width * 0.5);
            
            // Add points for this segment
            result.push_back(seg.start + perp);
            result.push_back(seg.end + perp);
        }
    }
    
    // Add return path
    for (int i = static_cast<int>(segments.size()) - 1; i >= 0; i--) {
        const auto& seg = segments[i];
        double width = widths[i];
        
        geometry::Point2D dir = seg.end - seg.start;
        double len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        
        if (len > 0.001) {
            dir.x /= len;
            dir.y /= len;
            
            geometry::Point2D perp(-dir.y, dir.x);
            perp = perp * (width * 0.5);
            
            result.push_back(seg.end - perp);
            result.push_back(seg.start - perp);
        }
    }
    
    return result;
}

} // namespace algorithms
} // namespace turbo_snail