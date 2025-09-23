/**
 * @file config_validator.hpp
 * @brief Configuration validation system
 */

#ifndef CONFIG_VALIDATOR_HPP
#define CONFIG_VALIDATOR_HPP

#include "config_types.hpp"
#include "gcode/print_config.hpp"
#include "materials/material_profile.hpp"
#include "printers/printer_profile.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace config {

/**
 * @brief Validation rule interface
 */
class ValidationRule {
public:
    virtual ~ValidationRule() = default;
    virtual ValidationResult validate(const std::string& key, const ConfigValue& value) const = 0;
    virtual std::string get_description() const = 0;
    virtual bool applies_to(const std::string& key) const = 0;
};

/**
 * @brief Range validation rule
 */
class RangeValidationRule : public ValidationRule {
public:
    RangeValidationRule(const std::string& key_pattern, ConfigValue min, ConfigValue max);
    ValidationResult validate(const std::string& key, const ConfigValue& value) const override;
    std::string get_description() const override;
    bool applies_to(const std::string& key) const override;

private:
    std::string key_pattern_;
    ConfigValue min_value_;
    ConfigValue max_value_;
};

/**
 * @brief Enum validation rule
 */
class EnumValidationRule : public ValidationRule {
public:
    EnumValidationRule(const std::string& key_pattern, std::vector<ConfigValue> allowed_values);
    ValidationResult validate(const std::string& key, const ConfigValue& value) const override;
    std::string get_description() const override;
    bool applies_to(const std::string& key) const override;

private:
    std::string key_pattern_;
    std::vector<ConfigValue> allowed_values_;
};

/**
 * @brief Cross-parameter validation rule
 */
class CrossParameterRule : public ValidationRule {
public:
    CrossParameterRule(const std::string& key_pattern,
                      std::vector<std::string> dependencies,
                      std::function<ValidationResult(const std::string&, const ConfigValue&,
                                                     const std::unordered_map<std::string, ConfigValue>&)> validator);
    ValidationResult validate(const std::string& key, const ConfigValue& value) const override;
    std::string get_description() const override;
    bool applies_to(const std::string& key) const override;

private:
    std::string key_pattern_;
    std::vector<std::string> dependencies_;
    std::function<ValidationResult(const std::string&, const ConfigValue&,
                                  const std::unordered_map<std::string, ConfigValue>&)> validator_;
};

/**
 * @brief Physics-based validation rule
 */
class PhysicsValidationRule : public ValidationRule {
public:
    PhysicsValidationRule(const std::string& key_pattern,
                         std::function<ValidationResult(const std::string&, const ConfigValue&,
                                                        const PrintConfig&, const MaterialProfile&,
                                                        const PrinterProfile&)> validator);
    ValidationResult validate(const std::string& key, const ConfigValue& value) const override;
    std::string get_description() const override;
    bool applies_to(const std::string& key) const override;

    void set_print_config(const PrintConfig& config);
    void set_material_profile(const MaterialProfile& material);
    void set_printer_profile(const PrinterProfile& printer);

private:
    std::string key_pattern_;
    std::function<ValidationResult(const std::string&, const ConfigValue&,
                                   const PrintConfig&, const MaterialProfile&,
                                   const PrinterProfile&)> validator_;

    PrintConfig print_config_;
    MaterialProfile material_profile_;
    PrinterProfile printer_profile_;
    bool has_profiles_;
};

/**
 * @brief Main configuration validator
 */
class ConfigValidator {
public:
    ConfigValidator();
    ~ConfigValidator();

    // Validation methods
    ValidationResult validate_value(const std::string& key, const ConfigValue& value) const;
    std::vector<ValidationResult> validate_all(const std::unordered_map<std::string, ConfigValue>& config) const;
    bool is_valid(const std::unordered_map<std::string, ConfigValue>& config) const;

    // Rule management
    void add_rule(std::unique_ptr<ValidationRule> rule);
    void remove_rule(const std::string& key_pattern);
    void clear_rules();

    // Profile-based validation
    void set_print_config(const PrintConfig& config);
    void set_material_profile(const MaterialProfile& material);
    void set_printer_profile(const PrinterProfile& printer);

    // Validation level
    void set_validation_level(ValidationLevel level);
    ValidationLevel get_validation_level() const;

    // Auto-correction
    bool auto_correct_value(const std::string& key, ConfigValue& value) const;
    std::vector<std::string> get_suggestions(const std::string& key, const ConfigValue& value) const;

    // Built-in validation rules
    void initialize_builtin_rules();
    void initialize_printing_rules();
    void initialize_physics_rules();
    void initialize_safety_rules();

    // Validation statistics
    size_t get_total_validations() const;
    size_t get_validation_failures() const;
    void reset_statistics();

private:
    std::vector<std::unique_ptr<ValidationRule>> rules_;
    ValidationLevel validation_level_;

    // Profile references for validation
    PrintConfig print_config_;
    MaterialProfile material_profile_;
    PrinterProfile printer_profile_;
    bool has_profiles_;

    // Statistics
    mutable size_t total_validations_;
    mutable size_t validation_failures_;

    // Helper methods
    bool rule_matches_key(const ValidationRule& rule, const std::string& key) const;
    std::vector<ValidationResult> validate_with_rules(const std::string& key, const ConfigValue& value) const;

    // Physics validation helpers
    ValidationResult validate_thermal_constraint(const std::string& key, const ConfigValue& value) const;
    ValidationResult validate_mechanical_constraint(const std::string& key, const ConfigValue& value) const;
    ValidationResult validate_flow_constraint(const std::string& key, const ConfigValue& value) const;
    ValidationResult validate_geometric_constraint(const std::string& key, const ConfigValue& value) const;
};

/**
 * @brief Factory functions for common validation rules
 */
namespace validation_rules {
    std::unique_ptr<ValidationRule> create_range_rule(const std::string& key_pattern, double min, double max);
    std::unique_ptr<ValidationRule> create_enum_rule(const std::string& key_pattern, const std::vector<std::string>& values);
    std::unique_ptr<ValidationRule> create_positive_rule(const std::string& key_pattern);
    std::unique_ptr<ValidationRule> create_non_negative_rule(const std::string& key_pattern);
    std::unique_ptr<ValidationRule> create_percentage_rule(const std::string& key_pattern);
    std::unique_ptr<ValidationRule> create_temperature_rule(const std::string& key_pattern, double min, double max);
    std::unique_ptr<ValidationRule> create_speed_rule(const std::string& key_pattern, double max_speed);
    std::unique_ptr<ValidationRule> create_layer_height_rule(const std::string& key_pattern, double nozzle_diameter);
}

/**
 * @brief Validation utility functions
 */
namespace validation_utils {
    bool is_valid_layer_height(double layer_height, double nozzle_diameter);
    bool is_valid_print_speed(double speed, double max_printer_speed);
    bool is_valid_temperature(double temp, double min_temp, double max_temp);
    bool is_valid_infill_density(double density);
    bool is_valid_extrusion_rate(double rate, double max_rate);
    bool is_valid_retraction_distance(double distance, double max_distance);

    std::string get_validation_error_suggestion(const ValidationResult& result);
    std::vector<std::string> get_common_validation_issues();

    // Cross-parameter validation
    bool validate_speed_layer_height_compatibility(double speed, double layer_height);
    bool validate_temperature_material_compatibility(double temp, const std::string& material);
    bool validate_printer_speed_limits(double speed, const PrinterProfile& printer);
    bool validate_material_flow_limits(double flow_rate, const MaterialProfile& material);
}

} // namespace config
} // namespace turbo_snail

#endif // CONFIG_VALIDATOR_HPP