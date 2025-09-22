/**
 * @file support_generator.hpp
 * @brief Advanced support structure generation algorithms
 * 
 * Implements intelligent support generation using:
 * - Ray casting for overhang detection
 * - Tree-like support structures for material efficiency
 * - Contact point optimization to minimize surface damage
 */

#pragma once

#include "../../engine/geometry/geometry_types.hpp"
#include "../../engine/performance/spatial_accelerator.hpp"
#include <vector>
#include <memory>

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Support generation configuration
 */
struct SupportConfig {
    // Overhang detection
    double overhang_angle_threshold = 45.0;    // degrees
    double min_supported_area = 1.0;           // mm² minimum area to support
    double max_bridge_length = 5.0;            // mm maximum unsupported span
    
    // Support structure parameters
    double support_density = 15.0;             // % support density
    double support_interface_layers = 3;       // layers of interface material
    double support_z_gap = 0.2;                // mm gap between support and model
    double support_xy_gap = 0.6;               // mm gap in XY direction
    
    // Support pattern
    enum class SupportPattern {
        GRID,           // Traditional grid pattern
        LINES,          // Parallel lines
        ZIGZAG,         // Zigzag pattern
        TREE,           // Tree-like organic supports
        ADAPTIVE        // Adaptive based on geometry
    } pattern = SupportPattern::TREE;
    
    // Tree support specific
    double tree_tip_diameter = 0.4;            // mm diameter at contact points
    double tree_branch_diameter = 1.0;         // mm diameter of main branches
    double tree_trunk_diameter = 2.0;          // mm diameter at base
    double tree_branch_angle = 60.0;           // degrees maximum branch angle
    
    // Material optimization
    bool minimize_contact_points = true;       // Reduce surface scarring
    bool use_interface_layer = true;           // Easier removal
    bool avoid_visible_surfaces = true;       // Smart contact point placement
    double contact_point_diameter = 0.2;      // mm contact point size
};

/**
 * @brief Support structure element
 */
struct SupportElement {
    enum class Type {
        CONTACT_POINT,  // Point touching the model
        BRANCH,         // Support beam/branch
        TRUNK,          // Main vertical support
        INTERFACE       // Interface layer between support and model
    };
    
    Type type;
    geometry::Point3D start_point;
    geometry::Point3D end_point;
    double diameter;
    int layer_start;
    int layer_end;
    
    // Contact information
    size_t supported_triangle_index = SIZE_MAX;  // Triangle being supported
    geometry::Point3D contact_normal;            // Normal at contact point
    double contact_area = 0.0;                   // Area of contact
    bool is_visible_surface = false;             // Contact on visible surface
};

/**
 * @brief Support generation result
 */
struct SupportStructure {
    std::vector<SupportElement> elements;
    
    // Statistics
    double total_volume = 0.0;                   // mm³ of support material
    double total_contact_area = 0.0;             // mm² of model contact
    int num_contact_points = 0;                  // Number of contact points
    int num_visible_contacts = 0;                // Contacts on visible surfaces
    
    // Per-layer support data
    std::vector<std::vector<geometry::LineSegment2D>> layer_supports;
};

/**
 * @brief Overhang region detection result
 */
struct OverhangRegion {
    std::vector<size_t> triangle_indices;      // Triangles needing support
    geometry::BoundingBox bounding_box;        // Region bounds
    geometry::Point3D centroid;                // Center of overhang
    double area = 0.0;                         // Total overhang area
    double max_angle = 0.0;                    // Most severe overhang angle
    bool is_bridging = false;                  // Unsupported bridge
    bool is_visible = true;                    // On visible surface
};

/**
 * @brief Advanced support structure generator
 */
class SupportGenerator {
public:
    /**
     * @brief Constructor with spatial accelerator
     * @param accelerator Spatial acceleration structure for fast queries
     */
    explicit SupportGenerator(std::shared_ptr<performance::SpatialAccelerator> accelerator);
    
    /**
     * @brief Generate support structures for mesh
     * @param mesh Input mesh to generate supports for
     * @param config Support generation configuration
     * @return Complete support structure
     */
    SupportStructure generate_supports(
        const geometry::Mesh& mesh,
        const SupportConfig& config = SupportConfig{}
    );
    
    /**
     * @brief Detect overhang regions requiring support
     * @param mesh Input mesh
     * @param config Support configuration
     * @return Vector of overhang regions
     */
    std::vector<OverhangRegion> detect_overhangs(
        const geometry::Mesh& mesh,
        const SupportConfig& config
    );
    
    /**
     * @brief Generate tree-like support structure for overhang region
     * @param region Overhang region to support
     * @param mesh Original mesh for collision detection
     * @param config Support configuration
     * @return Support elements for this region
     */
    std::vector<SupportElement> generate_tree_support(
        const OverhangRegion& region,
        const geometry::Mesh& mesh,
        const SupportConfig& config
    );
    
    /**
     * @brief Optimize contact points to minimize surface damage
     * @param elements Support elements to optimize
     * @param mesh Original mesh
     * @param config Support configuration
     */
    void optimize_contact_points(
        std::vector<SupportElement>& elements,
        const geometry::Mesh& mesh,
        const SupportConfig& config
    );
    
    /**
     * @brief Convert 3D support structure to per-layer 2D toolpaths
     * @param support Support structure
     * @param layer_heights Z-heights of each layer
     * @param config Support configuration
     * @return Per-layer support toolpaths
     */
    std::vector<std::vector<geometry::LineSegment2D>> generate_support_toolpaths(
        const SupportStructure& support,
        const std::vector<double>& layer_heights,
        const SupportConfig& config
    );

private:
    std::shared_ptr<performance::SpatialAccelerator> accelerator_;
    
    /**
     * @brief Check if triangle is an overhang requiring support
     * @param triangle Triangle to check
     * @param config Support configuration
     * @return True if triangle needs support
     */
    bool is_overhang(const geometry::Triangle& triangle, const SupportConfig& config);
    
    /**
     * @brief Check if point is supported by geometry below
     * @param point Point to check
     * @param mesh Original mesh
     * @param config Support configuration
     * @return True if point has natural support below
     */
    bool has_support_below(
        const geometry::Point3D& point,
        const geometry::Mesh& mesh,
        const SupportConfig& config
    );
    
    /**
     * @brief Generate contact points for overhang region
     * @param region Overhang region
     * @param config Support configuration
     * @return Optimal contact points
     */
    std::vector<geometry::Point3D> generate_contact_points(
        const OverhangRegion& region,
        const SupportConfig& config
    );
    
    /**
     * @brief Generate tree branches from contact points to base
     * @param contact_points Points to connect to base
     * @param mesh Original mesh for collision avoidance
     * @param config Support configuration
     * @return Tree branch elements
     */
    std::vector<SupportElement> generate_tree_branches(
        const std::vector<geometry::Point3D>& contact_points,
        const geometry::Mesh& mesh,
        const SupportConfig& config
    );
    
    /**
     * @brief Check if surface is visible (affects support placement)
     * @param triangle Triangle to check
     * @param mesh Complete mesh for visibility analysis
     * @return True if triangle is on visible surface
     */
    bool is_visible_surface(
        const geometry::Triangle& triangle,
        const geometry::Mesh& mesh
    );
    
    /**
     * @brief Generate grid pattern support for a layer
     * @param region Region needing support
     * @param layer_z Z height of current layer
     * @param config Support configuration
     * @return Line segments for grid support
     */
    std::vector<geometry::LineSegment2D> generate_grid_pattern(
        const OverhangRegion& region,
        double layer_z,
        const SupportConfig& config
    );
    
    /**
     * @brief Calculate support volume and statistics
     * @param support Support structure to analyze
     */
    void calculate_support_statistics(SupportStructure& support);
};

/**
 * @brief Support utility functions
 */
namespace support_utils {
    
    /**
     * @brief Calculate support material usage
     * @param support Support structure
     * @return Volume in mm³
     */
    double calculate_support_volume(const SupportStructure& support);
    
    /**
     * @brief Estimate support removal difficulty (0-1)
     * @param support Support structure
     * @return Difficulty score (0=easy, 1=very difficult)
     */
    double estimate_removal_difficulty(const SupportStructure& support);
    
    /**
     * @brief Check if two support elements intersect
     * @param a First support element
     * @param b Second support element
     * @return True if elements intersect
     */
    bool elements_intersect(const SupportElement& a, const SupportElement& b);
    
    /**
     * @brief Optimize support structure for material usage
     * @param support Support structure to optimize
     * @param config Support configuration
     */
    void optimize_for_material_usage(SupportStructure& support, const SupportConfig& config);
}

} // namespace algorithms
} // namespace turbo_snail