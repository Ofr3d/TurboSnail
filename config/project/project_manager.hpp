/**
 * @file project_manager.hpp
 * @brief Main project management system for TurboSnail
 *
 * Provides comprehensive project management including:
 * - Project lifecycle management (create, open, save, close)
 * - Recent projects tracking
 * - Auto-recovery and crash recovery
 * - Project templates
 * - Session management
 */

#pragma once

#include "project.hpp"
#include "../config/unified_config.hpp"
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
#include <unordered_map>
#include <functional>
#include <mutex>
#include <thread>
#include <condition_variable>

namespace turbo_snail {
namespace project {

/**
 * @brief Recent project entry
 */
struct RecentProject {
    std::filesystem::path file_path;
    std::string project_name;
    std::chrono::system_clock::time_point last_accessed;
    std::string thumbnail_path;         // Optional thumbnail path
    size_t model_count = 0;
    double estimated_print_time = 0.0;
    bool is_valid = true;
};

/**
 * @brief Auto-save entry
 */
struct AutoSaveEntry {
    std::filesystem::path project_path;
    std::filesystem::path autosave_path;
    std::chrono::system_clock::time_point timestamp;
    std::string project_name;
    bool is_valid = true;
};

/**
 * @brief Project template entry
 */
struct ProjectTemplate {
    std::string name;
    std::string description;
    std::string category;               // e.g., "Functional", "Artistic", "Mechanical"
    std::string thumbnail_path;         // Optional thumbnail
    std::filesystem::path template_file;
    std::vector<std::string> tags;      // Tags for searching
    std::string author = "TurboSnail";
    std::string version = "1.0";
    bool is_builtin = true;             // Built-in vs user-created
    std::chrono::system_clock::time_point created_at;
    int usage_count = 0;                // Usage statistics
};

/**
 * @brief Project manager event callbacks
 */
struct ProjectManagerCallbacks {
    using ProjectChangedCallback = std::function<void(Project*)>;
    using ProjectSavedCallback = std::function<void(const std::filesystem::path&)>;
    using ProjectLoadedCallback = std::function<void(Project*)>;
    using ProjectClosedCallback = std::function<void()>;
    using AutoSaveCallback = std::function<void(const AutoSaveEntry&)>;

    ProjectChangedCallback on_project_changed;
    ProjectSavedCallback on_project_saved;
    ProjectLoadedCallback on_project_loaded;
    ProjectClosedCallback on_project_closed;
    AutoSaveCallback on_auto_save;
};

/**
 * @brief Main project management class
 */
class ProjectManager {
public:
    static ProjectManager& instance();

    // Lifecycle management
    bool initialize();
    bool shutdown();

    // Project operations
    std::unique_ptr<Project> create_new_project(const std::string& name, const std::string& description = "");
    std::unique_ptr<Project> open_project(const std::filesystem::path& file_path);
    bool save_project(Project* project, const std::filesystem::path& file_path = "");
    bool save_project_as(Project* project, const std::filesystem::path& file_path);
    bool close_project(Project* project);
    std::unique_ptr<Project> get_current_project() const;

    // Project state
    bool has_open_project() const;
    bool is_project_modified() const;
    std::filesystem::path get_current_project_path() const;
    std::string get_current_project_name() const;

    // Recent projects management
    std::vector<RecentProject> get_recent_projects(size_t max_count = 10) const;
    bool add_to_recent_projects(const std::filesystem::path& project_path);
    bool remove_from_recent_projects(const std::filesystem::path& project_path);
    bool clear_recent_projects();
    bool load_recent_projects();

    // Auto-save management
    bool enable_auto_save(bool enable);
    bool set_auto_save_interval(int seconds);
    bool trigger_auto_save();
    std::vector<AutoSaveEntry> get_auto_saves() const;
    bool recover_from_auto_save(const AutoSaveEntry& autosave);
    bool clear_auto_saves();

    // Crash recovery
    bool check_for_crash_recovery();
    std::vector<AutoSaveEntry> get_crash_recovery_candidates() const;
    bool recover_from_crash(const AutoSaveEntry& recovery_entry);

    // Template management
    std::vector<ProjectTemplate> get_available_templates() const;
    std::unique_ptr<Project> create_project_from_template(const std::string& template_name);
    bool create_user_template(const Project* project, const std::string& template_name, const std::string& description = "");
    bool delete_user_template(const std::string& template_name);
    bool import_template(const std::filesystem::path& template_file);
    bool export_template(const std::string& template_name, const std::filesystem::path& output_path);

    // Project import/export
    bool import_project_from_file(const std::filesystem::path& file_path);
    bool export_project_to_file(const Project* project, const std::filesystem::path& output_path, bool include_models = true);
    bool backup_project(const Project* project, const std::filesystem::path& backup_path = "");

    // Configuration
    void set_callbacks(const ProjectManagerCallbacks& callbacks);
    void set_default_project_directory(const std::filesystem::path& directory);
    std::filesystem::path get_default_project_directory() const;
    void set_max_recent_projects(size_t max_count);
    size_t get_max_recent_projects() const;

    // Utility methods
    bool validate_project_file(const std::filesystem::path& file_path) const;
    std::string generate_project_name() const;
    std::filesystem::path get_suggested_project_path(const std::string& project_name) const;
    bool is_project_file(const std::filesystem::path& file_path) const;

    // Project information
    std::string get_project_info(const Project* project) const;
    std::vector<std::string> get_project_warnings(const Project* project) const;
    bool is_project_compatible(const Project* project) const;

    // Settings persistence
    bool save_settings();
    bool load_settings();

private:
    ProjectManager();
    ~ProjectManager();

    // Core data
    std::unique_ptr<Project> current_project_;
    std::vector<RecentProject> recent_projects_;
    std::vector<ProjectTemplate> builtin_templates_;
    std::vector<ProjectTemplate> user_templates_;
    std::vector<AutoSaveEntry> auto_saves_;

    // Configuration
    ProjectManagerCallbacks callbacks_;
    std::filesystem::path default_project_dir_;
    std::filesystem::path config_dir_;
    std::filesystem::path autosave_dir_;
    std::filesystem::path templates_dir_;
    size_t max_recent_projects_ = 10;
    bool auto_save_enabled_ = true;
    int auto_save_interval_ = 300; // 5 minutes

    // Threading
    mutable std::mutex mutex_;
    std::thread auto_save_thread_;
    std::condition_variable auto_save_cv_;
    bool shutdown_requested_ = false;
    bool auto_save_running_ = false;

    // Initialization
    bool initialize_directories();
    bool initialize_builtin_templates();
    bool load_configuration();
    bool save_configuration();

    // Auto-save thread
    void auto_save_worker();
    void start_auto_save_thread();
    void stop_auto_save_thread();

    // File operations
    bool save_recent_projects();
    bool save_auto_saves();
    bool save_templates();
    bool load_templates();
    bool clean_old_auto_saves();

    // Path management
    std::filesystem::path get_autosave_path(const std::filesystem::path& project_path) const;
    std::filesystem::path get_template_path(const std::string& template_name) const;
    std::filesystem::path get_recent_projects_file() const;
    std::filesystem::path get_settings_file() const;

    // Validation and cleanup
    bool validate_recent_projects();
    bool validate_auto_saves();
    bool cleanup_invalid_entries();

    // Template management
    bool register_template(const ProjectTemplate& template_info);
    bool unregister_template(const std::string& template_name);
    ProjectTemplate* find_template(const std::string& template_name);
    const ProjectTemplate* find_template(const std::string& template_name) const;

    // Event handling
    void notify_project_changed(Project* project);
    void notify_project_saved(const std::filesystem::path& path);
    void notify_project_loaded(Project* project);
    void notify_project_closed();
    void notify_auto_save(const AutoSaveEntry& autosave);

    // Project management helpers
    bool set_current_project(std::unique_ptr<Project> project);
    void update_project_access_time(const std::filesystem::path& project_path);
    bool backup_current_project() const;
    bool restore_project_backup(const std::filesystem::path& backup_path);

    // Configuration integration
    void sync_with_unified_config();
    void apply_project_config_to_unified(const ProjectConfig& config);
    void capture_unified_config_to_project(ProjectConfig& config);
};

/**
 * @brief Project management utilities
 */
namespace project_utils {
    std::string format_file_size(size_t bytes);
    std::string format_duration(std::chrono::system_clock::time_point time);
    std::string format_time_ago(std::chrono::system_clock::time_point time);
    bool create_project_thumbnail(const Project* project, const std::filesystem::path& output_path);
    std::vector<std::string> get_project_file_dependencies(const Project* project);
    bool validate_project_dependencies(const Project* project);
    std::string generate_project_description(const Project* project);
}

} // namespace project
} // namespace turbo_snail