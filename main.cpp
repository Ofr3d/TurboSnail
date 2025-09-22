/**
 * @file main.cpp
 * @brief Main entry point for TurboSnail command-line interface
 */

#include "application/slicer_app.hpp"
#include "utils/logging.hpp"

using namespace turbo_snail;

// Global settings instance for backward compatibility
SlicerSettings g_Settings;

int main(int argc, char* argv[]) {
    try {
        // Initialize the application
        SlicerApp app;

        // Parse command line arguments
        auto settings = app.parse_arguments(argc, argv);

        // Store in global settings for backward compatibility
        g_Settings = settings;

        // Initialize logging
        auto& logger = utils::Logger::instance();
        if (settings.verbose) {
            logger.set_level(utils::LogLevel::DEBUG);
        }

        // Handle profile listing commands
        if (settings.list_profiles) {
            std::cout << "📋 Available Quality Presets:\n\n";
            auto categorized = config::QualityPresetManager::get_categorized_presets();
            for (const auto& [category, presets] : categorized) {
                std::cout << "  " << category << ":\n";
                for (const auto& preset_name : presets) {
                    auto preset = config::QualityPresetManager::get_quality_preset(preset_name);
                    std::cout << "    • " << preset_name << "\n";
                    std::cout << "      " << preset.description << "\n";
                    std::cout << "      Layer: " << preset.layer_height << "mm, Speed: " << preset.print_speed << "mm/s\n\n";
                }
            }
            return 0;
        }

        if (settings.list_materials) {
            std::cout << "🧪 Available Materials:\n\n";
            auto materials = config::MaterialProfileManager::load_material_database();
            std::string current_type = "";
            for (const auto& material : materials) {
                if (material.material_type != current_type) {
                    current_type = material.material_type;
                    std::cout << "  " << current_type << ":\n";
                }
                std::cout << "    • " << material.name << " (" << material.manufacturer << ")\n";
                std::cout << "      Temp: " << material.thermal.nozzle_temperature << "°C / "
                         << material.thermal.bed_temperature << "°C\n";
            }
            return 0;
        }

        if (settings.list_printers) {
            std::cout << "🖨️  Available Printers:\n\n";
            auto printers = config::PrinterProfileManager::load_printer_database();
            for (const auto& printer : printers) {
                std::cout << "  • " << printer.name << " (" << printer.manufacturer << ")\n";
                std::cout << "    Build Volume: " << printer.build_volume_x << " x "
                         << printer.build_volume_y << " x " << printer.build_volume_z << " mm\n";
                std::cout << "    Firmware: " << printer.firmware_type << "\n\n";
            }
            return 0;
        }

        // Execute the main slicing pipeline
        auto result = app.run_slicing(settings);

        // Return appropriate exit code
        return result.success ? 0 : 1;

    } catch (const std::exception& e) {
        auto& logger = utils::Logger::instance();
        logger.error("💥 Fatal error: " + std::string(e.what()));
        return 1;
    } catch (...) {
        auto& logger = utils::Logger::instance();
        logger.error("💥 Unknown fatal error occurred");
        return 1;
    }
}