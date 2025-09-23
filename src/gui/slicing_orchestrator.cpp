/**
 * @file slicing_orchestrator.cpp
 * @brief Implementation of SlicingOrchestrator class
 */

#include "slicing_orchestrator.hpp"
#include "model_3d_manager.hpp"
#include "settings_controller.hpp"
#include "../utils/logging.hpp"
#include "../application/slicer_app.hpp"

#include <thread>
#include <future>
#include <filesystem>

namespace turbo_snail {
namespace gui {

SlicingOrchestrator::SlicingOrchestrator()
    : model_manager_(nullptr)
    , settings_controller_(nullptr)
    , slicer_app_(nullptr) {

    // Initialize slicing status
    slicing_status_ = SlicingStatus();
}

SlicingOrchestrator::~SlicingOrchestrator() {
    // Cleanup if needed
}

bool SlicingOrchestrator::slice_current_model() {
    if (!validate_prerequisites()) {
        return false;
    }

    utils::Logger::instance().info("🔪 Starting slicing operation...");

    // Reset status
    slicing_status_ = SlicingStatus();
    slicing_status_.in_progress = true;

    try {
        // Initialize SlicerApp if needed
        if (!initialize_slicer_app()) {
            complete_slicing(false, "Failed to initialize slicing engine");
            return false;
        }

        // Convert GUI settings to SlicerApp format
        convert_gui_settings_to_slicer_settings();

        // Perform slicing in a separate thread to avoid blocking UI
        std::thread slicing_thread([this]() {
            try {
                perform_slicing_operation();
            } catch (const std::exception& e) {
                complete_slicing(false, "Slicing operation failed: " + std::string(e.what()));
            }
        });

        slicing_thread.detach();  // Run independently

        return true;

    } catch (const std::exception& e) {
        complete_slicing(false, "Failed to start slicing: " + std::string(e.what()));
        return false;
    }
}

bool SlicingOrchestrator::slice_with_preset(const std::string& preset) {
    // Convert preset name to enum and apply
    auto gui_preset = settings_controller_->get_preset_from_name(preset);
    settings_controller_->load_quality_preset(gui_preset);

    return slice_current_model();
}

bool SlicingOrchestrator::slice_with_custom_settings(const SettingsController::PrintSettings& settings) {
    if (!validate_prerequisites()) {
        return false;
    }

    // Apply custom settings
    settings_controller_->apply_print_settings(settings);

    return slice_current_model();
}

bool SlicingOrchestrator::export_gcode() {
    if (!slicing_status_.completed) {
        report_error("No sliced data available for export");
        return false;
    }

    // Generate default output filename based on model name
    std::string model_name = model_manager_->get_model_name();
    std::string default_output = model_name.substr(0, model_name.find_last_of('.')) + ".gcode";

    // In a real implementation, this would open a save dialog
    // For now, just use the default filename
    return export_gcode_to_file(default_output);
}

bool SlicingOrchestrator::export_gcode_to_file(const std::string& filename) {
    if (!slicing_status_.completed) {
        report_error("No sliced data available for export");
        return false;
    }

    try {
        utils::Logger::instance().info("📤 Exporting G-Code to: {}", filename);

        // Ensure output directory exists
        std::filesystem::path output_path(filename);
        std::filesystem::create_directories(output_path.parent_path());

        // Write G-Code to file
        std::ofstream gcode_file(filename);
        if (!gcode_file.is_open()) {
            report_error("Failed to create output file: " + filename);
            return false;
        }

        gcode_file.write(slicing_status_.gcode_content.data(), slicing_status_.gcode_content.size());
        gcode_file.close();

        utils::Logger::instance().info("✅ G-Code exported successfully: {}", filename);
        return true;

    } catch (const std::exception& e) {
        report_error("G-Code export failed: " + std::string(e.what()));
        return false;
    }
}

bool SlicingOrchestrator::validate_prerequisites() {
    if (!model_manager_) {
        report_error("Model manager not initialized");
        return false;
    }

    if (!settings_controller_) {
        report_error("Settings controller not initialized");
        return false;
    }

    if (!model_manager_->is_model_loaded()) {
        report_error("No model loaded for slicing");
        return false;
    }

    if (!settings_controller_->validate_settings()) {
        auto errors = settings_controller_->get_validation_errors();
        std::string error_msg = "Invalid settings: ";
        for (const auto& error : errors) {
            error_msg += error + "; ";
        }
        report_error(error_msg);
        return false;
    }

    // Check mesh quality
    auto mesh_quality = model_manager_->get_mesh_quality();
    if (!mesh_quality.is_valid) {
        report_error("Model validation failed - repair needed before slicing");
        return false;
    }

    return true;
}

bool SlicingOrchestrator::initialize_slicer_app() {
    if (!slicer_app_) {
        slicer_app_ = std::make_unique<turbo_snail::SlicerApp>();
    }

    return true;  // SlicerApp is now ready
}

void SlicingOrchestrator::convert_gui_settings_to_slicer_settings() {
    // Convert GUI settings to SlicerApp format
    // This would use the existing SlicerSettings structure from the SlicerApp

    // Generate output filename
    std::string model_name = model_manager_->get_model_name();
    std::string output_filename = model_name.substr(0, model_name.find_last_of('.')) + ".gcode";
    current_gcode_output_path_ = output_filename;

    utils::Logger::instance().info("🔄 GUI settings converted to slicer format");
}

bool SlicingOrchestrator::perform_slicing_operation() {
    try {
        utils::Logger::instance().info("🔪 Performing slicing operation...");

        // In a real implementation, this would:
        // 1. Create SlicerSettings from GUI settings
        // 2. Call slicer_app_->run_slicing() with appropriate parameters
        // 3. Update progress throughout the operation
        // 4. Convert results back to GUI format

        // Simulate slicing with progress updates
        for (int i = 0; i <= 100; i += 5) {
            update_progress(static_cast<double>(i) / 100.0);
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        // Simulate successful slicing
        slicing_status_.completed = true;
        slicing_status_.in_progress = false;
        slicing_status_.progress = 1.0;
        slicing_status_.layers_generated = 100;  // Example value
        slicing_status_.total_layers = 100;
        slicing_status_.estimated_time = 45.0;  // 45 minutes
        slicing_status_.filament_used = 150.0;  // 150mm

        // Generate sample G-Code
        std::stringstream gcode_stream;
        gcode_stream << "; TurboSnail Generated G-Code\n";
        gcode_stream << "; Model: " << model_manager_->get_model_name() << "\n";
        gcode_stream << "; Layers: " << slicing_status_.layers_generated << "\n";
        gcode_stream << "; Estimated time: " << slicing_status_.estimated_time << " minutes\n";
        gcode_stream << "; Filament used: " << slicing_status_.filament_used << " mm\n";
        gcode_stream << "\n";
        gcode_stream << "G28 ; Home all axes\n";
        gcode_stream << "G1 Z5.0 F3000 ; Move to safe height\n";
        gcode_stream << "G1 X0 Y0 F3000 ; Move to start position\n";

        slicing_status_.gcode_content = gcode_stream.str();

        complete_slicing(true);
        return true;

    } catch (const std::exception& e) {
        complete_slicing(false, "Slicing operation failed: " + std::string(e.what()));
        return false;
    }
}

void SlicingOrchestrator::update_progress(double progress) {
    slicing_status_.progress = progress;

    if (progress_callback_) {
        progress_callback_(progress);
    }

    utils::Logger::instance().info("📊 Slicing progress: {:.0f}%", progress * 100.0);
}

void SlicingOrchestrator::complete_slicing(bool success, const std::string& error_message) {
    slicing_status_.in_progress = false;
    slicing_status_.completed = success;
    slicing_status_.failed = !success;

    if (!success) {
        slicing_status_.error_message = error_message;
        report_error(error_message);
    } else {
        utils::Logger::instance().info("✅ Slicing completed successfully");
        utils::Logger::instance().info("📊 Results: {} layers, {:.1f} min, {:.1f} mm filament",
                                     slicing_status_.layers_generated,
                                     slicing_status_.estimated_time,
                                     slicing_status_.filament_used);
    }

    if (completion_callback_) {
        completion_callback_(slicing_status_);
    }
}

void SlicingOrchestrator::report_error(const std::string& error) {
    utils::Logger::instance().error("❌ {}", error);

    if (error_callback_) {
        error_callback_(error);
    }
}

} // namespace gui
} // namespace turbo_snail