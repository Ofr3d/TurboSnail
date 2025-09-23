/**
 * @file advanced_infill_generator.cpp
 * @brief Implementation of industrial-grade advanced infill generation
 */

#include "advanced_infill_generator.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <thread>
#include <atomic>
#include <queue>
#include <unordered_map>
#include <sstream>
#include <random>

#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace turbo_snail {
namespace algorithms {

// =============================================================================
// AdvancedInfillGenerator Implementation
// =============================================================================

AdvancedInfillGenerator::AdvancedInfillGenerator(const InfillGenConfig& config)
    : config_(config), debug_mode_(false), gpu_context_(nullptr), gpu_initialized_(false) {

    auto& logger = utils::Logger::instance();
    logger.info("🔧 Initializing Advanced Infill Generator");

    if (config_.use_gpu_acceleration) {
        initialize_gpu_acceleration();
    }

    logger.info("✅ Advanced Infill Generator ready");
    logger.info("   - Pattern: " + std::to_string(static_cast<int>(config_.pattern)));
    logger.info("   - Density: " + std::to_string(config_.density * 100) + "%");
    logger.info("   - Adaptive density: " + std::string(config_.enable_adaptive_density ? "Enabled" : "Disabled"));
    logger.info("   - GPU acceleration: " + std::string(gpu_initialized_ ? "Available" : "Unavailable"));
}

AdvancedInfillGenerator::~AdvancedInfillGenerator() {
    if (gpu_initialized_) {
        shutdown_gpu_acceleration();
    }
}

InfillResult AdvancedInfillGenerator::generate_infill(
    const geometry::Polygons& boundaries,
    double layer_z,
    double layer_index
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("infill_generation");

    logger.info("🔄 Generating " + get_pattern_name(config_.pattern) + " infill at Z=" + std::to_string(layer_z));

    InfillResult result;

    if (boundaries.empty()) {
        logger.warn("⚠️ Empty boundaries provided for infill generation");
        return result;
    }

    update_progress(0.1);

    // Calculate effective spacing based on density
    double spacing = calculate_infill_spacing(config_.density, config_.line_width);

    // Generate infill pattern based on selected type
    std::vector<geometry::LineSegment2D> infill_segments;

    switch (config_.pattern) {
        case InfillPattern::LINES:
            infill_segments = generate_lines_infill(boundaries, 0.0, spacing);
            break;
        case InfillPattern::GRID:
            infill_segments = generate_grid_infill(boundaries, spacing);
            break;
        case InfillPattern::TRIANGLES:
            infill_segments = generate_triangular_infill(boundaries, spacing);
            break;
        case InfillPattern::CONCENTRIC:
            infill_segments = generate_concentric_infill(boundaries, spacing);
            break;
        case InfillPattern::HONEYCOMB:
            infill_segments = generate_honeycomb_infill(boundaries, layer_z);
            break;
        case InfillPattern::GYROID:
            infill_segments = generate_gyroid_infill(boundaries, layer_z);
            break;
        case InfillPattern::CUBIC:
            infill_segments = generate_3d_cubic_infill(boundaries, layer_z, layer_index);
            break;
        case InfillPattern::CROSS:
            infill_segments = generate_cross_infill(boundaries, spacing, M_PI / 4.0);
            break;
        default:
            infill_segments = generate_lines_infill(boundaries, 0.0, spacing);
            break;
    }

    update_progress(0.5);

    // Apply adaptive density if enabled
    if (config_.enable_adaptive_density) {
        auto density_zones = analyze_density_requirements(boundaries);
        result.density_zones = density_zones;
        // Apply density modifications (simplified implementation)
    }

    update_progress(0.6);

    // Clip infill to boundaries
#ifdef HAVE_CLIPPER2
    infill_segments = clip_segments_to_boundaries(infill_segments, boundaries);
#else
    // Fallback clipping implementation
    infill_segments = clip_segments_to_polygon(infill_segments, boundaries[0]);
#endif

    update_progress(0.7);

    // Apply post-processing optimizations
    if (config_.remove_short_segments) {
        infill_segments = remove_short_infill_segments(infill_segments, config_.min_segment_length);
    }

    if (config_.smooth_infill_joints) {
        infill_segments = smooth_infill_joints(infill_segments, config_.joint_smoothing_radius);
    }

    infill_segments = optimize_infill_connectivity(infill_segments);

    update_progress(0.8);

    // Apply perimeter overlap
    if (config_.perimeter_overlap > 0) {
        infill_segments = apply_infill_overlap(infill_segments, boundaries, config_.perimeter_overlap);
    }

    update_progress(0.9);

    // Calculate statistics and quality metrics
    result.infill_segments.push_back(infill_segments);

    for (const auto& segment : infill_segments) {
        result.total_infill_length += segment.length();
    }

    result.total_segments = static_cast<int>(infill_segments.size());
    result.density_efficiency = calculate_infill_density(infill_segments, boundaries);
    result.connectivity_score = calculate_connectivity_score(infill_segments);
    result.uniformity_score = calculate_uniformity_score(infill_segments);
    result.printability_score = calculate_printability_score(infill_segments);

    // Calculate material usage
    double cross_section_area = config_.line_width * config_.layer_height;
    result.estimated_material_usage = result.total_infill_length * cross_section_area;

    // Update statistics
    result.generation_time_ms = timer.end("infill_generation");
    stats_.patterns_generated++;
    stats_.segments_created += result.total_segments;
    stats_.total_generation_time += result.generation_time_ms;

    update_progress(1.0);

    logger.info("✅ Infill generation completed");
    logger.info("   - Generated " + std::to_string(result.total_segments) + " segments");
    logger.info("   - Total length: " + std::to_string(result.total_infill_length) + " mm");
    logger.info("   - Density efficiency: " + std::to_string(result.density_efficiency * 100) + "%");
    logger.info("   - Generation time: " + std::to_string(result.generation_time_ms) + " ms");

    return result;
}

// =============================================================================
// Pattern Generation Methods
// =============================================================================

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_gyroid_infill(
    const geometry::Polygons& boundaries,
    double layer_z
) {
    auto& logger = utils::Logger::instance();
    logger.debug("🌀 Generating mathematical gyroid infill");

    return generate_mathematical_gyroid(
        boundaries,
        layer_z,
        config_.gyroid_period,
        config_.line_width * 0.8
    );
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_honeycomb_infill(
    const geometry::Polygons& boundaries,
    double layer_z
) {
    auto& logger = utils::Logger::instance();
    logger.debug("🔷 Generating hexagonal honeycomb infill");

    return generate_hexagonal_honeycomb(
        boundaries,
        config_.honeycomb_cell_size,
        config_.line_width
    );
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_3d_cubic_infill(
    const geometry::Polygons& boundaries,
    double layer_z,
    double layer_index
) {
    auto& logger = utils::Logger::instance();
    logger.debug("🧊 Generating 3D cubic infill");

    // Generate base cubic pattern
    std::vector<geometry::LineSegment2D> base_pattern = generate_grid_infill(boundaries, config_.cubic_cell_size);

    // Apply 3D rotation based on layer index for inter-layer connectivity
    double rotation_angle = (layer_index * 45.0) * M_PI / 180.0; // 45-degree rotation per layer
    return rotate_segments(base_pattern, rotation_angle);
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_adaptive_infill(
    const geometry::Polygons& boundaries,
    const std::vector<DensityZone>& zones,
    double layer_z
) {
    auto& logger = utils::Logger::instance();
    logger.debug("🎯 Generating adaptive infill with " + std::to_string(zones.size()) + " density zones");

    std::vector<geometry::LineSegment2D> all_segments;

    for (const auto& zone : zones) {
        // Calculate density for this zone
        double zone_density = config_.density * zone.density_factor;
        double zone_spacing = calculate_infill_spacing(zone_density, config_.line_width);

        // Create boundary for this zone (simplified - circle)
        geometry::Polygons zone_boundaries = create_zone_boundary(boundaries, zone);

        // Generate infill for this zone
        std::vector<geometry::LineSegment2D> zone_segments = generate_lines_infill(
            zone_boundaries, 0.0, zone_spacing
        );

        // Add to total segments
        all_segments.insert(all_segments.end(), zone_segments.begin(), zone_segments.end());
    }

    return all_segments;
}

// =============================================================================
// Core Pattern Generation Algorithms
// =============================================================================

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_lines_infill(
    const geometry::Polygons& boundaries,
    double angle,
    double spacing
) {
    std::vector<geometry::LineSegment2D> segments;

    if (boundaries.empty() || spacing <= 0) {
        return segments;
    }

    // Calculate bounding box of all boundaries
    geometry::Point2D min_point, max_point;
    calculate_bounding_box(boundaries, min_point, max_point);

    if (min_point.x >= max_point.x || min_point.y >= max_point.y) {
        return segments;
    }

    // Generate parallel lines
    double cos_a = std::cos(angle);
    double sin_a = std::sin(angle);

    // Calculate line direction perpendicular to angle
    double perp_angle = angle + M_PI / 2.0;
    double perp_cos = std::cos(perp_angle);
    double perp_sin = std::sin(perp_angle);

    // Find the range to cover in the perpendicular direction
    std::vector<double> projections;
    for (const auto& boundary : boundaries) {
        for (const auto& point : boundary) {
            double proj = point.x * perp_cos + point.y * perp_sin;
            projections.push_back(proj);
        }
    }

    if (projections.empty()) {
        return segments;
    }

    double min_proj = *std::min_element(projections.begin(), projections.end());
    double max_proj = *std::max_element(projections.begin(), projections.end());

    // Generate lines
    for (double pos = min_proj; pos <= max_proj; pos += spacing) {
        // Create line perpendicular to the infill direction
        geometry::Point2D line_start, line_end;

        // Calculate line endpoints
        double line_length = std::max(max_point.x - min_point.x, max_point.y - min_point.y) * 1.5;
        line_start.x = pos * perp_cos - line_length * cos_a * 0.5;
        line_start.y = pos * perp_sin - line_length * sin_a * 0.5;
        line_end.x = pos * perp_cos + line_length * cos_a * 0.5;
        line_end.y = pos * perp_sin + line_length * sin_a * 0.5;

        geometry::LineSegment2D segment(line_start, line_end);
        segments.push_back(segment);
    }

    return segments;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_grid_infill(
    const geometry::Polygons& boundaries,
    double spacing
) {
    // Grid is two sets of perpendicular lines
    auto horizontal_lines = generate_lines_infill(boundaries, 0.0, spacing);
    auto vertical_lines = generate_lines_infill(boundaries, M_PI / 2.0, spacing);

    std::vector<geometry::LineSegment2D> grid_segments;
    grid_segments.insert(grid_segments.end(), horizontal_lines.begin(), horizontal_lines.end());
    grid_segments.insert(grid_segments.end(), vertical_lines.begin(), vertical_lines.end());

    return grid_segments;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_triangular_infill(
    const geometry::Polygons& boundaries,
    double spacing
) {
    std::vector<geometry::LineSegment2D> segments;

    // Triangular infill: three sets of lines at 60-degree angles
    std::vector<double> angles = {0.0, M_PI / 3.0, 2.0 * M_PI / 3.0};

    for (double angle : angles) {
        auto angle_lines = generate_lines_infill(boundaries, angle, spacing);
        segments.insert(segments.end(), angle_lines.begin(), angle_lines.end());
    }

    return segments;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_concentric_infill(
    const geometry::Polygons& boundaries,
    double spacing
) {
    std::vector<geometry::LineSegment2D> segments;

    if (boundaries.empty()) {
        return segments;
    }

    // Simplified concentric infill - offset boundaries inward
    geometry::Polygons current_boundaries = boundaries;
    int max_iterations = 100; // Prevent infinite loops

    for (int i = 0; i < max_iterations && !current_boundaries.empty(); ++i) {
        // Convert current boundaries to line segments
        for (const auto& boundary : current_boundaries) {
            for (size_t j = 0; j < boundary.size(); ++j) {
                size_t next = (j + 1) % boundary.size();
                geometry::LineSegment2D segment(boundary[j], boundary[next]);
                segments.push_back(segment);
            }
        }

        // Offset boundaries inward for next iteration
        current_boundaries = offset_polygons(current_boundaries, -spacing);

        // Stop if boundaries become too small
        bool all_small = true;
        for (const auto& boundary : current_boundaries) {
            if (calculate_polygon_area(boundary) > spacing * spacing * 4.0) {
                all_small = false;
                break;
            }
        }

        if (all_small) {
            break;
        }
    }

    return segments;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_cross_infill(
    const geometry::Polygons& boundaries,
    double spacing,
    double angle_offset
) {
    // Cross infill: two sets of lines at specified angle offset
    auto first_lines = generate_lines_infill(boundaries, angle_offset, spacing);
    auto second_lines = generate_lines_infill(boundaries, angle_offset + M_PI / 2.0, spacing);

    std::vector<geometry::LineSegment2D> cross_segments;
    cross_segments.insert(cross_segments.end(), first_lines.begin(), first_lines.end());
    cross_segments.insert(cross_segments.end(), second_lines.begin(), second_lines.end());

    return cross_segments;
}

// =============================================================================
// Mathematical Pattern Generation
// =============================================================================

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_mathematical_gyroid(
    const geometry::Polygons& boundaries,
    double layer_z,
    double period,
    double amplitude
) {
    std::vector<geometry::LineSegment2D> segments;

    if (boundaries.empty()) {
        return segments;
    }

    // Calculate bounding box
    geometry::Point2D min_point, max_point;
    calculate_bounding_box(boundaries, min_point, max_point);

    // Generate gyroid surface approximation
    double resolution = period / 20.0; // Sampling resolution
    double x_step = resolution;
    double y_step = resolution;

    // Gyroid equation: sin(x)cos(y) + cos(y)sin(z) + cos(z)sin(x) = 0
    // For 2D slice, we solve for z = layer_z

    for (double x = min_point.x; x <= max_point.x; x += x_step) {
        for (double y = min_point.y; y <= max_point.y; y += y_step) {
            // Calculate gyroid value at this point
            double gyroid_value = std::sin(2.0 * M_PI * x / period) * std::cos(2.0 * M_PI * y / period) +
                                 std::cos(2.0 * M_PI * y / period) * std::sin(2.0 * M_PI * layer_z / period) +
                                 std::cos(2.0 * M_PI * layer_z / period) * std::sin(2.0 * M_PI * x / period);

            // If we're near the zero crossing, create a line segment
            if (std::abs(gyroid_value) < 0.5) {
                // Calculate gradient direction
                double grad_x = (2.0 * M_PI / period) * (
                    std::cos(2.0 * M_PI * x / period) * std::cos(2.0 * M_PI * y / period) +
                    std::cos(2.0 * M_PI * layer_z / period) * std::cos(2.0 * M_PI * x / period)
                );

                double grad_y = (2.0 * M_PI / period) * (
                    -std::sin(2.0 * M_PI * x / period) * std::sin(2.0 * M_PI * y / period) -
                    std::sin(2.0 * M_PI * y / period) * std::sin(2.0 * M_PI * layer_z / period)
                );

                // Create perpendicular segment
                double length = amplitude;
                double norm = std::sqrt(grad_x * grad_x + grad_y * grad_y);

                if (norm > 1e-10) {
                    grad_x /= norm;
                    grad_y /= norm;

                    geometry::Point2D p1(x - grad_y * length / 2, y + grad_x * length / 2);
                    geometry::Point2D p2(x + grad_y * length / 2, y - grad_x * length / 2);

                    geometry::LineSegment2D segment(p1, p2);
                    segments.push_back(segment);
                }
            }
        }
    }

    return segments;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_hexagonal_honeycomb(
    const geometry::Polygons& boundaries,
    double cell_size,
    double wall_thickness
) {
    std::vector<geometry::LineSegment2D> segments;

    if (boundaries.empty()) {
        return segments;
    }

    // Calculate bounding box
    geometry::Point2D min_point, max_point;
    calculate_bounding_box(boundaries, min_point, max_point);

    // Honeycomb pattern parameters
    double hex_width = cell_size * std::sqrt(3.0) / 2.0; // Width of hexagon
    double hex_height = cell_size;                     // Height of hexagon

    // Generate hexagonal grid
    for (double y = min_point.y; y <= max_point.y + hex_height; y += hex_height * 1.5) {
        bool is_offset_row = static_cast<int>((y - min_point.y) / (hex_height * 1.5)) % 2 == 1;
        double x_offset = is_offset_row ? hex_width : 0.0;

        for (double x = min_point.x - hex_width; x <= max_point.x + hex_width; x += hex_width * 2.0) {
            // Generate hexagon at this position
            std::vector<geometry::LineSegment2D> hex_segments = generate_hexagon_outline(
                geometry::Point2D(x + x_offset, y),
                cell_size,
                wall_thickness
            );

            segments.insert(segments.end(), hex_segments.begin(), hex_segments.end());
        }
    }

    return segments;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_voronoi_infill(
    const geometry::Polygons& boundaries,
    int num_sites
) {
    std::vector<geometry::LineSegment2D> segments;

    if (boundaries.empty() || num_sites <= 0) {
        return segments;
    }

    // Generate random sites within boundaries
    std::vector<geometry::Point2D> sites = generate_voronoi_sites(boundaries, num_sites);

    // Simplified Voronoi diagram generation
    // In a full implementation, this would use Fortune's algorithm or similar
    for (size_t i = 0; i < sites.size(); ++i) {
        for (size_t j = i + 1; j < sites.size(); ++j) {
            // Create perpendicular bisector between sites
            geometry::Point2D mid_point = (sites[i] + sites[j]) / 2.0;
            geometry::Point2D direction = sites[j] - sites[i];

            // Perpendicular direction
            geometry::Point2D perp(-direction.y, direction.x);
            if (perp.length() > 0) {
                perp = perp.normalized();

                double length = 20.0; // Voronoi edge length
                geometry::Point2D p1 = mid_point - perp * length / 2;
                geometry::Point2D p2 = mid_point + perp * length / 2;

                geometry::LineSegment2D segment(p1, p2);
                segments.push_back(segment);
            }
        }
    }

    return segments;
}

// =============================================================================
// Density Analysis and Adaptive Methods
// =============================================================================

std::vector<DensityZone> AdvancedInfillGenerator::analyze_density_requirements(
    const geometry::Polygons& boundaries
) {
    std::vector<DensityZone> zones;

    if (boundaries.empty()) {
        return zones;
    }

    // Simplified density analysis
    // In a full implementation, this would use stress analysis, curvature analysis, etc.

    // Create zones based on distance from perimeter
    geometry::Point2D center = calculate_pattern_origin(boundaries);
    double max_distance = calculate_max_distance(boundaries, center);

    // Create core zone
    DensityZone core_zone;
    core_zone.center = center;
    core_zone.radius = max_distance * 0.5;
    core_zone.density_factor = config_.core_density_factor;
    core_zone.is_high_stress = false;
    zones.push_back(core_zone);

    // Create surface zone
    DensityZone surface_zone;
    surface_zone.center = center;
    surface_zone.radius = max_distance * 0.8;
    surface_zone.density_factor = config_.surface_density_factor;
    surface_zone.is_high_stress = true;
    zones.push_back(surface_zone);

    stats_.density_zones_created += zones.size();

    return zones;
}

std::vector<double> AdvancedInfillGenerator::calculate_optimal_density_map(
    const geometry::Polygons& boundaries,
    const std::vector<DensityZone>& zones
) {
    // This would create a density map for each point in the boundaries
    // Simplified implementation returns uniform density
    std::vector<double> density_map;
    density_map.push_back(config_.density);
    return density_map;
}

// =============================================================================
// Clipping and Boundary Handling
// =============================================================================

#ifdef HAVE_CLIPPER2
std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::clip_segments_to_boundaries(
    const std::vector<geometry::LineSegment2D>& segments,
    const geometry::Polygons& boundaries
) {
    auto& logger = utils::Logger::instance();
    utils::PerformanceTimer timer;
    timer.start("clipper_clipping");

    std::vector<geometry::LineSegment2D> clipped_segments;

    try {
        // Convert boundaries to Clipper format
        Clipper2Lib::PathsD clipper_boundaries = convert_to_clipper_paths(boundaries);

        for (const auto& segment : segments) {
            // Convert segment to Clipper path
            Clipper2Lib::PathD clipper_segment = {
                Clipper2Lib::PointD(segment.start.x, segment.start.y),
                Clipper2Lib::PointD(segment.end.x, segment.end.y)
            };

            // Clip segment against boundaries
            Clipper2Lib::PathsD clipped = Clipper2Lib::Intersect(
                clipper_boundaries,
                {clipper_segment},
                Clipper2Lib::FillRule::NonZero
            );

            // Convert back to segments
            for (const auto& clipped_path : clipped) {
                if (clipped_path.size() >= 2) {
                    geometry::LineSegment2D clipped_segment(
                        geometry::Point2D(clipped_path[0].x, clipped_path[0].y),
                        geometry::Point2D(clipped_path[1].x, clipped_path[1].y)
                    );
                    clipped_segments.push_back(clipped_segment);
                }
            }
        }

        stats_.clipping_time += timer.end("clipper_clipping");

    } catch (const std::exception& e) {
        logger.error("🚫 Clipper2 clipping failed: " + std::string(e.what()));
        // Return original segments on error
        return segments;
    }

    return clipped_segments;
}
#endif

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::clip_segments_to_polygon(
    const std::vector<geometry::LineSegment2D>& segments,
    const geometry::Polygon& boundary
) {
    std::vector<geometry::LineSegment2D> clipped_segments;

    for (const auto& segment : segments) {
        // Simple line-polygon intersection (simplified)
        std::vector<geometry::Point2D> intersection_points = line_polygon_intersection(segment, boundary);

        if (intersection_points.size() >= 2) {
            geometry::LineSegment2D clipped_segment(intersection_points[0], intersection_points[1]);
            clipped_segments.push_back(clipped_segment);
        }
    }

    return clipped_segments;
}

// =============================================================================
// Quality Optimization Methods
// =============================================================================

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::remove_short_infill_segments(
    const std::vector<geometry::LineSegment2D>& segments,
    double min_length
) {
    std::vector<geometry::LineSegment2D> filtered_segments;

    for (const auto& segment : segments) {
        if (segment.length() >= min_length) {
            filtered_segments.push_back(segment);
        }
    }

    return filtered_segments;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::optimize_infill_connectivity(
    const std::vector<geometry::LineSegment2D>& segments
) {
    // Simple connectivity optimization - could be enhanced with path planning
    return segments; // Return unchanged for now
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::smooth_infill_joints(
    const std::vector<geometry::LineSegment2D>& segments,
    double smoothing_radius
) {
    // This would smooth sharp corners in the infill pattern
    // For now, return segments unchanged
    return segments;
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::apply_infill_overlap(
    const std::vector<geometry::LineSegment2D>& segments,
    const geometry::Polygons& perimeters,
    double overlap_ratio
) {
    // This would extend infill segments to overlap with perimeters
    // Simplified implementation returns original segments
    return segments;
}

// =============================================================================
// Quality Analysis Methods
// =============================================================================

double AdvancedInfillGenerator::calculate_infill_density(
    const std::vector<geometry::LineSegment2D>& segments,
    const geometry::Polygons& boundaries
) {
    if (boundaries.empty()) {
        return 0.0;
    }

    // Calculate total area of boundaries
    double total_area = 0.0;
    for (const auto& boundary : boundaries) {
        total_area += std::abs(calculate_polygon_area(boundary));
    }

    if (total_area <= 0.0) {
        return 0.0;
    }

    // Calculate total infill area
    double infill_area = 0.0;
    for (const auto& segment : segments) {
        infill_area += segment.length() * config_.line_width;
    }

    // Calculate density ratio
    double density = infill_area / total_area;
    return std::clamp(density, 0.0, 1.0);
}

double AdvancedInfillGenerator::calculate_structural_efficiency(const InfillResult& result) {
    // Calculate how efficiently the infill provides structural support
    // This is a simplified calculation
    double density_score = std::clamp(result.density_efficiency, 0.0, 1.0);
    double connectivity_score = result.connectivity_score;
    double uniformity_score = result.uniformity_score;

    return (density_score * 0.5 + connectivity_score * 0.3 + uniformity_score * 0.2);
}

bool AdvancedInfillGenerator::validate_infill_integrity(const InfillResult& result) {
    // Validate that infill meets basic integrity requirements
    if (result.total_segments == 0) {
        return false;
    }

    if (result.density_efficiency < 0.1 || result.density_efficiency > 2.0) {
        return false;
    }

    return true;
}

// =============================================================================
// Utility Methods
// =============================================================================

double AdvancedInfillGenerator::calculate_infill_spacing(double density, double line_width) const {
    if (density <= 0.0 || density >= 1.0 || line_width <= 0.0) {
        return line_width * 2.0; // Default spacing
    }

    // Calculate spacing based on density: spacing = line_width / density
    return line_width / density;
}

void AdvancedInfillGenerator::set_config(const InfillGenConfig& config) {
    config_ = config;
}

const InfillGenConfig& AdvancedInfillGenerator::get_config() const {
    return config_;
}

void AdvancedInfillGenerator::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void AdvancedInfillGenerator::print_generation_report(const InfillResult& result) const {
    auto& logger = utils::Logger::instance();

    logger.info("📊 ADVANCED INFILL GENERATION REPORT");
    logger.info("═══════════════════════════════════════════════════════");
    logger.info("Pattern: " + get_pattern_name(config_.pattern));
    logger.info("Target Density: " + std::to_string(config_.density * 100) + "%");
    logger.info("Total Segments: " + std::to_string(result.total_segments));
    logger.info("Total Length: " + std::to_string(result.total_infill_length) + " mm");
    logger.info("Material Usage: " + std::to_string(result.estimated_material_usage) + " mm³");
    logger.info("Generation Time: " + std::to_string(result.generation_time_ms) + " ms");

    logger.info("Quality Metrics:");
    logger.info("  Density Efficiency: " + std::to_string(result.density_efficiency * 100) + "%");
    logger.info("  Connectivity Score: " + std::to_string(result.connectivity_score));
    logger.info("  Uniformity Score: " + std::to_string(result.uniformity_score));
    logger.info("  Printability Score: " + std::to_string(result.printability_score));
}

std::string AdvancedInfillGenerator::get_algorithm_stats() const {
    std::stringstream ss;
    ss << "AdvancedInfillGenerator Statistics:\n";
    ss << "  Patterns Generated: " << stats_.patterns_generated << "\n";
    ss << "  Segments Created: " << stats_.segments_created << "\n";
    ss << "  Density Zones: " << stats_.density_zones_created << "\n";
    ss << "  Optimization Passes: " << stats_.optimization_passes << "\n";
    ss << "  Total Generation Time: " << stats_.total_generation_time << " ms\n";
    ss << "  Pattern Generation Time: " << stats_.pattern_generation_time << " ms\n";
    ss << "  Clipping Time: " << stats_.clipping_time << " ms\n";
    ss << "  Optimization Time: " << stats_.optimization_time << " ms\n";
    return ss.str();
}

void AdvancedInfillGenerator::enable_debug_mode(bool enable) {
    debug_mode_ = enable;
}

void AdvancedInfillGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// =============================================================================
// Factory Functions
// =============================================================================

InfillGenConfig create_strength_infill_config() {
    InfillGenConfig config;
    config.pattern = InfillPattern::HONEYCOMB;
    config.density = 0.35;
    config.line_width = 0.45;
    config.enable_adaptive_density = true;
    config.core_density_factor = 0.3;
    config.surface_density_factor = 1.2;
    config.perimeter_overlap = 0.2;
    config.enable_3d_patterns = true;
    config.interlayer_connectivity = true;
    config.connection_strength = 0.9;
    return config;
}

InfillGenConfig create_lightweight_infill_config() {
    InfillGenConfig config;
    config.pattern = InfillPattern::GYROID;
    config.density = 0.15;
    config.line_width = 0.40;
    config.enable_adaptive_density = true;
    config.core_density_factor = 0.1;
    config.surface_density_factor = 0.8;
    config.perimeter_overlap = 0.1;
    config.remove_short_segments = true;
    config.min_segment_length = 2.0;
    return config;
}

InfillGenConfig create_balanced_infill_config() {
    InfillGenConfig config;
    config.pattern = InfillPattern::GYROID;
    config.density = 0.25;
    config.line_width = 0.45;
    config.enable_adaptive_density = true;
    config.core_density_factor = 0.5;
    config.surface_density_factor = 1.1;
    config.perimeter_overlap = 0.15;
    config.smooth_infill_joints = true;
    config.joint_smoothing_radius = 0.8;
    return config;
}

InfillGenConfig create_visual_infill_config() {
    InfillGenConfig config;
    config.pattern = InfillPattern::CUBIC;
    config.density = 0.20;
    config.line_width = 0.42;
    config.enable_3d_patterns = true;
    config.z_scaling = 1.2;
    config.interlayer_connectivity = true;
    config.connection_strength = 0.7;
    config.smooth_infill_joints = true;
    config.joint_smoothing_radius = 0.5;
    return config;
}

InfillGenConfig create_engineering_infill_config() {
    InfillGenConfig config;
    config.pattern = InfillPattern::HONEYCOMB;
    config.density = 0.40;
    config.line_width = 0.48;
    config.enable_adaptive_density = true;
    config.core_density_factor = 0.8;
    config.surface_density_factor = 1.3;
    config.perimeter_overlap = 0.25;
    config.enable_3d_patterns = true;
    config.interlayer_connectivity = true;
    config.connection_strength = 1.0;
    config.enforce_manifold_geometry = true;
    return config;
}

// =============================================================================
// Utility Functions
// =============================================================================

double calculate_optimal_infill_density(const geometry::Polygons& boundaries, const std::string& usage_type) {
    if (usage_type == "structural" || usage_type == "engineering") {
        return 0.35;
    } else if (usage_type == "visual" || usage_type == "display") {
        return 0.20;
    } else if (usage_type == "lightweight" || usage_type == "prototype") {
        return 0.15;
    } else {
        return 0.25; // Default balanced density
    }
}

std::vector<geometry::Point2D> generate_voronoi_sites(const geometry::Polygons& boundaries, int num_sites) {
    std::vector<geometry::Point2D> sites;

    if (boundaries.empty() || num_sites <= 0) {
        return sites;
    }

    // Calculate bounding box
    geometry::Point2D min_point, max_point;
    // calculate_bounding_box(boundaries, min_point, max_point);

    // Generate random sites within boundaries (simplified)
    std::random_device rd;
    std::mt19937 gen(rd());

    for (int i = 0; i < num_sites; ++i) {
        // Generate random point (simplified - should check if inside boundaries)
        geometry::Point2D site(
            min_point.x + (max_point.x - min_point.x) * (std::rand() / (double)RAND_MAX),
            min_point.y + (max_point.y - min_point.y) * (std::rand() / (double)RAND_MAX)
        );
        sites.push_back(site);
    }

    return sites;
}

double estimate_infill_print_time(const std::vector<geometry::LineSegment2D>& segments, double print_speed) {
    if (print_speed <= 0) {
        return 0.0;
    }

    double total_length = 0.0;
    for (const auto& segment : segments) {
        total_length += segment.length();
    }

    return total_length / print_speed; // Time in seconds
}

// =============================================================================
// Helper Methods
// =============================================================================

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::generate_hexagon_outline(
    const geometry::Point2D& center,
    double size,
    double thickness
) {
    std::vector<geometry::LineSegment2D> segments;

    // Generate hexagon vertices
    std::vector<geometry::Point2D> vertices;
    for (int i = 0; i < 6; ++i) {
        double angle = i * M_PI / 3.0;
        double x = center.x + size * std::cos(angle);
        double y = center.y + size * std::sin(angle);
        vertices.push_back(geometry::Point2D(x, y));
    }

    // Create line segments
    for (int i = 0; i < 6; ++i) {
        int next = (i + 1) % 6;
        segments.push_back(geometry::LineSegment2D(vertices[i], vertices[next]));
    }

    return segments;
}

geometry::Polygons AdvancedInfillGenerator::offset_polygons(
    const geometry::Polygons& polygons,
    double offset_distance
) {
#ifdef HAVE_CLIPPER2
    // Use Clipper2 for precise offsetting
    ProfessionalPerimeterGenerator perimeter_gen;
    std::vector<geometry::Polygons> result = perimeter_gen.generate_perimeter_sets(polygons,
        offset_distance > 0 ? 1 : 0, offset_distance > 0 ? 0 : 1);

    if (!result.empty()) {
        return result[0];
    }
    return geometry::Polygons();
#else
    // Fallback: simple scaling-based offset
    geometry::Polygons offset_polygons;
    for (const auto& polygon : polygons) {
        geometry::Polygon offset_polygon;
        geometry::Point2D center = calculate_polygon_centroid(polygon);

        for (const auto& point : polygon) {
            geometry::Point2D direction = point - center;
            double length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
            if (length > 1e-10) {
                direction = direction / length;
                geometry::Point2D offset_point = point + direction * offset_distance;
                offset_polygon.push_back(offset_point);
            } else {
                offset_polygon.push_back(point);
            }
        }
        offset_polygons.push_back(offset_polygon);
    }
    return offset_polygons;
#endif
}

double AdvancedInfillGenerator::calculate_polygon_area(const geometry::Polygon& polygon) {
    if (polygon.size() < 3) return 0.0;

    double area = 0.0;
    for (size_t i = 0; i < polygon.size(); ++i) {
        size_t j = (i + 1) % polygon.size();
        area += polygon[i].x * polygon[j].y;
        area -= polygon[j].x * polygon[i].y;
    }
    return std::abs(area) / 2.0;
}

geometry::Point2D AdvancedInfillGenerator::calculate_polygon_centroid(const geometry::Polygon& polygon) {
    if (polygon.empty()) return geometry::Point2D(0, 0);

    double area = 0.0;
    double cx = 0.0, cy = 0.0;

    for (size_t i = 0; i < polygon.size(); ++i) {
        size_t j = (i + 1) % polygon.size();
        double cross = polygon[i].x * polygon[j].y - polygon[j].x * polygon[i].y;
        area += cross;
        cx += (polygon[i].x + polygon[j].x) * cross;
        cy += (polygon[i].y + polygon[j].y) * cross;
    }

    area /= 2.0;
    if (std::abs(area) < 1e-10) {
        // Fallback to simple average
        for (const auto& point : polygon) {
            cx += point.x;
            cy += point.y;
        }
        cx /= polygon.size();
        cy /= polygon.size();
        return geometry::Point2D(cx, cy);
    }

    cx /= (6.0 * area);
    cy /= (6.0 * area);
    return geometry::Point2D(cx, cy);
}

void AdvancedInfillGenerator::calculate_bounding_box(
    const geometry::Polygons& polygons,
    geometry::Point2D& min_point,
    geometry::Point2D& max_point
) {
    if (polygons.empty() || polygons[0].empty()) {
        min_point = geometry::Point2D(0, 0);
        max_point = geometry::Point2D(0, 0);
        return;
    }

    min_point = polygons[0][0];
    max_point = polygons[0][0];

    for (const auto& polygon : polygons) {
        for (const auto& point : polygon) {
            min_point.x = std::min(min_point.x, point.x);
            min_point.y = std::min(min_point.y, point.y);
            max_point.x = std::max(max_point.x, point.x);
            max_point.y = std::max(max_point.y, point.y);
        }
    }
}

std::vector<geometry::LineSegment2D> AdvancedInfillGenerator::rotate_segments(
    const std::vector<geometry::LineSegment2D>& segments,
    double angle
) {
    std::vector<geometry::LineSegment2D> rotated;
    double cos_a = std::cos(angle);
    double sin_a = std::sin(angle);

    for (const auto& segment : segments) {
        geometry::Point2D p1_rot(
            segment.p1.x * cos_a - segment.p1.y * sin_a,
            segment.p1.x * sin_a + segment.p1.y * cos_a
        );
        geometry::Point2D p2_rot(
            segment.p2.x * cos_a - segment.p2.y * sin_a,
            segment.p2.x * sin_a + segment.p2.y * cos_a
        );
        rotated.push_back(geometry::LineSegment2D(p1_rot, p2_rot));
    }

    return rotated;
}

bool validate_infill_configuration(const InfillGenConfig& config) {
    if (config.density < 0.0 || config.density > 1.0) {
        return false;
    }
    if (config.line_width <= 0) {
        return false;
    }
    if (config.layer_height <= 0) {
        return false;
    }
    if (config.gyroid_period <= 0) {
        return false;
    }
    return true;
}

} // namespace algorithms
} // namespace turbo_snail