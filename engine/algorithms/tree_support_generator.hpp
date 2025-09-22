/**
 * @file tree_support_generator.hpp
 * @brief Industrial-grade tree support generation with organic branching structures
 *
 * This module implements sophisticated tree support algorithms featuring:
 * - Organic branching patterns that mimic natural tree growth
 * - Variable branch thickness based on load requirements
 * - Easy removal mechanisms with controlled contact points
 * - Integration with existing support detection systems
 * - Material usage optimization
 * - Multi-angle support generation
 */

#ifndef TREE_SUPPORT_GENERATOR_HPP
#define TREE_SUPPORT_GENERATOR_HPP

#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <queue>
#include <random>

#ifdef HAVE_CLIPPER2
#include <clipper2/clipper.h>
#endif

namespace turbo_snail {
namespace algorithms {

/**
 * @brief Tree support growth strategies
 */
enum class GrowthStrategy {
    ORGANIC = 0,        // Natural tree-like growth patterns
    RADIAL = 1,         // Radial branching from central trunk
    LAYER_BY_LAYER = 2, // Layer-by-layer upward growth
    HYBRID = 3,         // Hybrid approach combining multiple strategies
    MINIMAL = 4,        // Minimal support with optimized branching
    MAXIMAL = 5         // Maximum support with extensive branching
};

/**
 * @brief Branch type classifications
 */
enum class BranchType {
    TRUNK = 0,          // Main trunk support
    PRIMARY = 1,        // Primary branches
    SECONDARY = 2,      // Secondary branches
    TERTIARY = 3,       // Tertiary branches
    CONTACT = 4,        // Contact points with model
    ROOT = 5            // Base/root connections
};

/**
 * @brief Tree support node structure
 */
struct SupportNode {
    geometry::Point3D position;
    geometry::Point3D direction;
    double radius;
    BranchType type;
    int parent_index;
    std::vector<int> child_indices;
    double load_requirement;
    double removal_difficulty;

    // Growth parameters
    double growth_rate;
    double branching_angle;
    double curvature;

    // Connectivity
    std::vector<int> connected_layers;
    bool is_anchored;

    SupportNode() : radius(0.0), type(BranchType::TRUNK), parent_index(-1),
                   load_requirement(0.0), removal_difficulty(0.0), growth_rate(1.0),
                   branching_angle(45.0), curvature(0.0), is_anchored(false) {}
};

/**
 * @brief Tree support branch structure
 */
struct SupportBranch {
    std::vector<SupportNode> nodes;
    BranchType type;
    double total_length;
    double material_volume;
    double structural_strength;
    double removal_ease;

    SupportBranch() : type(BranchType::PRIMARY), total_length(0.0),
                     material_volume(0.0), structural_strength(0.0), removal_ease(0.0) {}
};

/**
 * @brief Contact point configuration
 */
struct ContactPoint {
    geometry::Point3D position;
    geometry::Point3D normal;
    double contact_area;
    double required_support_force;
    double max_overhang_angle;
    bool needs_dense_support;

    ContactPoint() : contact_area(0.0), required_support_force(0.0),
                    max_overhang_angle(45.0), needs_dense_support(false) {}
};

/**
 * @brief Tree support generation configuration
 */
struct TreeSupportConfig {
    // Basic configuration
    double base_radius = 3.0;              // Base trunk radius (mm)
    double tip_radius = 0.4;               // Tip radius at contact points (mm)
    double layer_height = 0.2;             // Layer height for support generation (mm)
    double nozzle_diameter = 0.4;         // Nozzle diameter (mm)

    // Growth parameters
    GrowthStrategy growth_strategy = GrowthStrategy::ORGANIC;
    double branching_factor = 0.7;         // Branching probability factor
    double max_branching_angle = 60.0;    // Maximum branching angle (degrees)
    double min_branch_length = 5.0;       // Minimum branch length (mm)
    double max_branch_length = 50.0;      // Maximum branch length (mm)

    // Material optimization
    bool enable_material_optimization = true;
    double material_saving_factor = 0.3;   // Material reduction factor (0.0-1.0)
    double structural_safety_factor = 2.0; // Safety factor for structural calculations
    bool enable_hollow_branches = true;    // Generate hollow branches for material saving
    double wall_thickness = 1.2;          // Wall thickness for hollow branches (mm)

    // Removal optimization
    bool optimize_for_removal = true;
    double min_contact_area = 0.5;        // Minimum contact area (mm²)
    double max_removal_force = 5.0;        // Maximum removal force (N)
    double contact_pattern_size = 2.0;    // Contact pattern size (mm)
    bool enable_breakaway_patterns = true; // Create breakaway patterns at contact points

    // Advanced parameters
    bool enable_variable_density = true;   // Variable support density based on need
    double density_gradient_factor = 0.8;  // Density gradient from base to tip
    bool enable_curved_branches = true;    // Generate curved organic branches
    double max_curvature = 0.1;           // Maximum branch curvature (1/mm)
    bool enable_adaptive_branching = true; // Adaptive branching based on model geometry

    // Performance settings
    bool use_gpu_acceleration = false;     // GPU acceleration for complex calculations
    bool use_parallel_processing = true;   // Multi-threaded generation
    int max_threads = 4;                   // Maximum threads for parallel processing
    bool enable_caching = true;            // Cache support calculations

    // Quality settings
    double resolution_multiplier = 1.0;     // Support resolution (0.5-2.0)
    bool smooth_branch_joints = true;      // Smooth branch connections
    double joint_smoothing_radius = 0.5;  // Joint smoothing radius (mm)
    bool enforce_manifold_geometry = true; // Ensure watertight support geometry

    TreeSupportConfig() = default;
};

/**
 * @brief Tree support generation result
 */
struct TreeSupportResult {
    std::vector<SupportBranch> branches;
    std::vector<ContactPoint> contact_points;
    geometry::Layers support_layers;

    // Statistics
    double total_material_usage = 0.0;
    double total_support_volume = 0.0;
    int total_branches = 0;
    int total_contact_points = 0;
    double generation_time_ms = 0.0;

    // Quality metrics
    double structural_efficiency = 0.0;   // Load capacity vs material usage
    double removal_ease_score = 0.0;      // Ease of removal (0.0-1.0)
    double contact_coverage = 0.0;        // Coverage of required support points
    double material_efficiency = 0.0;     // Material usage efficiency

    TreeSupportResult() : total_material_usage(0.0), total_support_volume(0.0),
                         total_branches(0), total_contact_points(0), generation_time_ms(0.0),
                         structural_efficiency(0.0), removal_ease_score(0.0),
                         contact_coverage(0.0), material_efficiency(0.0) {}
};

/**
 * @brief Industrial-grade tree support generator
 *
 * This class implements sophisticated tree support generation algorithms that
 * create organic, efficient support structures optimized for both structural
 * integrity and easy removal.
 */
class TreeSupportGenerator {
public:
    explicit TreeSupportGenerator(const TreeSupportConfig& config = TreeSupportConfig());
    ~TreeSupportGenerator();

    // Main generation methods
    TreeSupportResult generate_tree_supports(
        const geometry::TriangleMesh& model,
        const geometry::Layers& sliced_layers
    );

    TreeSupportResult generate_adaptive_tree_supports(
        const geometry::TriangleMesh& model,
        const geometry::Layers& sliced_layers,
        const std::vector<ContactPoint>& predefined_contacts
    );

    // Analysis and detection methods
    std::vector<ContactPoint> detect_support_requirements(
        const geometry::TriangleMesh& model,
        const geometry::Layers& sliced_layers
    );

    std::vector<geometry::Point3D> find_optimal_anchoring_points(
        const geometry::TriangleMesh& model,
        const std::vector<ContactPoint>& contact_points
    );

    // Branch generation methods
    SupportBranch generate_organic_branch(
        const geometry::Point3D& start,
        const geometry::Point3D& target,
        const ContactPoint& contact,
        BranchType type
    );

    std::vector<SupportBranch> generate_radial_branches(
        const geometry::Point3D& base,
        const std::vector<ContactPoint>& contacts
    );

    SupportBranch generate_layer_by_layer_support(
        const ContactPoint& contact,
        double start_height,
        double bed_height
    );

    // Optimization methods
    TreeSupportResult optimize_support_structure(
        const TreeSupportResult& initial_result,
        const geometry::TriangleMesh& model
    );

    std::vector<SupportBranch> prune_unnecessary_branches(
        const std::vector<SupportBranch>& branches,
        const geometry::TriangleMesh& model
    );

    std::vector<SupportBranch> optimize_branch_thickness(
        const std::vector<SupportBranch>& branches,
        double material_saving_factor
    );

    // Contact point optimization
    std::vector<ContactPoint> optimize_contact_points(
        const std::vector<ContactPoint>& contact_points,
        const geometry::TriangleMesh& model
    );

    std::vector<geometry::Point2D> generate_contact_patterns(
        const ContactPoint& contact,
        double pattern_size
    );

    // Layer generation
    geometry::Layers generate_support_layers(
        const std::vector<SupportBranch>& branches,
        double layer_height
    );

    geometry::Polygons generate_layer_support_areas(
        const std::vector<SupportBranch>& branches,
        double layer_height
    );

    // Quality analysis
    double calculate_structural_efficiency(const TreeSupportResult& result);
    double calculate_removal_ease(const TreeSupportResult& result);
    double calculate_contact_coverage(
        const std::vector<ContactPoint>& contacts,
        const std::vector<ContactPoint>& supported_contacts
    );

    bool validate_support_integrity(const TreeSupportResult& result);
    bool check_collision_avoidance(const TreeSupportResult& result, const geometry::TriangleMesh& model);

    // Configuration and utility methods
    void set_config(const TreeSupportConfig& config);
    const TreeSupportConfig& get_config() const;
    void set_progress_callback(std::function<void(double)> callback);

    // Statistics and debugging
    void print_generation_report(const TreeSupportResult& result) const;
    std::string get_algorithm_stats() const;
    void enable_debug_mode(bool enable);

private:
    // Core growth algorithms
    std::vector<SupportNode> grow_organic_tree(
        const geometry::Point3D& base,
        const std::vector<ContactPoint>& contacts
    );

    std::vector<SupportNode> grow_radial_tree(
        const geometry::Point3D& base,
        const std::vector<ContactPoint>& contacts
    );

    std::vector<SupportNode> grow_layer_by_layer_tree(
        const geometry::Point3D& base,
        const std::vector<ContactPoint>& contacts
    );

    // Branch growth algorithms
    SupportNode grow_branch_segment(
        const SupportNode& parent,
        const geometry::Point3D& target_direction,
        double segment_length,
        BranchType type
    );

    std::vector<SupportNode> create_branching_nodes(
        const SupportNode& parent,
        const std::vector<ContactPoint>& nearby_contacts,
        double branching_probability
    );

    // Load and structural analysis
    double calculate_load_requirement(
        const ContactPoint& contact,
        const geometry::TriangleMesh& model
    );

    double calculate_optimal_radius(
        const SupportNode& node,
        double load_requirement,
        double height_from_base
    );

    bool is_branch_structurally_sound(
        const SupportBranch& branch,
        const ContactPoint& contact
    );

    // Collision detection and avoidance
    bool check_branch_collision(
        const SupportBranch& branch,
        const geometry::TriangleMesh& model
    );

    std::vector<geometry::Point3D> find_collision_free_path(
        const geometry::Point3D& start,
        const geometry::Point3D& target,
        const geometry::TriangleMesh& model
    );

    // Overhang detection
    std::vector<ContactPoint> detect_overhangs(
        const geometry::TriangleMesh& model,
        const geometry::Layers& sliced_layers
    );

    bool is_point_overhanging(
        const geometry::Point3D& point,
        const geometry::TriangleMesh& model,
        double max_angle
    );

    // Contact point management
    std::vector<ContactPoint> cluster_contact_points(
        const std::vector<ContactPoint>& contacts,
        double clustering_distance
    );

    ContactPoint find_best_contact_for_branch(
        const std::vector<ContactPoint>& contacts,
        const geometry::Point3D& branch_tip
    );

    // Geometry processing
    geometry::Point3D calculate_growth_direction(
        const SupportNode& current,
        const geometry::Point3D& target,
        double curvature_factor
    );

    double calculate_branching_angle(
        const SupportNode& parent,
        const ContactPoint& target_contact
    );

    // Hollow branch generation
    geometry::Polygons generate_hollow_branch_cross_section(
        const SupportNode& node,
        double wall_thickness
    );

    // Breakaway pattern generation
    geometry::Polygons generate_breakaway_pattern(
        const ContactPoint& contact,
        double pattern_size
    );

    // Performance optimization
    void initialize_acceleration_structures();
    void cleanup_acceleration_structures();

    void process_supports_parallel(
        const std::vector<ContactPoint>& contact_sets,
        std::vector<SupportBranch>& results
    );

    // Progress and threading
    void update_progress(double progress);
    void process_growth_algorithm_parallel(
        const std::vector<geometry::Point3D>& base_points,
        std::vector<std::vector<SupportNode>>& results
    );

    // Member variables
    TreeSupportConfig config_;
    std::function<void(double)> progress_callback_;
    bool debug_mode_;

    // Performance tracking
    mutable struct {
        size_t branches_generated = 0;
        size_t contact_points_created = 0;
        size_t collision_checks = 0;
        size_t optimization_passes = 0;
        double total_generation_time = 0.0;
        double growth_time = 0.0;
        double optimization_time = 0.0;
        double collision_check_time = 0.0;
    } stats_;

    // Cache for repeated calculations
    std::unordered_map<std::string, std::vector<SupportNode>> growth_cache_;
    std::vector<geometry::Point3D> previous_anchoring_points_;

    // Spatial acceleration structures
    void* spatial_accelerator_ = nullptr;
    bool accelerator_initialized_ = false;

    // Random number generation for organic growth
    std::mt19937 random_generator_;
    std::uniform_real_distribution<double> distribution_;
};

// Factory functions for common configurations
TreeSupportConfig create_minimal_support_config();
TreeSupportConfig create_balanced_support_config();
TreeSupportConfig create_maximal_support_config();
TreeSupportConfig create_easy_removal_config();
TreeSupportConfig create_structural_support_config();

// Utility functions
double calculate_optimal_support_density(const geometry::TriangleMesh& model);
std::vector<geometry::Point3D> find_bed_anchoring_points(const geometry::TriangleMesh& model);
double estimate_support_removal_force(const SupportBranch& branch);
bool validate_support_configuration(const TreeSupportConfig& config);

} // namespace algorithms
} // namespace turbo_snail

#endif // TREE_SUPPORT_GENERATOR_HPP