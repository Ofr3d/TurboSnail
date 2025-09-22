/**
 * @file industrial_support_generator.hpp
 * @brief Industrial-grade support structure generation with advanced algorithms
 *
 * This module implements professional support generation algorithms including:
 * - Advanced tree support with organic branching and collision avoidance
 * - Automatic support detection with bridge analysis and critical angle calculation
 * - Multi-layer interface generation for easy removal
 * - Adaptive support patterns based on geometry and accessibility
 * - Smart contact point optimization with surface normal alignment
 */

#ifndef INDUSTRIAL_SUPPORT_GENERATOR_HPP
#define INDUSTRIAL_SUPPORT_GENERATOR_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <queue>
#include <unordered_map>

#ifdef HAVE_CLIPPER2
#include <clipper2/clipper.h>
#endif

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Industrial-grade support generation configuration
 */
struct IndustrialSupportConfig {
    // Overhang detection parameters
    double overhang_angle_threshold = 45.0;      // degrees - angle needing support
    double bridge_angle_threshold = 30.0;        // degrees - angle for bridge detection
    double min_supported_area = 1.0;             // mm² - minimum area to support
    double max_bridge_length = 10.0;             // mm - maximum unsupported bridge span
    double critical_overhang_angle = 60.0;       // degrees - angle requiring immediate support

    // Support structure parameters
    double support_density = 15.0;               // % - overall support density
    double support_z_gap = 0.2;                  // mm - vertical gap from model
    double support_xy_gap = 0.6;                 // mm - horizontal gap from model
    double support_interface_height = 0.6;      // mm - interface layer height
    double support_top_distance = 0.6;          // mm - distance to top of model
    double support_bottom_distance = 0.6;       // mm - distance from build plate

    // Support pattern types
    enum class SupportPattern {
        GRID = 0,               // Traditional rectangular grid
        LINES = 1,              // Parallel lines
        ZIGZAG = 2,             // Zigzag pattern
        TREE = 3,               // Tree-like organic supports
        CONCENTRIC = 4,         // Concentric circles
        CROSS_HATCH = 5,         // Cross-hatch pattern
        VORONOI = 6,            // Voronoi-based organic
        ADAPTIVE = 7,           // Geometry-adaptive pattern
        HYBRID = 8              // Multiple patterns combined
    } pattern = SupportPattern::TREE;

    // Tree support advanced parameters
    double tree_tip_diameter = 0.4;             // mm - diameter at contact points
    double tree_branch_diameter = 1.2;          // mm - branch diameter
    double tree_trunk_diameter = 3.0;           // mm - main trunk diameter
    double tree_branch_angle = 45.0;            // degrees - maximum branch angle
    double tree_growth_rate = 0.8;               // ratio - diameter growth rate
    int tree_max_recursion_depth = 8;           // levels - maximum branching depth
    double tree_collision_offset = 1.0;         // mm - offset from model for collision avoidance

    // Interface layer parameters
    int interface_layer_count = 3;               // layers - interface material layers
    double interface_pattern_spacing = 0.8;      // mm - interface pattern spacing
    enum class InterfacePattern {
        RECTANGULAR = 0,   // Rectangular grid interface
        CONCENTRIC = 1,    // Concentric circles interface
        LINES = 2,         // Parallel lines interface
        CUSTOM = 3         // Custom interface pattern
    } interface_pattern = InterfacePattern::RECTANGULAR;

    // Contact point optimization
    bool minimize_contact_points = true;          // Reduce surface scarring
    bool avoid_visible_surfaces = true;          // Smart placement on hidden surfaces
    bool align_with_surface_normals = true;     // Perpendicular contact for strength
    double contact_point_diameter = 0.3;        // mm - contact point size
    double contact_point_spacing = 2.0;         // mm - minimum spacing between contacts
    double contact_angle_threshold = 75.0;      // degrees - maximum contact angle

    // Material and removal optimization
    bool enable_easy_removal = true;             // Optimize for easy support removal
    bool use_soluble_materials = false;         // Assume soluble support material
    double removal_force_threshold = 5.0;       // N - maximum force for easy removal
    double breakaway_thickness = 0.8;           // mm - thickness for breakaway supports

    // Performance settings
    bool use_gpu_acceleration = false;          // GPU acceleration for complex calculations
    bool use_parallel_processing = true;        // Multi-threaded generation
    int max_threads = 4;                         // Maximum threads for parallel processing
    bool cache_support_calculations = true;      // Cache support structure calculations

    // Quality and safety
    double safety_margin = 1.2;                 // ratio - safety factor for support strength
    bool enforce_minimum_support = true;         // Ensure minimum support for critical areas
    bool validate_support_integrity = true;      // Check support structure validity

    IndustrialSupportConfig() = default;
};

/**
 * @brief Enhanced support structure element with advanced properties
 */
struct IndustrialSupportElement {
    enum class Type {
        CONTACT_POINT,      // Point touching the model
        BRANCH,             // Support beam/branch
        TRUNK,              // Main vertical support
        INTERFACE,          // Interface layer between support and model
        ANCHOR,             // Base anchor to build plate
        JOINT,              // Branch joint/node
        CROSS_BRACE         // Cross-bracing for stability
    };

    Type type;
    geometry::Point3D start_point;
    geometry::Point3D end_point;
    double start_diameter;
    double end_diameter;                        // Tapered supports
    int layer_start;
    int layer_end;

    // Advanced contact information
    size_t supported_triangle_index = SIZE_MAX;  // Triangle being supported
    geometry::Point3D contact_normal;            // Normal at contact point
    double contact_area = 0.0;                   // Area of contact
    bool is_visible_surface = false;             // Contact on visible surface
    double contact_angle = 0.0;                  // Angle from surface normal

    // Structural properties
    double structural_importance = 1.0;          // Importance score (0.0-1.0)
    bool is_critical_support = false;             // Critical for print success
    double removal_difficulty = 0.5;             // Estimated removal difficulty (0.0-1.0)

    // Tree support specific
    int branch_level = 0;                         // Hierarchy level (0=contact)
    std::vector<size_t> child_branches;          // Connected child branches
    size_t parent_branch = SIZE_MAX;             // Parent branch index

    IndustrialSupportElement() : start_diameter(0.0), end_diameter(0.0),
                               layer_start(0), layer_end(0), structural_importance(1.0),
                               is_critical_support(false), removal_difficulty(0.5),
                               branch_level(0) {}
};

/**
 * @brief Enhanced overhang region with detailed analysis
 */
struct IndustrialOverhangRegion {
    std::vector<size_t> triangle_indices;         // Triangles needing support
    geometry::BoundingBox bounding_box;           // Region bounds
    geometry::Point3D centroid;                   // Center of overhang
    double area = 0.0;                           // Total overhang area
    double max_angle = 0.0;                      // Most severe overhang angle
    double avg_angle = 0.0;                      // Average overhang angle

    // Enhanced analysis
    bool is_bridging = false;                    // Unsupported bridge
    bool is_critical = false;                    // Critical for print success
    bool is_enclosed = false;                    // Enclosed overhang (harder to access)
    double accessibility_score = 1.0;            // Accessibility for support placement (0.0-1.0)
    double structural_stress = 0.0;               // Estimated stress on this region

    // Geometry analysis
    std::vector<geometry::Point3D> boundary_points; // Boundary of overhang region
    std::vector<double> curvature_values;        // Surface curvature at boundary
    double minimum_radius = 0.0;                 // Minimum radius of curvature

    IndustrialOverhangRegion() : max_angle(0.0), avg_angle(0.0), is_bridging(false),
                                is_critical(false), is_enclosed(false),
                                accessibility_score(1.0), structural_stress(0.0),
                                minimum_radius(0.0) {}
};

/**
 * @brief Industrial-grade support structure generation result
 */
struct IndustrialSupportStructure {
    std::vector<IndustrialSupportElement> elements;
    std::vector<IndustrialOverhangRegion> supported_regions;

    // Comprehensive statistics
    double total_volume = 0.0;                   // mm³ of support material
    double total_contact_area = 0.0;             // mm² of model contact
    int num_contact_points = 0;                  // Number of contact points
    int num_visible_contacts = 0;                // Contacts on visible surfaces
    int num_critical_supports = 0;               // Critical support elements

    // Quality metrics
    double structural_integrity_score = 0.0;      // Overall structural integrity (0.0-1.0)
    double removal_ease_score = 0.0;             // Ease of removal score (0.0-1.0)
    double material_efficiency_score = 0.0;       // Material usage efficiency (0.0-1.0)
    double generation_time_ms = 0.0;             // Support generation time

    // Per-layer support data
    std::vector<std::vector<geometry::LineSegment2D>> layer_supports;
    std::vector<std::vector<geometry::LineSegment2D>> layer_interfaces;

    IndustrialSupportStructure() : total_volume(0.0), total_contact_area(0.0),
                                 num_contact_points(0), num_visible_contacts(0),
                                 num_critical_supports(0), structural_integrity_score(0.0),
                                 removal_ease_score(0.0), material_efficiency_score(0.0),
                                 generation_time_ms(0.0) {}
};

/**
 * @brief Industrial-grade support structure generator
 *
 * This class implements advanced support generation algorithms that produce
 * professional-quality support structures with optimal material usage and
 * ease of removal.
 */
class IndustrialSupportGenerator {
public:
    explicit IndustrialSupportGenerator(const IndustrialSupportConfig& config = IndustrialSupportConfig());
    ~IndustrialSupportGenerator();

    // Main generation methods
    IndustrialSupportStructure generate_supports(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    IndustrialSupportStructure generate_adaptive_supports(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights,
        const std::vector<geometry::Point3D>& critical_points
    );

    // Advanced overhang detection
    std::vector<IndustrialOverhangRegion> detect_overhangs(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    std::vector<geometry::Point3D> detect_bridge_points(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    // Enhanced tree support generation
    std::vector<IndustrialSupportElement> generate_advanced_tree_support(
        const IndustrialOverhangRegion& region,
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    std::vector<IndustrialSupportElement> generate_organic_tree_support(
        const std::vector<geometry::Point3D>& contact_points,
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    // Interface layer generation
    std::vector<geometry::LineSegment2D> generate_interface_layers(
        const IndustrialOverhangRegion& region,
        double layer_z,
        const IndustrialSupportConfig& config
    );

    std::vector<geometry::LineSegment2D> generate_easy_removal_patterns(
        const IndustrialOverhangRegion& region,
        double layer_z,
        const IndustrialSupportConfig& config
    );

    // Multi-pattern support generation
    std::vector<geometry::LineSegment2D> generate_pattern_support(
        const IndustrialOverhangRegion& region,
        double layer_z,
        IndustrialSupportConfig::SupportPattern pattern
    );

    // Advanced contact point optimization
    std::vector<geometry::Point3D> optimize_contact_points(
        const IndustrialOverhangRegion& region,
        const geometry::Mesh& mesh,
        int max_points = 20
    );

    geometry::Point3D find_optimal_contact_point(
        const geometry::Triangle& triangle,
        const std::vector<geometry::Point3D>& candidates,
        const IndustrialSupportConfig& config
    );

    // Quality analysis and validation
    double calculate_structural_integrity(const IndustrialSupportStructure& support);
    double calculate_removal_ease(const IndustrialSupportStructure& support);
    bool validate_support_structure(const IndustrialSupportStructure& support);
    std::vector<std::string> get_support_warnings(const IndustrialSupportStructure& support);

    // Configuration and utility methods
    void set_config(const IndustrialSupportConfig& config);
    const IndustrialSupportConfig& get_config() const;
    void set_progress_callback(std::function<void(double)> callback);

    // Statistics and debugging
    void print_generation_report(const IndustrialSupportStructure& support) const;
    std::string get_algorithm_stats() const;
    void enable_debug_mode(bool enable);

private:
    // Core support generation algorithms
    std::vector<IndustrialSupportElement> create_support_branch(
        const geometry::Point3D& start_point,
        const geometry::Point3D& target_point,
        double start_diameter,
        double end_diameter,
        int branch_level
    );

    std::vector<IndustrialSupportElement> generate_tree_branches_recursive(
        const geometry::Point3D& current_point,
        const geometry::Point3D& target_point,
        double current_diameter,
        int current_level,
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );

    // Overhang detection algorithms
    bool is_overhang_triangle(const geometry::Triangle& triangle, double threshold_angle) const;
    bool is_bridge_triangle(const geometry::Triangle& triangle, double bridge_threshold) const;
    double calculate_triangle_overhang_angle(const geometry::Triangle& triangle) const;
    double calculate_accessibility_score(const geometry::Point3D& point, const geometry::Mesh& mesh) const;

    // Collision detection and avoidance
    bool check_collision(
        const geometry::Point3D& start,
        const geometry::Point3D& end,
        double diameter,
        const geometry::Mesh& mesh
    );

    geometry::Point3D find_collision_free_path(
        const geometry::Point3D& start,
        const geometry::Point3D& target,
        double diameter,
        const geometry::Mesh& mesh
    );

    // Pattern generation algorithms
    std::vector<geometry::LineSegment2D> generate_grid_pattern(
        const geometry::Polygons& bounds,
        double spacing,
        double angle = 0.0
    );

    std::vector<geometry::LineSegment2D> generate_concentric_pattern(
        const geometry::Polygons& bounds,
        double spacing
    );

    std::vector<geometry::LineSegment2D> generate_voronoi_pattern(
        const geometry::Polygons& bounds,
        int num_sites
    );

    std::vector<geometry::LineSegment2D> generate_cross_hatch_pattern(
        const geometry::Polygons& bounds,
        double spacing,
        double angle_offset = 45.0
    );

    // Interface and easy removal patterns
    std::vector<geometry::LineSegment2D> generate_breakaway_interface(
        const geometry::Polygons& bounds,
        double thickness
    );

    std::vector<geometry::LineSegment2D> generate_soluble_interface(
        const geometry::Polygons& bounds,
        double spacing
    );

    // Utility methods
    double calculate_optimal_diameter(double height, double base_diameter) const;
    geometry::Point3D project_point_to_build_plate(const geometry::Point3D& point) const;
    std::vector<double> calculate_support_heights(const std::vector<double>& layer_heights) const;

    // Clipping and boundary operations
#ifdef HAVE_CLIPPER2
    geometry::Polygons clip_support_to_boundaries(
        const std::vector<geometry::LineSegment2D>& segments,
        const geometry::Polygons& boundaries
    );
#endif

    // Progress and threading
    void update_progress(double progress);
    void process_regions_parallel(
        const std::vector<IndustrialOverhangRegion>& regions,
        std::vector<std::vector<IndustrialSupportElement>>& results
    );

    // Member variables
    IndustrialSupportConfig config_;
    std::function<void(double)> progress_callback_;
    bool debug_mode_;

    // Performance tracking
    mutable struct {
        size_t supports_generated = 0;
        size_t contact_points_optimized = 0;
        size_t collisions_avoided = 0;
        size_t interfaces_generated = 0;
        double total_generation_time = 0.0;
        double overhang_detection_time = 0.0;
        double tree_generation_time = 0.0;
        double optimization_time = 0.0;
    } stats_;

    // Spatial indexing for fast queries
    std::unique_ptr<class SupportSpatialIndex> spatial_index_;
};

// Factory functions for common configurations
IndustrialSupportConfig create_lightweight_support_config();
IndustrialSupportConfig create_strength_support_config();
IndustrialSupportConfig create_balanced_support_config();
IndustrialSupportConfig create_easy_removal_support_config();
IndustrialSupportConfig create_industrial_support_config();

// Advanced utility functions
double calculate_support_failure_probability(const IndustrialSupportStructure& support);
std::vector<geometry::Point3D> find_critical_support_points(const geometry::Mesh& mesh);
bool validate_support_contact_points(const std::vector<geometry::Point3D>& points, const geometry::Mesh& mesh);
double estimate_support_print_time(const IndustrialSupportStructure& support, double print_speed);

} // namespace algorithms
} // namespace turbo_snail

#endif // INDUSTRIAL_SUPPORT_GENERATOR_HPP