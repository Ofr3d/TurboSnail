/**
 * @file support_generator.hpp
 * @brief Advanced Support Structure Generation
 * 
 * Implementation of intelligent support structure generation for 3D printing.
 * Uses shadow casting analysis and advanced algorithms to minimize support
 * material while ensuring print quality.
 * 
 * Key Features:
 * - Tree supports for minimal material usage
 * - Intelligent branching algorithms
 * - Integration with shadow casting overhang detection
 * - Adaptive support density based on geometry analysis
 * - Support interface layers for easy removal
 * - Support blocker and enforcer regions
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "../analysis/shadow_casting.hpp"
#include "../slicing/real_slicer.hpp"
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace supports {

/**
 * @brief Support structure types
 */
enum class SupportType {
    NONE,           // No support
    TREE,           // Tree-like branching supports
    GRID,           // Grid-based linear supports  
    NORMAL,         // Traditional linear supports
    ORGANIC,        // Organic curved supports
    HYBRID          // Combination of tree and grid
};

/**
 * @brief Support material types
 */
enum class SupportMaterial {
    SAME_AS_MODEL,  // Use same material as model
    SOLUBLE,        // Water-soluble support material
    BREAKAWAY,      // Easy-break support material
    FLEXIBLE        // Flexible support material
};

/**
 * @brief Support generation parameters
 */
struct SupportParameters {
    SupportType support_type = SupportType::TREE;
    SupportMaterial material_type = SupportMaterial::SAME_AS_MODEL;
    
    // Overhang detection
    double overhang_angle = 45.0;           // degrees - threshold for support need
    double critical_angle = 30.0;           // degrees - critical overhang threshold
    double bridge_threshold = 5.0;          // mm - maximum unsupported span
    
    // Support geometry
    double support_line_width = 0.35;       // mm - support extrusion width  
    double support_density = 0.15;          // support infill density (0.0 to 1.0)
    double support_z_distance = 0.2;        // mm - gap between support and model
    double support_xy_distance = 0.7;       // mm - horizontal gap from model
    
    // Tree support specific
    double tree_tip_diameter = 0.8;         // mm - diameter at support tips
    double tree_trunk_diameter = 3.0;       // mm - diameter at support base
    double tree_branch_angle = 45.0;        // degrees - maximum branch angle
    double tree_branch_diameter = 1.5;      // mm - branch diameter
    double tree_collision_radius = 1.0;     // mm - collision avoidance radius
    
    // Interface layers
    bool enable_interface = true;           // Enable support interface
    int interface_layers = 3;               // Number of interface layers
    double interface_density = 0.5;         // Interface layer density
    double interface_z_distance = 0.1;      // mm - interface gap
    
    // Performance and quality
    double support_resolution = 0.2;        // mm - support generation resolution
    bool optimize_support_paths = true;     // Optimize support toolpaths
    bool enable_support_brim = false;       // Add brim to support base
    double max_support_height = 200.0;      // mm - maximum support height
    
    // Advanced options
    bool enable_organic_branching = false;  // Use organic branching patterns
    bool enable_support_blockers = true;    // Respect support blocker regions
    bool connect_nearby_supports = true;    // Connect supports within range
    double connection_distance = 5.0;       // mm - max distance for connections
    
    // Printing optimization
    bool prioritize_removal_ease = true;    // Optimize for easy support removal
    bool minimize_surface_contact = true;   // Minimize support contact area
    double print_speed_factor = 0.7;        // Support print speed multiplier
};

/**
 * @brief Support structure element
 */
struct SupportElement {
    geometry::Point3D start_point;
    geometry::Point3D end_point;
    double diameter = 1.0;              // mm - support element diameter
    bool is_interface = false;          // True if interface layer element
    bool is_trunk = false;              // True if main trunk element
    bool is_branch = false;             // True if branch element
    bool is_tip = false;                // True if tip element
    
    // Connection information
    std::vector<int> connected_elements; // IDs of connected support elements
    int parent_element = -1;             // ID of parent element
    std::vector<int> child_elements;     // IDs of child elements
    
    // Quality metrics
    double stability_score = 1.0;       // Structural stability (0.0 to 1.0)
    double removal_ease = 1.0;           // Easy removal score (0.0 to 1.0)
    double material_efficiency = 1.0;   // Material usage efficiency (0.0 to 1.0)
};

/**
 * @brief Complete support structure
 */
struct SupportStructure {
    std::vector<SupportElement> elements;
    std::vector<geometry::Point3D> anchor_points;      // Points connected to build plate
    std::vector<geometry::Point3D> contact_points;     // Points touching model
    
    // Structure metrics
    double total_material_volume = 0.0;  // mm³ - total support material
    double total_height = 0.0;           // mm - maximum support height
    double base_area = 0.0;              // mm² - build plate contact area
    int interface_elements = 0;          // Count of interface elements
    
    // Quality assessment
    double structural_integrity = 1.0;   // Overall stability (0.0 to 1.0)
    double removal_difficulty = 0.5;     // Removal difficulty (0.0 to 1.0)
    double print_success_probability = 0.9; // Estimated print success rate
    double surface_quality_impact = 0.3; // Impact on surface quality (0.0 to 1.0)
};

/**
 * @brief Support generation result
 */
struct SupportGenerationResult {
    std::vector<SupportStructure> support_structures;
    analysis::MeshOverhangAnalysis overhang_analysis;
    
    // Generation statistics
    int overhangs_detected = 0;
    int supports_generated = 0;
    int interface_layers_created = 0;
    double total_support_volume = 0.0;   // mm³
    double support_to_model_ratio = 0.0; // Support volume / model volume
    
    // Performance metrics
    double generation_time = 0.0;        // seconds
    bool generation_successful = true;
    std::string error_message;
    std::vector<std::string> warnings;
};

/**
 * @brief Advanced Support Structure Generator
 * 
 * Generates intelligent support structures using shadow casting analysis,
 * tree algorithms, and geometric optimization. Minimizes material usage
 * while ensuring reliable printing of overhanging features.
 */
class SupportGenerator {
public:
    /**
     * @brief Constructor
     */
    SupportGenerator();
    
    /**
     * @brief Destructor
     */
    ~SupportGenerator();
    
    /**
     * @brief Generate support structures for mesh
     * @param mesh Input 3D mesh requiring supports
     * @param params Support generation parameters
     * @return Complete support generation result
     */
    SupportGenerationResult generate_supports(const geometry::Mesh& mesh,
                                              const SupportParameters& params);
    
    /**
     * @brief Generate supports for sliced layers
     * @param layers Sliced layer data
     * @param params Support generation parameters
     * @return Support structures integrated with layers
     */
    SupportGenerationResult generate_supports_for_layers(std::vector<slicing::SliceLayer>& layers,
                                                         const SupportParameters& params);
    
    /**
     * @brief Add support blockers (regions where supports should not be placed)
     * @param blocker_regions Polygonal regions to block supports
     */
    void add_support_blockers(const std::vector<geometry::Polygon>& blocker_regions);
    
    /**
     * @brief Add support enforcers (regions where supports must be placed)
     * @param enforcer_regions Polygonal regions requiring supports
     */
    void add_support_enforcers(const std::vector<geometry::Polygon>& enforcer_regions);
    
    /**
     * @brief Set progress callback for long operations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

private:
    // Core generation algorithms
    SupportGenerationResult generate_tree_supports(const geometry::Mesh& mesh,
                                                   const analysis::MeshOverhangAnalysis& overhang_analysis,
                                                   const SupportParameters& params);
    
    SupportGenerationResult generate_grid_supports(const geometry::Mesh& mesh,
                                                   const analysis::MeshOverhangAnalysis& overhang_analysis,
                                                   const SupportParameters& params);
    
    // Tree support algorithms
    struct TreeNode {
        geometry::Point3D position;
        double diameter;
        int parent_id = -1;
        std::vector<int> child_ids;
        bool is_root = false;
        bool is_tip = false;
        double branch_angle = 0.0;
    };
    
    std::vector<TreeNode> generate_tree_structure(const std::vector<geometry::Point3D>& support_points,
                                                  const SupportParameters& params);
    
    void grow_tree_branches(std::vector<TreeNode>& tree, const SupportParameters& params);
    void optimize_tree_connections(std::vector<TreeNode>& tree, const SupportParameters& params);
    void apply_collision_avoidance(std::vector<TreeNode>& tree, const geometry::Mesh& mesh);
    
    // Support placement algorithms
    std::vector<geometry::Point3D> find_optimal_support_points(const analysis::MeshOverhangAnalysis& overhang_analysis,
                                                              const SupportParameters& params);
    
    std::vector<geometry::Point3D> filter_support_points(const std::vector<geometry::Point3D>& candidate_points,
                                                         const SupportParameters& params);
    
    bool is_point_in_blocker_region(const geometry::Point3D& point);
    bool is_point_in_enforcer_region(const geometry::Point3D& point);
    
    // Interface generation
    void generate_support_interfaces(SupportStructure& structure,
                                    const geometry::Mesh& mesh,
                                    const SupportParameters& params);
    
    std::vector<SupportElement> create_interface_layers(const geometry::Point3D& contact_point,
                                                       const geometry::Point3D& support_direction,
                                                       const SupportParameters& params);
    
    // Optimization algorithms
    void optimize_support_structure(SupportStructure& structure, const SupportParameters& params);
    void minimize_material_usage(SupportStructure& structure);
    void maximize_structural_integrity(SupportStructure& structure);
    void optimize_for_removal(SupportStructure& structure, const SupportParameters& params);
    
    // Quality analysis
    double calculate_structural_integrity(const SupportStructure& structure);
    double calculate_removal_difficulty(const SupportStructure& structure, const SupportParameters& params);
    double estimate_print_success_probability(const SupportStructure& structure);
    double calculate_surface_quality_impact(const SupportStructure& structure, const geometry::Mesh& mesh);
    
    // Utility functions
    double calculate_support_volume(const SupportStructure& structure);
    geometry::Point3D project_to_build_plate(const geometry::Point3D& point);
    std::vector<geometry::Point3D> trace_support_path(const geometry::Point3D& start,
                                                     const geometry::Point3D& end,
                                                     const geometry::Mesh& mesh);
    
    // Internal state
    analysis::ShadowCaster shadow_caster_;
    std::function<void(double)> progress_callback_;
    
    std::vector<geometry::Polygon> support_blockers_;
    std::vector<geometry::Polygon> support_enforcers_;
    
    // Performance optimization
    struct SpatialGrid {
        std::vector<std::vector<std::vector<int>>> cells;
        int width, height, depth;
        double cell_size;
        geometry::Point3D origin;
    };
    
    SpatialGrid support_grid_;
    void build_support_grid(const geometry::Mesh& mesh, const SupportParameters& params);
    std::vector<int> get_nearby_supports(const geometry::Point3D& point, double radius);
    
    // Error handling
    void add_warning(SupportGenerationResult& result, const std::string& warning);
    void set_error(SupportGenerationResult& result, const std::string& error);
};

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Generate basic tree supports for mesh
 * @param mesh Mesh requiring supports
 * @param overhang_angle Overhang threshold in degrees
 * @return Generated support structures
 */
std::vector<SupportStructure> generate_tree_supports(const geometry::Mesh& mesh,
                                                     double overhang_angle = 45.0);

/**
 * @brief Generate supports for critical overhangs only
 * @param mesh Mesh to analyze
 * @param critical_angle Critical overhang threshold
 * @return Minimal support structures for critical areas
 */
std::vector<SupportStructure> generate_minimal_supports(const geometry::Mesh& mesh,
                                                        double critical_angle = 30.0);

/**
 * @brief Estimate support material requirements
 * @param mesh Mesh to analyze
 * @param params Support parameters
 * @return Estimated support volume in mm³
 */
double estimate_support_volume(const geometry::Mesh& mesh,
                              const SupportParameters& params = SupportParameters{});

/**
 * @brief Check if mesh requires supports
 * @param mesh Mesh to analyze
 * @param overhang_threshold Overhang angle threshold
 * @return True if supports are recommended
 */
bool mesh_requires_supports(const geometry::Mesh& mesh,
                           double overhang_threshold = 45.0);

} // namespace supports
} // namespace turbo_snail