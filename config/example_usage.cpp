/**
 * @file example_usage.cpp
 * @brief Example usage of the unified configuration system
 */

#include "unified_config.hpp"
#include "config_types.hpp"
#include <iostream>
#include <chrono>

using namespace turbo_snail::config;

void demonstrate_basic_usage() {
    std::cout << "=== Basic Configuration Usage ===" << std::endl;

    // Get the unified configuration instance
    auto& config = UnifiedConfig::instance();

    // Set and get configuration values
    config.set("print.layer_height", 0.2);
    config.set("print.nozzle_temperature", 210.0);
    config.set("print.infill_density", 0.15);
    config.set("ui.theme", std::string("dark"));

    // Get configuration values with defaults
    double layer_height = config.get<double>("print.layer_height", 0.2);
    std::string theme = config.get<std::string>("ui.theme", std::string("default"));
    int perimeter_count = config.get<int>("print.perimeter_count", 2);

    std::cout << "Layer Height: " << layer_height << "mm" << std::endl;
    std::cout << "Theme: " << theme << std::endl;
    std::cout << "Perimeter Count: " << perimeter_count << std::endl;

    // Check if configuration exists
    if (config.has("print.support_enabled")) {
        bool support_enabled = config.get<bool>("print.support_enabled", false);
        std::cout << "Support Enabled: " << (support_enabled ? "Yes" : "No") << std::endl;
    }

    std::cout << std::endl;
}

void demonstrate_category_usage() {
    std::cout << "=== Category-based Configuration ===" << std::endl;

    auto& config = UnifiedConfig::instance();

    // Use category-based access for better organization
    config.set_category(UnifiedConfig::Categories::PRINT, "layer_height", 0.15);
    config.set_category(UnifiedConfig::Categories::PRINT, "print_speed", 60.0);
    config.set_category(UnifiedConfig::Categories::MATERIAL, "material_type", std::string("PETG"));
    config.set_category(UnifiedConfig::Categories::PRINTER, "nozzle_diameter", 0.4);

    // Access using categories
    double layer_height = config.get_category<double>(UnifiedConfig::Categories::PRINT, "layer_height", 0.2);
    std::string material_type = config.get_category<std::string>(UnifiedConfig::Categories::MATERIAL, "material_type", std::string("PLA"));

    std::cout << "Print Layer Height: " << layer_height << "mm" << std::endl;
    std::cout << "Material Type: " << material_type << std::endl;

    std::cout << std::endl;
}

void demonstrate_profile_management() {
    std::cout << "=== Profile Management ===" << std::endl;

    auto& config = UnifiedConfig::instance();

    // Get available profiles
    auto quality_presets = config.get_available_quality_presets();
    auto material_profiles = config.get_available_material_profiles();
    auto printer_profiles = config.get_available_printer_profiles();

    std::cout << "Available Quality Presets:" << std::endl;
    for (const auto& preset : quality_presets) {
        std::cout << "  - " << preset << std::endl;
    }

    std::cout << "Available Material Profiles:" << std::endl;
    for (const auto& profile : material_profiles) {
        std::cout << "  - " << profile << std::endl;
    }

    // Apply profiles
    if (!quality_presets.empty()) {
        bool success = config.apply_quality_preset(quality_presets[0]);
        std::cout << "Applied quality preset '" << quality_presets[0] << "': " << (success ? "Success" : "Failed") << std::endl;
    }

    if (!material_profiles.empty()) {
        bool success = config.apply_material_profile(material_profiles[0]);
        std::cout << "Applied material profile '" << material_profiles[0] << "': " << (success ? "Success" : "Failed") << std::endl;
    }

    std::cout << std::endl;
}

void demonstrate_validation() {
    std::cout << "=== Configuration Validation ===" << std::endl;

    auto& config = UnifiedConfig::instance();

    // Set some valid values
    config.set("print.layer_height", 0.2);
    config.set("print.print_speed", 50.0);
    config.set("print.nozzle_temperature", 210.0);

    // Validate configuration
    bool is_valid = config.validate();
    std::cout << "Configuration is valid: " << (is_valid ? "Yes" : "No") << std::endl;

    if (!is_valid) {
        auto errors = config.get_validation_errors();
        std::cout << "Validation errors:" << std::endl;
        for (const auto& error : errors) {
            std::cout << "  - " << error << std::endl;
        }
    }

    // Try setting an invalid value (will throw if validation is strict)
    try {
        config.set("print.layer_height", -0.1);  // Invalid negative layer height
        std::cout << "Set invalid layer height" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "Validation caught error: " << e.what() << std::endl;
    }

    std::cout << std::endl;
}

void demonstrate_persistence() {
    std::cout << "=== Configuration Persistence ===" << std::endl;

    auto& config = UnifiedConfig::instance();

    // Set some configuration
    config.set("print.layer_height", 0.25);
    config.set("ui.theme", std::string("light"));
    config.set("system.log_level", std::string("debug"));

    // Save to file
    bool saved = config.save_to_file("example_config.json");
    std::cout << "Configuration saved: " << (saved ? "Success" : "Failed") << std::endl;

    // Modify configuration
    config.set("print.layer_height", 0.3);

    // Load from file
    bool loaded = config.load_from_file("example_config.json");
    std::cout << "Configuration loaded: " << (loaded ? "Success" : "Failed") << std::endl;

    // Check if value was restored
    double layer_height = config.get<double>("print.layer_height", 0.2);
    std::cout << "Layer height after load: " << layer_height << "mm" << std::endl;

    std::cout << std::endl;
}

void demonstrate_callbacks() {
    std::cout << "=== Configuration Change Callbacks ===" << std::endl;

    auto& config = UnifiedConfig::instance();

    // Register a callback for configuration changes
    config.register_change_callback([](const std::string& key, const ConfigValue& old_value, const ConfigValue& new_value) {
        std::cout << "Config changed: " << key << " = " << config_utils::config_value_to_string(new_value) << std::endl;
    });

    // Make some changes to trigger callbacks
    std::cout << "Making configuration changes..." << std::endl;
    config.set("print.layer_height", 0.15);
    config.set("print.print_speed", 75.0);
    config.set("ui.theme", std::string("blue"));

    std::cout << std::endl;
}

void demonstrate_transactions() {
    std::cout << "=== Configuration Transactions ===" << std::endl;

    auto& config = UnifiedConfig::instance();

    double original_height = config.get<double>("print.layer_height", 0.2);
    std::cout << "Original layer height: " << original_height << "mm" << std::endl;

    // Start a transaction
    config.begin_transaction("Optimize for speed");

    // Make multiple changes
    config.set("print.layer_height", 0.3);
    config.set("print.print_speed", 100.0);
    config.set("print.infill_density", 0.1);

    double modified_height = config.get<double>("print.layer_height", 0.2);
    std::cout << "Modified layer height: " << modified_height << "mm" << std::endl;

    // Undo the transaction
    bool undone = config.undo();
    std::cout << "Undo successful: " << (undone ? "Yes" : "No") << std::endl;

    double restored_height = config.get<double>("print.layer_height", 0.2);
    std::cout << "Restored layer height: " << restored_height << "mm" << std::endl;

    // Redo the transaction
    bool redone = config.redo();
    std::cout << "Redo successful: " << (redone ? "Yes" : "No") << std::endl;

    double redone_height = config.get<double>("print.layer_height", 0.2);
    std::cout << "Redone layer height: " << redone_height << "mm" << std::endl;

    std::cout << std::endl;
}

int main() {
    std::cout << "TurboSnail Unified Configuration System Examples" << std::endl;
    std::cout << "===============================================" << std::endl;
    std::cout << std::endl;

    try {
        demonstrate_basic_usage();
        demonstrate_category_usage();
        demonstrate_profile_management();
        demonstrate_validation();
        demonstrate_persistence();
        demonstrate_callbacks();
        demonstrate_transactions();

        std::cout << "All examples completed successfully!" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Error running examples: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}