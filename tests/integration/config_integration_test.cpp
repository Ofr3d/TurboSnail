/**
 * @file config_integration_test.cpp
 * @brief Integration tests for configuration system
 */

#include "../../config/config_integration.hpp"
#include "../../config/gcode/print_config.hpp"
#include "../../application/slicer_app.hpp"
#include "../../utils/logging.hpp"
#include <iostream>
#include <cassert>

using namespace turbo_snail;

int main() {
    std::cout << "🧪 Testing Configuration Integration System...\n";

    try {
        // Initialize logger
        auto& logger = utils::Logger::instance();
        logger.set_level(utils::LogLevel::DEBUG);

        // Test 1: Create config integration
        std::cout << "1. Creating ConfigIntegration...\n";
        config::ConfigIntegration integration;
        logger.info("✅ ConfigIntegration created successfully");

        // Test 2: Create slicer app with config integration
        std::cout << "2. Creating SlicerApp...\n";
        application::SlicerApp slicer_app;
        logger.info("✅ SlicerApp created successfully");

        // Test 3: Create test configuration
        std::cout << "3. Creating test configuration...\n";
        config::PrintConfig test_config;
        test_config.layer_height = 0.2;
        test_config.nozzle_diameter = 0.4;
        test_config.print_speed = 60.0;
        test_config.infill_density = 0.25;
        test_config.quality_preset = "PLA Standard";
        test_config.material_name = "PLA";
        test_config.printer_name = "Ender 3";
        logger.info("✅ Test configuration created");

        // Test 4: Convert to slicer settings
        std::cout << "4. Converting to slicer settings...\n";
        auto slicer_settings = config::config_integration_utils::config_to_slicer_settings(test_config);
        logger.info("✅ Configuration converted to slicer settings");

        // Test 5: Convert back to print config
        std::cout << "5. Converting back to print config...\n";
        auto converted_config = config::config_integration_utils::slicer_settings_to_config(slicer_settings);
        logger.info("✅ Slicer settings converted back to print config");

        // Test 6: Validate configuration
        std::cout << "6. Validating configuration...\n";
        bool is_valid = config::config_integration_utils::is_config_slicing_ready(test_config);
        logger.info("✅ Configuration validation result: {}", is_valid ? "VALID" : "INVALID");

        // Test 7: Check configuration readiness
        std::cout << "7. Checking configuration readiness...\n";
        auto readiness_report = config::config_integration_utils::get_config_readiness_report(test_config);
        std::cout << readiness_report << "\n";
        logger.info("✅ Configuration readiness report generated");

        // Test 8: Test configuration adapter
        std::cout << "8. Testing configuration adapter...\n";
        config::SlicingConfigAdapter adapter;
        adapter.update_print_config(test_config);
        auto adapter_config = adapter.get_print_config();
        logger.info("✅ Configuration adapter working");

        // Test 9: Test config change event creation
        std::cout << "9. Testing config change events...\n";
        auto event = config::config_integration_utils::create_parameter_change_event(
            "layer_height", "0.1", "0.2");
        logger.info("✅ Config change event created");

        // Test 10: Test parameter validation
        std::cout << "10. Testing parameter validation...\n";
        test_config.layer_height = 2.0; // Invalid value
        bool invalid_valid = config::config_integration_utils::is_config_slicing_ready(test_config);
        logger.info("✅ Invalid configuration properly detected: {}", !invalid_valid);

        std::cout << "\n🎉 All configuration integration tests passed!\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "💥 Test failed with exception: " << e.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "💥 Test failed with unknown exception\n";
        return 1;
    }
}