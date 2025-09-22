/**
 * @file file_dialog.hpp
 * @brief Cross-platform file dialog system for TurboSnail
 */

#pragma once

#include <string>
#include <vector>
#include <functional>

namespace turbo_snail {
namespace gui {

// File dialog types
enum class FileDialogType {
    OPEN_FILE,
    SAVE_FILE,
    OPEN_DIRECTORY
};

// File filter structure
struct FileFilter {
    std::string name;        // Display name (e.g., "3D Models")
    std::string pattern;     // Pattern (e.g., "*.stl;*.obj;*.3mf")
    
    FileFilter(const std::string& n, const std::string& p) : name(n), pattern(p) {}
};

// File dialog configuration
struct FileDialogConfig {
    FileDialogType type = FileDialogType::OPEN_FILE;
    std::string title = "Select File";
    std::string initial_directory;
    std::string default_filename;
    std::vector<FileFilter> filters;
    bool allow_multiple_selection = false;
    
    // Add common 3D model filters
    void add_3d_model_filters() {
        filters.clear();
        filters.emplace_back("All 3D Models", "*.stl;*.obj;*.3mf;*.ply;*.step;*.stp");
        filters.emplace_back("STL Files", "*.stl");
        filters.emplace_back("OBJ Files", "*.obj");
        filters.emplace_back("3MF Files", "*.3mf");
        filters.emplace_back("PLY Files", "*.ply");
        filters.emplace_back("STEP Files", "*.step;*.stp");
        filters.emplace_back("All Files", "*.*");
    }
    
    void add_gcode_filters() {
        filters.clear();
        filters.emplace_back("G-code Files", "*.gcode;*.g");
        filters.emplace_back("All Files", "*.*");
    }
};

// File dialog result
struct FileDialogResult {
    bool success = false;
    std::vector<std::string> selected_files;
    std::string selected_directory;
    
    // Convenience methods
    std::string get_first_file() const {
        return selected_files.empty() ? "" : selected_files[0];
    }
    
    bool has_files() const {
        return !selected_files.empty();
    }
    
    size_t file_count() const {
        return selected_files.size();
    }
};

// Cross-platform file dialog interface
class FileDialog {
public:
    // Static methods for common operations
    static FileDialogResult open_file_dialog(const FileDialogConfig& config);
    static FileDialogResult save_file_dialog(const FileDialogConfig& config);
    static FileDialogResult open_directory_dialog(const FileDialogConfig& config);
    
    // Convenience methods for 3D models
    static FileDialogResult open_3d_model() {
        FileDialogConfig config;
        config.title = "Open 3D Model";
        config.add_3d_model_filters();
        return open_file_dialog(config);
    }
    
    static FileDialogResult open_multiple_3d_models() {
        FileDialogConfig config;
        config.title = "Open 3D Models";
        config.allow_multiple_selection = true;
        config.add_3d_model_filters();
        return open_file_dialog(config);
    }
    
    static FileDialogResult save_gcode(const std::string& suggested_name = "") {
        FileDialogConfig config;
        config.type = FileDialogType::SAVE_FILE;
        config.title = "Save G-code";
        config.default_filename = suggested_name;
        config.add_gcode_filters();
        return save_file_dialog(config);
    }
    
    static FileDialogResult select_output_directory() {
        FileDialogConfig config;
        config.type = FileDialogType::OPEN_DIRECTORY;
        config.title = "Select Output Directory";
        return open_directory_dialog(config);
    }

    // Helper methods (made public for ImGuiFileBrowser access)
    static std::string build_filter_string(const std::vector<FileFilter>& filters);
    static std::vector<std::string> parse_multiple_files(const std::string& file_string);
    static std::string get_working_directory();
    static bool file_exists(const std::string& path);
    static bool directory_exists(const std::string& path);

private:
    // Platform-specific implementations
#ifdef _WIN32
    static FileDialogResult open_file_dialog_win32(const FileDialogConfig& config);
    static FileDialogResult save_file_dialog_win32(const FileDialogConfig& config);
    static FileDialogResult open_directory_dialog_win32(const FileDialogConfig& config);
#endif

#ifdef __linux__
    static FileDialogResult open_file_dialog_linux(const FileDialogConfig& config);
    static FileDialogResult save_file_dialog_linux(const FileDialogConfig& config);
    static FileDialogResult open_directory_dialog_linux(const FileDialogConfig& config);
#endif

#ifdef __APPLE__
    static FileDialogResult open_file_dialog_macos(const FileDialogConfig& config);
    static FileDialogResult save_file_dialog_macos(const FileDialogConfig& config);
    static FileDialogResult open_directory_dialog_macos(const FileDialogConfig& config);
#endif
};

// ImGui integrated file browser (fallback for when native dialogs are not available)
class ImGuiFileBrowser {
public:
    struct Config {
        std::string title = "File Browser";
        std::string current_directory;
        std::vector<std::string> allowed_extensions;
        bool show_directories = true;
        bool allow_multiple_selection = false;
        FileDialogType type = FileDialogType::OPEN_FILE;
        
        void set_3d_model_extensions() {
            allowed_extensions = {".stl", ".obj", ".3mf", ".ply", ".step", ".stp"};
        }
    };
    
private:
    Config config_;
    std::string current_path_;
    std::vector<std::string> directory_contents_;
    std::vector<std::string> selected_files_;
    std::string current_filename_;
    bool is_open_ = false;
    
public:
    ImGuiFileBrowser(const Config& config);
    
    // Show the file browser (call in ImGui render loop)
    bool show();
    
    // Get results
    FileDialogResult get_result() const;
    
    // Control
    void open();
    void close();
    bool is_open() const { return is_open_; }
    
    // Configuration
    void set_directory(const std::string& directory);
    void refresh_directory();

private:
    void draw_file_browser();
    void draw_directory_tree();
    void draw_file_list();
    void draw_controls();
    
    bool is_file_allowed(const std::string& filename) const;
    void navigate_to_directory(const std::string& directory);
    void navigate_up();
    void select_file(const std::string& filename);
    void toggle_file_selection(const std::string& filename);
    bool is_file_selected(const std::string& filename) const;
    
    std::string get_file_icon(const std::string& filename) const;
    std::string format_file_size(size_t size) const;
    std::string get_parent_directory(const std::string& path) const;
};

} // namespace gui
} // namespace turbo_snail