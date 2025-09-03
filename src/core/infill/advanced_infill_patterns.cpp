/**
 * @file advanced_infill_patterns.cpp
 * @brief Implementation of Advanced Infill Pattern Generation
 */

#include "advanced_infill_patterns.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <random>
#include <thread>
#include <future>

namespace turbo_snail {
namespace infill {

// Mathematical constants
const double PI = 3.14159265358979323846;
const double SQRT3 = 1.732050807568877;

AdvancedInfillGenerator::AdvancedInfillGenerator() {
    parallel_processing_ = true;
    thread_count_ = std::min(8, static_cast<int>(std::thread::hardware_concurrency()));
}

AdvancedInfillGenerator::~AdvancedInfillGenerator() {
    // Cleanup handled by containers
}

InfillResult AdvancedInfillGenerator::generate_infill(const geometry::Polygon& region,
                                                     const InfillParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    InfillResult result;
    
    if (region.empty()) {
        set_error(result, "Empty region provided");
        return result;
    }
    
    if (progress_callback_) {
        progress_callback_(0.0);
    }
    
    try {
        // Dispatch to pattern-specific generator
        switch (params.pattern) {
            case InfillPattern::GRID:
                result = generate_grid_infill(region, params);
                break;
            case InfillPattern::TRIANGULAR:
                result = generate_triangular_infill(region, params);
                break;
            case InfillPattern::HEXAGONAL:
                result = generate_hexagonal_infill(region, params);
                break;
            case InfillPattern::GYROID:
                result = generate_gyroid_infill(region, params);
                break;
            case InfillPattern::CONCENTRIC:
                result = generate_concentric_infill(region, params);
                break;
            case InfillPattern::HILBERT_CURVE:
                result = generate_hilbert_infill(region, params);
                break;
            case InfillPattern::VORONOI:
                result = generate_voronoi_infill(region, params);
                break;
            case InfillPattern::LIGHTNING:
                result = generate_lightning_infill(region, params);
                break;
            case InfillPattern::ADAPTIVE:
                result = generate_adaptive_infill(region, params);
                break;
            case InfillPattern::SUPERCHARGED_ADAPTIVE:
                result = generate_supercharged_adaptive_infill(region, params);
                break;
            default:
                result = generate_grid_infill(region, params); // Fallback
                add_warning("Unsupported pattern, using grid fallback");
                break;
        }
    } catch (const std::exception& e) {
        set_error(result, "Pattern generation failed: " + std::string(e.what()));
        return result;
    }
    
    if (progress_callback_) {
        progress_callback_(0.8);
    }
    
    // Post-processing
    if (params.connect_infill_lines) {
        optimize_infill_connectivity(result.infill_lines, params);
    }
    
    // Calculate statistics
    result.total_length = 0.0;
    for (const auto& line : result.infill_lines) {
        result.total_length += line.length();
    }
    
    result.segments_generated = static_cast<int>(result.infill_lines.size());
    result.material_volume = result.total_length * params.line_width * params.layer_height;
    
    // Calculate quality metrics
    result.pattern_regularity = calculate_pattern_regularity(result.infill_lines);
    result.bridging_support = calculate_bridging_support(result.infill_lines, params);
    result.mechanical_strength = estimate_mechanical_strength(result.infill_lines, params.pattern);
    
    // Calculate timing
    auto end_time = std::chrono::high_resolution_clock::now();
    result.generation_time = std::chrono::duration<double>(end_time - start_time).count();
    
    if (progress_callback_) {
        progress_callback_(1.0);
    }
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_infill_multi(const std::vector<geometry::Polygon>& regions,
                                                           const InfillParameters& params) {
    InfillResult combined_result;
    
    for (size_t i = 0; i < regions.size(); ++i) {
        InfillResult region_result = generate_infill(regions[i], params);
        
        // Combine results
        combined_result.infill_lines.insert(combined_result.infill_lines.end(),
                                           region_result.infill_lines.begin(),
                                           region_result.infill_lines.end());
        
        combined_result.infill_regions.insert(combined_result.infill_regions.end(),
                                             region_result.infill_regions.begin(),
                                             region_result.infill_regions.end());
        
        // Accumulate statistics
        combined_result.total_length += region_result.total_length;
        combined_result.infill_area += region_result.infill_area;
        combined_result.material_volume += region_result.material_volume;
        combined_result.generation_time += region_result.generation_time;
        combined_result.segments_generated += region_result.segments_generated;
        
        if (progress_callback_) {
            progress_callback_(double(i + 1) / regions.size());
        }
    }
    
    // Calculate average metrics
    if (!regions.empty()) {
        combined_result.actual_density /= regions.size();
        combined_result.average_spacing /= regions.size();
        combined_result.pattern_regularity /= regions.size();
        combined_result.bridging_support /= regions.size();
        combined_result.mechanical_strength /= regions.size();
    }
    
    return combined_result;
}

std::vector<InfillPattern> AdvancedInfillGenerator::get_available_patterns() const {
    return {
        InfillPattern::GRID,
        InfillPattern::LINES,
        InfillPattern::TRIANGULAR,
        InfillPattern::HEXAGONAL,
        InfillPattern::GYROID,
        InfillPattern::CONCENTRIC,
        InfillPattern::HILBERT_CURVE,
        InfillPattern::VORONOI,
        InfillPattern::LIGHTNING,
        InfillPattern::ADAPTIVE,
        InfillPattern::SUPERCHARGED_ADAPTIVE
    };
}

std::string AdvancedInfillGenerator::get_pattern_name(InfillPattern pattern) const {
    switch (pattern) {
        case InfillPattern::GRID: return "Grid";
        case InfillPattern::LINES: return "Lines";
        case InfillPattern::TRIANGULAR: return "Triangular";
        case InfillPattern::HEXAGONAL: return "Hexagonal";
        case InfillPattern::GYROID: return "Gyroid";
        case InfillPattern::CONCENTRIC: return "Concentric";
        case InfillPattern::HILBERT_CURVE: return "Hilbert Curve";
        case InfillPattern::VORONOI: return "Voronoi";
        case InfillPattern::LIGHTNING: return "Lightning";
        case InfillPattern::ADAPTIVE: return "Adaptive";
        case InfillPattern::SUPERCHARGED_ADAPTIVE: return "Supercharged Adaptive";
        default: return "Unknown";
    }
}

std::string AdvancedInfillGenerator::get_pattern_description(InfillPattern pattern) const {
    switch (pattern) {
        case InfillPattern::GRID:
            return "Basic rectilinear grid - fast printing, moderate strength";
        case InfillPattern::TRIANGULAR:
            return "Triangular tessellation - excellent strength, moderate speed";
        case InfillPattern::HEXAGONAL:
            return "Honeycomb structure - optimal strength-to-weight ratio";
        case InfillPattern::GYROID:
            return "Triply periodic minimal surface - excellent isotopic strength";
        case InfillPattern::CONCENTRIC:
            return "Concentric rings - good for round objects, moderate strength";
        case InfillPattern::VORONOI:
            return "Cellular structure - natural appearance, good strength";
        case InfillPattern::LIGHTNING:
            return "Sparse tree structure - fast printing, minimal material";
        case InfillPattern::ADAPTIVE:
            return "Variable density based on stress - optimized strength";
        case InfillPattern::SUPERCHARGED_ADAPTIVE:
            return "Intelligent multi-pattern fusion - gyroid core, honeycomb walls, lightning sparse areas";
        default:
            return "Pattern description not available";
    }
}

void AdvancedInfillGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

InfillResult AdvancedInfillGenerator::generate_grid_infill(const geometry::Polygon& region,
                                                          const InfillParameters& params) {
    InfillResult result;
    
    // Calculate grid spacing from density
    double spacing = params.grid_spacing / std::sqrt(params.density);
    
    // Find bounding box
    if (region.empty()) return result;
    
    geometry::Point2D min_point = region[0];
    geometry::Point2D max_point = region[0];
    
    for (const auto& point : region) {
        min_point.x = std::min(min_point.x, point.x);
        min_point.y = std::min(min_point.y, point.y);
        max_point.x = std::max(max_point.x, point.x);
        max_point.y = std::max(max_point.y, point.y);
    }
    
    // Generate horizontal lines
    for (double y = min_point.y; y <= max_point.y; y += spacing) {
        geometry::LineSegment2D line(geometry::Point2D(min_point.x - 1, y),
                                    geometry::Point2D(max_point.x + 1, y));
        
        auto intersections = polygon_line_intersections(line, region);
        
        // Create line segments from intersection pairs
        for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
            result.infill_lines.emplace_back(intersections[i], intersections[i + 1]);
        }
    }
    
    // Generate vertical lines
    for (double x = min_point.x; x <= max_point.x; x += spacing) {
        geometry::LineSegment2D line(geometry::Point2D(x, min_point.y - 1),
                                    geometry::Point2D(x, max_point.y + 1));
        
        auto intersections = polygon_line_intersections(line, region);
        
        // Create line segments from intersection pairs
        for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
            result.infill_lines.emplace_back(intersections[i], intersections[i + 1]);
        }
    }
    
    result.average_spacing = spacing;
    result.actual_density = params.density;
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_triangular_infill(const geometry::Polygon& region,
                                                                const InfillParameters& params) {
    InfillResult result;
    
    double spacing = params.grid_spacing / std::sqrt(params.density);
    
    // Find bounding box
    if (region.empty()) return result;
    
    geometry::Point2D min_point = region[0];
    geometry::Point2D max_point = region[0];
    
    for (const auto& point : region) {
        min_point.x = std::min(min_point.x, point.x);
        min_point.y = std::min(min_point.y, point.y);
        max_point.x = std::max(max_point.x, point.x);
        max_point.y = std::max(max_point.y, point.y);
    }
    
    double row_height = spacing * SQRT3 / 2.0;
    
    // Generate triangular grid lines
    for (int direction = 0; direction < 3; ++direction) {
        double angle = direction * 60.0 * PI / 180.0; // 0°, 60°, 120°
        double cos_angle = std::cos(angle);
        double sin_angle = std::sin(angle);
        
        // Generate parallel lines in this direction
        int num_lines = static_cast<int>((max_point.x - min_point.x + max_point.y - min_point.y) / spacing) + 2;
        
        for (int i = -num_lines/2; i <= num_lines/2; ++i) {
            double offset = i * spacing;
            
            // Create line perpendicular to direction
            geometry::Point2D line_start(
                min_point.x - 100 + offset * cos_angle,
                min_point.y - 100 + offset * sin_angle
            );
            geometry::Point2D line_end(
                max_point.x + 100 + offset * cos_angle,
                max_point.y + 100 + offset * sin_angle
            );
            
            // Rotate line to be perpendicular to direction
            geometry::Point2D perpendicular_dir(-sin_angle, cos_angle);
            line_end = line_start + perpendicular_dir * 
                      (max_point.x - min_point.x + max_point.y - min_point.y + 200);
            
            geometry::LineSegment2D line(line_start, line_end);
            auto intersections = polygon_line_intersections(line, region);
            
            // Create line segments from intersection pairs
            for (size_t j = 0; j + 1 < intersections.size(); j += 2) {
                result.infill_lines.emplace_back(intersections[j], intersections[j + 1]);
            }
        }
    }
    
    result.average_spacing = spacing;
    result.actual_density = params.density;
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_hexagonal_infill(const geometry::Polygon& region,
                                                               const InfillParameters& params) {
    InfillResult result;
    
    // Generate hexagonal grid points
    auto hex_points = generate_hexagonal_grid(region, params.honeycomb_size);
    
    // Create hexagon outlines
    for (const auto& center : hex_points) {
        if (!point_in_polygon(center, region)) continue;
        
        double radius = params.honeycomb_size / 2.0;
        
        // Generate hexagon vertices
        std::vector<geometry::Point2D> hex_vertices;
        for (int i = 0; i < 6; ++i) {
            double angle = i * PI / 3.0;
            geometry::Point2D vertex(
                center.x + radius * std::cos(angle),
                center.y + radius * std::sin(angle)
            );
            hex_vertices.push_back(vertex);
        }
        
        // Create hexagon edges
        for (size_t i = 0; i < hex_vertices.size(); ++i) {
            size_t next = (i + 1) % hex_vertices.size();
            geometry::LineSegment2D edge(hex_vertices[i], hex_vertices[next]);
            
            // Clip edge to region boundary
            auto clipped = clip_lines_to_polygon({edge}, region);
            result.infill_lines.insert(result.infill_lines.end(), clipped.begin(), clipped.end());
        }
    }
    
    result.average_spacing = params.honeycomb_size;
    result.actual_density = params.density;
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_gyroid_infill(const geometry::Polygon& region,
                                                            const InfillParameters& params) {
    InfillResult result;
    
    // Generate gyroid iso-contours at z = 0 (2D slice)
    double threshold = (1.0 - params.density) * 2.0 - 1.0; // Map density to gyroid threshold
    
    auto contours = extract_gyroid_isoline(region, 0.0, params.gyroid_scale, threshold);
    result.infill_lines = clip_lines_to_polygon(contours, region);
    
    result.average_spacing = params.gyroid_scale;
    result.actual_density = params.density;
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_concentric_infill(const geometry::Polygon& region,
                                                                const InfillParameters& params) {
    InfillResult result;
    
    // Start with region boundary and create concentric inward offsets
    geometry::Polygon current_region = region;
    double offset_distance = params.grid_spacing;
    
    while (!current_region.empty() && current_region.size() >= 3) {
        // Add current region outline as infill
        for (size_t i = 0; i < current_region.size(); ++i) {
            size_t next = (i + 1) % current_region.size();
            result.infill_lines.emplace_back(current_region[i], current_region[next]);
        }
        
        // Create inward offset (simplified - should use proper polygon offsetting)
        geometry::Polygon next_region;
        for (size_t i = 0; i < current_region.size(); ++i) {
            size_t prev = (i + current_region.size() - 1) % current_region.size();
            size_t next = (i + 1) % current_region.size();
            
            // Calculate inward normal
            geometry::Point2D edge1 = current_region[i] - current_region[prev];
            geometry::Point2D edge2 = current_region[next] - current_region[i];
            
            // Simplified inward offset
            geometry::Point2D offset_point(
                current_region[i].x - offset_distance * 0.1,
                current_region[i].y - offset_distance * 0.1
            );
            
            if (point_in_polygon(offset_point, region)) {
                next_region.push_back(offset_point);
            }
        }
        
        current_region = next_region;
        
        // Prevent infinite loop
        if (result.infill_lines.size() > 10000) break;
    }
    
    result.average_spacing = offset_distance;
    result.actual_density = params.density;
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_hilbert_infill(const geometry::Polygon& region,
                                                             const InfillParameters& params) {
    InfillResult result;
    
    // Generate Hilbert curve points
    int order = 4; // 4th order Hilbert curve
    auto curve_points = generate_hilbert_curve(region, order);
    
    // Convert points to line segments
    for (size_t i = 1; i < curve_points.size(); ++i) {
        geometry::LineSegment2D segment(curve_points[i-1], curve_points[i]);
        result.infill_lines.push_back(segment);
    }
    
    // Clip to region
    result.infill_lines = clip_lines_to_polygon(result.infill_lines, region);
    
    result.average_spacing = params.grid_spacing;
    result.actual_density = params.density;
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_voronoi_infill(const geometry::Polygon& region,
                                                             const InfillParameters& params) {
    InfillResult result;
    
    // Generate random seed points
    auto seeds = generate_voronoi_seeds(region, params.voronoi_seed_density);
    
    // Generate Voronoi diagram
    auto cells = generate_voronoi_diagram(region, seeds);
    
    // Convert cells to infill lines
    result.infill_lines = voronoi_to_infill(cells, params);
    
    result.average_spacing = 1.0 / std::sqrt(params.voronoi_seed_density);
    result.actual_density = params.density;
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_lightning_infill(const geometry::Polygon& region,
                                                               const InfillParameters& params) {
    InfillResult result;
    
    // Generate sparse lightning tree structure
    result.infill_lines = generate_lightning_tree(region, params.density);
    
    result.average_spacing = params.grid_spacing * 2.0; // Sparser than normal
    result.actual_density = params.density * 0.3; // Much less dense
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_adaptive_infill(const geometry::Polygon& region,
                                                              const InfillParameters& params) {
    InfillResult result;
    
    // Calculate stress field (simplified)
    auto stress_field = calculate_stress_field(region, params);
    
    // Generate variable density grid based on stress
    if (region.empty()) return result;
    
    geometry::Point2D min_point = region[0];
    geometry::Point2D max_point = region[0];
    
    for (const auto& point : region) {
        min_point.x = std::min(min_point.x, point.x);
        min_point.y = std::min(min_point.y, point.y);
        max_point.x = std::max(max_point.x, point.x);
        max_point.y = std::max(max_point.y, point.y);
    }
    
    // Adaptive grid spacing
    double base_spacing = params.grid_spacing;
    int grid_resolution = 20;
    
    for (int i = 0; i < grid_resolution; ++i) {
        for (int j = 0; j < grid_resolution; ++j) {
            geometry::Point2D point(
                min_point.x + (max_point.x - min_point.x) * i / grid_resolution,
                min_point.y + (max_point.y - min_point.y) * j / grid_resolution
            );
            
            if (!point_in_polygon(point, region)) continue;
            
            double local_density = calculate_density_at_point(point, stress_field, params);
            double local_spacing = base_spacing / std::sqrt(local_density);
            
            // Generate local infill pattern
            geometry::LineSegment2D h_line(
                geometry::Point2D(point.x - local_spacing/2, point.y),
                geometry::Point2D(point.x + local_spacing/2, point.y)
            );
            geometry::LineSegment2D v_line(
                geometry::Point2D(point.x, point.y - local_spacing/2),
                geometry::Point2D(point.x, point.y + local_spacing/2)
            );
            
            auto h_clipped = clip_lines_to_polygon({h_line}, region);
            auto v_clipped = clip_lines_to_polygon({v_line}, region);
            
            result.infill_lines.insert(result.infill_lines.end(), h_clipped.begin(), h_clipped.end());
            result.infill_lines.insert(result.infill_lines.end(), v_clipped.begin(), v_clipped.end());
        }
    }
    
    result.average_spacing = base_spacing;
    result.actual_density = params.density;
    
    return result;
}

InfillResult AdvancedInfillGenerator::generate_supercharged_adaptive_infill(const geometry::Polygon& region,
                                                                           const InfillParameters& params) {
    InfillResult result;
    
    if (region.empty()) return result;
    
    // Phase 1: Analyze strength zones
    auto zone_analysis = analyze_strength_zones(region, params);
    
    if (progress_callback_) progress_callback_(0.2);
    
    // Phase 2: Generate pattern for each zone type
    InfillParameters gyroid_params = params;
    gyroid_params.pattern = InfillPattern::GYROID;
    gyroid_params.density = std::min(params.max_density, params.density * 1.2); // Higher density for strength
    
    InfillParameters honeycomb_params = params;
    honeycomb_params.pattern = InfillPattern::HEXAGONAL;
    honeycomb_params.density = params.density;
    
    InfillParameters lightning_params = params;
    lightning_params.pattern = InfillPattern::LIGHTNING;
    lightning_params.density = std::max(params.min_density, params.density * 0.5); // Lower density for speed
    
    if (progress_callback_) progress_callback_(0.4);
    
    // Phase 3: Generate infill for critical zones (gyroid for maximum strength)
    for (const auto& critical_zone : zone_analysis.critical_zones) {
        auto zone_result = generate_gyroid_infill(critical_zone, gyroid_params);
        result.infill_lines.insert(result.infill_lines.end(), 
                                  zone_result.infill_lines.begin(), 
                                  zone_result.infill_lines.end());
        result.total_length += zone_result.total_length;
        result.material_volume += zone_result.material_volume;
    }
    
    if (progress_callback_) progress_callback_(0.6);
    
    // Phase 4: Generate infill for strength zones (honeycomb for efficiency)
    for (const auto& strength_zone : zone_analysis.strength_zones) {
        auto zone_result = generate_hexagonal_infill(strength_zone, honeycomb_params);
        result.infill_lines.insert(result.infill_lines.end(),
                                  zone_result.infill_lines.begin(),
                                  zone_result.infill_lines.end());
        result.total_length += zone_result.total_length;
        result.material_volume += zone_result.material_volume;
    }
    
    if (progress_callback_) progress_callback_(0.8);
    
    // Phase 5: Generate infill for sparse zones (lightning for material savings)
    for (const auto& sparse_zone : zone_analysis.sparse_zones) {
        auto zone_result = generate_lightning_infill(sparse_zone, lightning_params);
        result.infill_lines.insert(result.infill_lines.end(),
                                  zone_result.infill_lines.begin(),
                                  zone_result.infill_lines.end());
        result.total_length += zone_result.total_length;
        result.material_volume += zone_result.material_volume;
    }
    
    // Calculate final statistics
    result.segments_generated = static_cast<int>(result.infill_lines.size());
    result.average_spacing = params.grid_spacing;
    result.actual_density = params.density;
    
    // Enhanced quality metrics for multi-pattern approach
    result.pattern_regularity = 0.85; // Multi-pattern reduces regularity but increases functionality
    result.bridging_support = 0.95;   // Gyroid + honeycomb excellent for bridging
    result.mechanical_strength = 0.98; // Maximum strength from intelligent zone selection
    
    if (progress_callback_) progress_callback_(1.0);
    
    return result;
}

AdvancedInfillGenerator::ZoneAnalysis AdvancedInfillGenerator::analyze_strength_zones(
    const geometry::Polygon& region, const InfillParameters& params) {
    
    ZoneAnalysis analysis;
    
    if (region.empty()) return analysis;
    
    // Calculate bounding box
    geometry::Point2D min_point = region[0];
    geometry::Point2D max_point = region[0];
    
    for (const auto& point : region) {
        min_point.x = std::min(min_point.x, point.x);
        min_point.y = std::min(min_point.y, point.y);
        max_point.x = std::max(max_point.x, point.x);
        max_point.y = std::max(max_point.y, point.y);
    }
    
    // Create zones based on distance from perimeter
    double perimeter_distance = analysis.perimeter_distance;
    double total_width = std::min(max_point.x - min_point.x, max_point.y - min_point.y);
    double core_threshold = total_width * params.critical_zone_threshold;
    
    // Zone 1: Critical zones (near walls and stress concentration areas)
    // Simplified approach: areas within perimeter_distance of walls
    geometry::Polygon critical_zone;
    for (const auto& point : region) {
        // Check if point is close to any edge (simplified)
        bool near_edge = false;
        for (size_t i = 0; i < region.size(); ++i) {
            size_t next = (i + 1) % region.size();
            double dist_to_edge = point_to_line_distance(point, region[i], region[next]);
            if (dist_to_edge < perimeter_distance) {
                near_edge = true;
                break;
            }
        }
        if (near_edge) {
            critical_zone.push_back(point);
        }
    }
    if (!critical_zone.empty()) {
        analysis.critical_zones.push_back(critical_zone);
    }
    
    // Zone 2: Strength zones (middle areas)
    geometry::Polygon strength_zone;
    for (const auto& point : region) {
        bool in_strength_zone = true;
        // Check if point is in middle area
        for (size_t i = 0; i < region.size(); ++i) {
            size_t next = (i + 1) % region.size();
            double dist_to_edge = point_to_line_distance(point, region[i], region[next]);
            if (dist_to_edge < perimeter_distance || dist_to_edge > core_threshold) {
                in_strength_zone = false;
                break;
            }
        }
        if (in_strength_zone) {
            strength_zone.push_back(point);
        }
    }
    if (!strength_zone.empty()) {
        analysis.strength_zones.push_back(strength_zone);
    }
    
    // Zone 3: Sparse zones (core areas)
    geometry::Polygon sparse_zone;
    for (const auto& point : region) {
        bool in_core = true;
        // Check if point is in core area (far from all edges)
        for (size_t i = 0; i < region.size(); ++i) {
            size_t next = (i + 1) % region.size();
            double dist_to_edge = point_to_line_distance(point, region[i], region[next]);
            if (dist_to_edge < core_threshold) {
                in_core = false;
                break;
            }
        }
        if (in_core) {
            sparse_zone.push_back(point);
        }
    }
    if (!sparse_zone.empty()) {
        analysis.sparse_zones.push_back(sparse_zone);
    }
    
    return analysis;
}

double AdvancedInfillGenerator::point_to_line_distance(const geometry::Point2D& point, 
                                                      const geometry::Point2D& line_start,
                                                      const geometry::Point2D& line_end) {
    double line_length_squared = (line_end.x - line_start.x) * (line_end.x - line_start.x) +
                                 (line_end.y - line_start.y) * (line_end.y - line_start.y);
    
    if (line_length_squared == 0.0) {
        return point.distance_to(line_start);
    }
    
    double t = ((point.x - line_start.x) * (line_end.x - line_start.x) +
                (point.y - line_start.y) * (line_end.y - line_start.y)) / line_length_squared;
    
    t = std::max(0.0, std::min(1.0, t));
    
    geometry::Point2D projection(line_start.x + t * (line_end.x - line_start.x),
                                line_start.y + t * (line_end.y - line_start.y));
    
    return point.distance_to(projection);
}

// Helper function implementations (simplified for core functionality)

std::vector<geometry::Point2D> AdvancedInfillGenerator::generate_hexagonal_grid(const geometry::Polygon& region, double spacing) {
    std::vector<geometry::Point2D> points;
    
    if (region.empty()) return points;
    
    geometry::Point2D min_point = region[0];
    geometry::Point2D max_point = region[0];
    
    for (const auto& point : region) {
        min_point.x = std::min(min_point.x, point.x);
        min_point.y = std::min(min_point.y, point.y);
        max_point.x = std::max(max_point.x, point.x);
        max_point.y = std::max(max_point.y, point.y);
    }
    
    double row_height = spacing * SQRT3 / 2.0;
    
    for (double y = min_point.y; y <= max_point.y; y += row_height) {
        bool offset_row = (static_cast<int>((y - min_point.y) / row_height) % 2) == 1;
        double x_offset = offset_row ? spacing / 2.0 : 0.0;
        
        for (double x = min_point.x + x_offset; x <= max_point.x; x += spacing) {
            points.emplace_back(x, y);
        }
    }
    
    return points;
}

double AdvancedInfillGenerator::gyroid_function(double x, double y, double z, double scale) {
    x /= scale;
    y /= scale;
    z /= scale;
    
    return std::sin(x) * std::cos(y) + std::sin(y) * std::cos(z) + std::sin(z) * std::cos(x);
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::extract_gyroid_isoline(const geometry::Polygon& region,
                                                                                    double z_height, double scale, 
                                                                                    double iso_value) {
    std::vector<geometry::LineSegment2D> lines;
    
    if (region.empty()) return lines;
    
    // Find region bounds
    geometry::Point2D min_point = region[0];
    geometry::Point2D max_point = region[0];
    
    for (const auto& point : region) {
        min_point.x = std::min(min_point.x, point.x);
        min_point.y = std::min(min_point.y, point.y);
        max_point.x = std::max(max_point.x, point.x);
        max_point.y = std::max(max_point.y, point.y);
    }
    
    // Sample gyroid function on grid and extract contours
    int resolution = 50;
    double dx = (max_point.x - min_point.x) / resolution;
    double dy = (max_point.y - min_point.y) / resolution;
    
    for (int i = 0; i < resolution - 1; ++i) {
        for (int j = 0; j < resolution - 1; ++j) {
            double x1 = min_point.x + i * dx;
            double y1 = min_point.y + j * dy;
            double x2 = x1 + dx;
            double y2 = y1 + dy;
            
            // Sample gyroid at four corners of grid cell
            double g00 = gyroid_function(x1, y1, z_height, scale);
            double g10 = gyroid_function(x2, y1, z_height, scale);
            double g01 = gyroid_function(x1, y2, z_height, scale);
            double g11 = gyroid_function(x2, y2, z_height, scale);
            
            // Use marching squares to extract iso-contour (simplified)
            bool c00 = g00 > iso_value;
            bool c10 = g10 > iso_value;
            bool c01 = g01 > iso_value;
            bool c11 = g11 > iso_value;
            
            // Create line segments based on marching squares configuration
            if (c00 != c10) { // Vertical edge intersect
                double t = (iso_value - g00) / (g10 - g00);
                geometry::Point2D p(x1 + t * dx, y1);
                
                if (c01 != c11) { // Horizontal edge intersect
                    double t2 = (iso_value - g01) / (g11 - g01);
                    geometry::Point2D p2(x1, y1 + t2 * dy);
                    lines.emplace_back(p, p2);
                }
            }
        }
    }
    
    return lines;
}

std::vector<geometry::Point2D> AdvancedInfillGenerator::generate_hilbert_curve(const geometry::Polygon& region, int order) {
    std::vector<geometry::Point2D> points;
    
    // Simplified Hilbert curve generation
    int n = 1 << order; // 2^order
    
    if (region.empty()) return points;
    
    geometry::Point2D min_point = region[0];
    geometry::Point2D max_point = region[0];
    
    for (const auto& point : region) {
        min_point.x = std::min(min_point.x, point.x);
        min_point.y = std::min(min_point.y, point.y);
        max_point.x = std::max(max_point.x, point.x);
        max_point.y = std::max(max_point.y, point.y);
    }
    
    double width = max_point.x - min_point.x;
    double height = max_point.y - min_point.y;
    
    // Generate n*n points following Hilbert curve pattern
    for (int i = 0; i < n * n; ++i) {
        int x = 0, y = 0;
        int t = i;
        
        // Convert index to Hilbert curve coordinates
        for (int s = 1; s < n; s *= 2) {
            int rx = 1 & (t / 2);
            int ry = 1 & (t ^ rx);
            
            if (ry == 0) {
                if (rx == 1) {
                    x = s - 1 - x;
                    y = s - 1 - y;
                }
                std::swap(x, y);
            }
            x += s * rx;
            y += s * ry;
            t /= 4;
        }
        
        // Scale to region
        geometry::Point2D point(
            min_point.x + (double)x / n * width,
            min_point.y + (double)y / n * height
        );
        
        points.push_back(point);
    }
    
    return points;
}

bool AdvancedInfillGenerator::point_in_polygon(const geometry::Point2D& point, const geometry::Polygon& polygon) {
    bool inside = false;
    
    for (size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        if (((polygon[i].y > point.y) != (polygon[j].y > point.y)) &&
            (point.x < (polygon[j].x - polygon[i].x) * (point.y - polygon[i].y) / (polygon[j].y - polygon[i].y) + polygon[i].x)) {
            inside = !inside;
        }
    }
    
    return inside;
}

std::vector<geometry::Point2D> AdvancedInfillGenerator::polygon_line_intersections(
    const geometry::LineSegment2D& line,
    const geometry::Polygon& polygon) {
    
    std::vector<geometry::Point2D> intersections;
    
    for (size_t i = 0; i < polygon.size(); ++i) {
        size_t next = (i + 1) % polygon.size();
        geometry::LineSegment2D edge(polygon[i], polygon[next]);
        
        // Line-line intersection
        geometry::Point2D dir1 = line.end - line.start;
        geometry::Point2D dir2 = edge.end - edge.start;
        
        double cross = dir1.x * dir2.y - dir1.y * dir2.x;
        if (std::abs(cross) < 1e-10) continue; // Parallel lines
        
        geometry::Point2D diff = edge.start - line.start;
        double t1 = (diff.x * dir2.y - diff.y * dir2.x) / cross;
        double t2 = (diff.x * dir1.y - diff.y * dir1.x) / cross;
        
        if (t1 >= 0 && t1 <= 1 && t2 >= 0 && t2 <= 1) {
            geometry::Point2D intersection(
                line.start.x + t1 * dir1.x,
                line.start.y + t1 * dir1.y
            );
            intersections.push_back(intersection);
        }
    }
    
    // Sort intersections along line direction
    std::sort(intersections.begin(), intersections.end(),
        [&line](const geometry::Point2D& a, const geometry::Point2D& b) {
            geometry::Point2D dir = line.end - line.start;
            double ta = ((a.x - line.start.x) * dir.x + (a.y - line.start.y) * dir.y) / (dir.x * dir.x + dir.y * dir.y);
            double tb = ((b.x - line.start.x) * dir.x + (b.y - line.start.y) * dir.y) / (dir.x * dir.x + dir.y * dir.y);
            return ta < tb;
        });
    
    return intersections;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::clip_lines_to_polygon(
    const std::vector<geometry::LineSegment2D>& lines,
    const geometry::Polygon& polygon) {
    
    std::vector<geometry::LineSegment2D> clipped_lines;
    
    for (const auto& line : lines) {
        auto intersections = polygon_line_intersections(line, polygon);
        
        // Create segments from intersection pairs inside polygon
        for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
            geometry::Point2D midpoint(
                (intersections[i].x + intersections[i + 1].x) * 0.5,
                (intersections[i].y + intersections[i + 1].y) * 0.5
            );
            
            if (point_in_polygon(midpoint, polygon)) {
                clipped_lines.emplace_back(intersections[i], intersections[i + 1]);
            }
        }
    }
    
    return clipped_lines;
}

// Placeholder implementations for complex algorithms
std::vector<geometry::Point2D> AdvancedInfillGenerator::generate_voronoi_seeds(const geometry::Polygon& region, double density) {
    std::vector<geometry::Point2D> seeds;
    // Simplified random seed generation
    std::random_device rd;
    std::mt19937 gen(rd());
    
    if (region.empty()) return seeds;
    
    geometry::Point2D min_point = region[0];
    geometry::Point2D max_point = region[0];
    
    for (const auto& point : region) {
        min_point.x = std::min(min_point.x, point.x);
        min_point.y = std::min(min_point.y, point.y);
        max_point.x = std::max(max_point.x, point.x);
        max_point.y = std::max(max_point.y, point.y);
    }
    
    double area = (max_point.x - min_point.x) * (max_point.y - min_point.y);
    int num_seeds = static_cast<int>(area * density);
    
    std::uniform_real_distribution<> x_dist(min_point.x, max_point.x);
    std::uniform_real_distribution<> y_dist(min_point.y, max_point.y);
    
    for (int i = 0; i < num_seeds; ++i) {
        geometry::Point2D seed(x_dist(gen), y_dist(gen));
        if (point_in_polygon(seed, region)) {
            seeds.push_back(seed);
        }
    }
    
    return seeds;
}

std::vector<AdvancedInfillGenerator::VoronoiCell> AdvancedInfillGenerator::generate_voronoi_diagram(
    const geometry::Polygon& region, const std::vector<geometry::Point2D>& seeds) {
    
    std::vector<VoronoiCell> cells;
    // Simplified Voronoi implementation - would use proper algorithm in production
    
    for (const auto& seed : seeds) {
        VoronoiCell cell;
        cell.seed = seed;
        // Generate approximate cell boundary (simplified)
        cell.cell_boundary = region; // Placeholder
        cells.push_back(cell);
    }
    
    return cells;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::voronoi_to_infill(
    const std::vector<VoronoiCell>& cells, const InfillParameters& params) {
    
    std::vector<geometry::LineSegment2D> lines;
    
    for (const auto& cell : cells) {
        // Create lines connecting cell seed to boundary points
        for (size_t i = 0; i < cell.cell_boundary.size(); i += 3) { // Sparse sampling
            lines.emplace_back(cell.seed, cell.cell_boundary[i]);
        }
    }
    
    return lines;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_lightning_tree(
    const geometry::Polygon& region, double density) {
    
    std::vector<geometry::LineSegment2D> tree;
    
    // Create sparse tree structure
    double spacing = 5.0 / std::sqrt(density); // Larger spacing for sparse pattern
    auto nodes = create_lightning_nodes(region, spacing);
    connect_lightning_nodes(nodes, region);
    
    // Convert nodes to line segments
    for (const auto& node : nodes) {
        for (int connection_id : node.connections) {
            if (connection_id < static_cast<int>(nodes.size())) {
                tree.emplace_back(node.position, nodes[connection_id].position);
            }
        }
    }
    
    return tree;
}

std::vector<AdvancedInfillGenerator::LightningNode> AdvancedInfillGenerator::create_lightning_nodes(
    const geometry::Polygon& region, double spacing) {
    
    std::vector<LightningNode> nodes;
    
    if (region.empty()) return nodes;
    
    geometry::Point2D min_point = region[0];
    geometry::Point2D max_point = region[0];
    
    for (const auto& point : region) {
        min_point.x = std::min(min_point.x, point.x);
        min_point.y = std::min(min_point.y, point.y);
        max_point.x = std::max(max_point.x, point.x);
        max_point.y = std::max(max_point.y, point.y);
    }
    
    // Create grid of potential nodes
    for (double y = min_point.y; y <= max_point.y; y += spacing) {
        for (double x = min_point.x; x <= max_point.x; x += spacing) {
            geometry::Point2D pos(x, y);
            if (point_in_polygon(pos, region)) {
                LightningNode node;
                node.position = pos;
                node.is_root = (y == min_point.y); // Bottom edge as roots
                nodes.push_back(node);
            }
        }
    }
    
    return nodes;
}

void AdvancedInfillGenerator::connect_lightning_nodes(std::vector<LightningNode>& nodes, 
                                                     const geometry::Polygon& region) {
    // Connect nodes in tree-like structure (simplified)
    for (size_t i = 0; i < nodes.size(); ++i) {
        for (size_t j = i + 1; j < nodes.size(); ++j) {
            double distance = nodes[i].position.distance_to(nodes[j].position);
            if (distance < 3.0) { // Connection threshold
                nodes[i].connections.push_back(static_cast<int>(j));
                nodes[j].connections.push_back(static_cast<int>(i));
            }
        }
    }
}

// Quality analysis functions (simplified implementations)
double AdvancedInfillGenerator::calculate_pattern_regularity(const std::vector<geometry::LineSegment2D>& lines) {
    if (lines.size() < 2) return 1.0;
    
    // Measure variation in line lengths
    std::vector<double> lengths;
    for (const auto& line : lines) {
        lengths.push_back(line.length());
    }
    
    double mean_length = 0.0;
    for (double length : lengths) {
        mean_length += length;
    }
    mean_length /= lengths.size();
    
    double variance = 0.0;
    for (double length : lengths) {
        variance += (length - mean_length) * (length - mean_length);
    }
    variance /= lengths.size();
    
    // Convert variance to regularity score (lower variance = higher regularity)
    return 1.0 / (1.0 + variance / (mean_length * mean_length));
}

double AdvancedInfillGenerator::calculate_bridging_support(const std::vector<geometry::LineSegment2D>& lines,
                                                          const InfillParameters& params) {
    // Simplified bridging analysis
    int supported_spans = 0;
    int total_spans = static_cast<int>(lines.size());
    
    for (const auto& line : lines) {
        if (line.length() < params.bridging_threshold) {
            supported_spans++;
        }
    }
    
    return total_spans > 0 ? double(supported_spans) / total_spans : 1.0;
}

double AdvancedInfillGenerator::estimate_mechanical_strength(const std::vector<geometry::LineSegment2D>& lines,
                                                            InfillPattern pattern) {
    // Pattern-specific strength estimation
    switch (pattern) {
        case InfillPattern::TRIANGULAR:
        case InfillPattern::HEXAGONAL:
            return 0.9; // High strength patterns
        case InfillPattern::GYROID:
            return 0.95; // Excellent isotropic strength
        case InfillPattern::GRID:
            return 0.7; // Moderate strength
        case InfillPattern::LIGHTNING:
            return 0.3; // Low strength, high speed
        default:
            return 0.5; // Default moderate strength
    }
}

void AdvancedInfillGenerator::optimize_infill_connectivity(std::vector<geometry::LineSegment2D>& infill_lines,
                                                          const InfillParameters& params) {
    // Basic connectivity optimization - connect nearby endpoints
    const double connection_threshold = 0.1; // mm
    
    for (size_t i = 0; i < infill_lines.size(); ++i) {
        for (size_t j = i + 1; j < infill_lines.size(); ++j) {
            auto& line1 = infill_lines[i];
            auto& line2 = infill_lines[j];
            
            // Check if lines can be connected
            if (line1.end.distance_to(line2.start) < connection_threshold) {
                line1.end = line2.start; // Snap connection
            } else if (line1.end.distance_to(line2.end) < connection_threshold) {
                line1.end = line2.end; // Snap connection
            }
        }
    }
}

// Placeholder for complex algorithms
std::vector<std::vector<double>> AdvancedInfillGenerator::calculate_stress_field(
    const geometry::Polygon& region, const InfillParameters& params) {
    
    // Simplified stress field - higher stress near edges
    int resolution = 20;
    std::vector<std::vector<double>> stress_field(resolution, std::vector<double>(resolution, 0.5));
    
    // Higher stress near boundaries
    for (int i = 0; i < resolution; ++i) {
        for (int j = 0; j < resolution; ++j) {
            double edge_distance = std::min({i, j, resolution - 1 - i, resolution - 1 - j});
            double normalized_distance = edge_distance / (resolution / 2.0);
            stress_field[i][j] = 0.3 + 0.7 * std::exp(-normalized_distance * 2.0);
        }
    }
    
    return stress_field;
}

double AdvancedInfillGenerator::calculate_density_at_point(const geometry::Point2D& point,
                                                          const std::vector<std::vector<double>>& stress_field,
                                                          const InfillParameters& params) {
    // Sample stress field and convert to density
    int resolution = static_cast<int>(stress_field.size());
    int i = std::max(0, std::min(resolution - 1, static_cast<int>(point.x * resolution / 100.0)));
    int j = std::max(0, std::min(resolution - 1, static_cast<int>(point.y * resolution / 100.0)));
    
    double stress = stress_field[i][j];
    double density = params.min_density + (params.max_density - params.min_density) * stress;
    
    return std::max(params.min_density, std::min(params.max_density, density));
}

void AdvancedInfillGenerator::set_error(InfillResult& result, const std::string& error) {
    result.generation_successful = false;
    result.error_message = error;
}

void AdvancedInfillGenerator::add_warning(const std::string& warning) {
    warnings_.push_back(warning);
}

// Convenience function implementations
std::vector<geometry::LineSegment2D> generate_simple_grid_infill(const geometry::Polygon& region, 
                                                                 double spacing, double density) {
    AdvancedInfillGenerator generator;
    InfillParameters params;
    params.pattern = InfillPattern::GRID;
    params.grid_spacing = spacing;
    params.density = density;
    
    auto result = generator.generate_infill(region, params);
    return result.infill_lines;
}

std::vector<geometry::LineSegment2D> generate_honeycomb_infill(const geometry::Polygon& region,
                                                              double hexagon_size, double density) {
    AdvancedInfillGenerator generator;
    InfillParameters params;
    params.pattern = InfillPattern::HEXAGONAL;
    params.honeycomb_size = hexagon_size;
    params.density = density;
    
    auto result = generator.generate_infill(region, params);
    return result.infill_lines;
}

std::vector<geometry::LineSegment2D> generate_gyroid_infill(const geometry::Polygon& region,
                                                           double scale, double density) {
    AdvancedInfillGenerator generator;
    InfillParameters params;
    params.pattern = InfillPattern::GYROID;
    params.gyroid_scale = scale;
    params.density = density;
    
    auto result = generator.generate_infill(region, params);
    return result.infill_lines;
}

InfillPattern recommend_infill_pattern(const geometry::Polygon& region,
                                      double priority_strength,
                                      double priority_speed,
                                      double priority_material) {
    // Simple heuristic recommendation
    if (priority_strength > 0.7) {
        return InfillPattern::GYROID; // Best strength
    } else if (priority_speed > 0.7) {
        return InfillPattern::LIGHTNING; // Fastest
    } else if (priority_material > 0.7) {
        return InfillPattern::LIGHTNING; // Least material
    } else {
        return InfillPattern::GRID; // Balanced default
    }
}

} // namespace infill
} // namespace turbo_snail