/**
 * @file parameter_validation.hpp
 * @brief Comprehensive parameter validation and dependency management system
 *
 * Provides robust validation, dependency checking, and constraint resolution
 * for TurboSnail's 200+ parameter system.
 */

#pragma once

#include "parameter_registry.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <memory>
#include <optional>
#include <variant>

namespace turbo_snail {
namespace core {

/**
 * @brief Validation severity levels
 */
enum class ValidationSeverity {
    INFO,      // Informational message
    WARNING,   // Warning but not critical
    ERROR,     // Critical error that prevents operation
    FATAL      // Fatal error that requires immediate attention
};

/**
 * @brief Validation constraint types
 */
enum class ConstraintType {
    RANGE,           // Value must be within range
    ENUMERATION,     // Value must be in allowed set
    DEPENDENCY,      // Depends on other parameters
    PHYSICS,         // Physics-based validation
    CUSTOM,          // Custom validation function
    COMPATIBILITY,   // Parameter compatibility constraints
    PERFORMANCE,     // Performance-related constraints
    SAFETY           // Safety-related constraints
};

/**
 * @brief Detailed validation result
 */
struct ValidationDetail {
    ValidationSeverity severity = ValidationSeverity::INFO;
    ConstraintType constraint_type = ConstraintType::CUSTOM;
    std::string parameter_key;
    std::string message;
    std::string suggestion;
    std::vector<std::string> related_parameters;
    bool is_resolvable = false;
    std::function<bool()> resolution_function;
};

/**
 * @brief Comprehensive validation result
 */
struct ParameterValidationResult {
    bool is_valid = true;
    bool has_warnings = false;
    std::vector<ValidationDetail> details;
    std::vector<std::string> invalid_parameters;
    std::vector<std::string> warning_parameters;
    std::unordered_map<std::string, std::vector<ValidationDetail>> parameter_details;

    // Summary methods
    size_t error_count() const;
    size_t warning_count() const;
    size_t info_count() const;
    std::string summary() const;
    std::vector<ValidationDetail> get_details_for_parameter(const std::string& key) const;
};

/**
 * @brief Dependency relationship between parameters
 */
struct ParameterDependency {
    std::string dependent_parameter;      // Parameter that depends
    std::string required_parameter;       // Parameter it depends on
    std::function<bool(const ParameterValue&, const ParameterValue&)> condition;
    std::string description;
    std::string error_message;
    std::function<ParameterValue(const ParameterValue&)> calculator;  // Value calculation function
    bool is_strict = true;                // If true, dependency must be satisfied
    bool is_calculated = false;           // If true, value is calculated
};

/**
 * @brief Parameter constraint definition
 */
struct ParameterConstraint {
    std::string parameter_key;
    ConstraintType type;
    std::string description;
    std::function<bool(const ParameterValue&, const ParameterRegistry&)> validator;
    std::function<std::string(const ParameterValue&)> message_generator;
    std::function<ParameterValue(const ParameterValue&)> correction_function;
    std::vector<std::string> related_parameters;
    bool auto_correct = false;
    ValidationSeverity severity = ValidationSeverity::ERROR;
};

/**
 * @brief Parameter group for related validation
 */
struct ParameterGroup {
    std::string name;
    std::string description;
    std::vector<std::string> parameter_keys;
    std::function<ParameterValidationResult(const ParameterRegistry&)> group_validator;
    std::function<void(ParameterRegistry&)> group_optimizer;
    bool is_expert_group = false;
};

/**
 * @brief Comprehensive parameter validation and dependency management
 */
class ParameterValidationSystem {
public:
    static ParameterValidationSystem& instance();

    // Constraint registration
    void register_constraint(const ParameterConstraint& constraint);
    void register_constraints(const std::vector<ParameterConstraint>& constraints);
    void unregister_constraint(const std::string& parameter_key, ConstraintType type);

    // Dependency registration
    void register_dependency(const ParameterDependency& dependency);
    void register_dependencies(const std::vector<ParameterDependency>& dependencies);
    void unregister_dependency(const std::string& dependent_key, const std::string& required_key);

    // Group registration
    void register_group(const ParameterGroup& group);
    void register_groups(const std::vector<ParameterGroup>& groups);
    void unregister_group(const std::string& group_name);

    // Validation methods
    ParameterValidationResult validate_parameter(const std::string& key, const ParameterValue& value);
    ParameterValidationResult validate_all_parameters(const ParameterRegistry& registry);
    ParameterValidationResult validate_group(const std::string& group_name);

    // Dependency checking
    bool check_dependencies(const std::string& key) const;
    std::vector<ParameterDependency> get_unsatisfied_dependencies(const std::string& key) const;
    bool resolve_dependencies(const std::string& key, ParameterRegistry& registry);
    bool resolve_all_dependencies(ParameterRegistry& registry);

    // Constraint satisfaction
    bool satisfy_constraints(const std::string& key, ParameterRegistry& registry);
    bool auto_correct_parameter(const std::string& key, ParameterRegistry& registry);
    std::vector<std::string> get_violating_constraints(const std::string& key) const;

    // Group operations
    std::vector<std::string> get_group_names() const;
    std::vector<std::string> get_parameters_in_group(const std::string& group_name) const;
    bool optimize_group(const std::string& group_name, ParameterRegistry& registry);

    // Validation analysis
    std::vector<std::string> get_critical_parameters() const;
    std::vector<std::string> get_interdependent_parameters(const std::string& key) const;
    std::vector<std::string> get_parameter_conflicts() const;
    std::unordered_map<std::string, size_t> get_dependency_counts() const;

    // Physics validation
    bool validate_physics_constraints(const std::string& key, const ParameterValue& value);
    ParameterValue calculate_physics_compliant_value(const std::string& key, const ParameterValue& value);

    // Compatibility validation
    bool validate_parameter_compatibility(const std::string& key1, const std::string& key2);
    std::vector<std::string> get_incompatible_parameters(const std::string& key) const;

    // Performance validation
    bool validate_performance_constraints(const std::string& key, const ParameterValue& value);
    std::vector<std::string> get_performance_critical_parameters() const;

    // Safety validation
    bool validate_safety_constraints(const std::string& key, const ParameterValue& value);
    std::vector<std::string> get_safety_critical_parameters() const;

    // Batch operations
    ParameterValidationResult validate_and_optimize(ParameterRegistry& registry);
    void apply_best_practices(ParameterRegistry& registry);
    void validate_machine_constraints(ParameterRegistry& registry, const std::string& machine_profile);

    // Debug and analysis
    void dump_dependency_graph() const;
    void dump_constraint_analysis() const;
    std::vector<std::string> get_orphaned_constraints() const;
    std::vector<std::string> get_circular_dependencies() const;

private:
    ParameterValidationSystem();
    ~ParameterValidationSystem() = default;
    ParameterValidationSystem(const ParameterValidationSystem&) = delete;
    ParameterValidationSystem& operator=(const ParameterValidationSystem&) = delete;

    // Storage
    std::unordered_map<std::string, std::vector<ParameterConstraint>> constraints_;
    std::unordered_map<std::string, std::vector<ParameterDependency>> dependencies_;
    std::unordered_map<std::string, ParameterGroup> groups_;
    std::unordered_map<std::string, std::vector<std::string>> reverse_dependencies_;

    // Validation helpers
    void build_reverse_dependency_index();
    bool validate_range_constraint(const ParameterConstraint& constraint, const ParameterValue& value);
    bool validate_enumeration_constraint(const ParameterConstraint& constraint, const ParameterValue& value);
    bool validate_dependency_constraint(const ParameterConstraint& constraint, const ParameterValue& value);
    bool validate_physics_constraint(const ParameterConstraint& constraint, const ParameterValue& value);
    bool validate_custom_constraint(const ParameterConstraint& constraint, const ParameterValue& value);

    // Dependency resolution
    bool calculate_dependency_value(const ParameterDependency& dependency, ParameterRegistry& registry);
    bool resolve_dependency_conflict(const ParameterDependency& dependency, ParameterRegistry& registry);

    // Built-in constraints
    void register_builtin_constraints();
    void register_builtin_dependencies();
    void register_builtin_groups();

    // Constraint generators
    std::vector<ParameterConstraint> generate_range_constraints(const std::string& key);
    std::vector<ParameterConstraint> generate_physics_constraints(const std::string& key);
    std::vector<ParameterConstraint> generate_compatibility_constraints(const std::string& key);
    std::vector<ParameterDependency> generate_parameter_dependencies(const std::string& key);
};

/**
 * @brief Constraint builder for easy constraint creation
 */
class ConstraintBuilder {
public:
    static ParameterConstraint create_range_constraint(
        const std::string& key, const ParameterValue& min, const ParameterValue& max,
        const std::string& description = "");

    static ParameterConstraint create_enumeration_constraint(
        const std::string& key, const std::vector<ParameterValue>& allowed_values,
        const std::string& description = "");

    static ParameterConstraint create_dependency_constraint(
        const std::string& key, const std::vector<std::string>& dependencies,
        const std::string& description = "");

    static ParameterConstraint create_physics_constraint(
        const std::string& key, const std::string& physics_law,
        const std::string& description = "");

    static ParameterConstraint create_custom_constraint(
        const std::string& key, std::function<bool(const ParameterValue&)> validator,
        const std::string& description = "");

    static ParameterConstraint create_compatibility_constraint(
        const std::string& key, const std::string& compatible_key,
        const std::string& description = "");

    static ParameterConstraint create_performance_constraint(
        const std::string& key, std::function<bool(const ParameterValue&)> validator,
        const std::string& description = "");

    static ParameterConstraint create_safety_constraint(
        const std::string& key, const ParameterValue& safety_limit,
        const std::string& description = "");
};

/**
 * @brief Dependency builder for easy dependency creation
 */
class DependencyBuilder {
public:
    static ParameterDependency create_simple_dependency(
        const std::string& dependent, const std::string& required,
        const std::string& description = "");

    static ParameterDependency create_conditional_dependency(
        const std::string& dependent, const std::string& required,
        std::function<bool(const ParameterValue&, const ParameterValue&)> condition,
        const std::string& description = "");

    static ParameterDependency create_calculated_dependency(
        const std::string& dependent, const std::string& required,
        std::function<ParameterValue(const ParameterValue&)> calculator,
        const std::string& description = "");

    static ParameterDependency create_strict_dependency(
        const std::string& dependent, const std::string& required,
        const std::string& error_message = "");

    static ParameterDependency create_soft_dependency(
        const std::string& dependent, const std::string& required,
        const std::string& description = "");
};

/**
 * @brief Group builder for easy group creation
 */
class GroupBuilder {
public:
    static ParameterGroup create_simple_group(
        const std::string& name, const std::vector<std::string>& parameters,
        const std::string& description = "");

    static ParameterGroup create_validated_group(
        const std::string& name, const std::vector<std::string>& parameters,
        std::function<ParameterValidationResult(const ParameterRegistry&)> validator,
        const std::string& description = "");

    static ParameterGroup create_optimized_group(
        const std::string& name, const std::vector<std::string>& parameters,
        std::function<void(ParameterRegistry&)> optimizer,
        const std::string& description = "");

    static ParameterGroup create_expert_group(
        const std::string& name, const std::vector<std::string>& parameters,
        const std::string& description = "");
};

/**
 * @brief Pre-built constraint functions for common validation scenarios
 */
namespace ConstraintFunctions {
    // Range validation
    bool validate_positive_number(const ParameterValue& value);
    bool validate_percentage(const ParameterValue& value);
    bool validate_angle(const ParameterValue& value);
    bool validate_temperature(const ParameterValue& value);
    bool validate_speed(const ParameterValue& value);
    bool validate_distance(const ParameterValue& value);

    // Physics validation
    bool validate_acceleration_limit(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_volumetric_flow(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_layer_height_ratio(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_cooling_fan_speed(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_temperature_safety(const ParameterValue& value, const ParameterRegistry& registry);

    // Compatibility validation
    bool validate_material_compatibility(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_nozzle_compatibility(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_speed_acceleration_compatibility(const ParameterValue& value, const ParameterRegistry& registry);

    // Performance validation
    bool validate_print_time_efficiency(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_memory_usage(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_slicing_performance(const ParameterValue& value, const ParameterRegistry& registry);

    // Safety validation
    bool validate_machine_limits(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_thermal_safety(const ParameterValue& value, const ParameterRegistry& registry);
    bool validate_mechanical_safety(const ParameterValue& value, const ParameterRegistry& registry);
}

/**
 * @brief Pre-built dependency functions for common scenarios
 */
namespace DependencyFunctions {
    // Simple dependencies
    bool requires_enabled(const ParameterValue& dependent, const ParameterValue& required);
    bool requires_positive(const ParameterValue& dependent, const ParameterValue& required);
    bool requires_non_zero(const ParameterValue& dependent, const ParameterValue& required);

    // Calculated dependencies
    ParameterValue calculate_fan_speed_from_layer_time(const ParameterValue& layer_time);
    ParameterValue calculate_acceleration_from_speed(const ParameterValue& speed);
    ParameterValue calculate_temperature_from_material(const ParameterValue& material);
    ParameterValue calculate_line_width_from_nozzle(const ParameterValue& nozzle_diameter);

    // Complex dependencies
    ParameterValue calculate_cooling_parameters(const ParameterValue& layer_time);
    ParameterValue calculate_motion_parameters(const ParameterValue& print_speed);
    ParameterValue calculate_quality_parameters(const ParameterValue& quality_level);
}

/**
 * @brief Pre-built group validators for common scenarios
 */
namespace GroupValidators {
    // Quality groups
    ParameterValidationResult validate_quality_settings(const ParameterRegistry& registry);
    ParameterValidationResult validate_material_settings(const ParameterRegistry& registry);
    ParameterValidationResult validate_support_settings(const ParameterRegistry& registry);

    // Performance groups
    ParameterValidationResult validate_speed_settings(const ParameterRegistry& registry);
    ParameterValidationResult validate_cooling_settings(const ParameterRegistry& registry);
    ParameterValidationResult validate_motion_settings(const ParameterRegistry& registry);

    // Safety groups
    ParameterValidationResult validate_thermal_settings(const ParameterRegistry& registry);
    ParameterValidationResult validate_mechanical_settings(const ParameterRegistry& registry);
    ParameterValidationResult validate_machine_limits(const ParameterRegistry& registry);
}

/**
 * @brief Pre-built group optimizers for common scenarios
 */
namespace GroupOptimizers {
    // Quality optimizers
    void optimize_quality_settings(ParameterRegistry& registry);
    void optimize_material_settings(ParameterRegistry& registry);
    void optimize_support_settings(ParameterRegistry& registry);

    // Performance optimizers
    void optimize_speed_settings(ParameterRegistry& registry);
    void optimize_cooling_settings(ParameterRegistry& registry);
    void optimize_motion_settings(ParameterRegistry& registry);

    // Safety optimizers
    void optimize_thermal_safety(ParameterRegistry& registry);
    void optimize_mechanical_safety(ParameterRegistry& registry);
    void optimize_machine_limits(ParameterRegistry& registry);
}

} // namespace core
} // namespace turbo_snail