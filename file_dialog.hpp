/**
 * @file file_dialog.hpp
 * @brief File operations dialog component
 *
 * This component provides file dialog functionality for opening 3D models
 * and saving G-code files, with support for drag-and-drop operations.
 */

#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>

// Forward declarations
struct HWND__;

namespace turbo_snail {

/**
 * @struct FileFilter
 * @brief File type filter for dialog
 */
struct FileFilter {
    std::string name;        // Display name (e.g., "STL Files")
    std::string extensions;  // File extensions (e.g., "*.stl")
};

/**
 * @struct FileDialogResult
 * @brief Result from file dialog operation
 */
struct FileDialogResult {
    bool success = false;
    std::string filename;
    std::string error_message;
};

/**
 * @struct RecentFile
 * @brief Information about recently used file
 */
struct RecentFile {
    std::string filename;
    std::string display_name;
    std::string file_type;
    size_t file_size = 0;
    std::string last_accessed;
};

/**
 * @class FileDialog
 * @brief File operations dialog component
 */
class FileDialog {
public:
    FileDialog();
    ~FileDialog();

    /**
     * @brief Initialize file dialog with parent window
     * @param parent_window Parent window handle
     * @return true if initialization successful
     */
    bool initialize(HWND__* parent_window);

    /**
     * @brief Show open file dialog for 3D models
     * @param initial_dir Initial directory (optional)
     * @return Selected filename or empty string
     */
    std::string show_open_model_dialog(const std::string& initial_dir = "");

    /**
     * @brief Show save file dialog for G-code
     * @param default_name Default filename (optional)
     * @param initial_dir Initial directory (optional)
     * @return Selected filename or empty string
     */
    std::string show_save_gcode_dialog(const std::string& default_name = "",
                                       const std::string& initial_dir = "");

    /**
     * @brief Add custom file filter
     * @param filter File filter to add
     */
    void add_file_filter(const FileFilter& filter);

    /**
     * @brief Set recent files list
     * @param recent_files List of recent files
     */
    void set_recent_files(const std::vector<RecentFile>& recent_files);

    /**
     * @brief Add file to recent files list
     * @param filename Path to file
     * @param file_type Type of file ("STL", "OBJ", etc.)
     */
    void add_recent_file(const std::string& filename, const std::string& file_type);

    /**
     * @brief Get recent files list
     * @return Reference to recent files list
     */
    const std::vector<RecentFile>& get_recent_files() const { return recent_files_; }

    /**
     * @brief Clear recent files list
     */
    void clear_recent_files() { recent_files_.clear(); }

    /**
     * @brief Load recent files from storage
     * @param config_file Path to config file
     * @return true if loaded successfully
     */
    bool load_recent_files(const std::string& config_file);

    /**
     * @brief Save recent files to storage
     * @param config_file Path to config file
     * @return true if saved successfully
     */
    bool save_recent_files(const std::string& config_file);

    /**
     * @brief Set callback for when file is opened
     * @param callback Function to call when file is opened
     */
    void set_file_opened_callback(std::function<void(const std::string&)> callback) {
        file_opened_callback_ = callback;
    }

    /**
     * @brief Set callback for when file is saved
     * @param callback Function to call when file is saved
     */
    void set_file_saved_callback(std::function<void(const std::string&)> callback) {
        file_saved_callback_ = callback;
    }

    /**
     * @brief Check if filename has supported extension
     * @param filename Filename to check
     * @return true if extension is supported
     */
    bool is_supported_file(const std::string& filename) const;

    /**
     * @brief Get file type from extension
     * @param filename Filename to check
     * @return File type string
     */
    std::string get_file_type(const std::string& filename) const;

    /**
     * @brief Generate display name for file
     * @param filename Full file path
     * @return Display name (filename without path)
     */
    std::string get_display_name(const std::string& filename) const;

    /**
     * @brief Get file size in human-readable format
     * @param filename Path to file
     * @return File size string (e.g., "2.5 MB")
     */
    std::string get_file_size_string(const std::string& filename) const;

    /**
     * @brief Render recent files menu
     * @return True if a recent file was selected
     */
    bool render_recent_files_menu();

    /**
     * @brief Render quick access panel
     * @param width Panel width
     * @param height Panel height
     */
    void render_quick_access_panel(float width, float height);

private:
    /**
     * @brief Initialize default file filters
     */
    void initialize_default_filters();

    /**
     * @brief Show Windows file open dialog
     * @param filters File filters to use
     * @param initial_dir Initial directory
     * @return Selected filename or empty string
     */
    std::string show_windows_open_dialog(const std::vector<FileFilter>& filters,
                                         const std::string& initial_dir = "");

    /**
     * @brief Show Windows file save dialog
     * @param default_name Default filename
     * @param filters File filters to use
     * @param initial_dir Initial directory
     * @return Selected filename or empty string
     */
    std::string show_windows_save_dialog(const std::string& default_name,
                                         const std::vector<FileFilter>& filters,
                                         const std::string& initial_dir = "");

    /**
     * @brief Validate file before opening
     * @param filename Path to file
     * @return Validation result
     */
    FileDialogResult validate_file(const std::string& filename);

    /**
     * @brief Format file size for display
     * @param size File size in bytes
     * @return Formatted string
     */
    std::string format_file_size(size_t size) const;

    /**
     * @brief Get current timestamp string
     * @return Timestamp string
     */
    std::string get_timestamp() const;

    // Member variables
    HWND__* parent_window_;
    std::vector<FileFilter> file_filters_;
    std::vector<RecentFile> recent_files_;

    std::function<void(const std::string&)> file_opened_callback_;
    std::function<void(const std::string&)> file_saved_callback_;

    // Configuration
    std::string config_file_;
    int max_recent_files_;
    bool persist_recent_files_;
};

/**
 * @brief Helper function to create default file dialog
 * @param parent_window Parent window handle
 * @return Unique pointer to FileDialog instance
 */
std::unique_ptr<FileDialog> create_file_dialog(HWND__* parent_window = nullptr);

} // namespace turbo_snail