/**
 * @file file_browser.hpp
 * @brief Comprehensive file browser for TurboSnail
 *
 * Provides file browsing with recent files management, preview functionality,
 * and support for multiple 3D file formats.
 */

#ifndef TURBOSNAIL_FILE_BROWSER_HPP
#define TURBOSNAIL_FILE_BROWSER_HPP

#include <imgui.h>
#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <functional>
#include <filesystem>
#include <map>
#include <set>

namespace turbo_snail {
namespace gui {
namespace file_browser {

/**
 * @enum FileType
 * @brief Supported file types
 */
enum class FileType {
    STL,        ///< STL 3D model files
    OBJ,        ///< OBJ 3D model files
    THREE_MF,   ///< 3MF 3D model files
    PLY,        ///< PLY 3D model files
    STEP,       ///< STEP 3D model files
    GCODE,      ///< G-code files
    PROJECT,    ///< TurboSnail project files
    UNKNOWN     ///< Unknown file type
};

/**
 * @struct FilePreview
 * @brief File preview information
 */
struct FilePreview {
    std::string filename;
    std::string path;
    FileType type = FileType::UNKNOWN;
    size_t file_size = 0;
    std::chrono::system_clock::time_point modified_time;

    // 3D model specific info
    int triangle_count = 0;
    int vertex_count = 0;
    float volume_cm3 = 0.0f;
    ImVec3 bounding_box_min = {0.0f, 0.0f, 0.0f};
    ImVec3 bounding_box_max = {0.0f, 0.0f, 0.0f};

    // Preview thumbnail (placeholder for actual thumbnail data)
    bool has_thumbnail = false;
    std::vector<unsigned char> thumbnail_data;

    // Validation status
    bool is_valid = true;
    std::string validation_message;

    // File metadata
    std::map<std::string, std::string> metadata;
};

/**
 * @struct RecentFile
 * @brief Recent file entry
 */
struct RecentFile {
    std::string path;
    std::string display_name;
    FileType type = FileType::UNKNOWN;
    std::chrono::system_clock::time_point last_accessed;
    int access_count = 0;
    FilePreview preview;
};

/**
 * @struct BrowserState
 * @brief Current browser state
 */
struct BrowserState {
    std::string current_directory;
    std::string selected_file;
    std::vector<std::string> navigation_history;
    int history_index = -1;

    // View settings
    bool show_hidden_files = false;
    bool show_preview = true;
    bool show_details = false;
    bool sort_ascending = true;
    std::string sort_by = "name"; // name, size, date, type

    // Filter settings
    std::set<FileType> file_type_filter = {FileType::STL, FileType::OBJ, FileType::THREE_MF, FileType::PLY, FileType::STEP};
    std::string search_filter;

    // Selection
    std::vector<std::string> selected_files;
};

/**
 * @struct BrowserConfig
 * @brief Browser configuration
 */
struct BrowserConfig {
    int max_recent_files = 20;
    int max_history_entries = 50;
    bool remember_navigation = true;
    bool auto_refresh = true;
    int refresh_interval_ms = 5000;
    std::string default_directory = "";

    // Thumbnail settings
    bool generate_thumbnails = true;
    int thumbnail_size = 128;
    int max_thumbnail_cache = 1000;

    // Preview settings
    bool enable_3d_preview = true;
    float preview_quality = 0.8f;
    int max_preview_triangles = 100000;
};

/**
 * @class FileBrowser
 * @brief Main file browser class
 */
class FileBrowser {
public:
    FileBrowser();
    ~FileBrowser();

    // Initialization
    bool Initialize();
    void SetConfig(const BrowserConfig& config) { config_ = config; }
    const BrowserConfig& GetConfig() const { return config_; }

    // Main rendering
    void Render();
    void RenderFileList();
    void RenderPreviewPanel();
    void RenderNavigationControls();
    void RenderFilterControls();
    void RenderRecentFiles();
    void RenderFavorites();

    // File operations
    bool OpenFile(const std::string& path);
    bool SaveFile(const std::string& path, const std::string& content = "");
    std::string ShowOpenDialog();
    std::string ShowSaveDialog();
    std::vector<std::string> ShowOpenMultipleDialog();

    // Navigation
    void NavigateTo(const std::string& path);
    void NavigateUp();
    void NavigateBack();
    void NavigateForward();
    void NavigateHome();

    // Selection
    void SelectFile(const std::string& path);
    void SelectMultiple(const std::vector<std::string>& paths);
    void ClearSelection();
    const std::vector<std::string>& GetSelectedFiles() const { return state_.selected_files; }
    std::string GetSelectedFile() const { return state_.selected_file; }

    // Recent files management
    void AddRecentFile(const std::string& path);
    void RemoveRecentFile(const std::string& path);
    void ClearRecentFiles();
    const std::vector<RecentFile>& GetRecentFiles() const { return recent_files_; }

    // Favorites management
    void AddFavorite(const std::string& path, const std::string& name = "");
    void RemoveFavorite(const std::string& path);
    const std::vector<std::pair<std::string, std::string>>& GetFavorites() const { return favorites_; }

    // File type detection
    FileType DetectFileType(const std::string& path) const;
    std::string GetFileExtension(FileType type) const;
    std::string GetFileTypeDescription(FileType type) const;
    std::vector<std::string> GetSupportedExtensions() const;

    // Preview generation
    FilePreview GeneratePreview(const std::string& path);
    bool GenerateThumbnail(const std::string& path, std::vector<unsigned char>& thumbnail_data);

    // Search and filtering
    void SetSearchFilter(const std::string& filter) { state_.search_filter = filter; }
    void SetFileTypeFilter(const std::set<FileType>& filter) { state_.file_type_filter = filter; }
    std::vector<std::string> GetFilteredFiles() const;

    // Callbacks
    void SetFileSelectedCallback(std::function<void(const std::string&)> callback) {
        on_file_selected_ = callback;
    }

    void SetFileOpenedCallback(std::function<void(const std::string&)> callback) {
        on_file_opened_ = callback;
    }

    void SetDirectoryChangedCallback(std::function<void(const std::string&)> callback) {
        on_directory_changed_ = callback;
    }

    // State management
    const BrowserState& GetState() const { return state_; }
    void SetState(const BrowserState& state) { state_ = state; }

    // Persistence
    bool LoadSettings();
    bool SaveSettings();
    void LoadRecentFiles();
    void SaveRecentFiles();

private:
    // Configuration and state
    BrowserConfig config_;
    BrowserState state_;

    // File data
    std::vector<std::filesystem::directory_entry> directory_entries_;
    std::vector<RecentFile> recent_files_;
    std::vector<std::pair<std::string, std::string>> favorites_; // path -> name

    // Preview cache
    std::map<std::string, FilePreview> preview_cache_;
    std::map<std::string, std::vector<unsigned char>> thumbnail_cache_;

    // Callbacks
    std::function<void(const std::string&)> on_file_selected_;
    std::function<void(const std::string&)> on_file_opened_;
    std::function<void(const std::string&)> on_directory_changed_;

    // Internal state
    bool initialized_ = false;
    std::chrono::steady_clock::time_point last_refresh_;
    bool needs_refresh_ = true;

    // Helper methods
    void refresh_directory();
    void sort_directory_entries();
    void update_current_directory();

    void render_file_entry(const std::filesystem::directory_entry& entry, int index);
    void render_context_menu(const std::filesystem::directory_entry& entry);
    void render_breadcrumb_navigation();
    void render_file_details(const std::string& path);

    bool is_file_supported(const std::filesystem::directory_entry& entry) const;
    bool matches_filter(const std::filesystem::directory_entry& entry) const;

    std::string format_file_size(size_t size) const;
    std::string format_date_time(const std::chrono::system_clock::time_point& time) const;
    ImVec4 get_file_type_color(FileType type) const;

    void load_favorites();
    void save_favorites();
    void add_to_history(const std::string& path);

    // Preview helpers
    FilePreview generate_stl_preview(const std::string& path);
    FilePreview generate_obj_preview(const std::string& path);
    FilePreview generate_3mf_preview(const std::string& path);
    FilePreview generate_ply_preview(const std::string& path);
    FilePreview generate_step_preview(const std::string& path);
};

/**
 * @class FileBrowserPanel
 * @brief UI panel for file browser integration
 */
class FileBrowserPanel {
public:
    FileBrowserPanel();
    ~FileBrowserPanel();

    void Render();
    void SetBrowser(std::shared_ptr<FileBrowser> browser) { browser_ = browser; }

    void SetPanelVisible(bool visible) { is_visible_ = visible; }
    bool IsPanelVisible() const { return is_visible_; }

    void SetPanelTitle(const std::string& title) { panel_title_ = title; }

private:
    std::shared_ptr<FileBrowser> browser_;
    std::string panel_title_ = "File Browser";
    bool is_visible_ = false;
    float panel_width_ = 400.0f;

    void render_header();
    void render_toolbar();
    void render_content();
};

/**
 * @class RecentFilesMenu
 * @brief Recent files menu integration
 */
class RecentFilesMenu {
public:
    RecentFilesMenu();
    ~RecentFilesMenu();

    void Render();
    void SetBrowser(std::shared_ptr<FileBrowser> browser) { browser_ = browser; }

    void SetMaxItems(int max_items) { max_items_ = max_items; }
    int GetMaxItems() const { return max_items_; }

private:
    std::shared_ptr<FileBrowser> browser_;
    int max_items_ = 10;

    void render_recent_files_submenu();
    void render_favorites_submenu();
};

/**
 * @class FileDropZone
 * @brief Drag and drop file zone
 */
class FileDropZone {
public:
    FileDropZone();
    ~FileDropZone();

    void Render(const ImVec2& size);
    bool HasDroppedFiles() const { return has_dropped_files_; }
    const std::vector<std::string>& GetDroppedFiles() const { return dropped_files_; }

    void SetCallback(std::function<void(const std::vector<std::string>&)> callback) {
        on_files_dropped_ = callback;
    }

private:
    bool has_dropped_files_ = false;
    std::vector<std::string> dropped_files_;
    std::function<void(const std::vector<std::string>&)> on_files_dropped_;

    bool is_hovered_ = false;
    ImVec2 drop_zone_size_;
};

/**
 * @struct FileBrowserStyles
 * @brief Styling for file browser components
 */
struct FileBrowserStyles {
    static void apply_browser_style();
    static void apply_preview_style();
    static void apply_menu_style();

    static ImVec4 get_file_type_color(FileType type);
    static ImVec4 get_status_color(const std::string& status);
    static ImVec4 get_preview_background();
};

/**
 * @class FileBrowserIntegration
 * @brief Main integration class for file browser in TurboSnail
 */
class FileBrowserIntegration {
public:
    FileBrowserIntegration();
    ~FileBrowserIntegration();

    bool Initialize();
    void Render();
    void Shutdown();

    // Component access
    std::shared_ptr<FileBrowser> GetBrowser() { return browser_; }
    std::shared_ptr<FileBrowserPanel> GetPanel() { return panel_; }
    std::shared_ptr<RecentFilesMenu> GetMenu() { return menu_; }
    std::shared_ptr<FileDropZone> GetDropZone() { return drop_zone_; }

    // Convenience methods
    void ShowOpenDialog();
    void ShowSaveDialog();
    void AddRecentFile(const std::string& path);
    void NavigateTo(const std::string& path);

    // Callbacks for main application
    void SetFileOpenCallback(std::function<void(const std::string&)> callback) {
        on_file_open_ = callback;
    }

    void SetFileSaveCallback(std::function<void(const std::string&)> callback) {
        on_file_save_ = callback;
    }

private:
    std::shared_ptr<FileBrowser> browser_;
    std::shared_ptr<FileBrowserPanel> panel_;
    std::shared_ptr<RecentFilesMenu> menu_;
    std::shared_ptr<FileDropZone> drop_zone_;

    std::function<void(const std::string&)> on_file_open_;
    std::function<void(const std::string&)> on_file_save_;

    bool initialized_ = false;
};

} // namespace file_browser
} // namespace gui
} // namespace turbo_snail

#endif // TURBOSNAIL_FILE_BROWSER_HPP