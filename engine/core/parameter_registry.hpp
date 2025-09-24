/**
 * @file parameter_registry.hpp
 * @brief Scalable parameter registry for 200+ parameter system
 *
 * Provides a centralized registry for all slicing parameters with
 * validation, dependency management, and physics-based defaults.
 */

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <variant>
#include <memory>
#include <functional>
#include <optional>
#include <any>

namespace turbo_snail {
namespace core {

/**
 * @brief Parameter value types supported by the registry
 */
using ParameterValue = std::variant<bool, int, double, std::string>;

/**
 * @brief Parameter definition with metadata
 */
struct ParameterDefinition {
    // Basic identification
    std::string key;                    // Unique parameter identifier
    std::string category;              // Parameter category (e.g., "cooling", "motion")
    std::string display_name;          // User-friendly display name
    std::string description;           // Detailed description
    std::string unit;                  // Unit (e.g., "mm", "mm/s", "°C")

    // Value specification
    ParameterValue default_value;       // Default parameter value
    std::optional<ParameterValue> min_value;    // Minimum allowed value
    std::optional<ParameterValue> max_value;    // Maximum allowed value
    std::vector<ParameterValue> allowed_values; // Enumerated allowed values

    // Dependencies and constraints
    std::vector<std::string> dependencies;       // Parameter dependencies
    std::function<bool(const ParameterValue&)> validator; // Custom validator
    std::function<ParameterValue(const ParameterValue&)> calculator; // Physics-based calculator

    // UI and presentation
    bool expert_mode = false;          // Show only in expert mode
    std::string group;                 // UI grouping within category
    int display_order = 0;             // Order in UI display
    std::string help_text;             // Extended help text

    // Version control
    std::string since_version;         // Version when parameter was introduced
    std::string deprecated_version;    // Version when parameter was deprecated
    std::string replacement_key;       // Replacement parameter if deprecated

    // Advanced metadata
    bool hidden = false;               // Hidden from UI (system use only)
    bool read_only = false;            // User cannot modify
    bool experimental = false;         // Experimental feature
    std::vector<std::string> tags;     // Search tags
};

/**
 * @brief Parameter validation result
 */
struct ValidationResult {
    bool is_valid = true;
    std::string error_message;
    std::vector<std::string> warnings;
    std::vector<std::string> suggestions;
};

/**
 * @brief Parameter change event
 */
struct ParameterChangeEvent {
    std::string key;
    ParameterValue old_value;
    ParameterValue new_value;
    std::string source;  // "user", "preset", "validation", "dependency"
};

/**
 * @brief Scalable parameter registry for managing 200+ parameters
 */
class ParameterRegistry {
public:
    static ParameterRegistry& instance();

    // Parameter registration
    void register_parameter(const ParameterDefinition& definition);
    void register_parameters(const std::vector<ParameterDefinition>& definitions);
    void unregister_parameter(const std::string& key);

    // Parameter access
    const ParameterDefinition* get_parameter(const std::string& key) const;
    std::vector<const ParameterDefinition*> get_parameters_by_category(const std::string& category) const;
    std::vector<const ParameterDefinition*> get_parameters_by_group(const std::string& category, const std::string& group) const;
    std::vector<std::string> get_all_categories() const;
    std::vector<std::string> get_all_groups(const std::string& category) const;

    // Parameter values
    template<typename T>
    std::optional<T> get_value(const std::string& key) const;

    template<typename T>
    bool set_value(const std::string& key, const T& value, const std::string& source = "user");

    ParameterValue get_raw_value(const std::string& key) const;
    bool set_raw_value(const std::string& key, const ParameterValue& value, const std::string& source = "user");

    // Validation and constraints
    ValidationResult validate_parameter(const std::string& key, const ParameterValue& value) const;
    ValidationResult validate_all_parameters() const;
    std::vector<std::string> get_parameter_dependencies(const std::string& key) const;
    std::vector<std::string> get_dependent_parameters(const std::string& key) const;

    // Dependency management
    bool check_dependencies(const std::string& key) const;
    void update_dependent_parameters(const std::string& key);
    void resolve_dependency_conflicts();

    // Physics-based calculations
    ParameterValue calculate_physics_based_value(const std::string& key) const;
    void apply_physics_based_corrections();

    // Events and callbacks
    using ParameterCallback = std::function<void(const ParameterChangeEvent&)>;
    void add_parameter_callback(const std::string& key, ParameterCallback callback);
    void remove_parameter_callback(const std::string& key);
    void notify_parameter_changed(const ParameterChangeEvent& event);

    // Persistence
    void save_to_file(const std::string& filepath) const;
    void load_from_file(const std::string& filepath);
    void export_to_json(std::string& json) const;
    bool import_from_json(const std::string& json);

    // Search and discovery
    std::vector<const ParameterDefinition*> search_parameters(const std::string& query) const;
    std::vector<const ParameterDefinition*> get_parameters_by_tag(const std::string& tag) const;

    // Statistics
    size_t get_parameter_count() const;
    size_t get_category_count() const;
    std::unordered_map<std::string, size_t> get_category_statistics() const;

    // Debug and development
    void dump_parameter_registry() const;
    void validate_registry_integrity() const;
    std::vector<std::string> get_orphaned_dependencies() const;

private:
    ParameterRegistry();
    ~ParameterRegistry() = default;
    ParameterRegistry(const ParameterRegistry&) = delete;
    ParameterRegistry& operator=(const ParameterRegistry&) = delete;

    // Storage
    std::unordered_map<std::string, ParameterDefinition> parameters_;
    std::unordered_map<std::string, ParameterValue> parameter_values_;

    // Indexing
    std::unordered_map<std::string, std::vector<std::string>> category_index_;
    std::unordered_map<std::string, std::vector<std::string>> group_index_;
    std::unordered_map<std::string, std::vector<std::string>> tag_index_;
    std::unordered_map<std::string, std::vector<std::string>> dependency_graph_;
    std::unordered_map<std::string, std::vector<std::string>> reverse_dependency_graph_;

    // Callbacks
    std::unordered_map<std::string, std::vector<ParameterCallback>> parameter_callbacks_;

    // Internal helpers
    void build_indexes();
    void build_dependency_graph();
    bool validate_parameter_definition(const ParameterDefinition& def) const;
    std::string value_to_string(const ParameterValue& value) const;
    ParameterValue string_to_value(const std::string& str, const ParameterDefinition& def) const;
    void apply_default_values();

    // Physics calculators
    void initialize_physics_calculators();
    ParameterValue calculate_print_speed_default(const ParameterDefinition& def) const;
    ParameterValue calculate_layer_height_default(const ParameterDefinition& def) const;
    ParameterValue calculate_fan_speed_default(const ParameterDefinition& def) const;
    ParameterValue calculate_acceleration_default(const ParameterDefinition& def) const;
    ParameterValue calculate_temperature_default(const ParameterDefinition& def) const;
};

/**
 * @brief Parameter template helper functions
 */
template<typename T>
std::optional<T> ParameterRegistry::get_value(const std::string& key) const {
    auto it = parameter_values_.find(key);
    if (it == parameter_values_.end()) {
        const auto* def = get_parameter(key);
        if (def && std::holds_alternative<T>(def->default_value)) {
            return std::get<T>(def->default_value);
        }
        return std::nullopt;
    }

    if (std::holds_alternative<T>(it->second)) {
        return std::get<T>(it->second);
    }

    return std::nullopt;
}

template<typename T>
bool ParameterRegistry::set_value(const std::string& key, const T& value, const std::string& source) {
    const auto* def = get_parameter(key);
    if (!def) {
        return false;
    }

    ParameterValue new_value(value);

    // Validate the value
    ValidationResult validation = validate_parameter(key, new_value);
    if (!validation.is_valid) {
        return false;
    }

    // Get old value for event
    ParameterValue old_value = get_raw_value(key);

    // Set the value
    parameter_values_[key] = new_value;

    // Notify callbacks
    ParameterChangeEvent event{key, old_value, new_value, source};
    notify_parameter_changed(event);

    // Update dependent parameters
    update_dependent_parameters(key);

    return true;
}

/**
 * @brief Parameter validation utilities
 */
class ParameterValidator {
public:
    static ValidationResult validate_value(const ParameterDefinition& def, const ParameterValue& value);
    static bool check_range(const ParameterDefinition& def, const ParameterValue& value);
    static bool check_allowed_values(const ParameterDefinition& def, const ParameterValue& value);
    static bool check_dependencies(const ParameterDefinition& def, const ParameterRegistry& registry);
    static std::vector<std::string> get_validation_warnings(const ParameterDefinition& def, const ParameterValue& value);

private:
    template<typename T>
    static bool is_in_range(T value, T min, T max);
};

/**
 * @brief Physics-based parameter calculation utilities
 */
class PhysicsCalculator {
public:
    // Speed calculations based on nozzle diameter and material properties
    static double calculate_optimal_print_speed(double nozzle_diameter, double material_viscosity = 1.0);
    static double calculate_safe_travel_speed(double machine_weight = 5.0);
    static double calculate_bridge_speed(double overhang_angle, double material_stiffness = 1.0);

    // Temperature calculations
    static double calculate_optimal_nozzle_temp(const std::string& material_type, double layer_height);
    static double calculate_bed_temperature(const std::string& material_type, double bed_area);
    static double calculate_cooling_fan_speed(double layer_time, double material_cooling_rate = 1.0);

    // Motion dynamics
    static double calculate_acceleration_limit(double nozzle_diameter, double material_density = 1.0);
    static double calculate_jerk_limit(double machine_mass, double acceleration);
    static double calculate_volumetric_flow_limit(double nozzle_diameter, double nozzle_length = 10.0);

    // Quality optimization
    static double calculate_optimal_layer_height(double nozzle_diameter, double feature_size = 0.1);
    static double calculate_line_width_compensation(double nozzle_diameter, double material_shrinkage = 0.0);
    static double calculate_infill_density_optimization(double part_strength_requirement, double weight_saving_factor = 0.5);

    // Support structure calculations
    static double calculate_support_overhang_angle(double material_overhang_ability = 45.0);
    static double calculate_support_density(double model_weight, double support_strength_requirement = 0.5);
    static double calculate_support_interface_thickness(double nozzle_diameter, double interface_quality_requirement = 1.0);
};

/**
 * @brief Parameter factory for creating standard parameter definitions
 */
class ParameterFactory {
public:
    // Basic parameter types
    static ParameterDefinition create_boolean_parameter(
        const std::string& key, const std::string& category, const std::string& display_name,
        bool default_value, const std::string& description = "");

    static ParameterDefinition create_integer_parameter(
        const std::string& key, const std::string& category, const std::string& display_name,
        int default_value, int min_value = std::numeric_limits<int>::min(),
        int max_value = std::numeric_limits<int>::max(), const std::string& description = "",
        const std::string& unit = "");

    static ParameterDefinition create_double_parameter(
        const std::string& key, const std::string& category, const std::string& display_name,
        double default_value, double min_value = std::numeric_limits<double>::lowest(),
        double max_value = std::numeric_limits<double>::max(), const std::string& description = "",
        const std::string& unit = "");

    static ParameterDefinition create_string_parameter(
        const std::string& key, const std::string& category, const std::string& display_name,
        const std::string& default_value, const std::vector<std::string>& allowed_values = {},
        const std::string& description = "");

    // Specialized parameter types
    static ParameterDefinition create_speed_parameter(
        const std::string& key, const std::string& display_name, double default_value,
        double min_value = 1.0, double max_value = 300.0, const std::string& description = "");

    static ParameterDefinition create_temperature_parameter(
        const std::string& key, const std::string& display_name, double default_value,
        double min_value = 0.0, double max_value = 500.0, const std::string& description = "");

    static ParameterDefinition create_distance_parameter(
        const std::string& key, const std::string& display_name, double default_value,
        double min_value = 0.0, double max_value = 1000.0, const std::string& description = "");

    static ParameterDefinition create_percentage_parameter(
        const std::string& key, const std::string& display_name, double default_value,
        double min_value = 0.0, double max_value = 100.0, const std::string& description = "");

    static ParameterDefinition create_angle_parameter(
        const std::string& key, const std::string& display_name, double default_value,
        double min_value = 0.0, double max_value = 360.0, const std::string& description = "");

    static ParameterDefinition create_density_parameter(
        const std::string& key, const std::string& display_name, double default_value,
        double min_value = 0.0, double max_value = 1.0, const std::string& description = "");
};

} // namespace core
} // namespace turbo_snail