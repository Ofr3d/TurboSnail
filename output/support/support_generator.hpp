/**
 * @file support_generator.hpp
 * @brief Advanced support structure generation system
 *
 * Implements intelligent support generation with multiple pattern types,
 * automatic interface generation, and optimization for easy removal.
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include "../core/geometry/geometry_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/gcode/print_config.hpp"

namespace turbo_snail {
namespace support {

/**
 * @brief Support generation configuration
 */
struct SupportGenerationConfig {
    // Basic settings
    bool enable_support = true;
    double support_overhang_angle = 45.0;           // Overhang angle threshold (degrees)
    double support_density = 0.15;                  // Support density (0.0-1.0)
    std::string support_pattern = "rectilinear";    // Pattern type

    // Support placement
    bool support_build_plate_only = false;          // Only support from build plate
    bool support_enforce_layers = 0;               // Manual support enforcement layers
    double support_xy_distance = 0.7;              // XY distance from model (mm)
    double support_z_distance = 0.2;               // Z distance from model (mm)

    // Interface settings
    bool enable_support_interface = true;           // Enable support interface
    int support_interface_layers = 2;              // Interface layer count
    double support_interface_density = 0.8;        // Interface density
    std::string support_interface_pattern = "rectilinear"; // Interface pattern
    double support_interface_spacing = 0.0;        // Interface spacing (auto if 0)

    // Tree support specific
    bool enable_tree_support = false;              // Enable tree support
    double tree_support_branch_angle = 40.0;       // Tree branch angle (degrees)
    double tree_support_branch_diameter = 2.0;     // Tree branch diameter (mm)
    double tree_support_branch_distance = 1.0;    // Tree branch spacing (mm)
    bool tree_support_adaptive_layers = true;      // Adaptive layer heights

    // Advanced settings
    bool enable_support_removal_optimization = true; // Optimize for easy removal
    bool enable_support_raft = false;              // Use raft for support base
    double support_raft_contact_distance = 0.2;   // Raft contact distance (mm)
    bool enable_gradual_infill = false;            // Gradual support infill density
    double gradual_infill_step = 0.1;              // Gradual infill step per layer
    bool enable_dont_support_bridges = true;       // Don't support bridges
    bool enable_thick_bridges = false;             // Enable thick bridges for support

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

/**
 * @brief Support structure types
 */
enum class SupportType {
    NONE,           // No support
    STANDARD,       // Standard grid/line supports
    TREE,           // Tree supports
    ORGANIC,        // Organic supports
    HYBRID,         // Hybrid standard + tree
    CUSTOM          // Custom support pattern
};

/**
 * @brief Support interface configuration
 */
struct SupportInterfaceConfig {
    bool enabled = true;
    int layer_count = 2;
    double density = 0.8;
    double thickness = 0.2;
    std::string pattern = "rectilinear";
    bool enable_top_interface = true;
    bool enable_bottom_interface = false;
};

/**
 * @brief Support structure data
 */
struct SupportStructure {
    SupportType type;
    std::vector<geometry::Polygons> support_layers;
    std::vector<geometry::Polygons> interface_layers;
    std::vector<geometry::Polygons> raft_layers;

    // Support metadata
    double total_volume = 0.0;
    double estimated_removal_time = 0.0;      // Estimated removal time (minutes)
    double material_usage = 0.0;              // Material usage (mm)
    int layer_count = 0;
    double max_height = 0.0;

    // Quality metrics
    double stability_score = 0.0;              // 0.0-1.0 stability score
    double removal_difficulty = 0.0;           // 0.0-1.0 difficulty score
    double material_efficiency = 0.0;          // 0.0-1.0 efficiency score

    SupportStructure() : type(SupportType::NONE) {}
};

/**
 * @brief Advanced support structure generator
 *
 * This system provides:
 * - Multiple support pattern types (standard, tree, organic, hybrid)
 * - Intelligent interface generation
 * - Automatic overhang detection
 * - Easy-removal optimization
 * - Material-efficient generation
 */
class SupportGenerator {
public:
    explicit SupportGenerator(const SupportGenerationConfig& config = SupportGenerationConfig());
    ~SupportGenerator();

    /**
     * @brief Generate support structures for model
     * @param model_layers Model layer polygons
     * @param layer_heights Layer Z heights
     * @param model_mesh Original model mesh for analysis
     * @return Generated support structure
     */
    SupportStructure generate_supports(
        const std::vector<geometry::Polygons>& model_layers,
        const std::vector<double>& layer_heights,
        const geometry::Mesh& model_mesh);

    /**
     * @brief Generate tree supports specifically
     */
    SupportStructure generate_tree_supports(
        const std::vector<geometry::Polygons>& model_layers,
        const std::vector<double>& layer_heights,
        const geometry::Mesh& model_mesh);

    /**
     * @brief Generate organic supports
     */
    SupportStructure generate_organic_supports(
        const std::vector<geometry::Polygons>& model_layers,
        const std::vector<double>& layer_heights,
        const geometry::Mesh& model_mesh);

    /**
     * @brief Generate support interfaces
     */
    std::vector<geometry::Polygons> generate_support_interfaces(
        const std::vector<geometry::Polygons>& support_layers,
        const std::vector<geometry::Polygons>& model_layers,
        const SupportInterfaceConfig& interface_config);

    /**
     * @brief Analyze overhangs and generate support points
     */
    std::vector<geometry::Point3D> analyze_overhangs(
        const std::vector<geometry::Polygons>& model_layers,
        const std::vector<double>& layer_heights);

    /**
     * @brief Optimize supports for easy removal
     */
    SupportStructure optimize_for_removal(const SupportStructure& supports);

    /**
     * @brief Optimize supports for material efficiency
     */
    SupportStructure optimize_for_efficiency(const SupportStructure& supports);

    /**
     * @brief Generate support G-code commands
     */
    std::string generate_support_gcode(
        const SupportStructure& supports,
        const std::vector<double>& layer_heights,
        const config::PrintConfig& print_config);

    /**
     * @brief Generate support removal instructions
     */
    std::string generate_removal_instructions(const SupportStructure& supports);

    /**
     * @brief Set progress callback
     */
    void set_progress_callback(std::function<void(double, const std::string&)> callback);

    /**
     * @brief Enable/disable specific support types
     */
    void enable_tree_support(bool enable);
    void enable_organic_support(bool enable);
    void enable_interface_optimization(bool enable);

    /**
     * @brief Get support analysis
     */
    std::map<std::string, double> get_support_analysis() const;

    /**
     * @brief Get material usage estimate
     */
    double estimate_material_usage(const SupportStructure& supports) const;

private:
    SupportGenerationConfig config_;
    std::function<void(double, const std::string&)> progress_callback_;

    // Core support generation algorithms
    std::vector<geometry::Polygons> generate_standard_supports(
        const std::vector<geometry::Polygons>& model_layers,
        const std::vector<double>& layer_heights);

    std::vector<geometry::Point3D> generate_tree_support_points(
        const std::vector<geometry::Point3D>& support_points,
        const std::vector<double>& layer_heights);

    std::vector<geometry::Polygons> generate_organic_support_paths(
        const std::vector<geometry::Point3D>& support_points,
        const std::vector<double>& layer_heights);

    // Support pattern generation
    std::vector<geometry::Polygons> generate_rectilinear_pattern(
        const geometry::Polygons& bounds,
        double spacing,
        double angle = 0.0);

    std::vector<geometry::Polygons> generate_honeycomb_pattern(
        const geometry::Polygons& bounds,
        double spacing);

    std::vector<geometry::Polygons> generate_gyroid_pattern(
        const geometry::Polygons& bounds,
        double spacing);

    std::vector<geometry::Polygons> generate_concentric_pattern(
        const geometry::Polygons& bounds,
        double spacing);

    // Analysis algorithms
    std::vector<bool> detect_overhangs(
        const std::vector<geometry::Polygons>& model_layers,
        const std::vector<double>& layer_heights);

    std::vector<geometry::Point3D> find_critical_support_points(
        const std::vector<bool>& overhangs,
        const std::vector<geometry::Polygons>& model_layers);

    double calculate_support_needed(const geometry::Polygons& current_layer,
                                   const geometry::Polygons& layer_below);

    // Optimization algorithms
    SupportStructure apply_removal_optimizations(const SupportStructure& supports);
    SupportStructure apply_efficiency_optimizations(const SupportStructure& supports);
    std::vector<geometry::Polygons> optimize_support_topology(
        const std::vector<geometry::Polygons>& support_areas);

    // Interface generation
    std::vector<geometry::Polygons> generate_top_interface(
        const std::vector<geometry::Polygons>& support_tops,
        const std::vector<geometry::Polygons>& model_bottoms);

    std::vector<geometry::Polygons> generate_bottom_interface(
        const std::vector<geometry::Polygons>& support_bottoms,
        const std::vector<geometry::Polygons>& model_tops);

    // Quality assessment
    double calculate_stability_score(const SupportStructure& supports);
    double calculate_removal_difficulty(const SupportStructure& supports);
    double calculate_material_efficiency(const SupportStructure& supports);

    // Utility methods
    void update_progress(double progress, const std::string& message);
    std::vector<geometry::Polygons> offset_polygons(
        const geometry::Polygons& polygons,
        double distance);
    std::vector<geometry::Polygons> clip_polygons(
        const geometry::Polygons& polygons,
        const geometry::Polygons& clipping_bounds);
    double calculate_area(const geometry::Polygons& polygons);
};

/**
 * @brief Support visualization and analysis
 */
class SupportAnalyzer {
public:
    /**
     * @brief Analyze support requirements for model
     */
    struct SupportRequirements {
        double total_support_volume = 0.0;
        double support_percentage = 0.0;          // Support volume vs model volume
        std::vector<int> layers_needing_support; // Layer indices requiring support
        double max_overhang_angle = 0.0;           // Maximum overhang angle
        double average_overhang_angle = 0.0;       // Average overhang angle
        bool critical_supports_needed = false;      // Critical supports required
    };

    /**
     * @brief Analyze model support requirements
     */
    static SupportRequirements analyze_support_requirements(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights);

    /**
     * @brief Generate support quality report
     */
    static std::string generate_quality_report(const SupportStructure& supports);

    /**
     * @brief Visualize support structure (returns SVG data)
     */
    static std::string generate_support_visualization(
        const SupportStructure& supports,
        const std::vector<geometry::Polygons>& model_layers,
        size_t layer_index);
};

/**
 * @brief Support pattern database
 */
class SupportPatternDatabase {
public:
    static SupportPatternDatabase& instance();

    /**
     * @brief Get all available support patterns
     */
    std::vector<std::string> get_available_patterns() const;

    /**
     * @brief Get pattern parameters
     */
    std::map<std::string, double> get_pattern_parameters(const std::string& pattern_name) const;

    /**
     * @brief Get recommended pattern for overhang angle
     */
    std::string get_recommended_pattern(double overhang_angle, SupportType support_type) const;

private:
    SupportPatternDatabase() = default;
    std::map<std::string, std::map<std::string, double>> pattern_parameters_;
};

/**
 * @brief Support generation utilities
 */
namespace support_utils {
    /**
     * @brief Calculate optimal support density
     */
    double calculate_optimal_support_density(double overhang_angle, double layer_height);

    /**
     * @brief Calculate support interface thickness
     */
    double calculate_interface_thickness(double nozzle_diameter, double layer_height);

    /**
     * @brief Estimate support removal time
     */
    double estimate_removal_time(const SupportStructure& supports, SupportType type);

    /**
     * @brief Generate support recommendations
     */
    std::vector<std::string> generate_support_recommendations(
        const SupportRequirements& requirements,
        const config::PrinterProfile& printer_profile);

    /**
     * @brief Validate support settings
     */
    bool validate_support_settings(
        const SupportGenerationConfig& config,
        const config::PrintConfig& print_config,
        std::vector<std::string>& warnings);

    /**
     * @brief Calculate support failure risk
     */
    double calculate_support_failure_risk(const SupportStructure& supports);

    /**
     * @brief Optimize support contact points
     */
    std::vector<geometry::Point3D> optimize_contact_points(
        const std::vector<geometry::Point3D>& contact_points,
        const geometry::Mesh& model_mesh);
}

} // namespace support
} // namespace turbo_snail