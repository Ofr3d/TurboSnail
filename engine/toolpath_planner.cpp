/**
 * @file toolpath_planner.cpp
 * @brief Implementation of Toolpath Planning System
 */

#include "toolpath_planner.hpp"
#include "../utils/logging.hpp"
#include "../utils/memory_monitor.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <thread>
#include <atomic>
#include <unordered_set>
#include <queue>
#include <numeric>

namespace turbo_snail {
namespace geometry {

ToolpathPlanner::ToolpathPlanner() {
    // Initialize with default settings
    infill_cache_.max_cache_size = 50;
}

ToolpathPlanner::~ToolpathPlanner() {
    clear_cache();
}

ToolpathPlanningResult ToolpathPlanner::plan_toolpaths(const std::vector<Layer>& layers,
                                                      const ToolpathParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    ToolpathPlanningResult result;

    if (layers.empty()) {
        utils::Logger::instance().error("🚫 No layers provided for toolpath planning");
        return result;
    }

    update_progress(0.0);

    // Initialize result structures
    result.layer_toolpaths.reserve(layers.size());
    result.z_heights.reserve(layers.size());

    // Check memory requirements
    auto& memory_monitor = utils::MemoryMonitor::instance();
    size_t estimated_mb = memory_monitor.estimate_vector_memory_mb<LayerToolpath>(layers.size());

    if (!memory_monitor.can_allocate(estimated_mb)) {
        utils::Logger::instance().error("🚫 Insufficient memory for toolpath planning (" +
                                       std::to_string(estimated_mb) + "MB required)");
        return result;
    }

    update_progress(0.1);

    // Plan toolpaths for each layer
    utils::PerformanceTimer planning_timer("Toolpath Planning - All Layers");

    double total_filament = 0.0;
    double total_time = 0.0;
    double longest_layer_time = 0.0;
    double shortest_layer_time = std::numeric_limits<double>::max();

    for (size_t i = 0; i < layers.size(); ++i) {
        auto layer_start = std::chrono::high_resolution_clock::now();

        LayerToolpath layer_toolpath = plan_layer_toolpath(layers[i], static_cast<int>(i), params);

        auto layer_end = std::chrono::high_resolution_clock::now();
        double layer_processing_time = std::chrono::duration<double>(layer_end - layer_start).count();

        // Update layer statistics
        layer_toolpath.estimated_time = calculate_print_time_for_layer(layer_toolpath, params);

        result.layer_toolpaths.push_back(layer_toolpath);
        result.z_heights.push_back(layers[i].z_height);

        // Update overall statistics
        total_filament += layer_toolpath.total_extrusion;
        total_time += layer_toolpath.estimated_time;
        longest_layer_time = std::max(longest_layer_time, layer_toolpath.estimated_time);
        shortest_layer_time = std::min(shortest_layer_time, layer_toolpath.estimated_time);

        if (i % 10 == 0 || i == layers.size() - 1) {
            update_progress(0.1 + 0.8 * (i / static_cast<double>(layers.size())));
        }
    }

    planning_timer.stop();

    update_progress(0.9);

    // Calculate final statistics
    auto end_time = std::chrono::high_resolution_clock::now();
    result.processing_time = std::chrono::duration<double>(end_time - start_time).count();
    result.memory_used_mb = memory_monitor.get_current_usage_mb();

    result.total_layers = static_cast<double>(layers.size());
    result.total_print_time = total_time;
    result.total_filament_used = total_filament;
    result.average_layer_time = layers.size() > 0 ? total_time / layers.size() : 0.0;
    result.longest_layer_time = longest_layer_time;
    result.shortest_layer_time = shortest_layer_time;

    // Calculate travel and extrusion distances
    for (const auto& layer_toolpath : result.layer_toolpaths) {
        for (const auto& segment : layer_toolpath.segments) {
            double length = calculate_segment_length(segment);
            if (segment.is_travel) {
                result.total_travel_distance += length;
            } else {
                result.total_extrusion_distance += length;
            }
        }
    }

    // Ensure toolpath continuity between layers
    ensure_toolpath_continuity(result.layer_toolpaths);

    update_progress(1.0);

    return result;
}

LayerToolpath ToolpathPlanner::plan_layer_toolpath(const Layer& layer,
                                                   int layer_index,
                                                   const ToolpathParameters& params) {
    LayerToolpath toolpath(layer.z_height, params.layer_height, layer_index);

    // Generate different types of toolpaths
    std::vector<ToolpathSegment> perimeters = generate_perimeters(layer, layer_index, params);
    std::vector<ToolpathSegment> infill = generate_infill(layer, layer_index, params);
    std::vector<ToolpathSegment> support = generate_support(layer, layer_index, params);

    // Organize toolpaths by type
    toolpath.perimeters = perimeters;
    toolpath.infill = infill;
    toolpath.support = support;

    // Combine all segments
    toolpath.segments.reserve(perimeters.size() + infill.size() + support.size());
    toolpath.segments.insert(toolpath.segments.end(), perimeters.begin(), perimeters.end());
    toolpath.segments.insert(toolpath.segments.end(), infill.begin(), infill.end());
    toolpath.segments.insert(toolpath.segments.end(), support.begin(), support.end());

    // Optimize travel moves
    std::vector<ToolpathSegment> travel_moves = optimize_travel_moves(toolpath.segments, layer, params);
    toolpath.travel_moves = travel_moves;
    toolpath.segments.insert(toolpath.segments.end(), travel_moves.begin(), travel_moves.end());

    // Optimize overall toolpath order
    optimize_toolpath_order(toolpath.segments, params);

    // Calculate statistics
    toolpath.total_length = 0.0;
    toolpath.total_extrusion = 0.0;

    for (const auto& segment : toolpath.segments) {
        if (!segment.is_travel) {
            double length = calculate_segment_length(segment);
            toolpath.total_length += length;
            toolpath.total_extrusion += segment.extrusion_amount;
        }
    }

    // Validate and fix issues
    if (!validate_toolpath(toolpath, params)) {
        fix_toolpath_issues(toolpath, params);
    }

    return toolpath;
}

std::vector<ToolpathSegment> ToolpathPlanner::generate_perimeters(const Layer& layer,
                                                                 int layer_index,
                                                                 const ToolpathParameters& params) {
    std::vector<ToolpathSegment> perimeter_segments;

    if (layer.perimeters.empty()) {
        return perimeter_segments;
    }

    // Generate multiple perimeters
    Polygons current_perimeters = layer.perimeters;

    for (int perimeter_idx = 0; perimeter_idx < params.perimeter_count; ++perimeter_idx) {
        // Calculate offset distance for this perimeter
        double offset_distance = (perimeter_idx + 1) * params.perimeter_extrusion_width * 0.5;

        // Offset contours inward for inner perimeters
        Polygons offset_perimeters = offset_contours(current_perimeters, -offset_distance);

        // Create perimeter segments
        std::vector<ToolpathSegment> segments = create_perimeter_segments(
            offset_perimeters, layer_index, params);

        // Set perimeter-specific parameters
        for (auto& segment : segments) {
            segment.type = (perimeter_idx == 0) ? ToolpathType::PERIMETER : ToolpathType::INNER_PERIMETER;
            segment.perimeter_index = perimeter_idx;
            segment.extrusion_width = (perimeter_idx == 0) ?
                params.outer_perimeter_extrusion_width : params.perimeter_extrusion_width;
            segment.speed = params.perimeter_speed;
            segment.extrusion_amount = calculate_extrusion_amount(segment, params);
        }

        perimeter_segments.insert(perimeter_segments.end(), segments.begin(), segments.end());

        // Update current perimeters for next iteration
        if (!offset_perimeters.empty()) {
            current_perimeters = offset_perimeters;
        } else {
            break; // No more valid perimeters can be generated
        }
    }

    return perimeter_segments;
}

std::vector<Polygon> ToolpathPlanner::offset_contours(const Polygons& contours, double distance) {
    // Simple contour offset implementation
    // In a production implementation, this would use Clipper2 or similar library
    std::vector<Polygon> offset_contours;

    for (const auto& contour : contours) {
        if (contour.size() < 3) continue;

        Polygon offset_contour;
        offset_contour.reserve(contour.size());

        // Simple offset by moving each point along its normal
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t prev = (i + contour.size() - 1) % contour.size();
            size_t next = (i + 1) % contour.size();

            // Calculate normal at this vertex
            Point2D edge1 = contour[i] - contour[prev];
            Point2D edge2 = contour[next] - contour[i];

            // Normalize edges
            double len1 = edge1.length();
            double len2 = edge2.length();
            if (len1 > 1e-10) edge1 = edge1 / len1;
            if (len2 > 1e-10) edge2 = edge2 / len2;

            // Calculate normal (average of perpendicular edges)
            Point2D normal1(-edge1.y, edge1.x);
            Point2D normal2(-edge2.y, edge2.x);
            Point2D normal = (normal1 + normal2).normalized();

            // Offset point
            offset_contour.push_back(contour[i] + normal * distance);
        }

        offset_contours.push_back(offset_contour);
    }

    return offset_contours;
}

std::vector<ToolpathSegment> ToolpathPlanner::create_perimeter_segments(const Polygons& perimeters,
                                                                      int layer_index,
                                                                      const ToolpathParameters& params) {
    std::vector<ToolpathSegment> segments;

    for (const auto& contour : perimeters) {
        if (contour.size() < 3) continue;

        for (size_t i = 0; i < contour.size(); ++i) {
            size_t next = (i + 1) % contour.size();

            ToolpathSegment segment(contour[i], contour[next]);
            segment.layer_index = layer_index;
            segment.extrusion_height = params.layer_height;

            segments.push_back(segment);
        }
    }

    return segments;
}

std::vector<ToolpathSegment> ToolpathPlanner::generate_infill(const Layer& layer,
                                                             int layer_index,
                                                             const ToolpathParameters& params) {
    std::vector<ToolpathSegment> infill_segments;

    if (layer.perimeters.empty() || params.infill_density < 0.01) {
        return infill_segments;
    }

    // Calculate infill spacing based on density
    double spacing = params.infill_extrusion_width / params.infill_density;

    // Check cache first
    if (infill_cache_.get_pattern(layer.perimeters, spacing, params.infill_pattern, infill_segments)) {
        // Update layer indices and parameters for cached pattern
        for (auto& segment : infill_segments) {
            segment.layer_index = layer_index;
            segment.extrusion_height = params.layer_height;
            segment.extrusion_amount = calculate_extrusion_amount(segment, params);
        }
        return infill_segments;
    }

    // Generate infill pattern based on type
    switch (params.infill_pattern) {
        case 0: // Grid
            infill_segments = generate_grid_infill(layer.perimeters, spacing, params);
            break;
        case 1: // Lines
            infill_segments = generate_lines_infill(layer.perimeters, spacing, 0.0, params);
            break;
        case 2: // Honeycomb
            infill_segments = generate_honeycomb_infill(layer.perimeters, spacing, params);
            break;
        case 3: // Gyroid
            infill_segments = generate_gyroid_infill(layer.perimeters, spacing, params);
            break;
        default:
            infill_segments = generate_lines_infill(layer.perimeters, spacing, 0.0, params);
            break;
    }

    // Set infill-specific parameters
    for (auto& segment : infill_segments) {
        segment.type = ToolpathType::INFILL;
        segment.infill_index = 0; // Would be calculated based on pattern
        segment.extrusion_width = params.infill_extrusion_width;
        segment.speed = params.infill_speed;
        segment.extrusion_amount = calculate_extrusion_amount(segment, params);
        segment.layer_index = layer_index;
        segment.extrusion_height = params.layer_height;
    }

    // Cache the generated pattern
    if (params.infill_density > 0.1) { // Only cache significant infill patterns
        infill_cache_.add_pattern(layer.perimeters, spacing, params.infill_pattern, infill_segments);
    }

    return infill_segments;
}

std::vector<ToolpathSegment> ToolpathPlanner::generate_grid_infill(const Polygons& contours,
                                                                  double spacing,
                                                                  const ToolpathParameters& params) {
    std::vector<ToolpathSegment> segments;

    if (contours.empty()) {
        return segments;
    }

    // Calculate bounding box
    double min_x = contours[0][0].x, max_x = contours[0][0].x;
    double min_y = contours[0][0].y, max_y = contours[0][0].y;

    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }

    // Generate horizontal lines
    for (double y = min_y; y <= max_y; y += spacing) {
        std::vector<Point2D> intersections;

        // Find all intersections with this horizontal line
        for (const auto& contour : contours) {
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t next = (i + 1) % contour.size();

                const Point2D& p1 = contour[i];
                const Point2D& p2 = contour[next];

                // Check if line segment crosses our horizontal line
                if ((p1.y <= y && p2.y >= y) || (p2.y <= y && p1.y >= y)) {
                    if (std::abs(p1.y - p2.y) > 1e-10) {
                        double t = (y - p1.y) / (p2.y - p1.y);
                        if (t >= 0.0 && t <= 1.0) {
                            double x = p1.x + t * (p2.x - p1.x);
                            intersections.emplace_back(x, y);
                        }
                    }
                }
            }
        }

        // Sort intersections and create segments
        std::sort(intersections.begin(), intersections.end(),
                 [](const Point2D& a, const Point2D& b) { return a.x < b.x; });

        for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
            if (i + 1 < intersections.size()) {
                segments.emplace_back(intersections[i], intersections[i + 1]);
            }
        }
    }

    // Generate vertical lines (similar process)
    for (double x = min_x; x <= max_x; x += spacing) {
        std::vector<Point2D> intersections;

        for (const auto& contour : contours) {
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t next = (i + 1) % contour.size();

                const Point2D& p1 = contour[i];
                const Point2D& p2 = contour[next];

                if ((p1.x <= x && p2.x >= x) || (p2.x <= x && p1.x >= x)) {
                    if (std::abs(p1.x - p2.x) > 1e-10) {
                        double t = (x - p1.x) / (p2.x - p1.x);
                        if (t >= 0.0 && t <= 1.0) {
                            double y = p1.y + t * (p2.y - p1.y);
                            intersections.emplace_back(x, y);
                        }
                    }
                }
            }
        }

        std::sort(intersections.begin(), intersections.end(),
                 [](const Point2D& a, const Point2D& b) { return a.y < b.y; });

        for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
            if (i + 1 < intersections.size()) {
                segments.emplace_back(intersections[i], intersections[i + 1]);
            }
        }
    }

    return segments;
}

std::vector<ToolpathSegment> ToolpathPlanner::generate_lines_infill(const Polygons& contours,
                                                                   double spacing,
                                                                   double angle,
                                                                   const ToolpathParameters& params) {
    // Simplified line infill - similar to grid but only one direction
    std::vector<ToolpathSegment> segments;

    if (contours.empty()) {
        return segments;
    }

    // Calculate bounding box
    double min_x = contours[0][0].x, max_x = contours[0][0].x;
    double min_y = contours[0][0].y, max_y = contours[0][0].y;

    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }

    // For now, generate horizontal lines (angle = 0)
    // Full implementation would rotate lines by specified angle
    for (double y = min_y; y <= max_y; y += spacing) {
        std::vector<Point2D> intersections;

        for (const auto& contour : contours) {
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t next = (i + 1) % contour.size();

                const Point2D& p1 = contour[i];
                const Point2D& p2 = contour[next];

                if ((p1.y <= y && p2.y >= y) || (p2.y <= y && p1.y >= y)) {
                    if (std::abs(p1.y - p2.y) > 1e-10) {
                        double t = (y - p1.y) / (p2.y - p1.y);
                        if (t >= 0.0 && t <= 1.0) {
                            double x = p1.x + t * (p2.x - p1.x);
                            intersections.emplace_back(x, y);
                        }
                    }
                }
            }
        }

        std::sort(intersections.begin(), intersections.end(),
                 [](const Point2D& a, const Point2D& b) { return a.x < b.x; });

        for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
            if (i + 1 < intersections.size()) {
                segments.emplace_back(intersections[i], intersections[i + 1]);
            }
        }
    }

    return segments;
}

std::vector<ToolpathSegment> ToolpathPlanner::generate_honeycomb_infill(const Polygons& contours,
                                                                        double spacing,
                                                                        const ToolpathParameters& params) {
    // Placeholder for honeycomb infill - would implement hexagonal pattern
    // For now, return lines infill as fallback
    return generate_lines_infill(contours, spacing, 0.0, params);
}

std::vector<ToolpathSegment> ToolpathPlanner::generate_gyroid_infill(const Polygons& contours,
                                                                     double spacing,
                                                                     const ToolpathParameters& params) {
    // Placeholder for gyroid infill - complex mathematical pattern
    // For now, return lines infill as fallback
    return generate_lines_infill(contours, spacing, 0.0, params);
}

std::vector<ToolpathSegment> ToolpathPlanner::generate_support(const Layer& layer,
                                                             int layer_index,
                                                             const ToolpathParameters& params) {
    std::vector<ToolpathSegment> support_segments;

    if (!params.generate_support) {
        return support_segments;
    }

    // Detect support areas
    std::vector<Polygon> support_areas = detect_support_areas(layer, params.support_angle_threshold, params);

    if (support_areas.empty()) {
        return support_segments;
    }

    // Generate support infill
    double support_spacing = params.infill_extrusion_width / params.support_density;
    std::vector<ToolpathSegment> support_infill = generate_lines_infill(support_areas, support_spacing, 0.0, params);

    // Set support-specific parameters
    for (auto& segment : support_infill) {
        segment.type = ToolpathType::SUPPORT;
        segment.extrusion_width = params.infill_extrusion_width;
        segment.speed = params.support_speed;
        segment.extrusion_amount = calculate_extrusion_amount(segment, params);
        segment.layer_index = layer_index;
        segment.extrusion_height = params.layer_height;
    }

    return support_infill;
}

std::vector<Polygon> ToolpathPlanner::detect_support_areas(const Layer& layer,
                                                         double angle_threshold,
                                                         const ToolpathParameters& params) {
    // Placeholder for support detection
    // In full implementation, would analyze overhangs and generate support polygons
    return std::vector<Polygon>();
}

std::vector<ToolpathSegment> ToolpathPlanner::optimize_travel_moves(const std::vector<ToolpathSegment>& extrusion_moves,
                                                                    const Layer& layer,
                                                                    const ToolpathParameters& params) {
    std::vector<ToolpathSegment> travel_moves;

    if (extrusion_moves.empty()) {
        return travel_moves;
    }

    Point2D current_position = extrusion_moves[0].start;

    for (size_t i = 0; i < extrusion_moves.size(); ++i) {
        const ToolpathSegment& current_segment = extrusion_moves[i];

        // Check if we need a travel move to reach the next segment
        if (current_position.distance_to(current_segment.start) > params.tolerance) {
            // Find optimal travel path
            std::vector<Point2D> travel_path = find_travel_path(
                current_position, current_segment.start, layer.perimeters, params);

            // Create travel segments
            for (size_t j = 0; j + 1 < travel_path.size(); ++j) {
                ToolpathSegment travel_segment(travel_path[j], travel_path[j + 1]);
                travel_segment.type = ToolpathType::TRAVEL;
                travel_segment.is_travel = true;
                travel_segment.speed = params.travel_speed;

                // Check if we need to retract or Z-hop
                if (params.avoid_crossing_perimeters && params.retract_when_crossing) {
                    bool needs_retract = false;
                    for (const auto& perimeter : layer.perimeters) {
                        if (line_intersects_polygon(travel_path[j], travel_path[j + 1], perimeter)) {
                            needs_retract = true;
                            break;
                        }
                    }

                    if (needs_retract) {
                        travel_segment.is_retracted = true;
                        travel_segment.should_z_hop = params.z_hop > 0;
                    }
                }

                travel_moves.push_back(travel_segment);
            }
        }

        // Update current position
        current_position = current_segment.end;
    }

    return travel_moves;
}

std::vector<Point2D> ToolpathPlanner::find_travel_path(const Point2D& start,
                                                      const Point2D& end,
                                                      const Polygons& obstacles,
                                                      const ToolpathParameters& params) {
    // Simple pathfinding - direct line for now
    // Full implementation would use A* or similar to avoid obstacles
    std::vector<Point2D> path = {start, end};
    return path;
}

bool ToolpathPlanner::line_intersects_polygon(const Point2D& start,
                                             const Point2D& end,
                                             const Polygon& polygon) {
    if (polygon.size() < 3) return false;

    for (size_t i = 0; i < polygon.size(); ++i) {
        size_t next = (i + 1) % polygon.size();

        if (line_segments_intersect(start, end, polygon[i], polygon[next])) {
            return true;
        }
    }

    return false;
}

bool ToolpathPlanner::line_segments_intersect(const Point2D& p1, const Point2D& p2,
                                             const Point2D& p3, const Point2D& p4) {
    double d1 = direction(p3, p4, p1);
    double d2 = direction(p3, p4, p2);
    double d3 = direction(p1, p2, p3);
    double d4 = direction(p1, p2, p4);

    if (((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) &&
        ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0))) {
        return true;
    }

    return false;
}

double ToolpathPlanner::direction(const Point2D& pi, const Point2D& pj, const Point2D& pk) {
    return (pk.x - pi.x) * (pj.y - pi.y) - (pj.x - pi.x) * (pk.y - pi.y);
}

double ToolpathPlanner::calculate_extrusion_amount(const ToolpathSegment& segment,
                                                 const ToolpathParameters& params) {
    if (segment.is_travel) {
        return 0.0;
    }

    double length = calculate_segment_length(segment);
    double cross_section_area = segment.extrusion_width * segment.extrusion_height;
    double volume = length * cross_section_area;

    // Convert volume to filament length
    double filament_cross_section_area = M_PI * std::pow(params.filament_diameter / 2.0, 2);
    return volume / filament_cross_section_area;
}

double ToolpathPlanner::calculate_segment_length(const ToolpathSegment& segment) {
    return segment.start.distance_to(segment.end);
}

double ToolpathPlanner::calculate_print_time_for_layer(const LayerToolpath& toolpath,
                                                       const ToolpathParameters& params) {
    double total_time = 0.0;

    for (const auto& segment : toolpath.segments) {
        total_time += calculate_print_time(segment, params);
    }

    return total_time;
}

double ToolpathPlanner::calculate_print_time(const ToolpathSegment& segment,
                                           const ToolpathParameters& params) {
    double length = calculate_segment_length(segment);
    if (length < 1e-10) return 0.0;

    if (segment.is_travel) {
        return length / params.travel_speed;
    } else {
        return length / segment.speed;
    }
}

void ToolpathPlanner::optimize_toolpath_order(std::vector<ToolpathSegment>& segments,
                                             const ToolpathParameters& params) {
    // Simple nearest-neighbor optimization
    if (segments.empty()) return;

    std::vector<ToolpathSegment> optimized;
    optimized.reserve(segments.size());

    Point2D current_position = segments[0].start;
    std::vector<bool> used(segments.size(), false);

    // Find closest segment and add to optimized path
    for (size_t i = 0; i < segments.size(); ++i) {
        double min_distance = std::numeric_limits<double>::max();
        size_t closest_index = 0;

        for (size_t j = 0; j < segments.size(); ++j) {
            if (!used[j]) {
                double distance = current_position.distance_to(segments[j].start);
                if (distance < min_distance) {
                    min_distance = distance;
                    closest_index = j;
                }
            }
        }

        optimized.push_back(segments[closest_index]);
        used[closest_index] = true;
        current_position = segments[closest_index].end;
    }

    segments = optimized;
}

void ToolpathPlanner::merge_adjacent_segments(std::vector<ToolpathSegment>& segments,
                                            double tolerance) {
    if (segments.empty()) return;

    std::vector<ToolpathSegment> merged;
    std::vector<bool> used(segments.size(), false);

    for (size_t i = 0; i < segments.size(); ++i) {
        if (used[i]) continue;

        ToolpathSegment current = segments[i];
        used[i] = true;

        // Look for adjacent segments to merge
        bool found_merge = true;
        while (found_merge) {
            found_merge = false;

            for (size_t j = i + 1; j < segments.size(); ++j) {
                if (used[j]) continue;

                // Check if segments are adjacent and compatible
                if (current.end.distance_to(segments[j].start) < tolerance &&
                    std::abs(current.extrusion_width - segments[j].extrusion_width) < tolerance &&
                    current.type == segments[j].type) {

                    // Merge segments
                    current.end = segments[j].end;
                    used[j] = true;
                    found_merge = true;
                    break;
                }
            }
        }

        merged.push_back(current);
    }

    segments = merged;
}

void ToolpathPlanner::remove_redundant_travel_moves(std::vector<ToolpathSegment>& segments) {
    // Remove very short travel moves
    auto it = std::remove_if(segments.begin(), segments.end(),
        [](const ToolpathSegment& segment) {
            return segment.is_travel && segment.start.distance_to(segment.end) < 0.1;
        });

    segments.erase(it, segments.end());
}

bool ToolpathPlanner::validate_toolpath(const LayerToolpath& toolpath,
                                       const ToolpathParameters& params) {
    // Basic validation checks
    if (toolpath.segments.empty()) {
        return false;
    }

    for (const auto& segment : toolpath.segments) {
        if (segment.extrusion_width <= 0 || segment.extrusion_height <= 0) {
            return false;
        }

        if (!segment.is_travel && segment.speed <= 0) {
            return false;
        }
    }

    return true;
}

void ToolpathPlanner::fix_toolpath_issues(LayerToolpath& toolpath,
                                        const ToolpathParameters& params) {
    // Fix common issues
    for (auto& segment : toolpath.segments) {
        if (segment.extrusion_width <= 0) {
            segment.extrusion_width = params.nozzle_diameter;
        }

        if (segment.extrusion_height <= 0) {
            segment.extrusion_height = params.layer_height;
        }

        if (!segment.is_travel && segment.speed <= 0) {
            segment.speed = params.perimeter_speed;
        }
    }
}

void ToolpathPlanner::ensure_toolpath_continuity(std::vector<LayerToolpath>& toolpaths) {
    // Ensure toolpaths connect properly between layers
    for (size_t i = 1; i < toolpaths.size(); ++i) {
        auto& prev_layer = toolpaths[i - 1];
        auto& curr_layer = toolpaths[i];

        if (!prev_layer.segments.empty() && !curr_layer.segments.empty()) {
            Point2D prev_end = prev_layer.segments.back().end;
            Point2D curr_start = curr_layer.segments.front().start;

            // Add travel move if needed
            if (prev_end.distance_to(curr_start) > 0.1) {
                ToolpathSegment travel_move(prev_end, curr_start);
                travel_move.type = ToolpathType::TRAVEL;
                travel_move.is_travel = true;
                travel_move.layer_index = curr_layer.layer_index;
                travel_move.speed = 120.0; // Default travel speed

                curr_layer.segments.insert(curr_layer.segments.begin(), travel_move);
            }
        }
    }
}

void ToolpathPlanner::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void ToolpathPlanner::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void ToolpathPlanner::clear_cache() {
    infill_cache_.clear();
}

// Infill cache implementation
void ToolpathPlanner::InfillCache::add_pattern(const Polygons& contours, double spacing,
                                               int pattern_type, const std::vector<ToolpathSegment>& pattern) {
    if (cache.size() >= max_cache_size) {
        clear();
    }

    // Calculate bounding box area as cache key
    double min_x = contours[0][0].x, max_x = contours[0][0].x;
    double min_y = contours[0][0].y, max_y = contours[0][0].y;

    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }

    double area = (max_x - min_x) * (max_y - min_y);
    CacheKey key{area, spacing, pattern_type};
    cache[key] = pattern;
}

bool ToolpathPlanner::InfillCache::get_pattern(const Polygons& contours, double spacing,
                                              int pattern_type, std::vector<ToolpathSegment>& out_pattern) {
    // Calculate bounding box area
    double min_x = contours[0][0].x, max_x = contours[0][0].x;
    double min_y = contours[0][0].y, max_y = contours[0][0].y;

    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            min_x = std::min(min_x, point.x);
            max_x = std::max(max_x, point.x);
            min_y = std::min(min_y, point.y);
            max_y = std::max(max_y, point.y);
        }
    }

    double area = (max_x - min_x) * (max_y - min_y);
    CacheKey key{area, spacing, pattern_type};

    auto it = cache.find(key);
    if (it != cache.end()) {
        out_pattern = it->second;
        return true;
    }

    return false;
}

void ToolpathPlanner::InfillCache::clear() {
    cache.clear();
}

// Convenience function implementations
std::vector<LayerToolpath> plan_simple_toolpaths(const std::vector<Layer>& layers) {
    ToolpathPlanner planner;
    ToolpathParameters params;

    auto result = planner.plan_toolpaths(layers, params);
    return result.layer_toolpaths;
}

std::vector<LayerToolpath> plan_quality_toolpaths(const std::vector<Layer>& layers) {
    ToolpathPlanner planner;
    ToolpathParameters params;

    params.perimeter_count = 3;  // More perimeters for quality
    params.infill_density = 0.3; // Higher infill density
    params.perimeter_speed = 40.0; // Slower perimeters for quality
    params.infill_speed = 60.0;   // Slower infill

    auto result = planner.plan_toolpaths(layers, params);
    return result.layer_toolpaths;
}

std::vector<LayerToolpath> plan_speed_toolpaths(const std::vector<Layer>& layers) {
    ToolpathPlanner planner;
    ToolpathParameters params;

    params.perimeter_count = 2;  // Fewer perimeters for speed
    params.infill_density = 0.15; // Lower infill density
    params.perimeter_speed = 80.0; // Faster perimeters
    params.infill_speed = 100.0;   // Faster infill

    auto result = planner.plan_toolpaths(layers, params);
    return result.layer_toolpaths;
}

double estimate_toolpath_print_time(const std::vector<LayerToolpath>& toolpaths) {
    double total_time = 0.0;

    for (const auto& layer : toolpaths) {
        total_time += layer.estimated_time;
    }

    return total_time;
}

double estimate_toolpath_filament_usage(const std::vector<LayerToolpath>& toolpaths,
                                         double filament_diameter) {
    double total_extrusion = 0.0;

    for (const auto& layer : toolpaths) {
        total_extrusion += layer.total_extrusion;
    }

    // Convert from mm³ to mm of filament
    double filament_area = M_PI * std::pow(filament_diameter / 2.0, 2);
    return total_extrusion / filament_area;
}

ToolpathParameters get_recommended_toolpath_parameters(const std::vector<Layer>& layers) {
    ToolpathParameters params;

    if (layers.empty()) {
        return params;
    }

    // Calculate total model size
    double total_height = 0.0;
    double max_area = 0.0;

    for (const auto& layer : layers) {
        total_height += layer.layer_height;

        for (const auto& contour : layer.perimeters) {
            if (contour.size() >= 3) {
                double area = 0.0;
                for (size_t i = 0; i < contour.size(); ++i) {
                    size_t next = (i + 1) % contour.size();
                    area += contour[i].x * contour[next].y - contour[next].x * contour[i].y;
                }
                area = std::abs(area) * 0.5;
                max_area = std::max(max_area, area);
            }
        }
    }

    // Adjust parameters based on model size
    if (total_height < 20.0) {
        params.layer_height = 0.1;  // Fine detail for small models
        params.perimeter_count = 3;
        params.infill_density = 0.3;
    } else if (total_height < 100.0) {
        params.layer_height = 0.2;  // Standard settings
        params.perimeter_count = 2;
        params.infill_density = 0.2;
    } else {
        params.layer_height = 0.3;  // Faster printing for large models
        params.perimeter_count = 2;
        params.infill_density = 0.15;
    }

    return params;
}

} // namespace geometry
} // namespace turbo_snail