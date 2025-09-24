/**
 * @file parameter_validator.hpp
 * @brief Comprehensive validation system for TurboSnail parameters
 *
 * Implements physics-based validation, dependency checking, and constraint enforcement
 * for the 200+ parameter system with OrcaSlicer compatibility.
 */

#pragma once

#include "parameter_registry.hpp"
#include <unordered_map>
#include <functional>
#include <sstream>

namespace turbo_snail {
namespace config {

/**
 * @brief Validation severity levels
 */
enum class ValidationSeverity {
    INFO,        // Informational message
    WARNING,     // Warning that doesn't prevent printing
    ERROR,       // Error that should be fixed before printing
    CRITICAL     // Critical error that prevents printing
};

/**
 * @brief Detailed validation result with severity levels
 */
struct DetailedValidationResult {
    bool is_valid = true;
    std::unordered_map<ValidationSeverity, std::vector<std::string>> messages;
    std::vector<std::string> parameter_warnings;
    std::vector<std::string> parameter_errors;
    std::vector<std::string> suggestions;

    // Convenience methods
    void add_message(ValidationSeverity severity, const std::string& message) {
        messages[severity].push_back(message);
        if (severity == ValidationSeverity::ERROR || severity == ValidationSeverity::CRITICAL) {
            is_valid = false;
            parameter_errors.push_back(message);
        } else if (severity == ValidationSeverity::WARNING) {
            parameter_warnings.push_back(message);
        }
    }

    bool has_errors() const { return !parameter_errors.empty(); }
    bool has_warnings() const { return !parameter_warnings.empty(); }

    std::string get_summary() const {
        std::ostringstream ss;
        ss << "Validation Summary:\n";
        ss << "  Errors: " << parameter_errors.size() << "\n";
        ss << "  Warnings: " << parameter_warnings.size() << "\n";
        ss << "  Suggestions: " << suggestions.size() << "\n";
        return ss.str();
    }
};

/**
 * @brief Physics-based validation rules
 */
class PhysicsValidator {
public:
    /**
     * @brief Validate temperature based on material properties
     */
    static DetailedValidationResult validate_temperature_range(
        const std::string& material_type,
        double nozzle_temp,
        double bed_temp
    ) {
        DetailedValidationResult result;

        // Material-specific temperature ranges
        static const std::unordered_map<std::string, std::pair<double, double>> material_ranges = {
            {"PLA", {180.0, 230.0}},
            {"ABS", {220.0, 260.0}},
            {"PETG", {220.0, 250.0}},
            {"TPU", {210.0, 240.0}},
            {"NYLON", {240.0, 280.0}},
            {"PC", {260.0, 310.0}}
        };

        auto it = material_ranges.find(material_type);
        if (it != material_ranges.end()) {
            const auto& [min_temp, max_temp] = it->second;
            if (nozzle_temp < min_temp) {
                result.add_message(ValidationSeverity::ERROR,
                    "Nozzle temperature too low for " + material_type + ": " + std::to_string(nozzle_temp) +
                    "°C < " + std::to_string(min_temp) + "°C");
            }
            if (nozzle_temp > max_temp) {
                result.add_message(ValidationSeverity::ERROR,
                    "Nozzle temperature too high for " + material_type + ": " + std::to_string(nozzle_temp) +
                    "°C > " + std::to_string(max_temp) + "°C");
            }
        }

        // Bed temperature validation
        if (material_type == "ABS" && bed_temp < 90.0) {
            result.add_message(ValidationSeverity::WARNING,
                "ABS recommended bed temperature: 90-110°C, current: " + std::to_string(bed_temp) + "°C");
        }

        return result;
    }

    /**
     * @brief Validate speed vs acceleration relationship
     */
    static DetailedValidationResult validate_speed_acceleration_relationship(
        double print_speed,
        double acceleration,
        double nozzle_diameter
    ) {
        DetailedValidationResult result;

        // Calculate theoretical maximum speed for given acceleration
        double theoretical_max_speed = std::sqrt(2.0 * acceleration * nozzle_diameter);

        if (print_speed > theoretical_max_speed * 0.8) {
            result.add_message(ValidationSeverity::WARNING,
                "Print speed may be too high for acceleration. Consider increasing acceleration or reducing speed.");
        }

        // Check for quality degradation thresholds
        if (print_speed > 100.0 && acceleration < 1500.0) {
            result.add_message(ValidationSeverity::WARNING,
                "High speeds with low acceleration may cause ringing artifacts.");
        }

        return result;
    }

    /**
     * @brief Validate cooling requirements vs layer time
     */
    static DetailedValidationResult validate_cooling_requirements(
        double layer_height,
        double print_speed,
        double fan_speed,
        double nozzle_temp
    ) {
        DetailedValidationResult result;

        // Calculate layer time
        double layer_time = layer_height / print_speed;

        // Minimum cooling requirements based on temperature
        if (nozzle_temp > 200.0 && layer_time < 8.0 && fan_speed < 50.0) {
            result.add_message(ValidationSeverity::WARNING,
                "Hot material with short layer time requires more cooling. Increase fan speed or reduce print speed.");
        }

        // Maximum cooling for small features
        if (layer_time < 5.0 && fan_speed > 80.0) {
            result.add_message(ValidationSeverity::WARNING,
                "High fan speed with very short layer time may cause cooling warping.");
        }

        return result;
    }

    /**
     * @brief Validate retraction settings
     */
    static DetailedValidationResult validate_retraction_settings(
        double retraction_distance,
        double retraction_speed,
        double nozzle_diameter
    ) {
        DetailedValidationResult result;

        // Retraction distance should be proportional to nozzle diameter
        double recommended_min = nozzle_diameter * 1.0;
        double recommended_max = nozzle_diameter * 4.0;

        if (retraction_distance < recommended_min) {
            result.add_message(ValidationSeverity::WARNING,
                "Retraction distance may be too small for effective oozing prevention.");
        }

        if (retraction_distance > recommended_max) {
            result.add_message(ValidationSeverity::WARNING,
                "Retraction distance may be too large, risking clogs and filament grinding.");
        }

        // Retraction speed validation
        if (retraction_speed > 60.0) {
            result.add_message(ValidationSeverity::WARNING,
                "High retraction speed may cause filament grinding or clogs.");
        }

        return result;
    }
};

/**
 * @brief Dependency management system
 */
class DependencyManager {
public:
    /**
     * @brief Set up parameter dependencies
     */
    static void setup_dependencies(ParameterRegistry& registry) {
        // Temperature dependencies
        registry.add_dependency("nozzle_temperature", "selected_material_type",
            [](const std::string& key, const auto& value) -> bool {
                // Always trigger when material changes
                return true;
            },
            [](const std::string& key) {
                auto& registry = ParameterRegistry::instance();
                // Update temperature based on material
                try {
                    std::string material_type = registry.get_value<std::string>("selected_material_type");
                    double new_temp = 210.0;  // Default PLA
                    if (material_type == "ABS") new_temp = 250.0;
                    else if (material_type == "PETG") new_temp = 230.0;
                    else if (material_type == "TPU") new_temp = 220.0;
                    registry.set_value("nozzle_temperature", new_temp);
                } catch (...) {}
            });

        // Fan speed dependencies
        registry.add_dependency("fan_speed", "layer_height",
            [](const std::string& key, const auto& value) -> bool {
                try {
                    double layer_height = std::get<double>(value);
                    return layer_height < 0.2;  // Thin layers need more cooling
                } catch (...) {
                    return false;
                }
            },
            [](const std::string& key) {
                auto& registry = ParameterRegistry::instance();
                try {
                    double layer_height = registry.get_value<double>("layer_height");
                    double current_fan = registry.get_value<double>("fan_speed");
                    if (layer_height < 0.2 && current_fan < 70.0) {
                        registry.set_value("fan_speed", 80.0);
                    }
                } catch (...) {}
            });

        // Acceleration dependencies
        registry.add_dependency("acceleration_print", "print_speed",
            [](const std::string& key, const auto& value) -> bool {
                try {
                    double speed = std::get<double>(value);
                    return speed > 80.0;  // High speeds need higher acceleration
                } catch (...) {
                    return false;
                }
            },
            [](const std::string& key) {
                auto& registry = ParameterRegistry::instance();
                try {
                    double print_speed = registry.get_value<double>("print_speed");
                    double current_accel = registry.get_value<double>("acceleration_print");
                    if (print_speed > 80.0 && current_accel < 1500.0) {
                        registry.set_value("acceleration_print", 2000.0);
                    }
                } catch (...) {}
            });

        // Bridge speed dependencies
        registry.add_dependency("bridge_speed", "nozzle_diameter",
            [](const std::string& key, const auto& value) -> bool {
                return true;  // Always update bridge speed when nozzle changes
            },
            [](const std::string& key) {
                auto& registry = ParameterRegistry::instance();
                try {
                    double nozzle_diameter = registry.get_value<double>("nozzle_diameter");
                    double bridge_speed = 25.0 * (0.4 / nozzle_diameter);  // Scale by nozzle size
                    registry.set_value("bridge_speed", std::round(bridge_speed * 10.0) / 10.0);
                } catch (...) {}
            });

        // Layer height dependencies
        registry.add_dependency("first_layer_height", "layer_height",
            [](const std::string& key, const auto& value) -> bool {
                return true;  // Always adjust first layer height
            },
            [](const std::string& key) {
                auto& registry = ParameterRegistry::instance();
                try {
                    double layer_height = registry.get_value<double>("layer_height");
                    double first_layer_height = std::max(layer_height * 1.5, layer_height + 0.1);
                    registry.set_value("first_layer_height", std::round(first_layer_height * 100.0) / 100.0);
                } catch (...) {}
            });
    }

    /**
     * @brief Validate parameter interdependencies
     */
    static DetailedValidationResult validate_parameter_dependencies(const ParameterRegistry& registry) {
        DetailedValidationResult result;

        try {
            // Speed vs acceleration validation
            double print_speed = registry.get_value<double>("print_speed");
            double acceleration = registry.get_value<double>("acceleration_print");
            double nozzle_diameter = registry.get_value<double>("nozzle_diameter");

            auto speed_accel_result = PhysicsValidator::validate_speed_acceleration_relationship(
                print_speed, acceleration, nozzle_diameter);
            result = merge_results(result, speed_accel_result);

            // Temperature validation
            std::string material_type = registry.get_value<std::string>("selected_material_type");
            double nozzle_temp = registry.get_value<double>("nozzle_temperature");
            double bed_temp = registry.get_value<double>("bed_temperature");

            auto temp_result = PhysicsValidator::validate_temperature_range(
                material_type, nozzle_temp, bed_temp);
            result = merge_results(result, temp_result);

            // Cooling validation
            double layer_height = registry.get_value<double>("layer_height");
            double fan_speed = registry.get_value<double>("fan_speed");

            auto cooling_result = PhysicsValidator::validate_cooling_requirements(
                layer_height, print_speed, fan_speed, nozzle_temp);
            result = merge_results(result, cooling_result);

            // Retraction validation
            double retraction_distance = registry.get_value<double>("retraction_distance");
            double retraction_speed = registry.get_value<double>("retraction_speed");

            auto retraction_result = PhysicsValidator::validate_retraction_settings(
                retraction_distance, retraction_speed, nozzle_diameter);
            result = merge_results(result, retraction_result);

        } catch (const std::exception& e) {
            result.add_message(ValidationSeverity::ERROR,
                "Dependency validation error: " + std::string(e.what()));
        }

        return result;
    }

private:
    static DetailedValidationResult merge_results(
        const DetailedValidationResult& a,
        const DetailedValidationResult& b) {
        DetailedValidationResult result = a;

        // Merge messages
        for (const auto& [severity, messages] : b.messages) {
            for (const auto& message : messages) {
                result.add_message(severity, message);
            }
        }

        // Merge suggestions
        result.suggestions.insert(result.suggestions.end(),
            b.suggestions.begin(), b.suggestions.end());

        return result;
    }
};

/**
 * @brief Comprehensive parameter validator
 */
class ParameterValidator {
public:
    /**
     * @brief Validate all parameters in the registry
     */
    static DetailedValidationResult validate_all_parameters() {
        auto& registry = ParameterRegistry::instance();
        DetailedValidationResult result;

        // Validate individual parameters
        for (const auto& key : registry.get_all_parameter_keys()) {
            auto param_def = registry.get_definition(key);
            if (param_def) {
                auto single_result = registry.validate_parameter(key, param_def->current_value);
                if (!single_result) {
                    for (const auto& error : single_result.errors) {
                        result.add_message(ValidationSeverity::ERROR, key + ": " + error);
                    }
                }
                for (const auto& warning : single_result.warnings) {
                    result.add_message(ValidationSeverity::WARNING, key + ": " + warning);
                }
            }
        }

        // Validate dependencies
        auto dependency_result = DependencyManager::validate_parameter_dependencies(registry);
        result = DependencyManager::merge_results(result, dependency_result);

        // Generate suggestions
        generate_suggestions(result);

        return result;
    }

    /**
     * @brief Validate specific parameter changes
     */
    static DetailedValidationResult validate_parameter_change(
        const std::string& key,
        const std::variant<bool, int, double, std::string>& new_value
    ) {
        auto& registry = ParameterRegistry::instance();
        DetailedValidationResult result;

        // Validate the parameter itself
        auto param_result = registry.validate_parameter(key, new_value);
        if (!param_result) {
            for (const auto& error : param_result.errors) {
                result.add_message(ValidationSeverity::ERROR, key + ": " + error);
            }
        }

        // Simulate the change and validate dependencies
        auto old_value = registry.get_value<std::variant<bool, int, double, std::string>>(key);
        registry.set_value(key, new_value, false);  // Set without validation to test dependencies

        auto dependency_result = DependencyManager::validate_parameter_dependencies(registry);
        result = DependencyManager::merge_results(result, dependency_result);

        // Restore old value
        registry.set_value(key, old_value, false);

        return result;
    }

private:
    static void generate_suggestions(DetailedValidationResult& result) {
        auto& registry = ParameterRegistry::instance();

        // High-speed printing suggestions
        try {
            double print_speed = registry.get_value<double>("print_speed");
            if (print_speed > 100.0) {
                result.suggestions.push_back("For high-speed printing, consider:");
                result.suggestions.push_back("  - Increasing acceleration to 2000+ mm/s²");
                result.suggestions.push_back("  - Using larger nozzle diameter");
                result.suggestions.push_back("  - Reducing retraction distance");
            }
        } catch (...) {}

        // Quality printing suggestions
        try {
            double layer_height = registry.get_value<double>("layer_height");
            if (layer_height < 0.15) {
                result.suggestions.push_back("For fine detail printing:");
                result.suggestions.push_back("  - Use smaller nozzle diameter (0.25-0.3mm)");
                result.suggestions.push_back("  - Increase cooling fan speed");
                result.suggestions.push_back("  - Reduce print speeds");
            }
        } catch (...) {}

        // Material-specific suggestions
        try {
            std::string material_type = registry.get_value<std::string>("selected_material_type");
            if (material_type == "ABS") {
                result.suggestions.push_back("ABS printing recommendations:");
                result.suggestions.push_back("  - Use enclosed chamber if available");
                result.suggestions.push_back("  - Bed temperature: 90-110°C");
                result.suggestions.push_back("  - Consider reducing cooling fan");
            } else if (material_type == "TPU") {
                result.suggestions.push_back("TPU printing recommendations:");
                result.suggestions.push_back("  - Reduce retraction distance");
                result.suggestions.push_back("  - Use direct drive extruder");
                result.suggestions.push_back("  - Lower print speeds");
            }
        } catch (...) {}
    }
};

} // namespace config
} // namespace turbo_snail