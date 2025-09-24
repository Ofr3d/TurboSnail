#include "parameter_validator.hpp"
#include <algorithm>
#include <cmath>

namespace turbo_snail {
namespace config {

// Implementation details for the validation system

/**
 * @brief Additional physics validation functions
 */
namespace PhysicsValidation {

    /**
     * @brief Validate volumetric flow rate limits
     */
    DetailedValidationResult validate_volumetric_flow(
        double line_width,
        double layer_height,
        double print_speed,
        double nozzle_diameter,
        double max_volumetric_flow
    ) {
        DetailedValidationResult result;

        // Calculate actual volumetric flow rate
        double actual_flow = line_width * layer_height * print_speed;

        if (actual_flow > max_volumetric_flow) {
            result.add_message(ValidationSeverity::ERROR,
                "Volumetric flow rate exceeds hotend capability: " +
                std::to_string(actual_flow) + " mm³/s > " +
                std::to_string(max_volumetric_flow) + " mm³/s");

            result.suggestions.push_back("Reduce print speed, line width, or layer height");
        }

        // Warning when approaching limits
        if (actual_flow > max_volumetric_flow * 0.8) {
            result.add_message(ValidationSeverity::WARNING,
                "Volumetric flow rate approaching hotend limit");
        }

        return result;
    }

    /**
     * @brief Validate print time estimates
     */
    DetailedValidationResult validate_print_time_feasibility(
        double estimated_time_hours,
        double layer_height,
        double print_speed
    ) {
        DetailedValidationResult result;

        // Very long prints may have reliability issues
        if (estimated_time_hours > 48.0) {
            result.add_message(ValidationSeverity::WARNING,
                "Very long print time: " + std::to_string(estimated_time_hours) + " hours");
            result.suggestions.push_back("Consider splitting into smaller parts");
            result.suggestions.push_back("Ensure stable environment and power");
        }

        // Ultra-long prints
        if (estimated_time_hours > 100.0) {
            result.add_message(ValidationSeverity::ERROR,
                "Extremely long print time: " + std::to_string(estimated_time_hours) + " hours");
            result.suggestions.push_back("Strongly recommend splitting this print");
        }

        return result;
    }

    /**
     * @brief Validate layer height vs nozzle diameter
     */
    DetailedValidationResult validate_layer_height_constraints(
        double layer_height,
        double nozzle_diameter
    ) {
        DetailedValidationResult result;

        double min_layer_height = nozzle_diameter * 0.075;  // 7.5% of nozzle diameter
        double max_layer_height = nozzle_diameter * 0.8;    // 80% of nozzle diameter

        if (layer_height < min_layer_height) {
            result.add_message(ValidationSeverity::ERROR,
                "Layer height too small for nozzle: " + std::to_string(layer_height) +
                "mm < " + std::to_string(min_layer_height) + "mm");
        }

        if (layer_height > max_layer_height) {
            result.add_message(ValidationSeverity::ERROR,
                "Layer height too large for nozzle: " + std::to_string(layer_height) +
                "mm > " + std::to_string(max_layer_height) + "mm");
        }

        // Quality warnings
        if (layer_height < nozzle_diameter * 0.25) {
            result.add_message(ValidationSeverity::WARNING,
                "Very fine layer height may require slower speeds and increased cooling");
        }

        if (layer_height > nozzle_diameter * 0.6) {
            result.add_message(ValidationSeverity::WARNING,
                "Thick layer height may reduce surface quality and detail");
        }

        return result;
    }

    /**
     * @brief Validate extrusion width constraints
     */
    DetailedValidationResult validate_extrusion_width(
        double extrusion_width,
        double nozzle_diameter
    ) {
        DetailedValidationResult result;

        double min_width = nozzle_diameter * 0.6;
        double max_width = nozzle_diameter * 2.0;

        if (extrusion_width < min_width) {
            result.add_message(ValidationSeverity::ERROR,
                "Extrusion width too small: " + std::to_string(extrusion_width) +
                "mm < " + std::to_string(min_width) + "mm");
        }

        if (extrusion_width > max_width) {
            result.add_message(ValidationSeverity::ERROR,
                "Extrusion width too large: " + std::to_string(extrusion_width) +
                "mm > " + std::to_string(max_width) + "mm");
        }

        return result;
    }

    /**
     * @brief Validate support settings
     */
    DetailedValidationResult validate_support_settings(
        bool enable_support,
        double support_overhang_threshold,
        double support_density,
        std::string support_pattern
    ) {
        DetailedValidationResult result;

        if (!enable_support) {
            return result;  // No validation needed if supports disabled
        }

        // Overhang threshold validation
        if (support_overhang_threshold < 30.0) {
            result.add_message(ValidationSeverity::WARNING,
                "Low overhang threshold may generate excessive support material");
        }

        if (support_overhang_threshold > 70.0) {
            result.add_message(ValidationSeverity::WARNING,
                "High overhang threshold may miss areas that need support");
        }

        // Support density validation
        if (support_density < 0.05) {
            result.add_message(ValidationSeverity::ERROR,
                "Support density too low for effective support");
        }

        if (support_density > 0.5) {
            result.add_message(ValidationSeverity::WARNING,
                "Very high support density may be difficult to remove");
        }

        // Pattern-specific validation
        if (support_pattern == "tree" || support_pattern == "organic") {
            if (support_density > 0.3) {
                result.add_message(ValidationSeverity::WARNING,
                    "Tree/organic supports generally work best with lower density");
            }
        }

        return result;
    }
}

/**
 * @brief Initialize the validation system
 */
void initialize_validation_system() {
    auto& registry = ParameterRegistry::instance();

    // Set up parameter dependencies
    DependencyManager::setup_dependencies(registry);

    // Register custom validators for complex parameters

    // Custom validator for volumetric flow
    registry.register_callback("print_speed", [](const std::string& key, const auto& value) {
        auto& registry = ParameterRegistry::instance();
        try {
            double print_speed = std::get<double>(value);
            double line_width = registry.get_value<double>("line_width");
            double layer_height = registry.get_value<double>("layer_height");
            double nozzle_diameter = registry.get_value<double>("nozzle_diameter");
            double max_flow = registry.get_value<double>("volumetric_flow_limit");

            auto flow_result = PhysicsValidation::validate_volumetric_flow(
                line_width, layer_height, print_speed, nozzle_diameter, max_flow);

            if (!flow_result) {
                for (const auto& error : flow_result.errors) {
                    LOG_ERROR("Flow validation error: " + error);
                }
            }
        } catch (...) {}
    });

    // Custom validator for layer height
    registry.register_callback("layer_height", [](const std::string& key, const auto& value) {
        auto& registry = ParameterRegistry::instance();
        try {
            double layer_height = std::get<double>(value);
            double nozzle_diameter = registry.get_value<double>("nozzle_diameter");

            auto layer_result = PhysicsValidation::validate_layer_height_constraints(
                layer_height, nozzle_diameter);

            if (!layer_result) {
                for (const auto& error : layer_result.errors) {
                    LOG_ERROR("Layer height validation error: " + error);
                }
            }
        } catch (...) {}
    });

    // Custom validator for extrusion width
    registry.register_callback("line_width", [](const std::string& key, const auto& value) {
        auto& registry = ParameterRegistry::instance();
        try {
            double line_width = std::get<double>(value);
            double nozzle_diameter = registry.get_value<double>("nozzle_diameter");

            auto width_result = PhysicsValidation::validate_extrusion_width(
                line_width, nozzle_diameter);

            if (!width_result) {
                for (const auto& error : width_result.errors) {
                    LOG_ERROR("Extrusion width validation error: " + error);
                }
            }
        } catch (...) {}
    });

    // Custom validator for support settings
    registry.register_callback("enable_support", [](const std::string& key, const auto& value) {
        auto& registry = ParameterRegistry::instance();
        try {
            bool enable_support = std::get<bool>(value);
            double overhang_threshold = registry.get_value<double>("support_overhang_threshold");
            double support_density = registry.get_value<double>("support_density");
            std::string support_pattern = registry.get_value<std::string>("support_pattern");

            auto support_result = PhysicsValidation::validate_support_settings(
                enable_support, overhang_threshold, support_density, support_pattern);

            if (!support_result) {
                for (const auto& error : support_result.errors) {
                    LOG_ERROR("Support validation error: " + error);
                }
            }
        } catch (...) {}
    });

    LOG_INFO("Validation system initialized with physics-based rules");
}

/**
 * @brief Get parameter validation report
 */
DetailedValidationResult get_parameter_validation_report() {
    return ParameterValidator::validate_all_parameters();
}

/**
 * @brief Validate configuration before slicing
 */
bool validate_configuration_for_slicing() {
    auto result = ParameterValidator::validate_all_parameters();

    if (!result) {
        LOG_ERROR("Configuration validation failed:");
        for (const auto& error : result.parameter_errors) {
            LOG_ERROR("  " + error);
        }
        return false;
    }

    if (result.has_warnings()) {
        LOG_WARNING("Configuration validation warnings:");
        for (const auto& warning : result.parameter_warnings) {
            LOG_WARNING("  " + warning);
        }
    }

    LOG_INFO("Configuration validation passed");
    return true;
}

} // namespace config
} // namespace turbo_snail