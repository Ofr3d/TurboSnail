#include "parameter_system_integration.hpp"
#include <iomanip>

namespace turbo_snail {
namespace config {

/**
 * @brief Demo function to showcase the parameter system capabilities
 */
void demo_parameter_system() {
    LOG_INFO("=== TurboSnail Parameter System Demo ===");

    auto& integration = ParameterSystemIntegration::instance();
    integration.initialize();

    // Show system statistics
    auto stats = integration.get_statistics();
    LOG_INFO("Parameter System Statistics:");
    LOG_INFO("  Total Parameters: " + std::to_string(stats.total_parameters));
    LOG_INFO("  Physics-Based: " + std::to_string(stats.physics_based_parameters));
    LOG_INFO("  Modified: " + std::to_string(stats.modified_parameters));
    LOG_INFO("  Invalid: " + std::to_string(stats.invalid_parameters));
    LOG_INFO("  Warnings: " + std::to_string(stats.warning_parameters));

    LOG_INFO("\nParameters by Category:");
    for (const auto& [category, count] : stats.parameters_by_category) {
        std::string category_name = "Unknown";
        switch (category) {
            case ParameterCategory::BASIC: category_name = "Basic"; break;
            case ParameterCategory::COOLING: category_name = "Cooling"; break;
            case ParameterCategory::MOTION: category_name = "Motion"; break;
            case ParameterCategory::QUALITY: category_name = "Quality"; break;
            case ParameterCategory::SUPPORT: category_name = "Support"; break;
            default: break;
        }
        LOG_INFO("  " + category_name + ": " + std::to_string(count));
    }

    // Demonstrate physics calculations
    LOG_INFO("\n=== Physics Calculations Demo ===");

    // Test nozzle temperature physics
    LOG_INFO("Testing nozzle temperature physics...");
    integration.set_parameter_value("selected_material_type", std::string("PLA"));
    double pla_temp = integration.get_parameter_value<double>("nozzle_temperature");
    LOG_INFO("PLA nozzle temperature: " + std::to_string(pla_temp) + "°C");

    integration.set_parameter_value("selected_material_type", std::string("ABS"));
    double abs_temp = integration.get_parameter_value<double>("nozzle_temperature");
    LOG_INFO("ABS nozzle temperature: " + std::to_string(abs_temp) + "°C");

    // Test bridge speed physics
    LOG_INFO("\nTesting bridge speed physics...");
    integration.set_parameter_value("nozzle_diameter", 0.4);
    double bridge_speed_04 = integration.get_parameter_value<double>("bridge_speed");
    LOG_INFO("Bridge speed (0.4mm nozzle): " + std::to_string(bridge_speed_04) + " mm/s");

    integration.set_parameter_value("nozzle_diameter", 0.6);
    double bridge_speed_06 = integration.get_parameter_value<double>("bridge_speed");
    LOG_INFO("Bridge speed (0.6mm nozzle): " + std::to_string(bridge_speed_06) + " mm/s");

    // Test validation system
    LOG_INFO("\n=== Validation System Demo ===");

    // Test invalid configuration
    LOG_INFO("Testing invalid configuration...");
    integration.set_parameter_value("nozzle_temperature", 500.0);  // Too high
    integration.set_parameter_value("print_speed", 200.0);         // Too high for default acceleration

    auto validation_result = integration.validate_system();
    LOG_INFO("Validation Result: " + std::string(validation_result ? "PASSED" : "FAILED"));
    LOG_INFO("Errors: " + std::to_string(validation_result.parameter_errors.size()));
    LOG_INFO("Warnings: " + std::to_string(validation_result.parameter_warnings.size()));

    for (const auto& error : validation_result.parameter_errors) {
        LOG_ERROR("  " + error);
    }

    for (const auto& warning : validation_result.parameter_warnings) {
        LOG_WARNING("  " + warning);
    }

    // Test valid configuration
    LOG_INFO("\nTesting valid configuration...");
    integration.set_parameter_value("nozzle_temperature", 210.0);
    integration.set_parameter_value("print_speed", 50.0);

    validation_result = integration.validate_system();
    LOG_INFO("Validation Result: " + std::to_string(validation_result ? "PASSED" : "FAILED"));

    // Test parameter callbacks
    LOG_INFO("\n=== Parameter Callbacks Demo ===");

    integration.register_parameter_callback("layer_height",
        [](const std::string& key, const auto& value) {
            try {
                double layer_height = std::get<double>(value);
                LOG_INFO("Layer height changed to: " + std::to_string(layer_height) + " mm");
            } catch (...) {}
        });

    integration.set_parameter_value("layer_height", 0.15);

    // Test import/export
    LOG_INFO("\n=== Import/Export Demo ===");

    // Export to JSON
    auto& registry = ParameterRegistry::instance();
    auto json_export = registry.export_to_json();
    LOG_INFO("Exported JSON with " + std::to_string(json_export["parameters"].size()) + " parameters");

    // Test OrcaSlicer compatibility
    auto orca_export = integration.export_orcaslicer_format();
    LOG_INFO("Exported OrcaSlicer-compatible configuration");

    // Import back
    bool import_success = integration.import_orcaslicer_format(orca_export);
    LOG_INFO("Import back success: " + std::string(import_success ? "YES" : "NO"));

    LOG_INFO("\n=== Parameter System Demo Complete ===");
}

/**
 * @brief Initialize the parameter system with production defaults
 */
void initialize_production_parameter_system() {
    LOG_INFO("Initializing TurboSnail Production Parameter System...");

    auto& integration = ParameterSystemIntegration::instance();
    integration.initialize();

    // Set production-grade defaults
    integration.set_parameter_value("selected_material_type", std::string("PLA"));
    integration.set_parameter_value("layer_height", 0.2);
    integration.set_parameter_value("nozzle_diameter", 0.4);
    integration.set_parameter_value("print_speed", 50.0);
    integration.set_parameter_value("infill_density", 0.15);
    integration.set_parameter_value("perimeter_count", 2);
    integration.set_parameter_value("enable_cooling", true);
    integration.set_parameter_value("enable_support", true);

    // Enable physics calculations
    integration.recalculate_physics_parameters();

    // Validate initial configuration
    auto validation = integration.validate_system();
    if (validation) {
        LOG_INFO("Production parameter system initialized successfully");
    } else {
        LOG_ERROR("Production parameter system initialization failed");
        for (const auto& error : validation.parameter_errors) {
            LOG_ERROR("  " + error);
        }
    }

    LOG_INFO("Ready for commercial-grade 3D slicing with " +
            std::to_string(integration.get_statistics().total_parameters) + " parameters");
}

/**
 * @brief Get parameter system summary for UI display
 */
std::string get_parameter_system_summary() {
    auto& integration = ParameterSystemIntegration::instance();
    auto stats = integration.get_statistics();

    std::ostringstream ss;
    ss << "TurboSnail Parameter System v2.0\n";
    ss << "================================\n";
    ss << "Total Parameters: " << stats.total_parameters << "\n";
    ss << "Physics-Based: " << stats.physics_based_parameters << " (" <<
       std::round((double)stats.physics_based_parameters / stats.total_parameters * 100) << "%)\n";
    ss << "Current Status: " << (stats.invalid_parameters == 0 ? "VALID" : "INVALID") << "\n";
    ss << "Validation Issues: " << (stats.invalid_parameters + stats.warning_parameters) << "\n";
    ss << "Modified from Defaults: " << stats.modified_parameters << "\n\n";

    ss << "Parameter Categories:\n";
    for (const auto& [category, count] : stats.parameters_by_category) {
        std::string category_name;
        switch (category) {
            case ParameterCategory::BASIC: category_name = "Basic Settings"; break;
            case ParameterCategory::COOLING: category_name = "Cooling System"; break;
            case ParameterCategory::MOTION: category_name = "Motion Dynamics"; break;
            case ParameterCategory::QUALITY: category_name = "Quality Optimization"; break;
            case ParameterCategory::SUPPORT: category_name = "Support Structures"; break;
            case ParameterCategory::ADHESION: category_name = "Bed Adhesion"; break;
            case ParameterCategory::ADVANCED: category_name = "Advanced Settings"; break;
            case ParameterCategory::MATERIAL: category_name = "Material Settings"; break;
            case ParameterCategory::PRINTER: category_name = "Printer Settings"; break;
            case ParameterCategory::EXPERIMENTAL: category_name = "Experimental"; break;
            default: category_name = "Other"; break;
        }
        ss << "  " << category_name << ": " << count << " parameters\n";
    }

    return ss.str();
}

/**
 * @brief Migrate existing PrintConfig to new parameter system
 */
bool migrate_print_config_to_new_system(const PrintConfig& old_config) {
    LOG_INFO("Migrating existing PrintConfig to new parameter system...");

    auto& integration = ParameterSystemIntegration::instance();
    integration.initialize();

    try {
        // Import old configuration
        integration.import_from_print_config(old_config);

        // Recalculate physics-based parameters with new defaults
        integration.recalculate_physics_parameters();

        // Validate migrated configuration
        auto validation = integration.validate_system();

        if (validation) {
            LOG_INFO("Migration completed successfully");
            if (validation.has_warnings()) {
                LOG_INFO("Migration warnings:");
                for (const auto& warning : validation.parameter_warnings) {
                    LOG_WARNING("  " + warning);
                }
            }
            return true;
        } else {
            LOG_ERROR("Migration failed with validation errors");
            for (const auto& error : validation.parameter_errors) {
                LOG_ERROR("  " + error);
            }
            return false;
        }

    } catch (const std::exception& e) {
        LOG_ERROR("Migration failed with exception: " + std::string(e.what()));
        return false;
    }
}

} // namespace config
} // namespace turbo_snail