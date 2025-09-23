/**
 * @file cli_application.cpp
 * @brief Implementation of CLI application class
 */

#include "cli_application.hpp"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <filesystem>

namespace turbo_snail {

CLIApplication::CLIApplication()
    : logger_(utils::Logger::instance()), initialized_(false) {

    progress_.current_progress = 0.0;
    progress_.current_stage = "Initializing";
    progress_.start_time = std::chrono::steady_clock::now();

    logger_.info("🐚 CLI Application created");
}

CLIApplication::~CLIApplication() {
    if (initialized_) {
        logger_.info("👋 CLI Application shutting down");
    }
}

bool CLIApplication::initialize() {
    try {
        logger_.info("🚀 Initializing CLI Application...");

        // Create and initialize the core SlicerApp
        slicer_app_ = std::make_unique<SlicerApp>();

        initialized_ = true;
        progress_.current_stage = "Ready";

        logger_.info("✅ CLI Application initialized successfully");
        return true;

    } catch (const std::exception& e) {
        logger_.error("💥 CLI Application initialization failed: " + std::string(e.what()));
        print_error("Failed to initialize application: " + std::string(e.what()));
        return false;
    }
}

int CLIApplication::run(const SlicerSettings& settings) {
    if (!initialized_) {
        print_error("Application not initialized");
        return 1;
    }

    try {
        // Handle profile listing commands
        if (settings.list_profiles) {
            list_presets();
            return 0;
        }

        if (settings.list_materials) {
            list_materials();
            return 0;
        }

        if (settings.list_printers) {
            list_printers();
            return 0;
        }

        // Validate settings
        if (!validate_settings(settings)) {
            return 1;
        }

        // Prepare settings for execution
        auto prepared_settings = prepare_settings(settings);

        // Execute based on mode
        if (settings.enable_batch_processing) {
            return handle_batch_mode(prepared_settings);
        } else {
            return handle_single_file(prepared_settings);
        }

    } catch (const std::exception& e) {
        print_error("Execution failed: " + std::string(e.what()));
        return 1;
    }
}

void CLIApplication::list_presets() const {
    std::cout << "📋 Available Quality Presets:\n\n";

    auto categorized = config::QualityPresetManager::get_categorized_presets();
    for (const auto& [category, presets] : categorized) {
        std::cout << "  " << category << ":\n";
        for (const auto& preset_name : presets) {
            try {
                auto preset = config::QualityPresetManager::get_quality_preset(preset_name);
                std::cout << "    • " << preset_name << "\n";
                std::cout << "      " << preset.description << "\n";
                std::cout << "      Layer: " << preset.layer_height << "mm, ";
                std::cout << "Speed: " << preset.print_speed << "mm/s\n";
                std::cout << "      Infill: " << (preset.infill_density * 100) << "%\n\n";
            } catch (const std::exception& e) {
                logger_.warn("Failed to load preset '" + preset_name + "': " + e.what());
            }
        }
    }
}

void CLIApplication::list_materials() const {
    std::cout << "🧪 Available Materials:\n\n";

    auto materials = config::MaterialProfileManager::load_material_database();
    std::string current_type = "";

    for (const auto& material : materials) {
        if (material.material_type != current_type) {
            current_type = material.material_type;
            std::cout << "  " << current_type << ":\n";
        }
        std::cout << "    • " << material.name << " (" << material.manufacturer << ")\n";
        std::cout << "      Nozzle: " << material.thermal.nozzle_temperature << "°C / "
                  << "Bed: " << material.thermal.bed_temperature << "°C\n";
        std::cout << "      Density: " << material.properties.density << " g/cm³\n\n";
    }
}

void CLIApplication::list_printers() const {
    std::cout << "🖨️  Available Printers:\n\n";

    auto printers = config::PrinterProfileManager::load_printer_database();
    for (const auto& printer : printers) {
        std::cout << "  • " << printer.name << " (" << printer.manufacturer << ")\n";
        std::cout << "    Build Volume: " << printer.build_volume_x << " x "
                  << printer.build_volume_y << " x " << printer.build_volume_z << " mm\n";
        std::cout << "    Nozzle: " << printer.nozzle_diameter << "mm\n";
        std::cout << "    Firmware: " << printer.firmware_type << "\n\n";
    }
}

std::string CLIApplication::get_version() {
    return "TurboSnail v1.0.0 - Production-Grade 3D Slicer";
}

bool CLIApplication::validate_settings(const SlicerSettings& settings) const {
    if (settings.enable_batch_processing) {
        if (settings.batch_directory.empty()) {
            print_error("Batch mode requires a directory path");
            return false;
        }

        if (!std::filesystem::exists(settings.batch_directory)) {
            print_error("Batch directory does not exist: " + settings.batch_directory);
            return false;
        }

        if (!std::filesystem::is_directory(settings.batch_directory)) {
            print_error("Path is not a directory: " + settings.batch_directory);
            return false;
        }

        return true;
    }

    // Single file mode validation
    if (settings.input_file.empty()) {
        print_error("No input file specified");
        std::cout << "Use --help for usage information\n";
        return false;
    }

    if (!std::filesystem::exists(settings.input_file)) {
        print_error("Input file does not exist: " + settings.input_file);
        return false;
    }

    if (!std::filesystem::is_regular_file(settings.input_file)) {
        print_error("Input path is not a file: " + settings.input_file);
        return false;
    }

    // Check file extension
    std::string ext = std::filesystem::path(settings.input_file).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    const std::vector<std::string> supported_extensions = {
        ".stl", ".obj", ".3mf", ".ply", ".step", ".stp", ".iges", ".igs"
    };

    if (std::find(supported_extensions.begin(), supported_extensions.end(), ext) == supported_extensions.end()) {
        print_error("Unsupported file format: " + ext);
        return false;
    }

    return true;
}

SlicerSettings CLIApplication::prepare_settings(const SlicerSettings& settings) const {
    SlicerSettings prepared = settings;

    // Generate output filename if not specified
    if (prepared.output_file.empty() && !prepared.input_file.empty()) {
        std::filesystem::path input_path(prepared.input_file);
        prepared.output_file = input_path.stem().string() + ".gcode";
    }

    // Set default quality preset if not specified
    if (prepared.quality_preset.empty()) {
        prepared.quality_preset = "PLA Standard - Standard";
    }

    return prepared;
}

int CLIApplication::handle_batch_mode(const SlicerSettings& settings) {
    print_progress("Starting batch processing...");

    auto batch_id = slicer_app_->start_batch_processing(settings);

    if (batch_id.find("error:") == 0) {
        print_error("Batch processing failed to start: " + batch_id.substr(6));
        return 1;
    }

    print_progress("Batch processing started with ID: " + batch_id);

    // Monitor batch progress
    const int max_wait_time = 300; // 5 minutes max wait
    const int check_interval = 5;   // Check every 5 seconds
    int elapsed_time = 0;

    while (elapsed_time < max_wait_time) {
        double progress = slicer_app_->get_batch_progress(batch_id);

        {
            std::stringstream ss;
            ss << "Batch progress: " << static_cast<int>(progress * 100) << "%";
            print_progress(ss.str());
        }

        if (progress >= 1.0) {
            break;
        }

        std::this_thread::sleep_for(std::chrono::seconds(check_interval));
        elapsed_time += check_interval;
    }

    // Get results
    auto results = slicer_app_->get_batch_results(batch_id);

    print_progress("Batch processing completed");
    std::cout << "📊 Processed " << results.size() << " files\n";

    int success_count = 0;
    int failure_count = 0;

    for (const auto& result : results) {
        if (result.success) {
            success_count++;
            std::cout << "✅ " << result.error_message << "\n"; // error_message contains filename
        } else {
            failure_count++;
            std::cout << "❌ " << result.error_message << "\n";
        }
    }

    std::cout << "\n📈 Summary: " << success_count << " successful, "
              << failure_count << " failed\n";

    return failure_count > 0 ? 1 : 0;
}

int CLIApplication::handle_single_file(const SlicerSettings& settings) {
    print_progress("Processing file: " + settings.input_file);

    progress_.start_time = std::chrono::steady_clock::now();
    progress_.current_stage = "Loading model";

    auto result = slicer_app_->run_slicing(settings);

    if (result.success) {
        print_results(result);
        return 0;
    } else {
        print_error(result.error_message);
        return 1;
    }
}

void CLIApplication::print_results(const SlicingResult& result) const {
    auto total_time = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - progress_.start_time).count();

    std::cout << "\n✅ Slicing completed successfully!\n\n";

    std::cout << "📊 Model Statistics:\n";
    std::cout << "   Triangles: " << result.triangles_loaded << "\n";
    std::cout << "   Dimensions: " << result.model_size.x << " x "
              << result.model_size.y << " x " << result.model_size.z << " mm\n";
    std::cout << "   Layers: " << result.total_layers << "\n";
    std::cout << "   Contours: " << result.total_contours << "\n\n";

    std::cout << "📈 G-code Statistics:\n";
    std::cout << "   Lines: " << result.total_lines << "\n";

    int print_time_minutes = static_cast<int>(result.estimated_print_time / 60);
    int print_time_seconds = static_cast<int>(result.estimated_print_time) % 60;
    std::cout << "   Estimated print time: " << print_time_minutes << "m " << print_time_seconds << "s\n";

    std::cout << "   Filament used: " << static_cast<int>(result.filament_used) << " mm ("
              << std::fixed << std::setprecision(1) << (result.filament_used * 1.24f / 1000.0f) << " g)\n\n";

    std::cout << "⏱️  Performance:\n";
    std::cout << "   Processing time: " << std::fixed << std::setprecision(2)
              << total_time << " seconds\n";
    std::cout << "   Processing rate: " << std::fixed << std::setprecision(1)
              << (result.triangles_loaded / total_time) << " triangles/second\n";
}

void CLIApplication::print_error(const std::string& message) const {
    std::cerr << "❌ Error: " << message << "\n";
}

void CLIApplication::print_progress(const std::string& message) const {
    std::cout << "🔄 " << message << "\n";
}

} // namespace turbo_snail