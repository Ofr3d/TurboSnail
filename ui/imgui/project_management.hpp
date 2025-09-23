/**
 * @file project_management.hpp
 * @brief ImGui-based project management interface for TurboSnail
 *
 * Provides comprehensive GUI components for project management including:
 * - Project file dialogs (new, open, save, save as)
 * - Recent projects menu and panel
 * - Project properties dialog
 * - Template selection dialog
 * - Project browser and search
 * - Import/export dialogs
 * - Auto-recovery interface
 */

#pragma once

#include "../../config/project/project.hpp"
#include "../../config/project/project_manager.hpp"
#include "../../config/project/project_template.hpp"
#include "../../config/project/recent_projects.hpp"
#include <memory>
#include <string>
#include <functional>

// Forward declarations for ImGui
struct ImGuiContext;
struct ImFont;

namespace turbo_snail {
namespace ui {

/**
 * @brief Project management dialog result
 */
struct ProjectDialogResult {
    bool success = false;
    std::filesystem::path file_path;
    std::string project_name;
    std::string template_name;
    bool create_new = false;
    bool open_existing = false;
    bool save_as = false;
};

/**
 * @brief Project management UI state
 */
struct ProjectManagementUIState {
    bool show_new_project_dialog = false;
    bool show_open_project_dialog = false;
    bool show_save_project_dialog = false;
    bool show_save_as_project_dialog = false;
    bool show_project_properties_dialog = false;
    bool show_template_selection_dialog = false;
    bool show_recent_projects_panel = false;
    bool show_project_browser = false;
    bool show_import_dialog = false;
    bool show_export_dialog = false;
    bool show_recovery_dialog = false;

    // Dialog state
    std::string new_project_name;
    std::string new_project_description;
    std::string selected_template;
    std::string search_query;
    std::filesystem::path current_path;
    std::string file_filter;

    // UI preferences
    bool show_thumbnails = true;
    bool show_project_stats = true;
    bool show_preview_panel = true;
    bool compact_view = false;
    float thumbnail_size = 128.0f;
    int sort_option = 0; // 0: Name, 1: Date, 2: Size, etc.

    // Recent projects UI state
    std::string recent_projects_search;
    bool recent_projects_show_favorites = false;
    bool recent_projects_sort_descending = true;
    int recent_projects_filter_category = -1; // -1: All, 0: Functional, etc.

    // Template UI state
    std::string template_search;
    int template_category_filter = -1;
    int template_difficulty_filter = -1;
};

/**
 * @brief Project management interface class
 */
class ProjectManagementUI {
public:
    ProjectManagementUI();
    ~ProjectManagementUI();

    // Main interface methods
    void initialize();
    void shutdown();
    void render();
    void render_menu_bar();
    void render_dialogs();
    void render_panels();

    // Dialog operations
    ProjectDialogResult show_new_project_dialog();
    ProjectDialogResult show_open_project_dialog();
    ProjectDialogResult show_save_project_dialog();
    ProjectDialogResult show_save_as_project_dialog();
    void show_project_properties_dialog();
    void show_template_selection_dialog();
    void show_recovery_dialog();

    // Panel rendering
    void render_recent_projects_panel();
    void render_project_browser();
    void render_project_properties_panel();
    void render_template_panel();
    void render_project_stats_panel();

    // File dialogs
    bool show_file_dialog(const std::string& title, const std::string& filters, bool save_mode = false);
    std::filesystem::path get_selected_file_path() const;

    // Template selection
    std::string get_selected_template() const;
    void set_selected_template(const std::string& template_name);

    // State management
    void set_current_project(std::shared_ptr<project::Project> project);
    std::shared_ptr<project::Project> get_current_project() const;
    void refresh_project_list();
    void update_ui_state();

    // Event callbacks
    using ProjectCreatedCallback = std::function<void(const std::filesystem::path&)>;
    using ProjectOpenedCallback = std::function<void(const std::filesystem::path&)>;
    using ProjectSavedCallback = std::function<void(const std::filesystem::path&)>;
    using ProjectClosedCallback = std::function<void()>;

    void set_callbacks(ProjectCreatedCallback created, ProjectOpenedCallback opened,
                      ProjectSavedCallback saved, ProjectClosedCallback closed);

    // UI customization
    void set_ui_preferences(const ProjectManagementUIState& preferences);
    const ProjectManagementUIState& get_ui_preferences() const;

    // Utility methods
    bool is_any_dialog_open() const;
    void close_all_dialogs();
    void focus_search_box();
    void render_project_thumbnail(const std::shared_ptr<project::Project>& project, float size = 128.0f);
    void render_project_stats(const std::shared_ptr<project::Project>& project);

private:
    // Core data
    std::shared_ptr<project::Project> current_project_;
    ProjectManagementUIState ui_state_;
    bool initialized_ = false;

    // Callbacks
    ProjectCreatedCallback on_project_created_;
    ProjectOpenedCallback on_project_opened_;
    ProjectSavedCallback on_project_saved_;
    ProjectClosedCallback on_project_closed_;

    // File dialog state
    std::filesystem::path selected_file_path_;
    bool file_dialog_active_ = false;
    bool file_dialog_save_mode_ = false;
    std::string file_dialog_title_;
    std::string file_dialog_filters_;

    // Internal rendering methods
    void render_new_project_dialog();
    void render_open_project_dialog();
    void render_save_project_dialog();
    void render_save_as_project_dialog();
    void render_project_properties_dialog();
    void render_template_selection_dialog_internal();
    void render_recovery_dialog_internal();

    // Panel rendering helpers
    void render_recent_projects_list();
    void render_project_grid();
    void render_template_grid();
    void render_project_details(const std::shared_ptr<project::Project>& project);
    void render_template_details(const std::shared_ptr<project::ProjectTemplate>& template_def);

    // File dialog rendering
    void render_file_dialog();
    void render_file_browser(const std::filesystem::path& current_path);
    void render_file_list(const std::filesystem::path& directory);
    void render_file_filter_combo();
    void render_path_navigation();

    // Template rendering helpers
    void render_template_card(const std::shared_ptr<project::ProjectTemplate>& template_def);
    void render_template_filters();
    void render_template_search();
    void render_template_categories();

    // Project rendering helpers
    void render_project_card(const std::shared_ptr<project::Project>& project);
    void render_project_context_menu(const std::shared_ptr<project::Project>& project);
    void render_project_actions(const std::shared_ptr<project::Project>& project);
    void render_project_status(const std::shared_ptr<project::Project>& project);

    // Statistics rendering
    void render_project_statistics(const std::shared_ptr<project::Project>& project);
    void render_project_timeline(const std::shared_ptr<project::Project>& project);
    void render_project_activity(const std::shared_ptr<project::Project>& project);

    // Utility rendering methods
    void render_thumbnail_placeholder(float size);
    void render_loading_spinner(const std::string& text);
    void render_error_message(const std::string& message);
    void render_success_message(const std::string& message);
    void render_help_text(const std::string& text);
    void render_progress_bar(float progress, const std::string& label);

    // Input handling
    void handle_keyboard_shortcuts();
    void handle_mouse_input();
    void handle_drag_drop();

    // State management helpers
    void update_project_list();
    void update_template_list();
    void update_recent_projects_list();
    void update_ui_preferences();

    // File operations helpers
    std::vector<std::filesystem::path> get_project_files_in_directory(const std::filesystem::path& directory);
    std::vector<std::filesystem::path> get_project_files_matching_search(const std::string& query);
    bool is_project_file(const std::filesystem::path& file_path) const;

    // Template helpers
    std::vector<std::shared_ptr<project::ProjectTemplate>> get_filtered_templates() const;
    std::string get_template_category_name(int category) const;
    std::string get_template_difficulty_name(int difficulty) const;

    // Project helpers
    std::string get_project_status_text(const std::shared_ptr<project::Project>& project) const;
    std::string get_project_size_text(const std::shared_ptr<project::Project>& project) const;
    std::string get_project_date_text(const std::shared_ptr<project::Project>& project) const;
    ImVec4 get_project_status_color(const std::shared_ptr<project::Project>& project) const;

    // UI helpers
    bool is_hovered_over_thumbnail(const ImVec2& pos, float size) const;
    void center_dialog_on_screen();
    void set_dialog_size(const ImVec2& size);
    void add_dialog_padding();

    // Formatting helpers
    std::string format_file_size(size_t bytes) const;
    std::string format_date(const std::chrono::system_clock::time_point& time) const;
    std::string format_duration(double seconds) const;
    std::string truncate_string(const std::string& str, size_t max_length) const;

    // Constants
    static constexpr float DEFAULT_THUMBNAIL_SIZE = 128.0f;
    static constexpr int MAX_PROJECT_NAME_LENGTH = 100;
    static constexpr int MAX_SEARCH_LENGTH = 200;
    static constexpr int MAX_PATH_LENGTH = 1000;
    static constexpr float DIALOG_PADDING = 10.0f;
    static constexpr float CARD_SPACING = 5.0f;
    static constexpr int GRID_COLUMNS = 4;
    static constexpr int RECENT_PROJECTS_MAX_ITEMS = 10;
};

/**
 * @brief Project management menu bar integration
 */
class ProjectMenuBar {
public:
    static void render_project_menu(ProjectManagementUI& project_ui);
    static void render_file_menu(ProjectManagementUI& project_ui);
    static void render_edit_menu(ProjectManagementUI& project_ui);
    static void render_view_menu(ProjectManagementUI& project_ui);
    static void render_help_menu(ProjectManagementUI& project_ui);

private:
    static void render_recent_projects_menu(ProjectManagementUI& project_ui);
    static void render_templates_menu(ProjectManagementUI& project_ui);
    static void render_project_actions_menu(ProjectManagementUI& project_ui);
};

/**
 * @brief Project management toolbar
 */
class ProjectToolbar {
public:
    static void render_toolbar(ProjectManagementUI& project_ui);
    static void render_project_actions(ProjectManagementUI& project_ui);
    static void render_view_options(ProjectManagementUI& project_ui);
    static void render_search_box(ProjectManagementUI& project_ui);
    static void render_status_info(ProjectManagementUI& project_ui);

private:
    static void render_new_project_button(ProjectManagementUI& project_ui);
    static void render_open_project_button(ProjectManagementUI& project_ui);
    static void render_save_project_button(ProjectManagementUI& project_ui);
    static void render_save_as_project_button(ProjectManagementUI& project_ui);
    static void render_project_properties_button(ProjectManagementUI& project_ui);
};

/**
 * @brief Project management keyboard shortcuts
 */
class ProjectShortcuts {
public:
    static void handle_shortcuts(ProjectManagementUI& project_ui);
    static void register_default_shortcuts();
    static bool is_modifier_pressed();
    static bool is_new_project_shortcut();
    static bool is_open_project_shortcut();
    static bool is_save_project_shortcut();
    static bool is_save_as_project_shortcut();
    static bool is_close_project_shortcut();

private:
    static void handle_project_creation_shortcuts(ProjectManagementUI& project_ui);
    static void handle_project_file_shortcuts(ProjectManagementUI& project_ui);
    static void handle_project_view_shortcuts(ProjectManagementUI& project_ui);
    static void handle_project_dialog_shortcuts(ProjectManagementUI& project_ui);
};

/**
 * @brief Project management drag and drop support
 */
class ProjectDragDrop {
public:
    static void handle_drag_drop(ProjectManagementUI& project_ui);
    static bool is_project_file_drop(const ImGuiPayload* payload);
    static bool is_model_file_drop(const ImGuiPayload* payload);
    static bool is_project_template_drop(const ImGuiPayload* payload);
    static void process_project_file_drop(const std::filesystem::path& file_path);
    static void process_model_file_drop(const std::filesystem::path& file_path);
    static void process_template_drop(const std::string& template_name);

private:
    static void setup_drag_drop_types();
    static void render_drop_target_indicators();
    static void render_drag_source_visualization();
};

/**
 * @brief Project management preferences and settings
 */
class ProjectPreferences {
public:
    static void render_preferences_dialog(ProjectManagementUI& project_ui);
    static void save_preferences(const ProjectManagementUIState& state);
    static void load_preferences(ProjectManagementUIState& state);
    static void reset_to_defaults(ProjectManagementUIState& state);

private:
    static void render_general_preferences(ProjectManagementUI& project_ui);
    static void render_ui_preferences(ProjectManagementUI& project_ui);
    static void render_file_preferences(ProjectManagementUI& project_ui);
    static void render_template_preferences(ProjectManagementUI& project_ui);
    static void render_recent_projects_preferences(ProjectManagementUI& project_ui);
};

} // namespace ui
} // namespace turbo_snail