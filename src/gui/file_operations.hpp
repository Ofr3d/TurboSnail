/**
 * @file file_operations.hpp
 * @brief File I/O operations and dialog management
 *
 * Handles model file loading, saving projects, and file dialogs.
 */

#pragma once

#include <string>
#include <functional>

// Forward declarations
namespace turbo_snail {
namespace gui {
    class Model3DManager;
    class SettingsController;
}
}

namespace turbo_snail {
namespace gui {

/**
 * @brief File operations class
 *
 * Handles all file-related operations including loading models,
 * saving projects, and managing file dialogs.
 */
class FileOperations {
public:
    FileOperations();
    ~FileOperations();

    // Component references
    void set_model_manager(Model3DManager* manager) { model_manager_ = manager; }
    void set_settings_controller(SettingsController* controller) { settings_controller_ = controller; }

    // File operations
    bool show_open_file_dialog();
    bool show_save_project_dialog();
    bool show_export_gcode_dialog();

    // Direct file operations
    bool load_model_file(const std::string& filename);
    bool save_project_file(const std::string& filename);
    bool export_gcode_file(const std::string& filename);

    // Supported file formats
    bool is_supported_model_format(const std::string& filename) const;
    std::vector<std::string> get_supported_extensions() const;

    // Error handling
    void set_error_callback(std::function<void(const std::string&)> callback) {
        error_callback_ = callback;
    }

private:
    // Dialog helpers
    std::string browse_for_file(const std::string& title, const std::string& filter);
    std::string browse_for_save(const std::string& title, const std::string& default_ext, const std::string& filter);

    // File validation
    bool validate_model_file(const std::string& filename) const;
    bool file_exists(const std::string& filename) const;

    // Error reporting
    void report_error(const std::string& error);

    // Member variables
    Model3DManager* model_manager_;
    SettingsController* settings_controller_;
    std::function<void(const std::string&)> error_callback_;

    // Constants
    static constexpr int MAX_PATH_LENGTH = 260;
};

} // namespace gui
} // namespace turbo_snail