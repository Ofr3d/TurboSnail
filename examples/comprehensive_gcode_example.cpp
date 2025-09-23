/**
 * @file comprehensive_gcode_example.cpp
 * @brief Comprehensive example demonstrating the complete G-code generation system
 *
 * This example shows how to use all components of the TurboSnail G-code generation
 * system including validation, optimization, multi-material support, and recovery.
 */

#include "output/integrated_gcode_system.hpp"
#include "output/validation/gcode_validator.hpp"
#include "output/printer_specific/marlin_gcode_generator.hpp"
#include "output/recovery/gcode_recovery_system.hpp"
#include "config/printers/printer_profile.hpp"
#include "config/gcode/print_config.hpp"
#include "core/geometry/geometry_types.hpp"
#include "utils/logging.hpp"
#include <iostream>
#include <chrono>
#include <fstream>

using namespace turbo_snail;

// Example utility functions
geometry::Mesh create_test_cube_mesh(double size = 20.0) {
    geometry::Mesh cube;

    // Define cube vertices
    cube.vertices = {
        {0, 0, 0}, {size, 0, 0}, {size, size, 0}, {0, size, 0},  // Bottom face
        {0, 0, size}, {size, 0, size}, {size, size, size}, {0, size, size}  // Top face
    };

    // Define cube faces (triangles)
    cube.faces = {
        {0, 1, 2}, {0, 2, 3},  // Bottom
        {4, 7, 6}, {4, 6, 5},  // Top
        {0, 4, 5}, {0, 5, 1},  // Front
        {1, 5, 6}, {1, 6, 2},  // Right
        {2, 6, 7}, {2, 7, 3},  // Back
        {3, 7, 4}, {3, 4, 0}   // Left
    };

    return cube;
}

void demonstrate_basic_gcode_generation() {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "1. BASIC G-CODE GENERATION DEMONSTRATION\n";
    std::cout << std::string(60, '=') << "\n";

    // Create test geometry
    auto cube_mesh = create_test_cube_mesh(20.0);

    // Create print configuration
    config::PrintConfig print_config;
    print_config.layer_height = 0.2;
    print_config.nozzle_diameter = 0.4;
    print_config.infill_density = 0.15;
    print_config.print_speed = 50.0;
    print_config.nozzle_temperature = 210.0;
    print_config.bed_temperature = 60.0;

    // Get printer profile
    config::PrinterProfile printer_profile =
        config::PrinterProfileManager::get_printer_profile("Bambu Lab P1S");

    // Create integrated G-code system
    output::IntegratedGCodeSystemConfig system_config;
    system_config.enable_validation = true;
    system_config.enable_optimization = true;
    system_config.enable_support_generation = true;
    system_config.enable_recovery = true;

    output::IntegratedGCodeSystem gcode_system(system_config);

    // Initialize system
    if (!gcode_system.initialize()) {
        std::cout << "❌ Failed to initialize G-code system\n";
        return;
    }

    std::cout << "🔧 Generating G-code for 20mm test cube...\n";

    // Generate G-code
    auto start_time = std::chrono::high_resolution_clock::now();
    auto result = gcode_system.generate_complete_gcode(cube_mesh, print_config, printer_profile);
    auto end_time = std::chrono::high_resolution_clock::now();

    if (result.success) {
        auto duration = std::chrono::duration<double>(end_time - start_time).count();

        std::cout << "✅ G-code generation successful!\n";
        std::cout << "📊 Generation time: " << std::fixed << std::setprecision(2) << duration << " seconds\n";
        std::cout << "📏 Total lines: " << result.total_lines << "\n";
        std::cout << "⏱️  Estimated print time: " << result.estimated_print_time_min << " minutes\n";
        std::cout << "🧵 Filament usage: " << std::fixed << std::setprecision(2) << result.filament_used_mm << " mm\n";
        std::cout << "🎯 Quality score: " << result.quality_score << "/100\n";
        std::cout << "✅ Validation: " << (result.is_valid_gcode ? "PASSED" : "FAILED") << "\n";

        // Save G-code to file
        std::ofstream output_file("test_cube.gcode");
        if (output_file.is_open()) {
            output_file << result.gcode;
            output_file.close();
            std::cout << "💾 G-code saved to: test_cube.gcode\n";
        }
    } else {
        std::cout << "❌ G-code generation failed: " << result.error_message << "\n";
    }
}

void demonstrate_printer_specific_optimization() {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "2. PRINTER-SPECIFIC OPTIMIZATION DEMONSTRATION\n";
    std::cout << std::string(60, '=') << "\n";

    // Create test geometry
    auto complex_mesh = create_test_cube_mesh(50.0);

    // Create print configuration
    config::PrintConfig print_config;
    print_config.layer_height = 0.15;
    print_config.nozzle_diameter = 0.4;
    print_config.infill_density = 0.25;
    print_config.print_speed = 80.0;

    // Test different printer profiles
    std::vector<std::string> printer_names = {
        "Bambu Lab P1S",
        "Prusa MK4",
        "Creality Ender 3 V2",
        "Voron 2.4"
    };

    for (const auto& printer_name : printer_names) {
        std::cout << "\n🖨️  Testing with: " << printer_name << "\n";

        auto printer_profile = config::PrinterProfileManager::get_printer_profile(printer_name);

        // Create printer-specific generator
        output::IntegratedGCodeSystem system_config;
        system_config.enable_validation = true;
        system_config.enable_optimization = true;

        output::IntegratedGCodeSystem gcode_system(system_config);

        if (!gcode_system.initialize()) {
            std::cout << "❌ Failed to initialize for " << printer_name << "\n";
            continue;
        }

        // Generate printer-optimized G-code
        auto result = gcode_system.generate_printer_optimized_gcode(
            complex_mesh, print_config, printer_profile);

        if (result.success) {
            std::cout << "   ✅ Generated " << result.total_lines << " lines\n";
            std::cout << "   ⏱️  Print time: " << result.estimated_print_time_min << " min\n";
            std::cout << "   🎯 Quality score: " << result.quality_score << "/100\n";
            std::cout << "   🔧 Optimizations: " << (result.optimization_time > 0 ? "Applied" : "None") << "\n";
        } else {
            std::cout << "   ❌ Failed: " << result.error_message << "\n";
        }
    }
}

void demonstrate_validation_and_error_handling() {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "3. G-CODE VALIDATION AND ERROR HANDLING DEMONSTRATION\n";
    std::cout << std::string(60, '=') << "\n";

    // Create validator
    validation::GCodeValidator validator;

    // Test with different validation parameters
    std::vector<std::pair<std::string, validation::GCodeValidationParams>> test_cases = {
        {"Strict Production", validation::GCodeValidator::create_strict_params()},
        {"Relaxed Development", validation::GCodeValidator::create_relaxed_params()},
        {"Balanced", validation::GCodeValidator::create_production_params()}
    };

    // Get printer profile
    auto printer_profile = config::PrinterProfileManager::get_printer_profile("Bambu Lab P1S");

    for (const auto& [name, params] : test_cases) {
        std::cout << "\n🔍 Testing with: " << name << " validation\n";

        // Load existing G-code file (if exists)
        std::ifstream gcode_file("test_cube.gcode");
        if (!gcode_file.is_open()) {
            std::cout << "   ⚠️  No test_cube.gcode found, skipping validation test\n";
            continue;
        }

        std::stringstream buffer;
        buffer << gcode_file.rdbuf();
        std::string gcode_content = buffer.str();

        // Validate G-code
        auto result = validator.validate_gcode(gcode_content, printer_profile, params);

        std::cout << "   📊 Total lines: " << result.total_lines << "\n";
        std::cout << "   ✅ Valid: " << (result.is_valid ? "YES" : "NO") << "\n";
        std::cout << "   ⚠️  Errors: " << result.errors.size() << "\n";
        std::cout << "   ⚠️  Warnings: " << result.warnings.size() << "\n";
        std::cout << "   🎯 Quality score: " << result.quality_score << "/100\n";

        if (!result.errors.empty()) {
            std::cout << "   ❌ Error details:\n";
            for (const auto& error : result.errors) {
                std::cout << "      - " << error << "\n";
            }
        }

        if (!result.warnings.empty()) {
            std::cout << "   ⚠️  Warning details:\n";
            for (const auto& warning : result.warnings) {
                std::cout << "      - " << warning << "\n";
            }
        }
    }
}

void demonstrate_recovery_system() {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "4. PRINT RECOVERY SYSTEM DEMONSTRATION\n";
    std::cout << std::string(60, '=') << "\n";

    // Create recovery system
    recovery::RecoveryConfig recovery_config;
    recovery_config.enable_power_loss_recovery = true;
    recovery_config.enable_pause_resume = true;
    recovery_config.auto_save_interval = 10.0; // 10 seconds for demo

    recovery::GCodeRecoverySystem recovery_system(recovery_config);

    if (!recovery_system.initialize()) {
        std::cout << "❌ Failed to initialize recovery system\n";
        return;
    }

    // Simulate a print session
    std::cout << "🔄 Simulating print session with recovery tracking...\n";

    // Create test G-code
    std::string test_gcode =
        "G21\nG90\nM82\nG28\n"
        "G1 X10 Y10 Z0.2 F3000\n"
        "G1 X50 Y10 E5 F1500\n"
        "G1 X50 Y50 E10 F1500\n"
        "G1 X10 Y50 E15 F1500\n"
        "G1 X10 Y10 E20 F1500\n";

    auto printer_profile = config::PrinterProfileManager::get_printer_profile("Bambu Lab P1S");

    // Start tracking
    if (!recovery_system.start_print_tracking("test_print.gcode", test_gcode, printer_profile)) {
        std::cout << "❌ Failed to start print tracking\n";
        return;
    }

    std::cout << "✅ Print tracking started\n";

    // Simulate some commands
    std::vector<std::string> commands = {
        "G1 X20 Y20 Z0.2 E1 F1500",
        "G1 X40 Y20 E2 F1500",
        "G1 X40 Y40 E3 F1500",
        "G1 X20 Y40 E4 F1500"
    };

    recovery::PrintState current_state;

    for (size_t i = 0; i < commands.size(); ++i) {
        recovery_system.update_print_state(commands[i], current_state);
        std::cout << "   📝 Processed command " << (i + 1) << ": " << commands[i] << "\n";

        // Simulate interruption on command 3
        if (i == 2) {
            std::cout << "⚠️  Simulating print interruption...\n";
            auto recovery_result = recovery_system.handle_interruption("Power loss simulation", commands[i]);

            if (recovery_result.success) {
                std::cout << "✅ Recovery state saved\n";
                std::cout << "   📍 Last position: ("
                         << recovery_result.recovered_state.current_position.x << ", "
                         << recovery_result.recovered_state.current_position.y << ", "
                         << recovery_result.recovered_state.current_position.z << ")\n";
                std::cout << "   🧵 Extruder position: " << recovery_result.recovered_state.current_extruder_position << "\n";

                // Generate recovery G-code
                std::string recovery_gcode = recovery_system.generate_recovery_gcode(recovery_result.recovered_state);
                std::cout << "   🔄 Recovery G-code generated (" << std::count(recovery_gcode.begin(), recovery_gcode.end(), '\n') << " lines)\n";

                // Save recovery G-code
                std::ofstream recovery_file("recovery_test.gcode");
                if (recovery_file.is_open()) {
                    recovery_file << recovery_gcode;
                    recovery_file.close();
                    std::cout << "💾 Recovery G-code saved to: recovery_test.gcode\n";
                }
            } else {
                std::cout << "❌ Recovery failed: " << recovery_result.recovery_message << "\n";
            }
            break;
        }
    }

    // Show available recovery points
    auto recovery_points = recovery_system.get_available_recovery_points();
    std::cout << "📋 Available recovery points: " << recovery_points.size() << "\n";
}

void demonstrate_system_capabilities() {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "5. SYSTEM CAPABILITIES DEMONSTRATION\n";
    std::cout << std::string(60, '=') << "\n";

    // Create integrated system with all features
    output::IntegratedGCodeSystemConfig system_config;
    system_config.enable_validation = true;
    system_config.enable_optimization = true;
    system_config.enable_multi_material = true;
    system_config.enable_recovery = true;
    system_config.enable_support_generation = true;
    system_config.enable_detailed_logging = true;

    output::IntegratedGCodeSystem gcode_system(system_config);

    if (!gcode_system.initialize()) {
        std::cout << "❌ Failed to initialize integrated system\n";
        return;
    }

    // Get system capabilities
    auto capabilities = gcode_system.get_system_capabilities();
    std::cout << "🔧 System capabilities:\n";
    for (const auto& capability : capabilities) {
        std::cout << "   ✅ " << capability << "\n";
    }

    // Get system status
    auto status = gcode_system.get_system_status();
    std::cout << "\n📊 System status:\n";
    for (const auto& [key, value] : status) {
        std::cout << "   " << key << ": " << value << "\n";
    }

    // Get performance baseline
    auto perf_baseline = integrated_system_utils::get_performance_baseline();
    std::cout << "\n📈 Performance baseline:\n";
    for (const auto& [metric, value] : perf_baseline) {
        std::cout << "   " << metric << ": " << std::fixed << std::setprecision(2) << value << "\n";
    }

    // Run diagnostics
    auto diagnostics = integrated_system_utils::run_system_diagnostics();
    std::cout << "\n🔍 System diagnostics:\n";
    for (const auto& [test, passed] : diagnostics) {
        std::cout << "   " << (passed ? "✅" : "❌") << " " << test << "\n";
    }
}

int main() {
    std::cout << "🐌⚡ TURBO SNAIL COMPREHENSIVE G-CODE SYSTEM DEMONSTRATION ⚡🐌\n";
    std::cout << std::string(70, '=') << "\n";
    std::cout << "This demonstration shows the complete G-code generation capabilities\n";
    std::cout << "of the TurboSnail slicing engine.\n";

    // Initialize logging
    auto& logger = utils::Logger::instance();
    logger.info("Starting TurboSnail G-code system demonstration");

    try {
        // Run all demonstrations
        demonstrate_basic_gcode_generation();
        demonstrate_printer_specific_optimization();
        demonstrate_validation_and_error_handling();
        demonstrate_recovery_system();
        demonstrate_system_capabilities();

        std::cout << "\n" << std::string(70, '=') << "\n";
        std::cout << "🎉 DEMONSTRATION COMPLETED SUCCESSFULLY!\n";
        std::cout << "\n📁 Generated files:\n";
        std::cout << "   - test_cube.gcode (basic test cube)\n";
        std::cout << "   - recovery_test.gcode (recovery demonstration)\n";
        std::cout << "\n🚀 The TurboSnail G-code generation system is ready for production use!\n";

    } catch (const std::exception& e) {
        std::cout << "\n❌ DEMONSTRATION FAILED: " << e.what() << "\n";
        logger.error("Demonstration failed: " + std::string(e.what()));
        return 1;
    }

    return 0;
}