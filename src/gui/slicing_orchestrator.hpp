/**
 * @file slicing_orchestrator.hpp
 * @brief Slicing orchestration and integration with SlicerApp
 *
 * Coordinates between GUI components and the core SlicerApp engine,
 * manages slicing operations, and provides progress feedback.
 */

#pragma once

#include <string>
#include <memory>
#include <functional>

// Forward declarations
namespace turbo_snail {
namespace gui {
    class Model3DManager;
    class SettingsController;
}

class SlicerApp;
}

namespace turbo_snail {
namespace gui {

/**
 * @brief Slicing operation status
 */
struct SlicingStatus {
    bool in_progress = false;
    bool completed = false;
    bool failed = false;
    std::string error_message;
    double progress = 0.0;
    size_t layers_generated = 0;
    size_t total_layers = 0;
    double estimated_time = 0.0;
    double filament_used = 0.0;
    std::string gcode_content;
};

/**
 * @brief Slicing orchestrator class
 *
 * Coordinates between GUI components and the core SlicerApp engine,
 * manages slicing operations, and provides progress feedback.
 */
class SlicingOrchestrator {
public:
    SlicingOrchestrator();
    ~SlicingOrchestrator();

    // Component references
    void set_model_manager(Model3DManager* manager) { model_manager_ = manager; }
    void set_settings_controller(SettingsController* controller) { settings_controller_ = controller; }

    // Slicing operations
    bool slice_current_model();
    bool slice_with_preset(const std::string& preset);
    bool slice_with_custom_settings(const SettingsController::PrintSettings& settings);

    // Export operations
    bool export_gcode();
    bool export_gcode_to_file(const std::string& filename);

    // Slicing status
    SlicingStatus get_slicing_status() const { return slicing_status_; }
    bool is_slicing_in_progress() const { return slicing_status_.in_progress; }
    bool is_slicing_complete() const { return slicing_status_.completed; }

    // Access settings
    const SettingsController& get_settings() const { return *settings_controller_; }

    // Callbacks
    void set_progress_callback(std::function<void(double)> callback) {
        progress_callback_ = callback;
    }

    void set_completion_callback(std::function<void(const SlicingStatus&)> callback) {
        completion_callback_ = callback;
    }

    void set_error_callback(std::function<void(const std::string&)> callback) {
        error_callback_ = callback;
    }

private:
    // Core slicing operations
    bool perform_slicing_operation();
    bool validate_prerequisites();
    void update_progress(double progress);
    void complete_slicing(bool success, const std::string& error_message = "");

    // SlicerApp integration
    bool initialize_slicer_app();
    void convert_gui_settings_to_slicer_settings();
    void convert_slicer_result_to_gui_status(const SlicingResult& result);

    // Error reporting
    void report_error(const std::string& error);

    // Member variables
    Model3DManager* model_manager_;
    SettingsController* settings_controller_;
    std::unique_ptr<turbo_snail::SlicerApp> slicer_app_;

    // Current operation status
    SlicingStatus slicing_status_;
    std::string current_gcode_output_path_;

    // Callbacks
    std::function<void(double)> progress_callback_;
    std::function<void(const SlicingStatus&)> completion_callback_;
    std::function<void(const std::string&)> error_callback_;
};

} // namespace gui
} // namespace turbo_snail