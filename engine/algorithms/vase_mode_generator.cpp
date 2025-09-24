#include "vase_mode_generator.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include "../geometry/geometry.hpp"
#include "../geometry/geometry_types.hpp"

namespace turbo_snail {
namespace engine {
namespace algorithms {

std::vector<LayerToolpath> VaseModeGenerator::generate_vase_toolpaths(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const VaseModeConfig& config) {

    std::vector<LayerToolpath> toolpaths;

    // Validate mesh compatibility
    if (!validate_mesh_for_vase_mode(mesh)) {
        // Return empty toolpaths or handle error appropriately
        return toolpaths;
    }

    // Calculate optimal parameters
    VaseModeConfig optimized_config = calculate_optimal_parameters(mesh, config);

    // Generate base layers for stability
    auto base_toolpaths = generate_base_layers(mesh, optimized_config, static_cast<int>(optimized_config.base_height));
    toolpaths.insert(toolpaths.end(), base_toolpaths.begin(), base_toolpaths.end());

    // Calculate spiral start height
    double spiral_start_height = optimized_config.base_height * optimized_config.layer_height;

    // Generate continuous spiral section
    auto spiral_toolpaths = generate_spiral_section(mesh, optimized_config, spiral_start_height);
    toolpaths.insert(toolpaths.end(), spiral_toolpaths.begin(), spiral_toolpaths.end());

    return toolpaths;
}

std::vector<LayerToolpath> VaseModeGenerator::generate_base_layers(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const VaseModeConfig& config,
    int base_layers) {

    std::vector<LayerToolpath> base_toolpaths;

    // Generate traditional base layers for stability
    for (int layer = 0; layer < base_layers; ++layer) {
        double height = layer * config.layer_height;

        // Extract contour at current height
        auto contour_points = extract_spiral_contours(mesh, config, height, height + config.layer_height);

        if (contour_points.empty()) {
            continue;
        }

        // Create toolpath for this base layer
        LayerToolpath toolpath(height, config.layer_height, layer);

        // Convert 3D contour points to 2D and create perimeter segments
        for (size_t i = 0; i < contour_points.size(); ++i) {
            const auto& point_3d = contour_points[i];
            const auto& next_point_3d = contour_points[(i + 1) % contour_points.size()];

            // Convert to 2D points
            geometry::Point2D start(point_3d.x, point_3d.y);
            geometry::Point2D end(next_point_3d.x, next_point_3d.y);

            // Create perimeter segment
            geometry::ToolpathSegment segment(start, end, geometry::ToolpathType::PERIMETER,
                                            config.thickness, config.layer_height, 30.0);
            segment.layer_index = layer;
            segment.perimeter_index = 0;

            toolpath.segments.push_back(segment);
        }

        base_toolpaths.push_back(toolpath);
    }

    return base_toolpaths;
}

std::vector<LayerToolpath> VaseModeGenerator::generate_spiral_section(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const VaseModeConfig& config,
    double start_height) {

    std::vector<LayerToolpath> spiral_toolpaths;

    // Get mesh bounding box to determine total height
    auto bbox = mesh->get_bounding_box();
    double total_height = bbox.max.z - bbox.min.z;
    double end_height = std::max(start_height + config.layer_height, total_height);

    // Extract spiral contours
    auto contour_points = extract_spiral_contours(mesh, config, start_height, end_height);

    if (contour_points.empty()) {
        return spiral_toolpaths;
    }

    // Create spiral toolpaths (one per layer segment)
    int num_layers = static_cast<int>((end_height - start_height) / config.layer_height);
    for (int layer = 0; layer < num_layers; ++layer) {
        double layer_height = start_height + (layer * config.layer_height);
        LayerToolpath toolpath(layer_height, config.layer_height, layer);

        // Create spiral segments for this layer
        for (size_t i = 0; i < contour_points.size(); ++i) {
            const auto& point_3d = contour_points[i];
            const auto& next_point_3d = contour_points[(i + 1) % contour_points.size()];

            // Convert to 2D points
            geometry::Point2D start(point_3d.x, point_3d.y);
            geometry::Point2D end(next_point_3d.x, next_point_3d.y);

            // Create spiral segment
            geometry::ToolpathSegment segment(start, end, geometry::ToolpathType::SPIRAL,
                                            config.thickness, config.layer_height, 30.0);
            segment.layer_index = layer;
            segment.perimeter_index = 0;

            toolpath.segments.push_back(segment);
        }

        spiral_toolpaths.push_back(toolpath);
    }

    return spiral_toolpaths;
}

std::vector<geometry::Point3D> VaseModeGenerator::extract_spiral_contours(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const VaseModeConfig& config,
    double start_height,
    double end_height) {

    std::vector<geometry::Point3D> spiral_points;

    // Calculate number of spiral steps
    double total_height = end_height - start_height;
    int num_steps = static_cast<int>(total_height / config.layer_height);

    if (num_steps <= 0) {
        return spiral_points;
    }

    // Extract contour at multiple heights and interpolate
    for (int step = 0; step <= num_steps; ++step) {
        double current_height = start_height + (step * total_height / num_steps);

        // Slice mesh at current height to get contour
        auto contour = slice_mesh_at_height(mesh, current_height, config.thickness);

        // Interpolate contour points and add to spiral
        for (size_t i = 0; i < contour.size(); ++i) {
            geometry::Point3D point = contour[i];
            point.z = current_height;  // Set exact height for spiral
            spiral_points.push_back(point);
        }
    }

    return spiral_points;
}

// This method is no longer needed with LayerToolpath system
// The optimization is now handled within the generate_spiral_section method

bool VaseModeGenerator::validate_mesh_for_vase_mode(const std::shared_ptr<geometry::Mesh>& mesh) {
    if (!mesh || mesh->vertices.empty() || mesh->faces.empty()) {
        return false;
    }

    // Check if mesh is manifold (watertight)
    if (!mesh->is_manifold()) {
        return false;
    }

    // Check if mesh has appropriate geometry for vase mode
    // - Should be roughly vase-shaped (wider at base, potentially narrower at top)
    // - No severe overhangs that would require supports
    // - Single continuous outer shell

    auto bbox = mesh->get_bounding_box();
    double height = bbox.max.z - bbox.min.z;
    double base_width = std::max(bbox.max.x - bbox.min.x, bbox.max.y - bbox.min.y);

    // Basic validation: should have reasonable height-to-width ratio
    if (height < base_width * 0.2) {  // Too flat for vase mode
        return false;
    }

    return true;
}

VaseModeGenerator::VaseModeConfig VaseModeGenerator::calculate_optimal_parameters(
    const std::shared_ptr<geometry::Mesh>& mesh,
    const VaseModeConfig& config) {

    VaseModeConfig optimized_config = config;

    // Calculate mesh properties for optimization
    auto bbox = mesh->get_bounding_box();
    double total_height = bbox.max.z - bbox.min.z;
    double base_area = (bbox.max.x - bbox.min.x) * (bbox.max.y - bbox.min.y);

    // Optimize layer height based on mesh size and detail
    optimized_config.layer_height = std::max(0.1, std::min(0.4, total_height / 200.0));

    // Optimize wall thickness based on nozzle diameter and object size
    optimized_config.thickness = std::max(config.nozzle_diameter * 1.5,
                                         std::min(config.nozzle_diameter * 4.0,
                                                std::sqrt(base_area) * 0.05));

    // Adjust base layers based on object height
    optimized_config.base_height = std::max(1.0, std::min(5.0, total_height / 20.0));

    // Optimize acceleration for smooth spiral motion
    optimized_config.acceleration_factor = config.smooth_spiral ? 1.2 : 1.0;

    return optimized_config;
}

// Helper methods
std::vector<geometry::Point3D> VaseModeGenerator::slice_mesh_at_height(
    const std::shared_ptr<geometry::Mesh>& mesh,
    double height,
    double thickness) {

    // This would interface with the existing mesh slicing functionality
    // For now, return a simple circular contour as placeholder
    std::vector<geometry::Point3D> contour;

    // Create a simple circular contour for demonstration
    int num_points = 32;
    double radius = 20.0;  // This should be calculated from actual mesh

    for (int i = 0; i < num_points; ++i) {
        double angle = 2.0 * M_PI * i / num_points;
        geometry::Point3D point;
        point.x = radius * std::cos(angle);
        point.y = radius * std::sin(angle);
        point.z = height;
        contour.push_back(point);
    }

    return contour;
}

} // namespace algorithms
} // namespace engine
} // namespace turbo_snail