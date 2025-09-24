/**
 * @file parameter_registry.hpp
 * @brief Scalable parameter registry system for TurboSnail 200+ parameter expansion
 *
 * Implements a template-based parameter registry with physics-based defaults,
 * validation, dependency management, and real-time change notifications.
 * Designed for commercial-grade parameter system with OrcaSlicer compatibility.
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <variant>
#include <memory>
#include <functional>
#include <typeindex>
#include <stdexcept>
#include <sstream>
#include <nlohmann/json.hpp>
#include "../../utils/logging.hpp"

namespace turbo_snail {
namespace config {

/**
 * @brief Parameter categories for organization and UI grouping
 */
enum class ParameterCategory {
    BASIC,              // Essential print settings
    COOLING,            // Fan and temperature control
    MOTION,             // Speed, acceleration, jerk
    QUALITY,            // Surface finish and quality optimization
    SUPPORT,            // Support structure parameters
    ADHESION,           // Bed adhesion settings
    ADVANCED,           // Expert-level parameters
    MATERIAL,           // Material-specific settings
    PRINTER,            // Printer-specific settings
    EXPERIMENTAL        // Beta/development features
};

/**
 * @brief Parameter validation result
 */
struct ValidationResult {
    bool is_valid = true;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;

    explicit operator bool() const { return is_valid; }
};

/**
 * @brief Parameter metadata and constraints
 */
struct ParameterConstraints {
    std::variant<double, int> min_value;
    std::variant<double, int> max_value;
    double step_size = 1.0;
    std::string unit;
    std::string description;
    std::vector<std::string> valid_options;  // For enum/string parameters
    bool is_readonly = false;
    bool is_hidden = false;
    int ui_priority = 0;  // Higher = more important
};

/**
 * @brief Parameter dependency relationship
 */
struct ParameterDependency {
    std::string dependent_parameter;
    std::function<bool(const std::string&, const std::variant<bool, int, double, std::string>&)> condition;
    std::function<void(const std::string&)> action;
};

/**
 * @brief Physics calculation function for parameter defaults
 */
using PhysicsCalculator = std::function<std::variant<bool, int, double, std::string>(
    const std::map<std::string, std::variant<bool, int, double, std::string>>& context
)>;

/**
 * @brief Individual parameter definition with full metadata
 */
struct ParameterDefinition {
    std::string key;
    std::string display_name;
    std::variant<bool, int, double, std::string> default_value;
    std::variant<bool, int, double, std::string> current_value;
    ParameterCategory category;
    ParameterConstraints constraints;

    // Physics-based default calculation
    PhysicsCalculator physics_calculator = nullptr;

    // Dependencies
    std::vector<ParameterDependency> dependencies;

    // Change notification
    std::vector<std::function<void(const std::string&, const std::variant<bool, int, double, std::string>&)>> change_callbacks;

    // Validation
    std::function<ValidationResult(const std::variant<bool, int, double, std::string>&)> custom_validator = nullptr;

    // UI hints
    std::string ui_group;
    std::string ui_tab;
    int ui_order = 0;
    bool ui_simple_mode = false;  // Show in simple mode
    bool ui_expert_mode = true;   // Show in expert mode

    ParameterDefinition() = default;

    template<typename T>
    ParameterDefinition(
        const std::string& key,
        const std::string& display_name,
        const T& default_value,
        ParameterCategory category,
        const ParameterConstraints& constraints = {}
    ) : key(key), display_name(display_name), default_value(default_value),
        current_value(default_value), category(category), constraints(constraints) {}
};

/**
 * @brief Template-based parameter registry
 */
class ParameterRegistry {
public:
    static ParameterRegistry& instance() {
        static ParameterRegistry instance;
        return instance;
    }

    /**
     * @brief Register a new parameter
     */
    template<typename T>
    void register_parameter(const std::string& key, const std::string& display_name,
                          const T& default_value, ParameterCategory category,
                          const ParameterConstraints& constraints = {}) {

        auto param = std::make_shared<ParameterDefinition>(
            key, display_name, default_value, category, constraints
        );

        parameters_[key] = param;
        category_map_[category].push_back(key);

        LOG_INFO("Registered parameter: " + key + " (" + display_name + ")");
    }

    /**
     * @brief Register parameter with physics-based calculator
     */
    template<typename T>
    void register_parameter_with_physics(
        const std::string& key,
        const std::string& display_name,
        ParameterCategory category,
        const ParameterConstraints& constraints,
        PhysicsCalculator calculator
    ) {
        auto param = std::make_shared<ParameterDefinition>();
        param->key = key;
        param->display_name = display_name;
        param->category = category;
        param->constraints = constraints;
        param->physics_calculator = calculator;

        // Calculate initial value using physics
        auto context = get_current_context();
        param->default_value = calculator(context);
        param->current_value = param->default_value;

        parameters_[key] = param;
        category_map_[category].push_back(key);

        LOG_INFO("Registered physics-based parameter: " + key);
    }

    /**
     * @brief Get parameter value (template-based)
     */
    template<typename T>
    T get_value(const std::string& key) const {
        auto it = parameters_.find(key);
        if (it == parameters_.end()) {
            throw std::runtime_error("Parameter not found: " + key);
        }

        try {
            return std::get<T>(it->second->current_value);
        } catch (const std::bad_variant_access&) {
            throw std::runtime_error("Type mismatch for parameter: " + key);
        }
    }

    /**
     * @brief Set parameter value with validation and notifications
     */
    template<typename T>
    bool set_value(const std::string& key, const T& value, bool validate = true) {
        auto it = parameters_.find(key);
        if (it == parameters_.end()) {
            LOG_ERROR("Parameter not found: " + key);
            return false;
        }

        auto& param = it->second;

        // Validate if requested
        if (validate) {
            auto result = validate_parameter(key, std::variant<bool, int, double, std::string>(value));
            if (!result) {
                for (const auto& error : result.errors) {
                    LOG_ERROR("Validation error for " + key + ": " + error);
                }
                return false;
            }
        }

        // Store old value for comparison
        auto old_value = param->current_value;
        param->current_value = value;

        // Process dependencies
        process_dependencies(key);

        // Notify change callbacks
        for (const auto& callback : param->change_callbacks) {
            callback(key, param->current_value);
        }

        LOG_DEBUG("Set parameter " + key + " = " + value_to_string(value));
        return true;
    }

    /**
     * @brief Get parameter definition
     */
    std::shared_ptr<ParameterDefinition> get_definition(const std::string& key) const {
        auto it = parameters_.find(key);
        return it != parameters_.end() ? it->second : nullptr;
    }

    /**
     * @brief Get all parameters in a category
     */
    std::vector<std::shared_ptr<ParameterDefinition>> get_parameters_by_category(ParameterCategory category) const {
        std::vector<std::shared_ptr<ParameterDefinition>> result;
        auto it = category_map_.find(category);
        if (it != category_map_.end()) {
            for (const auto& key : it->second) {
                result.push_back(parameters_.at(key));
            }
        }
        return result;
    }

    /**
     * @brief Register change callback for parameter
     */
    void register_callback(const std::string& key,
                         std::function<void(const std::string&, const std::variant<bool, int, double, std::string>&)> callback) {
        auto it = parameters_.find(key);
        if (it != parameters_.end()) {
            it->second->change_callbacks.push_back(callback);
        }
    }

    /**
     * @brief Add dependency relationship
     */
    void add_dependency(const std::string& dependent_key,
                       const std::string& dependency_key,
                       std::function<bool(const std::string&, const std::variant<bool, int, double, std::string>&)> condition,
                       std::function<void(const std::string&)> action) {

        auto it = parameters_.find(dependent_key);
        if (it != parameters_.end()) {
            ParameterDependency dep;
            dep.dependent_parameter = dependency_key;
            dep.condition = condition;
            dep.action = action;
            it->second->dependencies.push_back(dep);
        }
    }

    /**
     * @brief Validate parameter value
     */
    ValidationResult validate_parameter(const std::string& key, const std::variant<bool, int, double, std::string>& value) const {
        ValidationResult result;

        auto it = parameters_.find(key);
        if (it == parameters_.end()) {
            result.is_valid = false;
            result.errors.push_back("Parameter not found: " + key);
            return result;
        }

        const auto& param = it->second;
        const auto& constraints = param->constraints;

        // Range validation for numeric types
        if (std::holds_alternative<double>(value) || std::holds_alternative<int>(value)) {
            double val = std::holds_alternative<double>(value) ? std::get<double>(value) : static_cast<double>(std::get<int>(value));

            if (std::holds_alternative<double>(constraints.min_value)) {
                double min_val = std::get<double>(constraints.min_value);
                if (val < min_val) {
                    result.is_valid = false;
                    result.errors.push_back("Value " + std::to_string(val) + " is below minimum " + std::to_string(min_val));
                }
            }

            if (std::holds_alternative<double>(constraints.max_value)) {
                double max_val = std::get<double>(constraints.max_value);
                if (val > max_val) {
                    result.is_valid = false;
                    result.errors.push_back("Value " + std::to_string(val) + " is above maximum " + std::to_string(max_val));
                }
            }
        }

        // Custom validation
        if (param->custom_validator) {
            auto custom_result = param->custom_validator(value);
            if (!custom_result) {
                result.is_valid = false;
                result.errors.insert(result.errors.end(), custom_result.errors.begin(), custom_result.errors.end());
            }
            result.warnings.insert(result.warnings.end(), custom_result.warnings.begin(), custom_result.warnings.end());
        }

        return result;
    }

    /**
     * @brief Recalculate physics-based parameters
     */
    void recalculate_physics_parameters() {
        auto context = get_current_context();

        for (auto& [key, param] : parameters_) {
            if (param->physics_calculator) {
                auto new_value = param->physics_calculator(context);
                if (new_value != param->current_value) {
                    param->current_value = new_value;
                    LOG_DEBUG("Recalculated physics parameter: " + key);
                }
            }
        }
    }

    /**
     * @brief Export all parameters to JSON
     */
    nlohmann::json export_to_json() const {
        nlohmann::json json;

        for (const auto& [key, param] : parameters_) {
            nlohmann::json param_json;
            param_json["key"] = key;
            param_json["display_name"] = param->display_name;
            param_json["category"] = static_cast<int>(param->category);

            // Export current value based on type
            std::visit([&param_json](const auto& value) {
                param_json["value"] = value;
            }, param->current_value);

            json["parameters"].push_back(param_json);
        }

        return json;
    }

    /**
     * @brief Import parameters from JSON
     */
    bool import_from_json(const nlohmann::json& json) {
        if (!json.contains("parameters")) {
            return false;
        }

        for (const auto& param_json : json["parameters"]) {
            std::string key = param_json["key"];
            auto it = parameters_.find(key);
            if (it != parameters_.end()) {
                // Import based on type
                if (param_json["value"].is_boolean()) {
                    set_value(key, param_json["value"].get<bool>());
                } else if (param_json["value"].is_number()) {
                    if (param_json["value"].is_number_integer()) {
                        set_value(key, param_json["value"].get<int>());
                    } else {
                        set_value(key, param_json["value"].get<double>());
                    }
                } else if (param_json["value"].is_string()) {
                    set_value(key, param_json["value"].get<std::string>());
                }
            }
        }

        return true;
    }

    /**
     * @brief Get all registered parameter keys
     */
    std::vector<std::string> get_all_parameter_keys() const {
        std::vector<std::string> keys;
        for (const auto& [key, _] : parameters_) {
            keys.push_back(key);
        }
        return keys;
    }

    /**
     * @brief Get parameter count
     */
    size_t get_parameter_count() const {
        return parameters_.size();
    }

private:
    ParameterRegistry() = default;
    ~ParameterRegistry() = default;

    std::unordered_map<std::string, std::shared_ptr<ParameterDefinition>> parameters_;
    std::map<ParameterCategory, std::vector<std::string>> category_map_;

    /**
     * @brief Get current parameter context for physics calculations
     */
    std::map<std::string, std::variant<bool, int, double, std::string>> get_current_context() const {
        std::map<std::string, std::variant<bool, int, double, std::string>> context;

        for (const auto& [key, param] : parameters_) {
            context[key] = param->current_value;
        }

        return context;
    }

    /**
     * @brief Process parameter dependencies
     */
    void process_dependencies(const std::string& changed_key) {
        for (auto& [key, param] : parameters_) {
            for (const auto& dep : param->dependencies) {
                if (dep.dependent_parameter == changed_key) {
                    auto it = parameters_.find(changed_key);
                    if (it != parameters_.end() && dep.condition(changed_key, it->second->current_value)) {
                        dep.action(key);
                    }
                }
            }
        }
    }

    /**
     * @brief Convert parameter value to string for logging
     */
    std::string value_to_string(const std::variant<bool, int, double, std::string>& value) const {
        return std::visit([](const auto& val) -> std::string {
            if constexpr (std::is_same_v<decltype(val), bool>) {
                return val ? "true" : "false";
            } else if constexpr (std::is_same_v<decltype(val), std::string>) {
                return "\"" + val + "\"";
            } else {
                return std::to_string(val);
            }
        }, value);
    }
};

} // namespace config
} // namespace turbo_snail