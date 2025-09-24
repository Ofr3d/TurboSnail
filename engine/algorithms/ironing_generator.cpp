#include "ironing_generator.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include "../geometry/geometry.hpp"
#include "../config/gcode/print_config.hpp"

namespace turbo_snail {
namespace engine {
namespace algorithms {

std::vector<geometry::LayerToolpath> IroningGenerator::generate_ironing_toolpaths(
    const std::vector<geometry::LayerToolpath>& layers,
    const IroningConfig& config) {

    std::vector<geometry::LayerToolpath> ironing_layers;

    if (!validate_ironing_config(config)) {
        return ironing_layers;
    }

    // Process each layer that might need ironing
    for (size_t i = 0; i < layers.size(); ++i) {
        const geometry::LayerToolpath& layer = layers[i];

        // Skip if this layer is not in the top N layers
        int layers_from_top = static_cast<int>(layers.size()) - static_cast<int>(i) - 1;
        if (layers_from_top >= config.top_layers) {
            continue;
        }

        // Detect areas that need ironing
        geometry::Polygons ironing_areas = detect_ironing_areas(layer, layers, config);

        if (ironing_areas.empty()) {
            continue;
        }

        // Create ironing layer
        geometry::LayerToolpath ironing_layer(layer.z_height, layer.layer_height, layer.layer_index);

        // Generate ironing patterns for each area
        for (const auto& area : ironing_areas) {
            if (!should_apply_ironing(area, config)) {
                continue;
            }

            if (config.enable_temperature_control) {
                // Use temperature-controlled ironing for advanced finishing
                auto temp_ironing_layers = generate_temperature_controlled_ironing(area, layer.layer_height, config);

                // Add all temperature-controlled layers
                for (const auto& temp_layer : temp_ironing_layers) {
                    ironing_layer.segments.insert(ironing_layer.segments.end(),
                                               temp_layer.segments.begin(), temp_layer.segments.end());
                }
            } else {
                // Assess surface quality if enabled
                QualityAssessment assessment = assess_surface_quality(area, i, layers, config);

                if (config.adaptive_ironing && assessment.needs_ironing) {
                    // Enhanced adaptive ironing with curvature analysis
                    CurvatureAnalysis curvature = analyze_surface_curvature(area, i, layers);

                    if (curvature.is_highly_curved) {
                        // Use curvature-aware ironing for complex surfaces
                        std::vector<geometry::ToolpathSegment> curvature_pattern =
                            generate_curvature_adaptive_ironing(area, i, layers, config);
                        ironing_layer.segments.insert(ironing_layer.segments.end(),
                                                     curvature_pattern.begin(), curvature_pattern.end());
                    } else {
                        // Use quality-based adaptive ironing for standard surfaces
                        std::vector<geometry::ToolpathSegment> adaptive_pattern =
                            generate_adaptive_ironing(area, assessment, config);
                        ironing_layer.segments.insert(ironing_layer.segments.end(),
                                                     adaptive_pattern.begin(), adaptive_pattern.end());
                    }
                } else {
                    // Calculate optimal ironing angle with curvature consideration
                    double angle = calculate_optimal_ironing_angle(area);

                    // Generate ironing pattern
                    std::vector<geometry::ToolpathSegment> pattern = generate_ironing_pattern(area, layer.layer_height, config);

                    // Add pattern to ironing layer
                    ironing_layer.segments.insert(ironing_layer.segments.end(), pattern.begin(), pattern.end());
                }
            }
        }

        // Optimize ironing order
        optimize_ironing_order(ironing_layer.segments);

        if (!ironing_layer.segments.empty()) {
            ironing_layers.push_back(ironing_layer);
        }
    }

    return ironing_layers;
}

geometry::Polygons IroningGenerator::detect_ironing_areas(
    const geometry::LayerToolpath& layer,
    const std::vector<geometry::LayerToolpath>& all_layers,
    const IroningConfig& config) {

    geometry::Polygons ironing_areas;

    // For this implementation, we'll consider solid top surface areas
    // In a real implementation, this would use the actual layer geometry data

    // Extract solid surface areas from perimeter and infill segments
    std::vector<geometry::Point2D> surface_points;

    for (const auto& segment : layer.segments) {
        if (segment.type == geometry::ToolpathType::PERIMETER ||
            segment.type == geometry::ToolpathType::INFILL) {
            surface_points.push_back(segment.start);
            surface_points.push_back(segment.end);
        }
    }

    if (surface_points.size() < 3) {
        return ironing_areas;
    }

    // Create a simple bounding polygon for demonstration
    // In practice, this would use actual contour data
    geometry::Polygon surface_area;

    // Calculate bounding box of surface points
    double min_x = surface_points[0].x, max_x = surface_points[0].x;
    double min_y = surface_points[0].y, max_y = surface_points[0].y;

    for (const auto& point : surface_points) {
        min_x = std::min(min_x, point.x);
        max_x = std::max(max_x, point.x);
        min_y = std::min(min_y, point.y);
        max_y = std::max(max_y, point.y);
    }

    // Apply inset
    min_x += config.inset;
    max_x -= config.inset;
    min_y += config.inset;
    max_y -= config.inset;

    // Create rectangular area
    surface_area.push_back(geometry::Point2D(min_x, min_y));
    surface_area.push_back(geometry::Point2D(max_x, min_y));
    surface_area.push_back(geometry::Point2D(max_x, max_y));
    surface_area.push_back(geometry::Point2D(min_x, max_y));

    if (surface_area.size() >= 3) {
        ironing_areas.push_back(surface_area);
    }

    return ironing_areas;
}

std::vector<geometry::ToolpathSegment> IroningGenerator::generate_ironing_pattern(
    const geometry::Polygon& area,
    double layer_height,
    const IroningConfig& config) {

    std::vector<geometry::ToolpathSegment> pattern;

    if (area.size() < 3) {
        return pattern;
    }

    // Calculate area properties
    AreaProperties properties = calculate_area_properties(area);

    // Select best pattern based on area properties
    IroningPattern pattern_type = select_pattern(properties, config);

    switch (pattern_type) {
        case IroningPattern::LINEAR:
            pattern = generate_linear_pattern(area, calculate_optimal_ironing_angle(area), config);
            break;
        case IroningPattern::CROSSHATCH:
            pattern = generate_crosshatch_pattern(area, config);
            break;
        case IroningPattern::CONCENTRIC:
            pattern = generate_concentric_pattern(area, config);
            break;
        case IroningPattern::ADAPTIVE:
            // Use linear as default for adaptive
            pattern = generate_linear_pattern(area, calculate_optimal_ironing_angle(area), config);
            break;
    }

    // Set ironing-specific properties
    for (auto& segment : pattern) {
        segment.type = geometry::ToolpathType::CUSTOM; // Use custom for ironing
        segment.speed = config.speed;
        segment.extrusion_height = layer_height * 0.1; // Very thin layer for ironing
        segment.extrusion_width = config.nozzle_diameter * 0.8;
    }

    return pattern;
}

double IroningGenerator::calculate_optimal_ironing_angle(const geometry::Polygon& area) {
    AreaProperties properties = calculate_area_properties(area);

    // Use the longer dimension as primary ironing direction
    if (properties.width > properties.height) {
        return 0.0; // Horizontal lines
    } else {
        return M_PI / 2.0; // Vertical lines
    }
}

bool IroningGenerator::should_apply_ironing(const geometry::Polygon& area, const IroningConfig& config) {
    // Check minimum area requirement
    AreaProperties properties = calculate_area_properties(area);

    // Don't iron very small areas
    if (properties.area < (config.nozzle_diameter * config.nozzle_diameter * 4.0)) {
        return false;
    }

    // Check if area is suitable for ironing (roughly horizontal)
    if (properties.aspect_ratio > 10.0 || properties.aspect_ratio < 0.1) {
        return false; // Too elongated
    }

    return true;
}

bool IroningGenerator::validate_ironing_config(const IroningConfig& config) const {
    if (config.spacing <= 0.0 || config.spacing > config.nozzle_diameter) {
        return false;
    }

    if (config.speed <= 0.0 || config.speed > 100.0) {
        return false;
    }

    if (config.flow <= 0.0 || config.flow > 1.0) {
        return false;
    }

    if (config.top_layers <= 0 || config.top_layers > 10) {
        return false;
    }

    if (config.inset < 0.0 || config.inset > config.nozzle_diameter) {
        return false;
    }

    // Validate temperature parameters
    if (config.enable_temperature_control) {
        if (config.base_temperature <= 0.0 || config.base_temperature > 300.0) {
            return false;
        }
        if (config.max_temperature <= config.base_temperature || config.max_temperature > 300.0) {
            return false;
        }
        if (config.temperature_gradient <= 0.0 || config.temperature_gradient > 10.0) {
            return false;
        }
    }

    // Validate quality parameters
    if (config.enable_quality_assessment) {
        if (config.min_quality_threshold < 0.0 || config.min_quality_threshold > 1.0) {
            return false;
        }
        if (config.max_roughness_allowed <= 0.0 || config.max_roughness_allowed > 1.0) {
            return false;
        }
        if (config.max_ironing_passes <= 0 || config.max_ironing_passes > 10) {
            return false;
        }
    }

    return true;
}

std::vector<geometry::ToolpathSegment> IroningGenerator::generate_linear_pattern(
    const geometry::Polygon& area,
    double angle,
    const IroningConfig& config) {

    std::vector<geometry::ToolpathSegment> segments;

    // Calculate area bounds
    double min_x = area[0].x, max_x = area[0].x;
    double min_y = area[0].y, max_y = area[0].y;

    for (const auto& point : area) {
        min_x = std::min(min_x, point.x);
        max_x = std::max(max_x, point.x);
        min_y = std::min(min_y, point.y);
        max_y = std::max(max_y, point.y);
    }

    // Calculate spacing perpendicular to ironing direction
    double spacing = config.spacing;
    double perp_angle = angle + M_PI / 2.0;
    double dx = std::cos(perp_angle) * spacing;
    double dy = std::sin(perp_angle) * spacing;

    // Generate ironing lines
    int num_lines = static_cast<int>((max_x - min_x) / std::abs(dx)) + 1;
    if (std::abs(dy) > std::abs(dx)) {
        num_lines = static_cast<int>((max_y - min_y) / std::abs(dy)) + 1;
    }

    for (int i = 0; i < num_lines; ++i) {
        // Calculate line start and end points
        geometry::Point2D start(min_x + i * dx, min_y + i * dy);
        geometry::Point2D end(max_x + i * dx, max_y + i * dy);

        // Rotate line by ironing angle
        geometry::Point2D center((min_x + max_x) / 2.0, (min_y + max_y) / 2.0);

        start = rotate_point(start, center, angle);
        end = rotate_point(end, center, angle);

        geometry::ToolpathSegment segment(start, end, geometry::ToolpathType::CUSTOM,
                                       config.nozzle_diameter * 0.8, 0.02, config.speed);
        segments.push_back(segment);
    }

    return clip_lines_to_area(segments, area);
}

std::vector<geometry::ToolpathSegment> IroningGenerator::generate_crosshatch_pattern(
    const geometry::Polygon& area,
    const IroningConfig& config) {

    std::vector<geometry::ToolpathSegment> segments;

    // Generate first direction (0 degrees)
    auto first_direction = generate_linear_pattern(area, 0.0, config);
    segments.insert(segments.end(), first_direction.begin(), first_direction.end());

    // Generate second direction (90 degrees)
    auto second_direction = generate_linear_pattern(area, M_PI / 2.0, config);
    segments.insert(segments.end(), second_direction.begin(), second_direction.end());

    return segments;
}

std::vector<geometry::ToolpathSegment> IroningGenerator::generate_concentric_pattern(
    const geometry::Polygon& area,
    const IroningConfig& config) {

    std::vector<geometry::ToolpathSegment> segments;

    // Calculate area properties
    AreaProperties properties = calculate_area_properties(area);

    // Generate concentric rectangles (simplified)
    int num_concentric = static_cast<int>(std::min(properties.width, properties.height) / (2.0 * config.spacing));

    for (int i = 0; i < num_concentric; ++i) {
        double inset = i * config.spacing;

        // Create inset rectangle
        geometry::Polygon inset_area;
        inset_area.push_back(geometry::Point2D(properties.centroid.x - properties.width/2 + inset,
                                             properties.centroid.y - properties.height/2 + inset));
        inset_area.push_back(geometry::Point2D(properties.centroid.x + properties.width/2 - inset,
                                             properties.centroid.y - properties.height/2 + inset));
        inset_area.push_back(geometry::Point2D(properties.centroid.x + properties.width/2 - inset,
                                             properties.centroid.y + properties.height/2 - inset));
        inset_area.push_back(geometry::Point2D(properties.centroid.x - properties.width/2 + inset,
                                             properties.centroid.y + properties.height/2 - inset));

        // Create segments for this inset
        for (size_t j = 0; j < inset_area.size(); ++j) {
            const auto& start = inset_area[j];
            const auto& end = inset_area[(j + 1) % inset_area.size()];

            geometry::ToolpathSegment segment(start, end, geometry::ToolpathType::CUSTOM,
                                           config.nozzle_diameter * 0.8, 0.02, config.speed);
            segments.push_back(segment);
        }
    }

    return segments;
}

std::vector<geometry::ToolpathSegment> IroningGenerator::clip_lines_to_area(
    const std::vector<geometry::ToolpathSegment>& lines,
    const geometry::Polygon& area) {

    // Simplified line clipping - in practice would use proper polygon clipping
    std::vector<geometry::ToolpathSegment> clipped;

    for (const auto& line : lines) {
        // Simple point-in-polygon check for line endpoints
        bool start_inside = point_in_polygon(line.start, area);
        bool end_inside = point_in_polygon(line.end, area);

        if (start_inside && end_inside) {
            clipped.push_back(line);
        }
        // In practice, would implement proper line-polygon intersection
    }

    return clipped;
}

std::vector<geometry::ToolpathSegment> IroningGenerator::optimize_ironing_order(
    const std::vector<geometry::ToolpathSegment>& segments) {

    // Simple optimization: sort by proximity to reduce travel distance
    if (segments.empty()) {
        return segments;
    }

    std::vector<geometry::ToolpathSegment> optimized;
    std::vector<bool> used(segments.size(), false);

    // Start with first segment
    optimized.push_back(segments[0]);
    used[0] = true;
    geometry::Point2D current_pos = segments[0].end;

    // Greedy nearest neighbor
    for (size_t i = 1; i < segments.size(); ++i) {
        double min_distance = std::numeric_limits<double>::max();
        size_t best_index = 0;

        for (size_t j = 0; j < segments.size(); ++j) {
            if (!used[j]) {
                double distance = current_pos.distance_to(segments[j].start);
                if (distance < min_distance) {
                    min_distance = distance;
                    best_index = j;
                }
            }
        }

        optimized.push_back(segments[best_index]);
        used[best_index] = true;
        current_pos = segments[best_index].end;
    }

    return optimized;
}

IroningGenerator::AreaProperties IroningGenerator::calculate_area_properties(const geometry::Polygon& area) {
    AreaProperties props;

    // Calculate area (simplified shoelace formula)
    double area = 0.0;
    for (size_t i = 0; i < area.size(); ++i) {
        size_t j = (i + 1) % area.size();
        area += area[i].x * area[j].y;
        area -= area[j].x * area[i].y;
    }
    props.area = std::abs(area) * 0.5;

    // Calculate bounding box
    double min_x = area[0].x, max_x = area[0].x;
    double min_y = area[0].y, max_y = area[0].y;

    for (const auto& point : area) {
        min_x = std::min(min_x, point.x);
        max_x = std::max(max_x, point.x);
        min_y = std::min(min_y, point.y);
        max_y = std::max(max_y, point.y);
    }

    props.width = max_x - min_x;
    props.height = max_y - min_y;
    props.aspect_ratio = props.width / props.height;

    // Calculate centroid
    props.centroid.x = (min_x + max_x) / 2.0;
    props.centroid.y = (min_y + max_y) / 2.0;

    // Simple shape detection
    props.is_rectangular = (props.aspect_ratio > 0.8 && props.aspect_ratio < 1.2);
    props.is_circular = (props.aspect_ratio > 0.8 && props.aspect_ratio < 1.2);

    return props;
}

bool IroningGenerator::detect_overhangs(const geometry::Polygon& area,
                                        int layer_index,
                                        const std::vector<geometry::LayerToolpath>& all_layers) {
    // Simplified overhang detection
    if (layer_index == 0) {
        return false; // No overhangs on first layer
    }

    // Compare with layer below
    const geometry::LayerToolpath& layer_below = all_layers[layer_index - 1];

    // Check if area extends significantly beyond layer below
    // This is a simplified implementation
    return false; // Default to no overhangs for now
}

IroningGenerator::IroningPattern IroningGenerator::select_pattern(
    const AreaProperties& properties, const IroningConfig& config) {

    // Select pattern based on area shape and size
    if (properties.is_circular) {
        return IroningPattern::CONCENTRIC;
    } else if (properties.area > 1000.0) { // Large areas
        return IroningPattern::CROSSHATCH;
    } else {
        return IroningPattern::LINEAR;
    }
}

double IroningGenerator::calculate_adaptive_spacing(const geometry::Polygon& area, double base_spacing) {
    AreaProperties properties = calculate_area_properties(area);

    // Reduce spacing for smaller areas, increase for larger areas
    double area_factor = std::sqrt(properties.area / 100.0);
    return base_spacing * (0.8 + 0.4 * area_factor);
}

// Helper functions
geometry::Point2D IroningGenerator::rotate_point(const geometry::Point2D& point,
                                                const geometry::Point2D& center, double angle) {
    double cos_a = std::cos(angle);
    double sin_a = std::sin(angle);

    double dx = point.x - center.x;
    double dy = point.y - center.y;

    return geometry::Point2D(
        center.x + dx * cos_a - dy * sin_a,
        center.y + dx * sin_a + dy * cos_a
    );
}

bool IroningGenerator::point_in_polygon(const geometry::Point2D& point, const geometry::Polygon& polygon) {
    bool inside = false;
    for (size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        if (((polygon[i].y > point.y) != (polygon[j].y > point.y)) &&
            (point.x < (polygon[j].x - polygon[i].x) * (point.y - polygon[i].y) /
             (polygon[j].y - polygon[i].y) + polygon[i].x)) {
            inside = !inside;
        }
    }
    return inside;
}

// High-level convenience function
std::vector<geometry::LayerToolpath> apply_ironing_to_layers(
    const std::vector<geometry::LayerToolpath>& layers,
    const config::PrintConfig& config) {

    if (!config.enable_ironing) {
        return layers;
    }

    algorithms::IroningGenerator ironing_generator;
    algorithms::IroningGenerator::IroningConfig ironing_config;
    ironing_config.spacing = config.ironing_spacing;
    ironing_config.speed = config.ironing_speed;
    ironing_config.flow = config.ironing_flow;
    ironing_config.top_layers = config.ironing_top_layers;
    ironing_config.inset = config.ironing_inset;
    ironing_config.overhangs_only = config.ironing_overhangs_only;
    ironing_config.all_top_surfaces = config.ironing_all_top_surfaces;
    ironing_config.nozzle_diameter = config.nozzle_diameter;
    ironing_config.layer_height = config.layer_height;

    return ironing_generator.generate_ironing_toolpaths(layers, ironing_config);
}

// ============================================================================
// Advanced Ironing Algorithm Implementations
// ============================================================================

std::vector<geometry::LayerToolpath> IroningGenerator::generate_temperature_controlled_ironing(
    const geometry::Polygon& area,
    double layer_height,
    const IroningConfig& config) {

    std::vector<geometry::LayerToolpath> temperature_layers;

    if (!config.enable_temperature_control) {
        // Fall back to standard ironing
        auto standard_pattern = generate_ironing_pattern(area, layer_height, config);
        if (!standard_pattern.empty()) {
            geometry::LayerToolpath layer(layer_height, layer_height * 0.1, 0);
            layer.segments = standard_pattern;
            temperature_layers.push_back(layer);
        }
        return temperature_layers;
    }

    // Quality assessment to determine number of passes
    QualityAssessment assessment;
    assessment.quality_score = 0.5; // Default medium quality
    assessment.surface_roughness = 0.03; // Default roughness
    assessment.needs_ironing = true;
    assessment.recommended_passes = 3; // Default 3 passes for temperature control
    assessment.optimal_temperature = config.base_temperature;

    int num_passes = std::min(assessment.recommended_passes, config.max_ironing_passes);

    for (int pass = 0; pass < num_passes; ++pass) {
        geometry::LayerToolpath pass_layer(layer_height, layer_height * 0.1, pass);

        // Calculate temperature for this pass
        double pass_temperature = config.base_temperature + (pass * config.temperature_gradient);
        pass_temperature = std::min(pass_temperature, config.max_temperature);

        // Adjust parameters based on temperature
        double temp_factor = (pass_temperature - config.base_temperature) /
                           (config.max_temperature - config.base_temperature);

        // Higher temperature = slower speed, lower flow for better smoothing
        double pass_speed = config.speed * (1.0 - temp_factor * 0.3); // Reduce speed with temperature
        double pass_flow = config.flow * (1.0 - temp_factor * 0.1);   // Slightly reduce flow

        // Generate pattern with adjusted parameters
        IroningConfig pass_config = config;
        pass_config.speed = pass_speed;
        pass_config.flow = pass_flow;
        pass_config.spacing = config.spacing * (1.0 - temp_factor * 0.2); // Tighter spacing at higher temps

        auto pattern = generate_ironing_pattern(area, layer_height, pass_config);

        // Add temperature metadata to segments
        for (auto& segment : pattern) {
            segment.speed = pass_speed;
            // Store temperature in custom data (simplified)
            segment.extrusion_height = layer_height * 0.1; // Very thin for ironing
        }

        pass_layer.segments = pattern;
        temperature_layers.push_back(pass_layer);
    }

    return temperature_layers;
}

IroningGenerator::QualityAssessment IroningGenerator::assess_surface_quality(
    const geometry::Polygon& area,
    int layer_index,
    const std::vector<geometry::LayerToolpath>& all_layers,
    const IroningConfig& config) {

    QualityAssessment assessment;

    if (!config.enable_quality_assessment) {
        // Default assessment without detailed analysis
        assessment.quality_score = 0.7;
        assessment.surface_roughness = 0.02;
        assessment.needs_ironing = true;
        assessment.recommended_passes = 2;
        assessment.optimal_temperature = config.base_temperature;
        return assessment;
    }

    // Calculate area properties
    AreaProperties props = calculate_area_properties(area);

    // Base quality assessment based on area size and shape
    double size_factor = std::log10(props.area + 1.0) / 3.0; // Normalize area
    double shape_factor = props.is_circular ? 1.0 : (props.is_rectangular ? 0.8 : 0.6);

    assessment.quality_score = (size_factor * 0.4 + shape_factor * 0.6);
    assessment.surface_roughness = 0.05 * (1.0 - assessment.quality_score); // Roughness inversely related to quality

    // Determine if ironing is needed
    assessment.needs_ironing = (assessment.quality_score < config.min_quality_threshold) ||
                              (assessment.surface_roughness > config.max_roughness_allowed);

    if (assessment.needs_ironing) {
        // Calculate recommended passes based on quality deficit
        double quality_deficit = config.min_quality_threshold - assessment.quality_score;
        double roughness_excess = assessment.surface_roughness - config.max_roughness_allowed;

        double pass_multiplier = std::max(quality_deficit * 5.0, roughness_excess * 20.0);
        assessment.recommended_passes = static_cast<int>(2 + pass_multiplier);
        assessment.recommended_passes = std::clamp(assessment.recommended_passes, 1, config.max_ironing_passes);

        // Calculate optimal temperature based on required improvement
        double improvement_needed = quality_deficit + roughness_excess;
        assessment.optimal_temperature = config.base_temperature +
                                       (improvement_needed * 50.0); // Scale improvement to temperature
        assessment.optimal_temperature = std::clamp(assessment.optimal_temperature,
                                                   config.base_temperature, config.max_temperature);
    } else {
        assessment.recommended_passes = 0;
        assessment.optimal_temperature = config.base_temperature;
    }

    return assessment;
}

std::vector<geometry::ToolpathSegment> IroningGenerator::generate_adaptive_ironing(
    const geometry::Polygon& area,
    const QualityAssessment& assessment,
    const IroningConfig& config) {

    std::vector<geometry::ToolpathSegment> adaptive_segments;

    if (!assessment.needs_ironing || assessment.recommended_passes <= 0) {
        return adaptive_segments;
    }

    // Generate adaptive patterns for each recommended pass
    for (int pass = 0; pass < assessment.recommended_passes; ++pass) {
        // Pass-specific adjustments based on quality requirements
        double pass_intensity = (pass + 1.0) / assessment.recommended_passes;

        // Adaptive spacing - tighter for final passes
        double adaptive_spacing = config.spacing * (1.0 - pass_intensity * 0.3);

        // Adaptive speed - slower for final passes
        double adaptive_speed = config.speed * (1.0 - pass_intensity * 0.4);

        // Adaptive flow - precise control for final passes
        double adaptive_flow = config.flow * (1.0 - pass_intensity * 0.1);

        // Create pass-specific configuration
        IroningConfig pass_config = config;
        pass_config.spacing = adaptive_spacing;
        pass_config.speed = adaptive_speed;
        pass_config.flow = adaptive_flow;

        // Generate pattern for this pass
        auto pass_pattern = generate_ironing_pattern(area, 0.02, pass_config); // Thin layer for ironing

        // Add pass-specific metadata
        for (auto& segment : pass_pattern) {
            segment.speed = adaptive_speed;
            segment.extrusion_height = 0.02 * (1.0 - pass_intensity * 0.5); // Thinner for final passes
        }

        // Add pass segments to adaptive collection
        adaptive_segments.insert(adaptive_segments.end(), pass_pattern.begin(), pass_pattern.end());
    }

    return adaptive_segments;
}

// ============================================================================
// Enhanced Adaptive Pattern Generation Methods
// ============================================================================

IroningGenerator::CurvatureAnalysis IroningGenerator::analyze_surface_curvature(
    const geometry::Polygon& area,
    int layer_index,
    const std::vector<geometry::LayerToolpath>& all_layers) {

    CurvatureAnalysis analysis;

    if (area.size() < 3 || layer_index <= 0) {
        return analysis;
    }

    // Compare with adjacent layers to estimate surface curvature
    const geometry::LayerToolpath& current_layer = all_layers[layer_index];
    const geometry::LayerToolpath& layer_below = all_layers[layer_index - 1];

    // Calculate centroid of the area
    geometry::Point2D centroid;
    for (const auto& point : area) {
        centroid.x += point.x;
        centroid.y += point.y;
    }
    centroid.x /= area.size();
    centroid.y /= area.size();

    // Sample points around the area to estimate curvature
    std::vector<double> curvature_values;
    const int sample_points = std::min(16, static_cast<int>(area.size()));

    for (int i = 0; i < sample_points; ++i) {
        size_t idx = (i * area.size()) / sample_points;
        const geometry::Point2D& current_point = area[idx];

        // Find nearby points in current and lower layers to estimate curvature
        std::vector<geometry::Point3D> height_samples;

        // Sample current layer
        for (const auto& segment : current_layer.segments) {
            if (segment.type == geometry::ToolpathType::PERIMETER) {
                double dist = current_point.distance_to(segment.start);
                if (dist < 2.0) { // Within 2mm
                    height_samples.push_back(geometry::Point3D(segment.start.x, segment.start.y, current_layer.z_height));
                }
            }
        }

        // Sample layer below
        for (const auto& segment : layer_below.segments) {
            if (segment.type == geometry::ToolpathType::PERIMETER) {
                double dist = current_point.distance_to(segment.start);
                if (dist < 2.0) { // Within 2mm
                    height_samples.push_back(geometry::Point3D(segment.start.x, segment.start.y, layer_below.z_height));
                }
            }
        }

        // Calculate local curvature if we have enough samples
        if (height_samples.size() >= 3) {
            // Simple curvature estimation using height differences
            double max_height_diff = 0.0;
            for (size_t j = 1; j < height_samples.size(); ++j) {
                double height_diff = std::abs(height_samples[j].z - height_samples[0].z);
                max_height_diff = std::max(max_height_diff, height_diff);
            }

            double local_curvature = max_height_diff / 2.0; // Simplified curvature estimate
            curvature_values.push_back(local_curvature);

            if (local_curvature > 0.1) { // Threshold for high curvature
                analysis.high_curvature_points.push_back(current_point);
            }
        }
    }

    if (!curvature_values.empty()) {
        // Calculate curvature statistics
        analysis.mean_curvature = std::accumulate(curvature_values.begin(), curvature_values.end(), 0.0) / curvature_values.size();

        double variance_sum = 0.0;
        analysis.max_curvature = 0.0;
        for (double curvature : curvature_values) {
            variance_sum += std::pow(curvature - analysis.mean_curvature, 2);
            analysis.max_curvature = std::max(analysis.max_curvature, curvature);
        }
        analysis.curvature_variance = variance_sum / curvature_values.size();

        // Determine if surface is highly curved
        analysis.is_highly_curved = (analysis.mean_curvature > 0.05) ||
                                   (analysis.max_curvature > 0.15) ||
                                   (analysis.curvature_variance > 0.01);

        // Calculate dominant curvature direction
        if (!analysis.high_curvature_points.empty()) {
            // Use vector from centroid to high curvature points
            double sum_dx = 0.0, sum_dy = 0.0;
            for (const auto& point : analysis.high_curvature_points) {
                sum_dx += point.x - centroid.x;
                sum_dy += point.y - centroid.y;
            }
            analysis.dominant_curvature_direction = std::atan2(sum_dy, sum_dx);
        }
    }

    return analysis;
}

std::vector<geometry::ToolpathSegment> IroningGenerator::generate_curvature_adaptive_ironing(
    const geometry::Polygon& area,
    int layer_index,
    const std::vector<geometry::LayerToolpath>& all_layers,
    const IroningConfig& config) {

    std::vector<geometry::ToolpathSegment> curvature_segments;

    // Analyze surface curvature
    CurvatureAnalysis curvature = analyze_surface_curvature(area, layer_index, all_layers);

    // If no significant curvature, fall back to standard adaptive ironing
    if (!curvature.is_highly_curved) {
        QualityAssessment assessment;
        assessment.quality_score = 0.7;
        assessment.needs_ironing = true;
        assessment.recommended_passes = 2;
        return generate_adaptive_ironing(area, assessment, config);
    }

    // Create ironing zones based on curvature
    std::vector<std::pair<geometry::Polygon, double>> curvature_zones;

    // High curvature zones - tighter spacing, slower speed
    if (!curvature.high_curvature_points.empty()) {
        geometry::Polygon high_curvature_zone = create_curvature_zone(
            curvature.high_curvature_points, curvature.dominant_curvature_direction, 3.0);
        if (!high_curvature_zone.empty()) {
            curvature_zones.emplace_back(high_curvature_zone, 1.0); // High priority
        }
    }

    // Standard zone for the rest of the area
    curvature_zones.emplace_back(area, 0.5); // Medium priority

    // Generate ironing patterns for each zone
    for (const auto& zone : curvature_zones) {
        const geometry::Polygon& zone_area = zone.first;
        double zone_priority = zone.second;

        // Adjust parameters based on curvature priority
        IroningConfig zone_config = config;
        zone_config.spacing = config.spacing * (1.0 - zone_priority * 0.3); // Tighter spacing for high curvature
        zone_config.speed = config.speed * (1.0 - zone_priority * 0.4);   // Slower speed for high curvature
        zone_config.flow = config.flow * (1.0 + zone_priority * 0.1);     // Slightly more flow for high curvature

        // Generate pattern for this zone
        std::vector<geometry::ToolpathSegment> zone_pattern;

        if (zone_priority > 0.7) {
            // Use concentric pattern for high curvature areas
            zone_pattern = generate_concentric_pattern(zone_area, zone_config);
        } else {
            // Use linear pattern aligned with curvature direction
            double optimal_angle = curvature.dominant_curvature_direction + M_PI / 2.0;
            zone_pattern = generate_linear_pattern(zone_area, optimal_angle, zone_config);
        }

        // Add zone-specific metadata
        for (auto& segment : zone_pattern) {
            segment.speed = zone_config.speed;
            segment.extrusion_width = zone_config.nozzle_diameter * 0.8;
        }

        curvature_segments.insert(curvature_segments.end(), zone_pattern.begin(), zone_pattern.end());
    }

    return curvature_segments;
}

std::vector<geometry::ToolpathSegment> IroningGenerator::generate_multi_resolution_ironing(
    const geometry::Polygon& area,
    double base_resolution,
    const std::map<std::string, double>& quality_requirements,
    const IroningConfig& config) {

    std::vector<geometry::ToolpathSegment> multi_res_segments;

    // Determine quality requirements
    double visual_quality = 0.7; // Default
    double structural_quality = 0.7; // Default

    auto visual_it = quality_requirements.find("visual");
    if (visual_it != quality_requirements.end()) {
        visual_quality = visual_it->second;
    }

    auto structural_it = quality_requirements.find("structural");
    if (structural_it != quality_requirements.end()) {
        structural_quality = structural_it->second;
    }

    // Calculate area properties
    AreaProperties properties = calculate_area_properties(area);

    // Generate multi-resolution passes
    int num_passes = static_cast<int>(1 + (visual_quality + structural_quality) / 2.0);
    num_passes = std::min(num_passes, config.max_ironing_passes);

    for (int pass = 0; pass < num_passes; ++pass) {
        double pass_intensity = (pass + 1.0) / num_passes;

        // Calculate pass-specific resolution
        double pass_resolution = base_resolution * (1.0 - pass_intensity * 0.5);

        // Adjust parameters for this pass
        IroningConfig pass_config = config;
        pass_config.spacing = pass_resolution;
        pass_config.speed = config.speed * (1.0 - pass_intensity * 0.3);
        pass_config.flow = config.flow * (1.0 + pass_intensity * 0.1);

        // Select pattern based on pass and area properties
        IroningPattern pattern_type;
        if (pass == 0) {
            // First pass: cover large areas efficiently
            pattern_type = (properties.is_circular) ? IroningPattern::CONCENTRIC : IroningPattern::LINEAR;
        } else if (pass == num_passes - 1) {
            // Final pass: maximum detail
            pattern_type = IroningPattern::CROSSHATCH;
        } else {
            // Middle passes: balanced approach
            pattern_type = IroningPattern::LINEAR;
        }

        // Generate pattern for this pass
        std::vector<geometry::ToolpathSegment> pass_pattern;
        switch (pattern_type) {
            case IroningPattern::LINEAR:
                pass_pattern = generate_linear_pattern(area, calculate_optimal_ironing_angle(area), pass_config);
                break;
            case IroningPattern::CROSSHATCH:
                pass_pattern = generate_crosshatch_pattern(area, pass_config);
                break;
            case IroningPattern::CONCENTRIC:
                pass_pattern = generate_concentric_pattern(area, pass_config);
                break;
            default:
                pass_pattern = generate_linear_pattern(area, 0.0, pass_config);
                break;
        }

        // Add pass-specific metadata
        for (auto& segment : pass_pattern) {
            segment.extrusion_height = config.layer_height * 0.1 * (1.0 - pass_intensity * 0.5);
            segment.speed = pass_config.speed;
        }

        multi_res_segments.insert(multi_res_segments.end(), pass_pattern.begin(), pass_pattern.end());
    }

    return multi_res_segments;
}

// Helper method to create curvature zones
geometry::Polygon IroningGenerator::create_curvature_zone(
    const std::vector<geometry::Point2D>& high_curvature_points,
    double dominant_direction,
    double radius) {

    if (high_curvature_points.empty()) {
        return geometry::Polygon();
    }

    // Create a zone around high curvature points
    geometry::Polygon zone;

    // Simple approach: create bounding polygon around high curvature points
    double min_x = high_curvature_points[0].x;
    double max_x = high_curvature_points[0].x;
    double min_y = high_curvature_points[0].y;
    double max_y = high_curvature_points[0].y;

    for (const auto& point : high_curvature_points) {
        min_x = std::min(min_x, point.x - radius);
        max_x = std::max(max_x, point.x + radius);
        min_y = std::min(min_y, point.y - radius);
        max_y = std::max(max_y, point.y + radius);
    }

    // Create rectangular zone (simplified)
    zone.push_back(geometry::Point2D(min_x, min_y));
    zone.push_back(geometry::Point2D(max_x, min_y));
    zone.push_back(geometry::Point2D(max_x, max_y));
    zone.push_back(geometry::Point2D(min_x, max_y));

    return zone;
}

} // namespace algorithms
} // namespace engine
} // namespace turbo_snail