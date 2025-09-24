#pragma once

#include <vector>
#include <memory>
#include "../types.hpp"
#include "../toolpath_planner.hpp"
#include "../geometry/geometry.hpp"

namespace turbo_snail {
namespace engine {
namespace algorithms {

/**
 * @class VaseModeGenerator
 * @brief Generates continuous spiral toolpaths for vase mode printing
 *
 * Creates seamless single-walled objects by printing in a continuous spiral
 * motion that eliminates layer lines and creates smooth curved surfaces.
 */
class VaseModeGenerator {
public:
    struct VaseModeConfig {
        double base_height = 1.0;           // Number of solid base layers
        double layer_height = 0.2;          // Layer height for spiral section
        double thickness = 0.8;            // Wall thickness
        bool smooth_spiral = true;          // Enable smooth spiral transitions
        double acceleration_factor = 1.2;   // Acceleration multiplier
        double nozzle_diameter = 0.4;       // Nozzle diameter for calculations
    };

    /**
     * @brief Generate vase mode toolpaths from a mesh
     * @param mesh Input 3D mesh
     * @param config Vase mode configuration
     * @return Vector of spiral toolpath segments organized by height
     */
    std::vector<LayerToolpath> generate_vase_toolpaths(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const VaseModeConfig& config);

    /**
     * @brief Generate base layers (traditional layer-by-layer for stability)
     * @param mesh Input mesh
     * @param config Vase mode configuration
     * @param base_layers Number of base layers to generate
     * @return Base layer toolpaths
     */
    std::vector<LayerToolpath> generate_base_layers(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const VaseModeConfig& config,
        int base_layers);

    /**
     * @brief Generate continuous spiral section
     * @param mesh Input mesh
     * @param config Vase mode configuration
     * @param start_height Height to begin spiral
     * @return Spiral toolpath layers
     */
    std::vector<LayerToolpath> generate_spiral_section(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const VaseModeConfig& config,
        double start_height);

private:
    /**
     * @brief Extract spiral contours from mesh at varying heights
     * @param mesh Input mesh
     * @param config Vase mode configuration
     * @param start_height Starting height
     * @param end_height Ending height
     * @return Vector of contour points for spiral
     */
    std::vector<geometry::Point3D> extract_spiral_contours(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const VaseModeConfig& config,
        double start_height,
        double end_height);

    /**
     * @brief Optimize spiral path for smooth continuous motion
     * @param contour_points Raw contour points
     * @param config Vase mode configuration
     * @return Optimized spiral toolpath
     */
    std::shared_ptr<Toolpath> optimize_spiral_path(
        const std::vector<geometry::Point3D>& contour_points,
        const VaseModeConfig& config);

    /**
     * @brief Validate mesh for vase mode compatibility
     * @param mesh Input mesh
     * @return True if mesh is suitable for vase mode
     */
    bool validate_mesh_for_vase_mode(const std::shared_ptr<geometry::Mesh>& mesh);

    /**
     * @brief Calculate optimal spiral parameters based on mesh geometry
     * @param mesh Input mesh
     * @param config Base configuration
     * @return Optimized configuration
     */
    VaseModeConfig calculate_optimal_parameters(
        const std::shared_ptr<geometry::Mesh>& mesh,
        const VaseModeConfig& config);
};

} // namespace algorithms
} // namespace engine
} // namespace turbo_snail