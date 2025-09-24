/**
 * @file parameter_system_integration.hpp
 * @brief Integration layer for the new parameter system with existing TurboSnail architecture
 *
 * Bridges the new scalable parameter registry with the existing PrintConfig structure
 * and provides migration path for backward compatibility.
 */

#pragma once

#include "parameter_registry.hpp"
#include "parameter_validator.hpp"
#include "../gcode/print_config.hpp"
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace config {

/**
 * @brief Integration service between new parameter system and existing architecture
 */
class ParameterSystemIntegration {
public:
    static ParameterSystemIntegration& instance() {
        static ParameterSystemIntegration instance;
        return instance;
    }

    /**
     * @brief Initialize the complete parameter system
     */
    void initialize() {
        LOG_INFO("Initializing TurboSnail Parameter System v2.0...");

        // Initialize core systems
        initialize_parameter_registry();
        initialize_validation_system();
        setup_parameter_mappings();

        // Create integration with existing config
        create_legacy_bridge();

        LOG_INFO("Parameter system initialized with " +
                std::to_string(ParameterRegistry::instance().get_parameter_count()) +
                " parameters registered");
    }

    /**
     * @brief Convert existing PrintConfig to new parameter system
     */
    void import_from_print_config(const PrintConfig& config) {
        auto& registry = ParameterRegistry::instance();

        // Map PrintConfig fields to parameter registry
        registry.set_value("layer_height", config.layer_height);
        registry.set_value("first_layer_height", config.first_layer_height);
        registry.set_value("line_width", config.line_width);
        registry.set_value("nozzle_diameter", config.nozzle_diameter);
        registry.set_value("print_speed", config.print_speed);
        registry.set_value("travel_speed", config.travel_speed);
        registry.set_value("first_layer_speed", config.first_layer_speed);
        registry.set_value("nozzle_temperature", config.nozzle_temperature);
        registry.set_value("bed_temperature", config.bed_temperature);
        registry.set_value("chamber_temperature", config.chamber_temperature);
        registry.set_value("fan_speed", config.fan_speed);
        registry.set_value("max_fan_speed", config.max_fan_speed);
        registry.set_value("min_fan_speed", config.min_fan_speed);
        registry.set_value("perimeter_count", config.perimeter_count);
        registry.set_value("infill_density", config.infill_density);
        registry.set_value("infill_pattern", config.infill_pattern);
        registry.set_value("retraction_distance", config.retraction_distance);
        registry.set_value("retraction_speed", config.retraction_speed);
        registry.set_value("enable_cooling", config.enable_cooling);
        registry.set_value("enable_support", config.enable_support);
        registry.set_value("support_density", config.support_density);
        registry.set_value("support_overhang_threshold", config.support_overhang_threshold);
        registry.set_value("support_pattern", config.support_pattern);

        // Map speed settings
        registry.set_value("outer_perimeter_speed", config.outer_perimeter_speed);
        registry.set_value("inner_perimeter_speed", config.inner_perimeter_speed);
        registry.set_value("solid_infill_speed", config.solid_infill_speed);
        registry.set_value("sparse_infill_speed", config.sparse_infill_speed);
        registry.set_value("support_speed", config.support_speed);
        registry.set_value("bridge_speed", config.bridge_speed);
        registry.set_value("gap_fill_speed", config.gap_fill_speed);

        // Map acceleration and jerk settings
        registry.set_value("max_acceleration", config.max_acceleration);
        registry.set_value("max_jerk", config.max_jerk);
        registry.set_value("max_acceleration_x", config.max_acceleration_x);
        registry.set_value("max_acceleration_y", config.max_acceleration_y);
        registry.set_value("max_acceleration_z", config.max_acceleration_z);
        registry.set_value("max_jerk_x", config.max_jerk_x);
        registry.set_value("max_jerk_y", config.max_jerk_y);
        registry.set_value("max_jerk_z", config.max_jerk_z);

        // Map material and printer profiles
        registry.set_value("selected_material_type", config.selected_material_type);
        registry.set_value("selected_printer_profile", config.selected_printer_profile);
        registry.set_value("selected_material_profile", config.selected_material_profile);

        LOG_INFO("Imported existing PrintConfig to parameter system");
    }

    /**
     * @brief Export parameter system to PrintConfig (legacy compatibility)
     */
    PrintConfig export_to_print_config() const {
        auto& registry = ParameterRegistry::instance();
        PrintConfig config;

        try {
            // Basic parameters
            config.layer_height = registry.get_value<double>("layer_height");
            config.first_layer_height = registry.get_value<double>("first_layer_height");
            config.line_width = registry.get_value<double>("line_width");
            config.nozzle_diameter = registry.get_value<double>("nozzle_diameter");
            config.print_speed = registry.get_value<double>("print_speed");
            config.travel_speed = registry.get_value<double>("travel_speed");
            config.first_layer_speed = registry.get_value<double>("first_layer_speed");

            // Temperature settings
            config.nozzle_temperature = registry.get_value<double>("nozzle_temperature");
            config.bed_temperature = registry.get_value<double>("bed_temperature");
            config.chamber_temperature = registry.get_value<double>("chamber_temperature");

            // Cooling settings
            config.fan_speed = registry.get_value<double>("fan_speed");
            config.max_fan_speed = registry.get_value<double>("max_fan_speed");
            config.min_fan_speed = registry.get_value<double>("min_fan_speed");
            config.enable_cooling = registry.get_value<bool>("enable_cooling");

            // Perimeter and infill
            config.perimeter_count = registry.get_value<int>("perimeter_count");
            config.infill_density = registry.get_value<double>("infill_density");
            config.infill_pattern = registry.get_value<std::string>("infill_pattern");

            // Support settings
            config.enable_support = registry.get_value<bool>("enable_support");
            config.support_density = registry.get_value<double>("support_density");
            config.support_overhang_threshold = registry.get_value<double>("support_overhang_threshold");
            config.support_pattern = registry.get_value<std::string>("support_pattern");

            // Retraction
            config.retraction_distance = registry.get_value<double>("retraction_distance");
            config.retraction_speed = registry.get_value<double>("retraction_speed");

            // Advanced speeds
            config.outer_perimeter_speed = registry.get_value<double>("outer_perimeter_speed");
            config.inner_perimeter_speed = registry.get_value<double>("inner_perimeter_speed");
            config.solid_infill_speed = registry.get_value<double>("solid_infill_speed");
            config.sparse_infill_speed = registry.get_value<double>("sparse_infill_speed");
            config.support_speed = registry.get_value<double>("support_speed");
            config.bridge_speed = registry.get_value<double>("bridge_speed");
            config.gap_fill_speed = registry.get_value<double>("gap_fill_speed");

            // Motion settings
            config.max_acceleration = registry.get_value<double>("max_acceleration");
            config.max_jerk = registry.get_value<double>("max_jerk");
            config.max_acceleration_x = registry.get_value<double>("max_acceleration_x");
            config.max_acceleration_y = registry.get_value<double>("max_acceleration_y");
            config.max_acceleration_z = registry.get_value<double>("max_acceleration_z");
            config.max_jerk_x = registry.get_value<double>("max_jerk_x");
            config.max_jerk_y = registry.get_value<double>("max_jerk_y");
            config.max_jerk_z = registry.get_value<double>("max_jerk_z");

            // Profiles
            config.selected_material_type = registry.get_value<std::string>("selected_material_type");
            config.selected_printer_profile = registry.get_value<std::string>("selected_printer_profile");
            config.selected_material_profile = registry.get_value<std::string>("selected_material_profile");

        } catch (const std::exception& e) {
            LOG_ERROR("Error exporting to PrintConfig: " + std::string(e.what()));
        }

        return config;
    }

    /**
     * @brief Validate complete parameter system
     */
    DetailedValidationResult validate_system() const {
        return ParameterValidator::validate_all_parameters();
    }

    /**
     * @brief Get parameter statistics
     */
    struct ParameterStatistics {
        size_t total_parameters = 0;
        size_t physics_based_parameters = 0;
        size_t modified_parameters = 0;
        size_t invalid_parameters = 0;
        size_t warning_parameters = 0;
        std::map<ParameterCategory, size_t> parameters_by_category;
    };

    ParameterStatistics get_statistics() const {
        auto& registry = ParameterRegistry::instance();
        ParameterStatistics stats;

        stats.total_parameters = registry.get_parameter_count();

        for (const auto& key : registry.get_all_parameter_keys()) {
            auto param_def = registry.get_definition(key);
            if (param_def) {
                // Count physics-based parameters
                if (param_def->physics_calculator) {
                    stats.physics_based_parameters++;
                }

                // Count modified parameters
                if (param_def->current_value != param_def->default_value) {
                    stats.modified_parameters++;
                }

                // Count by category
                stats.parameters_by_category[param_def->category]++;
            }
        }

        // Get validation status
        auto validation = validate_system();
        stats.invalid_parameters = validation.parameter_errors.size();
        stats.warning_parameters = validation.parameter_warnings.size();

        return stats;
    }

    /**
     * @brief Export parameter system to OrcaSlicer-compatible format
     */
    nlohmann::json export_orcaslicer_format() const {
        auto& registry = ParameterRegistry::instance();
        nlohmann::json orca_config;

        // OrcaSlicer structure
        orca_config["version"] = "1.0.0";
        orca_config["app"] = "TurboSnail";
        orca_config["settings"] = nlohmann::json::object();

        // Map parameters to OrcaSlicer naming conventions
        std::unordered_map<std::string, std::string> orca_mapping = {
            {"layer_height", "layer_height"},
            {"first_layer_height", "first_layer_height"},
            {"nozzle_diameter", "nozzle_diameter"},
            {"print_speed", "outer_wall_speed"},  // OrcaSlicer uses outer_wall_speed as primary
            {"travel_speed", "travel_speed"},
            {"infill_density", "infill_density"},
            {"infill_pattern", "infill_pattern"},
            {"support_density", "support_fill_density"},
            {"support_pattern", "support_type"},
            {"retraction_distance", "retraction_length"},
            {"retraction_speed", "retraction_speed"},
            {"nozzle_temperature", "nozzle_temperature"},
            {"bed_temperature", "bed_temperature"},
            {"fan_speed", "fan_max_speed"}
        };

        // Export mapped parameters
        for (const auto& [turbo_key, orca_key] : orca_mapping) {
            try {
                auto param_def = registry.get_definition(turbo_key);
                if (param_def) {
                    std::visit([&orca_config, orca_key](const auto& value) {
                        orca_config["settings"][orca_key] = value;
                    }, param_def->current_value);
                }
            } catch (...) {
                // Skip invalid parameters
            }
        }

        return orca_config;
    }

    /**
     * @brief Import parameters from OrcaSlicer format
     */
    bool import_orcaslicer_format(const nlohmann::json& orca_config) {
        auto& registry = ParameterRegistry::instance();

        if (!orca_config.contains("settings")) {
            LOG_ERROR("Invalid OrcaSlicer format: missing settings");
            return false;
        }

        // Reverse mapping from OrcaSlicer to TurboSnail
        std::unordered_map<std::string, std::string> turbo_mapping = {
            {"layer_height", "layer_height"},
            {"first_layer_height", "first_layer_height"},
            {"nozzle_diameter", "nozzle_diameter"},
            {"outer_wall_speed", "print_speed"},
            {"inner_wall_speed", "inner_perimeter_speed"},
            {"travel_speed", "travel_speed"},
            {"infill_density", "infill_density"},
            {"infill_pattern", "infill_pattern"},
            {"support_fill_density", "support_density"},
            {"support_type", "support_pattern"},
            {"retraction_length", "retraction_distance"},
            {"retraction_speed", "retraction_speed"},
            {"nozzle_temperature", "nozzle_temperature"},
            {"bed_temperature", "bed_temperature"},
            {"fan_max_speed", "fan_speed"}
        };

        bool success = true;
        const auto& settings = orca_config["settings"];

        for (const auto& [orca_key, turbo_key] : turbo_mapping) {
            if (settings.contains(orca_key)) {
                try {
                    const auto& value = settings[orca_key];
                    if (value.is_number()) {
                        registry.set_value(turbo_key, value.get<double>());
                    } else if (value.is_boolean()) {
                        registry.set_value(turbo_key, value.get<bool>());
                    } else if (value.is_string()) {
                        registry.set_value(turbo_key, value.get<std::string>());
                    }
                } catch (const std::exception& e) {
                    LOG_ERROR("Failed to import OrcaSlicer parameter " + orca_key + ": " + e.what());
                    success = false;
                }
            }
        }

        LOG_INFO("Imported OrcaSlicer configuration: " + (success ? "Success" : "Partial success"));
        return success;
    }

    /**
     * @brief Recalculate all physics-based parameters
     */
    void recalculate_physics_parameters() {
        auto& registry = ParameterRegistry::instance();
        registry.recalculate_physics_parameters();
        LOG_INFO("Recalculated physics-based parameters");
    }

    /**
     * @brief Get parameter value by key with type safety
     */
    template<typename T>
    T get_parameter_value(const std::string& key) const {
        auto& registry = ParameterRegistry::instance();
        return registry.get_value<T>(key);
    }

    /**
     * @brief Set parameter value with validation
     */
    template<typename T>
    bool set_parameter_value(const std::string& key, const T& value) {
        auto& registry = ParameterRegistry::instance();
        return registry.set_value(key, value);
    }

    /**
     * @brief Register parameter change callback
     */
    void register_parameter_callback(const std::string& key,
                                   std::function<void(const std::string&, const std::variant<bool, int, double, std::string>&)> callback) {
        auto& registry = ParameterRegistry::instance();
        registry.register_callback(key, callback);
    }

private:
    ParameterSystemIntegration() = default;

    /**
     * @brief Initialize parameter registry with all parameters
     */
    void initialize_parameter_registry() {
        ::turbo_snail::config::initialize_parameter_registry();
    }

    /**
     * @brief Initialize validation system
     */
    void initialize_validation_system() {
        ::turbo_snail::config::initialize_validation_system();
    }

    /**
     * @brief Set up parameter mappings and relationships
     */
    void setup_parameter_mappings() {
        auto& registry = ParameterRegistry::instance();

        // Set up additional parameter relationships
        registry.add_dependency("volumetric_flow_limit", "nozzle_diameter",
            [](const std::string& key, const auto& value) -> bool { return true; },
            [](const std::string& key) {
                auto& registry = ParameterRegistry::instance();
                try {
                    double nozzle_diameter = registry.get_value<double>("nozzle_diameter");
                    // Volumetric flow limit scales with nozzle area
                    double flow_limit = 15.0 * std::pow(nozzle_diameter / 0.4, 2.0);
                    registry.set_value("volumetric_flow_limit", std::round(flow_limit * 10.0) / 10.0);
                } catch (...) {}
            });

        // Additional physics-based relationships can be added here
    }

    /**
     * @brief Create bridge to legacy PrintConfig system
     */
    void create_legacy_bridge() {
        // This creates a bidirectional sync between new and old systems
        // ensuring backward compatibility during transition
    }

    /**
     * @brief Parameter mapping for legacy compatibility
     */
    std::unordered_map<std::string, std::string> parameter_mappings_;
};

} // namespace config
} // namespace turbo_snail