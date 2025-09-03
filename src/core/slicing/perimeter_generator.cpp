/**
 * @file perimeter_generator.cpp
 * @brief Implementation of production-grade perimeter generation
 */

#include "perimeter_generator.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace turbo_snail {
namespace slicing {

PerimeterGenerator::PerimeterGenerator() {
    // Initialize Clipper2 wrapper and statistics
    stats_ = PerimeterStats{};
}

PerimeterGenerator::~PerimeterGenerator() {
    // Cleanup
}

PerimeterLayer PerimeterGenerator::generate_perimeters(const geometry::Polygons& layer_contours,
                                                      double z_height,
                                                      const PerimeterParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    PerimeterLayer result;
    result.layer_z_height = z_height;
    
    if (layer_contours.empty()) {
        return result;
    }
    
    update_progress(0.0);
    
    // Step 1: Generate perimeter paths through progressive offsetting
    geometry::Polygons current_contours = layer_contours;
    std::vector<PerimeterPath> all_perimeters;
    
    for (int i = 0; i < params.perimeter_count; ++i) {
        if (current_contours.empty()) break;
        
        bool is_external = (i == 0);
        double offset_distance = params.line_width * 0.5;
        
        // Create perimeter paths from current contours
        for (const auto& contour : current_contours) {
            if (contour.size() < 3) continue; // Skip degenerate polygons
            
            PerimeterPath path = create_perimeter_from_polygon(
                contour, i, is_external, false, params);
            
            if (is_external) {
                path.speed = params.outer_perimeter_speed;
                result.external_perimeters.push_back(path);
            } else {
                path.speed = params.inner_perimeter_speed;
                result.internal_perimeters.push_back(path);
            }
            
            all_perimeters.push_back(path);
        }
        
        // Offset contours inward for next perimeter
        current_contours = offset_polygons_inward(current_contours, offset_distance, params);
        
        update_progress(0.3 + 0.4 * (i + 1) / params.perimeter_count);
    }
    
    update_progress(0.7);
    
    // Step 2: Detect and fill thin wall gaps
    if (params.enable_gap_fill && params.perimeter_count > 1) {
        geometry::Polygons outer_boundaries = layer_contours;
        geometry::Polygons inner_boundaries = current_contours;
        
        auto gap_fills = detect_and_fill_gaps(outer_boundaries, inner_boundaries, params);
        result.gap_fill_paths = gap_fills;
        
        stats_.gap_fills_created += static_cast<int>(gap_fills.size());
    }
    
    update_progress(0.85);
    
    // Step 3: Optimize perimeter order and seam positions
    optimize_perimeter_order(result.external_perimeters, params);
    optimize_perimeter_order(result.internal_perimeters, params);
    
    // Step 4: Calculate statistics
    result.perimeter_count = static_cast<int>(all_perimeters.size());
    result.total_perimeter_length = 0.0;
    
    for (const auto& perimeter : all_perimeters) {
        result.total_perimeter_length += perimeter.total_length;
        if (perimeter.has_thin_sections) {
            result.thin_wall_sections++;
        }
    }
    
    if (!all_perimeters.empty()) {
        double total_width = 0.0;
        for (const auto& perimeter : all_perimeters) {
            total_width += perimeter.width;
        }
        result.average_line_width = total_width / all_perimeters.size();
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.total_processing_time = std::chrono::duration<double>(end_time - start_time).count();
    stats_.total_perimeters_generated += result.perimeter_count;
    
    update_progress(1.0);
    
    return result;
}

PerimeterLayer PerimeterGenerator::generate_perimeters_from_config(const geometry::Polygons& layer_contours,
                                                                   double z_height,
                                                                   const config::PrintConfig& print_config) {
    // Convert PrintConfig to PerimeterParameters
    PerimeterParameters params;
    params.perimeter_count = print_config.perimeter_count;
    params.line_width = print_config.line_width;
    params.nozzle_diameter = print_config.nozzle_diameter;
    params.perimeter_overlap = print_config.perimeter_overlap;
    params.external_perimeters_first = print_config.external_perimeters_first;
    
    // Speed settings from comprehensive config
    params.outer_perimeter_speed = print_config.outer_perimeter_speed;
    params.inner_perimeter_speed = print_config.inner_perimeter_speed;
    params.gap_fill_speed = print_config.gap_fill_speed;
    
    return generate_perimeters(layer_contours, z_height, params);
}

void PerimeterGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

std::vector<PerimeterPath> PerimeterGenerator::generate_perimeter_paths(const geometry::Polygons& contours,
                                                                        const PerimeterParameters& params) {
    std::vector<PerimeterPath> paths;
    
    for (size_t i = 0; i < contours.size(); ++i) {
        const auto& contour = contours[i];
        if (contour.size() < 3) continue;
        
        PerimeterPath path = create_perimeter_from_polygon(
            contour, 0, true, false, params);
        paths.push_back(path);
    }
    
    return paths;
}

PerimeterPath PerimeterGenerator::create_perimeter_from_polygon(const geometry::Polygon& polygon,
                                                               int perimeter_index,
                                                               bool is_external,
                                                               bool is_hole,
                                                               const PerimeterParameters& params) {
    PerimeterPath path;
    path.points = polygon;
    path.is_external = is_external;
    path.is_hole = is_hole;
    path.perimeter_index = perimeter_index;
    path.width = params.line_width;
    path.speed = is_external ? params.outer_perimeter_speed : params.inner_perimeter_speed;
    
    // Calculate total length
    path.total_length = 0.0;
    for (size_t i = 0; i < polygon.size(); ++i) {
        size_t next = (i + 1) % polygon.size();
        path.total_length += polygon[i].distance_to(polygon[next]);
    }
    
    // Find optimal seam position
    geometry::Point2D previous_seam(0, 0); // TODO: Use actual previous seam position
    path.seam_position = find_optimal_seam_position(polygon, params, previous_seam);
    path.seam_quality_score = calculate_seam_quality_score(polygon, path.seam_position, params);
    
    // Detect thin wall sections
    for (size_t i = 0; i < polygon.size(); ++i) {
        if (is_thin_wall_section(polygon, i, (i + 1) % polygon.size(), params)) {
            path.has_thin_sections = true;
            path.thin_section_indices.push_back(i);
        }
    }
    
    return path;
}

geometry::Polygons PerimeterGenerator::offset_polygons_inward(const geometry::Polygons& polygons,
                                                             double offset_distance,
                                                             const PerimeterParameters& params) {
    geometry::Polygons result;
    
    for (const auto& polygon : polygons) {
        // Use Clipper2 for robust offsetting
        geometry::Clipper2Wrapper::OffsetParameters offset_params;
        offset_params.offset_distance = -offset_distance; // Negative = inward
        offset_params.tolerance = params.simplification_tolerance;
        offset_params.round_corners = true;
        
        auto offset_result = clipper_wrapper_.offset_polygon(polygon, offset_params);
        if (offset_result.has_value()) {
            // Only keep polygons that are large enough to be printable
            double area = 0.0;
            const auto& offset_poly = offset_result.value();
            
            // Calculate area using shoelace formula
            for (size_t i = 0; i < offset_poly.size(); ++i) {
                size_t next = (i + 1) % offset_poly.size();
                area += offset_poly[i].x * offset_poly[next].y - offset_poly[next].x * offset_poly[i].y;
            }
            area = std::abs(area) * 0.5;
            
            // Only keep if area is above minimum threshold
            double min_area = params.min_perimeter_width * params.min_perimeter_width;
            if (area > min_area) {
                result.push_back(offset_poly);
            }
        }
    }
    
    return result;
}

geometry::Polygons PerimeterGenerator::offset_polygons_outward(const geometry::Polygons& polygons,
                                                              double offset_distance,
                                                              const PerimeterParameters& params) {
    geometry::Polygons result;
    
    for (const auto& polygon : polygons) {
        geometry::Clipper2Wrapper::OffsetParameters offset_params;
        offset_params.offset_distance = offset_distance; // Positive = outward
        offset_params.tolerance = params.simplification_tolerance;
        offset_params.round_corners = true;
        
        auto offset_result = clipper_wrapper_.offset_polygon(polygon, offset_params);
        if (offset_result.has_value()) {
            result.push_back(offset_result.value());
        }
    }
    
    return result;
}

std::vector<PerimeterPath> PerimeterGenerator::detect_and_fill_gaps(const geometry::Polygons& outer_contours,
                                                                    const geometry::Polygons& inner_contours,
                                                                    const PerimeterParameters& params) {
    std::vector<PerimeterPath> gap_fills;
    
    // Simple gap detection: find areas between outer and inner contours
    // that are thin enough to require gap fill but wide enough to print
    
    for (const auto& outer_contour : outer_contours) {
        for (const auto& inner_contour : inner_contours) {
            // Calculate minimum distance between contours
            double min_distance = std::numeric_limits<double>::max();
            
            for (const auto& outer_point : outer_contour) {
                for (const auto& inner_point : inner_contour) {
                    double distance = outer_point.distance_to(inner_point);
                    min_distance = std::min(min_distance, distance);
                }
            }
            
            // If gap is within fill threshold, create gap fill path
            if (min_distance < params.gap_fill_threshold && 
                min_distance > params.thin_wall_min_width) {
                
                PerimeterPath gap_fill;
                gap_fill.is_external = false;
                gap_fill.is_hole = false;
                gap_fill.perimeter_index = -1; // Mark as gap fill
                gap_fill.width = min_distance;
                gap_fill.speed = params.gap_fill_speed;
                gap_fill.has_thin_sections = true;
                
                // Create simple gap fill path (midline between contours)
                // This is simplified - production implementation would use medial axis
                if (outer_contour.size() > 0 && inner_contour.size() > 0) {
                    for (size_t i = 0; i < std::min(outer_contour.size(), inner_contour.size()); ++i) {
                        geometry::Point2D midpoint(
                            (outer_contour[i].x + inner_contour[i].x) * 0.5,
                            (outer_contour[i].y + inner_contour[i].y) * 0.5
                        );
                        gap_fill.points.push_back(midpoint);
                    }
                    
                    if (gap_fill.points.size() >= 2) {
                        gap_fills.push_back(gap_fill);
                    }
                }
            }
        }
    }
    
    return gap_fills;
}

size_t PerimeterGenerator::find_optimal_seam_position(const geometry::Polygon& perimeter,
                                                     const PerimeterParameters& params,
                                                     const geometry::Point2D& previous_seam_position) {
    if (perimeter.empty()) return 0;
    
    switch (params.seam_position) {
        case PerimeterParameters::SeamPosition::SHARPEST_CORNER:
            return find_sharpest_corner(perimeter);
            
        case PerimeterParameters::SeamPosition::HIDDEN:
            return find_most_hidden_position(perimeter);
            
        case PerimeterParameters::SeamPosition::REAR:
            // Find point with maximum Y coordinate (rear of build plate)
            {
                size_t rear_pos = 0;
                double max_y = perimeter[0].y;
                for (size_t i = 1; i < perimeter.size(); ++i) {
                    if (perimeter[i].y > max_y) {
                        max_y = perimeter[i].y;
                        rear_pos = i;
                    }
                }
                return rear_pos;
            }
            
        case PerimeterParameters::SeamPosition::ALIGNED:
            // Find position closest to previous seam (vertical alignment)
            if (params.optimize_seam_travel) {
                size_t closest_pos = 0;
                double min_distance = perimeter[0].distance_to(previous_seam_position);
                for (size_t i = 1; i < perimeter.size(); ++i) {
                    double distance = perimeter[i].distance_to(previous_seam_position);
                    if (distance < min_distance) {
                        min_distance = distance;
                        closest_pos = i;
                    }
                }
                return closest_pos;
            }
            return 0;
            
        case PerimeterParameters::SeamPosition::RANDOM:
        default:
            return rand() % perimeter.size();
    }
}

size_t PerimeterGenerator::find_sharpest_corner(const geometry::Polygon& perimeter) {
    if (perimeter.size() < 3) return 0;
    
    size_t sharpest = 0;
    double min_angle = M_PI * 2; // Maximum possible angle
    
    for (size_t i = 0; i < perimeter.size(); ++i) {
        size_t prev = (i + perimeter.size() - 1) % perimeter.size();
        size_t next = (i + 1) % perimeter.size();
        
        // Calculate vectors
        geometry::Point2D v1(perimeter[i].x - perimeter[prev].x, 
                            perimeter[i].y - perimeter[prev].y);
        geometry::Point2D v2(perimeter[next].x - perimeter[i].x,
                            perimeter[next].y - perimeter[i].y);
        
        // Calculate angle between vectors
        double dot = v1.x * v2.x + v1.y * v2.y;
        double mag1 = std::sqrt(v1.x * v1.x + v1.y * v1.y);
        double mag2 = std::sqrt(v2.x * v2.x + v2.y * v2.y);
        
        if (mag1 > 1e-6 && mag2 > 1e-6) {
            double cos_angle = dot / (mag1 * mag2);
            cos_angle = std::max(-1.0, std::min(1.0, cos_angle)); // Clamp
            double angle = std::acos(cos_angle);
            
            if (angle < min_angle) {
                min_angle = angle;
                sharpest = i;
            }
        }
    }
    
    return sharpest;
}

size_t PerimeterGenerator::find_most_hidden_position(const geometry::Polygon& perimeter) {
    // Simplified: find most concave position
    // Production version would use visibility analysis
    return find_sharpest_corner(perimeter);
}

double PerimeterGenerator::calculate_seam_quality_score(const geometry::Polygon& perimeter,
                                                       size_t position,
                                                       const PerimeterParameters& params) {
    if (perimeter.size() < 3 || position >= perimeter.size()) return 0.0;
    
    // Higher score = better seam location
    double score = 0.0;
    
    // Bonus for sharp corners (easier to hide)
    size_t prev = (position + perimeter.size() - 1) % perimeter.size();
    size_t next = (position + 1) % perimeter.size();
    
    geometry::Point2D v1(perimeter[position].x - perimeter[prev].x, 
                        perimeter[position].y - perimeter[prev].y);
    geometry::Point2D v2(perimeter[next].x - perimeter[position].x,
                        perimeter[next].y - perimeter[position].y);
    
    double dot = v1.x * v2.x + v1.y * v2.y;
    double mag1 = std::sqrt(v1.x * v1.x + v1.y * v1.y);
    double mag2 = std::sqrt(v2.x * v2.x + v2.y * v2.y);
    
    if (mag1 > 1e-6 && mag2 > 1e-6) {
        double cos_angle = dot / (mag1 * mag2);
        double angle = std::acos(std::max(-1.0, std::min(1.0, cos_angle)));
        
        // Sharp corners get higher scores
        score += (M_PI - angle) / M_PI * 10.0;
    }
    
    return score;
}

bool PerimeterGenerator::is_thin_wall_section(const geometry::Polygon& contour,
                                             size_t start_idx,
                                             size_t end_idx,
                                             const PerimeterParameters& params) {
    // Simplified thin wall detection
    // Production version would calculate actual wall thickness
    if (contour.size() < 3) return false;
    
    double segment_length = contour[start_idx].distance_to(contour[end_idx]);
    return segment_length < params.thin_wall_min_width * 2.0;
}

void PerimeterGenerator::optimize_perimeter_order(std::vector<PerimeterPath>& perimeters,
                                                 const PerimeterParameters& params) {
    if (perimeters.size() <= 1) return;
    
    // Sort by print order preference
    if (params.external_perimeters_first) {
        std::sort(perimeters.begin(), perimeters.end(), 
                 [](const PerimeterPath& a, const PerimeterPath& b) {
                     if (a.is_external != b.is_external) {
                         return a.is_external; // External first
                     }
                     return a.perimeter_index < b.perimeter_index;
                 });
    } else {
        std::sort(perimeters.begin(), perimeters.end(),
                 [](const PerimeterPath& a, const PerimeterPath& b) {
                     if (a.is_external != b.is_external) {
                         return !a.is_external; // Internal first
                     }
                     return a.perimeter_index < b.perimeter_index;
                 });
    }
}

void PerimeterGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// High-level convenience functions
std::vector<PerimeterPath> generate_simple_perimeters(const geometry::Polygons& contours,
                                                     int perimeter_count,
                                                     double line_width) {
    PerimeterGenerator generator;
    PerimeterParameters params;
    params.perimeter_count = perimeter_count;
    params.line_width = line_width;
    
    auto result = generator.generate_perimeters(contours, 0.0, params);
    
    std::vector<PerimeterPath> all_paths;
    all_paths.insert(all_paths.end(), result.external_perimeters.begin(), result.external_perimeters.end());
    all_paths.insert(all_paths.end(), result.internal_perimeters.begin(), result.internal_perimeters.end());
    
    return all_paths;
}

std::vector<geometry::PathSegment> perimeters_to_toolpath(const std::vector<PerimeterPath>& perimeters) {
    std::vector<geometry::PathSegment> toolpath;
    
    for (const auto& perimeter : perimeters) {
        if (perimeter.points.size() < 2) continue;
        
        // Convert polygon points to path segments
        for (size_t i = 0; i < perimeter.points.size(); ++i) {
            size_t next = (i + 1) % perimeter.points.size();
            
            geometry::PathSegment segment(
                perimeter.points[i],
                perimeter.points[next],
                perimeter.width,
                perimeter.speed
            );
            segment.is_travel_move = false;
            
            toolpath.push_back(segment);
        }
    }
    
    return toolpath;
}

} // namespace slicing  
} // namespace turbo_snail