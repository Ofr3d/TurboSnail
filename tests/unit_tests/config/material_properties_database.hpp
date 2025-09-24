/**
 * @file material_properties_database.hpp
 * @brief Comprehensive material properties database for TurboSnail testing
 *
 * This file contains realistic material properties for all supported 3D printing materials
 * used in testing and validation systems.
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>

namespace turbo_snail {
namespace testing {

/**
 * @brief Comprehensive material properties structure
 */
struct MaterialProperties {
    std::string name;
    std::string type;
    std::string description;

    // Temperature properties (°C)
    double min_extrusion_temp;
    double max_extrusion_temp;
    double optimal_extrusion_temp;
    double glass_transition_temp;
    double min_bed_temp;
    double max_bed_temp;
    double optimal_bed_temp;
    double heat_deflection_temp;

    // Mechanical properties
    double density; // g/cm³
    double tensile_strength; // MPa
    double tensile_modulus; // MPa
    double flexural_strength; // MPa
    double flexural_modulus; // MPa
    double impact_strength; // kJ/m²
    double elongation_at_break; // %
    double shore_hardness;

    // Thermal properties
    double thermal_conductivity; // W/m·K
    double thermal_expansion; // 1/K
    double specific_heat_capacity; // J/g·K
    double melting_point; // °C
    double decomposition_temp; // °C

    // Processing properties
    double max_print_speed; // mm/s
    double min_print_speed; // mm/s
    double optimal_print_speed; // mm/s
    double max_retraction_distance; // mm
    double max_retraction_speed; // mm/s
    double max_volumetric_flow; // mm³/s
    double optimal_volumetric_flow; // mm³/s

    // Optical properties
    double transparency; // 0-1 (opaque to transparent)
    std::string color_options;

    // Environmental properties
    double water_absorption; // % (24h)
    double uv_resistance; // 0-1 (poor to excellent)
    double chemical_resistance; // 0-1 (poor to excellent)
    bool food_safe;
    bool biodegradable;

    // Safety properties
    bool requires_enclosure;
    bool requires_heated_chamber;
    bool emits_hazardous_fumes;
    std::string safety_precautions;

    // Compatibility properties
    std::vector<std::string> compatible_bed_surfaces;
    std::vector<std::string> compatible_nozzle_types;
    std::vector<std::string> compatible_materials; // for multi-material

    // Print quality properties
    double cooling_rate_factor; // relative to PLA
    double shrinkage_rate; // %
    double warping_tendency; // 0-1 (low to high)
    double layer_adhesion_strength; // 0-1 (poor to excellent)
    double surface_finish_quality; // 0-1 (poor to excellent)

    // Special properties
    bool is_flexible;
    bool is_conductive;
    bool is_magnetic;
    bool is_glow_in_dark;
    bool is_water_soluble;
    double filler_content; // % (for composites)
    std::string filler_type;

    // Application recommendations
    std::vector<std::string> best_applications;
    std::vector<std::string> worst_applications;
    std::string recommended_layer_height_range;
    std::string recommended_infill_patterns;

    // Default constructor
    MaterialProperties();

    // Factory methods for common materials
    static MaterialProperties create_pla();
    static MaterialProperties create_abs();
    static MaterialProperties create_petg();
    static MaterialProperties create_tpu();
    static MaterialProperties create_nylon();
    static MaterialProperties create_pc();
    static MaterialProperties create_asa();
    static MaterialProperties create_pva();
    static MaterialProperties create_hips();
    static MaterialProperties create_carbon_fiber_pla();
    static MaterialProperties create_glass_fiber_nylon();
    static MaterialProperties create_metal_fill_pla();
    static MaterialProperties create_wood_fill_pla();
    static MaterialProperties create_conductive_pla();

    // Validation methods
    bool is_valid() const;
    bool is_compatible_with(const MaterialProperties& other) const;
    double get_property_similarity(const MaterialProperties& other) const;
    std::vector<std::string> get_validation_warnings() const;

    // Utility methods
    std::string get_temperature_range_string() const;
    std::string get_speed_range_string() const;
    std::string get_mechanical_properties_string() const;
    std::string get_processing_recommendations() const;
};

/**
 * @brief Material database manager
 */
class MaterialDatabase {
public:
    MaterialDatabase();
    ~MaterialDatabase();

    // Material management
    void register_material(const MaterialProperties& material);
    MaterialProperties get_material(const std::string& name) const;
    std::vector<std::string> get_all_material_names() const;
    std::vector<MaterialProperties> get_all_materials() const;
    bool has_material(const std::string& name) const;
    void remove_material(const std::string& name);

    // Search and filtering
    std::vector<MaterialProperties> search_by_type(const std::string& type) const;
    std::vector<MaterialProperties> search_by_property_range(
        const std::string& property, double min_value, double max_value) const;
    std::vector<MaterialProperties> search_by_compatibility(
        const std::string& compatible_material) const;
    std::vector<MaterialProperties> search_by_application(
        const std::string& application) const;

    // Recommendation engine
    MaterialProperties get_best_material_for_application(const std::string& application) const;
    std::vector<MaterialProperties> get_compatible_materials_for_printer(
        double max_temp, double max_bed_temp, double max_flow_rate) const;
    MaterialProperties get_material_with_highest_property(const std::string& property) const;
    MaterialProperties get_material_with_lowest_property(const std::string& property) const;

    // Validation and compatibility
    bool are_materials_compatible(const std::string& material1, const std::string& material2) const;
    std::vector<std::string> get_compatibility_warnings(
        const std::string& material1, const std::string& material2) const;
    bool validate_print_parameters(const MaterialProperties& material,
                                  double temp, double bed_temp, double speed,
                                  double layer_height, double nozzle_diameter) const;

    // Database persistence
    void load_from_file(const std::string& filename);
    void save_to_file(const std::string& filename) const;
    void reset_to_default();

    // Statistics and analysis
    size_t get_material_count() const;
    std::vector<std::string> get_property_statistics(const std::string& property) const;
    std::map<std::string, int> get_material_type_distribution() const;
    std::vector<std::string> find_materials_with_similar_properties(
        const MaterialProperties& reference, double similarity_threshold = 0.8) const;

private:
    std::map<std::string, MaterialProperties> materials_;

    void initialize_default_materials();
    void validate_material_properties(const MaterialProperties& material) const;
    double calculate_similarity(const MaterialProperties& mat1, const MaterialProperties& mat2) const;
    std::vector<std::string> generate_compatibility_warnings(
        const MaterialProperties& mat1, const MaterialProperties& mat2) const;
};

/**
 * @brief Material compatibility matrix
 */
class MaterialCompatibilityMatrix {
public:
    MaterialCompatibilityMatrix();
    ~MaterialCompatibilityMatrix();

    // Compatibility checking
    bool are_compatible(const std::string& material1, const std::string& material2) const;
    double get_compatibility_score(const std::string& material1, const std::string& material2) const;
    std::string get_compatibility_explanation(const std::string& material1, const std::string& material2) const;

    // Compatibility management
    void set_compatibility(const std::string& material1, const std::string& material2,
                          bool compatible, double score = 1.0, const std::string& explanation = "");
    void remove_compatibility(const std::string& material1, const std::string& material2);

    // Multi-material support
    std::vector<std::string> get_compatible_materials(const std::string& material) const;
    std::vector<std::string> get_incompatible_materials(const std::string& material) const;
    bool is_multi_material_compatible(const std::vector<std::string>& materials) const;

    // Data persistence
    void load_from_file(const std::string& filename);
    void save_to_file(const std::string& filename) const;

private:
    struct CompatibilityInfo {
        bool compatible;
        double score;
        std::string explanation;
    };

    std::map<std::pair<std::string, std::string>, CompatibilityInfo> compatibility_matrix_;

    void initialize_default_compatibilities();
    void validate_compatibility_entry(const std::string& material1, const std::string& material2) const;
};

/**
 * @brief Material property validation utilities
 */
class MaterialPropertyValidator {
public:
    MaterialPropertyValidator();
    ~MaterialPropertyValidator();

    // Property validation
    bool validate_temperature_range(double min_temp, double max_temp,
                                   const MaterialProperties& material) const;
    bool validate_print_speed(double speed, const MaterialProperties& material) const;
    bool validate_volumetric_flow(double flow_rate, const MaterialProperties& material) const;
    bool validate_layer_height(double layer_height, double nozzle_diameter,
                              const MaterialProperties& material) const;
    bool validate_retraction_distance(double distance, const MaterialProperties& material) const;

    // Complete configuration validation
    struct ValidationResult {
        bool is_valid;
        std::vector<std::string> warnings;
        std::vector<std::string> errors;
        std::vector<std::string> recommendations;
        double quality_score; // 0-1
    };

    ValidationResult validate_print_configuration(const MaterialProperties& material,
                                                 double nozzle_temp, double bed_temp,
                                                 double print_speed, double layer_height,
                                                 double nozzle_diameter, double retraction_distance) const;

    // Optimization suggestions
    struct OptimizationSuggestion {
        std::string parameter;
        double current_value;
        double suggested_value;
        std::string reason;
        double improvement_factor; // estimated improvement
    };

    std::vector<OptimizationSuggestion> get_optimization_suggestions(
        const MaterialProperties& material,
        const ValidationResult& validation_result) const;

private:
    void initialize_validation_rules();
    double calculate_quality_score(const std::vector<std::string>& warnings,
                                 const std::vector<std::string>& errors) const;
    std::vector<OptimizationSuggestion> generate_suggestions(
        const MaterialProperties& material, const ValidationResult& validation_result) const;
};

// Global instances
extern MaterialDatabase& get_global_material_database();
extern MaterialCompatibilityMatrix& get_global_compatibility_matrix();
extern MaterialPropertyValidator& get_global_material_validator();

} // namespace testing
} // namespace turbo_snail