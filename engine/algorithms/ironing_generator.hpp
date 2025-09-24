/**
 * @file ironing_generator.hpp
 * @brief Ironing Surface Finishing Algorithm for TurboSnail
 *
 * Ironing is a post-processing technique that creates ultra-smooth top surfaces
 * by going over solid top layers with a hot nozzle to melt and smooth out
 * layer lines and surface imperfections.
 *
 * Key Features:
 * - Detects top surface areas automatically
 * - Generates optimized ironing patterns
 * - Configurable spacing, speed, and flow parameters
 * - Support for selective ironing (overhangs only)
 * - Compatible with existing toolpath system
 */

#pragma once

#include <vector>
#include <memory>
#include "../geometry/geometry_types.hpp"
#include "../toolpath_planner.hpp"

namespace turbo_snail {
namespace engine {
namespace algorithms {

/**
 * @class IroningGenerator
 * @brief Generates ironing toolpaths for surface finishing
 *
 * Creates additional toolpaths that go over top surfaces with controlled
 * heat and extrusion to melt and smooth the surface, eliminating layer lines
 * and creating glass-like finishes.
 */
class IroningGenerator {
public:
    struct IroningConfig {
        double spacing = 0.1;                // Spacing between ironing lines (mm)
        double speed = 15.0;                 // Ironing speed (mm/s)
        double flow = 0.95;                  // Flow rate (0.0-1.0)
        int top_layers = 2;                  // Number of top layers to iron
        double inset = 0.0;                  // Distance from edge to start ironing (mm)
        bool overhangs_only = false;         // Only iron overhanging areas
        bool all_top_surfaces = true;        // Apply to all top surfaces
        double nozzle_diameter = 0.4;        // Nozzle diameter for calculations
        double layer_height = 0.2;           // Layer height for reference

        // Temperature-based ironing parameters
        bool enable_temperature_control = true;     // Enable temperature-based ironing
        double base_temperature = 200.0;            // Base ironing temperature (°C)
        double max_temperature = 230.0;            // Maximum ironing temperature (°C)
        double temperature_gradient = 0.5;        // Temperature increase per pass (°C)
        bool variable_temperature = true;          // Variable temperature based on area

        // Quality assessment parameters
        bool enable_quality_assessment = true;      // Enable quality assessment
        double min_quality_threshold = 0.7;        // Minimum quality threshold (0.0-1.0)
        double max_roughness_allowed = 0.02;        // Maximum allowed surface roughness (mm)
        bool adaptive_ironing = true;               // Adaptive ironing based on quality
        int max_ironing_passes = 5;                 // Maximum number of ironing passes
    };

    /**
     * @brief Generate ironing toolpaths for top surface finishing
     * @param layers Complete layer data
     * @param config Ironing configuration
     * @return Additional ironing toolpaths to append to existing layers
     */
    std::vector<geometry::LayerToolpath> generate_ironing_toolpaths(
        const std::vector<geometry::LayerToolpath>& layers,
        const IroningConfig& config);

    /**
     * @brief Detect top surface areas that need ironing
     * @param layer Current layer to analyze
     * @param all_layers All layers for comparison
     * @param config Ironing configuration
     * @return Polygons representing areas to iron
     */
    geometry::Polygons detect_ironing_areas(
        const geometry::LayerToolpath& layer,
        const std::vector<geometry::LayerToolpath>& all_layers,
        const IroningConfig& config);

    /**
     * @brief Generate ironing pattern for a specific area
     * @param area Area to iron (polygon)
     * @param layer_height Height of this layer
     * @param config Ironing configuration
     * @return Toolpath segments for ironing this area
     */
    std::vector<geometry::ToolpathSegment> generate_ironing_pattern(
        const geometry::Polygon& area,
        double layer_height,
        const IroningConfig& config);

    /**
     * @brief Calculate optimal ironing direction based on area geometry
     * @param area Area to analyze
     * @return Optimal angle in radians for ironing lines
     */
    double calculate_optimal_ironing_angle(const geometry::Polygon& area);

    /**
     * @brief Check if ironing is beneficial for this surface
     * @param area Area to evaluate
     * @param config Ironing configuration
     * @return True if ironing should be applied
     */
    bool should_apply_ironing(const geometry::Polygon& area, const IroningConfig& config);

    /**
     * @brief Validate ironing configuration parameters
     * @param config Configuration to validate
     * @return True if configuration is valid
     */
    bool validate_ironing_config(const IroningConfig& config) const;

    /**
     * @brief Generate temperature-based ironing patterns
     * @param area Area to iron
     * @param layer_height Height of current layer
     * @param config Ironing configuration
     * @return Multi-pass toolpaths with temperature control
     */
    std::vector<geometry::LayerToolpath> generate_temperature_controlled_ironing(
        const geometry::Polygon& area,
        double layer_height,
        const IroningConfig& config);

    /**
     * @brief Assess surface quality and determine ironing requirements
     * @param area Area to assess
     * @param layer_index Current layer index
     * @param all_layers All layers for comparison
     * @param config Ironing configuration
     * @return Quality assessment result
     */
    struct QualityAssessment {
        double quality_score = 0.0;           // Overall quality score (0.0-1.0)
        double surface_roughness = 0.0;        // Estimated surface roughness (mm)
        bool needs_ironing = false;           // Whether ironing is needed
        int recommended_passes = 0;           // Recommended number of ironing passes
        double optimal_temperature = 200.0;   // Optimal ironing temperature (°C)
    };

    QualityAssessment assess_surface_quality(
        const geometry::Polygon& area,
        int layer_index,
        const std::vector<geometry::LayerToolpath>& all_layers,
        const IroningConfig& config);

    /**
     * @brief Generate adaptive ironing patterns based on quality assessment
     * @param area Area to iron
     * @param assessment Quality assessment result
     * @param config Ironing configuration
     * @return Adaptive ironing toolpaths
     */
    std::vector<geometry::ToolpathSegment> generate_adaptive_ironing(
        const geometry::Polygon& area,
        const QualityAssessment& assessment,
        const IroningConfig& config);

    /**
     * @brief Generate curvature-aware adaptive ironing patterns
     * @param area Area to iron
     * @param layer_index Current layer index
     * @param all_layers All layers for curvature analysis
     * @param config Ironing configuration
     * @return Curvature-aware ironing toolpaths
     */
    std::vector<geometry::ToolpathSegment> generate_curvature_adaptive_ironing(
        const geometry::Polygon& area,
        int layer_index,
        const std::vector<geometry::LayerToolpath>& all_layers,
        const IroningConfig& config);

    /**
     * @brief Generate multi-resolution ironing patterns
     * @param area Area to iron
     * @param base_resolution Base resolution for ironing
     * @param quality_requirements Quality requirements map
     * @param config Ironing configuration
     * @return Multi-resolution ironing toolpaths
     */
    std::vector<geometry::ToolpathSegment> generate_multi_resolution_ironing(
        const geometry::Polygon& area,
        double base_resolution,
        const std::map<std::string, double>& quality_requirements,
        const IroningConfig& config);

    /**
     * @brief Analyze surface curvature for adaptive ironing
     * @param area Area to analyze
     * @param layer_index Current layer index
     * @param all_layers All layers for comparison
     * @return Curvature analysis results
     */
    struct CurvatureAnalysis {
        double mean_curvature = 0.0;          // Mean curvature of the surface
        double max_curvature = 0.0;          // Maximum curvature
        double curvature_variance = 0.0;     // Variance in curvature
        std::vector<geometry::Point2D> high_curvature_points; // Points with high curvature
        bool is_highly_curved = false;      // Flag for highly curved surfaces
        double dominant_curvature_direction = 0.0; // Dominant curvature direction (radians)
    };

    CurvatureAnalysis analyze_surface_curvature(
        const geometry::Polygon& area,
        int layer_index,
        const std::vector<geometry::LayerToolpath>& all_layers);

private:
    /**
     * @brief Generate linear ironing pattern
     * @param area Area to iron
     * @param angle Direction of ironing lines (radians)
     * @param config Ironing configuration
     * @return Toolpath segments for linear pattern
     */
    std::vector<geometry::ToolpathSegment> generate_linear_pattern(
        const geometry::Polygon& area,
        double angle,
        const IroningConfig& config);

    /**
     * @brief Generate cross-hatch ironing pattern for extra smoothness
     * @param area Area to iron
     * @param config Ironing configuration
     * @return Toolpath segments for cross-hatch pattern
     */
    std::vector<geometry::ToolpathSegment> generate_crosshatch_pattern(
        const geometry::Polygon& area,
        const IroningConfig& config);

    /**
     * @brief Generate concentric ironing pattern for curved surfaces
     * @param area Area to iron
     * @param config Ironing configuration
     * @return Toolpath segments for concentric pattern
     */
    std::vector<geometry::ToolpathSegment> generate_concentric_pattern(
        const geometry::Polygon& area,
        const IroningConfig& config);

    /**
     * @brief Clip ironing lines to area boundaries
     * @param lines Raw ironing lines
     * @param area Boundary polygon
     * @return Clipped line segments
     */
    std::vector<geometry::ToolpathSegment> clip_lines_to_area(
        const std::vector<geometry::ToolpathSegment>& lines,
        const geometry::Polygon& area);

    /**
     * @brief Optimize ironing toolpath order for minimal travel
     * @param segments Ironing segments to optimize
     * @return Optimized segment order
     */
    std::vector<geometry::ToolpathSegment> optimize_ironing_order(
        const std::vector<geometry::ToolpathSegment>& segments);

    /**
     * @brief Calculate area properties for ironing optimization
     * @param area Area to analyze
     * @return Structure containing area properties
     */
    struct AreaProperties {
        double area;
        double width;
        double height;
        double aspect_ratio;
        geometry::Point2D centroid;
        bool is_circular;
        bool is_rectangular;
    };

    AreaProperties calculate_area_properties(const geometry::Polygon& area);

    /**
     * @brief Detect overhangs in an area
     * @param area Area to check for overhangs
     * @param layer Current layer index
     * @param all_layers All layers for comparison
     * @return True if area contains significant overhangs
     */
    bool detect_overhangs(const geometry::Polygon& area,
                         int layer_index,
                         const std::vector<geometry::LayerToolpath>& all_layers);

    /**
     * @brief Select best ironing pattern based on area properties
     * @param properties Area properties
     * @param config Ironing configuration
     * @return Best pattern type for this area
     */
    enum class IroningPattern {
        LINEAR,         // Straight line pattern
        CROSSHATCH,     // Cross-hatch pattern
        CONCENTRIC,     // Concentric pattern
        ADAPTIVE        // Pattern chosen automatically
    };

    IroningPattern select_pattern(const AreaProperties& properties, const IroningConfig& config);

    /**
     * @brief Apply adaptive spacing based on surface curvature
     * @param area Area to analyze
     * @param base_spacing Base spacing from config
     * @return Adaptive spacing for different areas
     */
    double calculate_adaptive_spacing(const geometry::Polygon& area, double base_spacing);

    /**
     * @brief Rotate a point around a center
     * @param point Point to rotate
     * @param center Center of rotation
     * @param angle Rotation angle in radians
     * @return Rotated point
     */
    geometry::Point2D rotate_point(const geometry::Point2D& point,
                                  const geometry::Point2D& center, double angle);

    /**
     * @brief Check if a point is inside a polygon
     * @param point Point to check
     * @param polygon Polygon to test against
     * @return True if point is inside polygon
     */
    bool point_in_polygon(const geometry::Point2D& point, const geometry::Polygon& polygon);
};

/**
 * @brief High-level convenience function for ironing generation
 * @param layers Input layers
 * @param config Print configuration with ironing settings
 * @return Layers with additional ironing toolpaths
 */
std::vector<geometry::LayerToolpath> apply_ironing_to_layers(
    const std::vector<geometry::LayerToolpath>& layers,
    const config::PrintConfig& config);

} // namespace algorithms
} // namespace engine
} // namespace turbo_snail