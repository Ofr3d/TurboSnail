/**
 * @file user_workflow.hpp
 * @brief User Workflow Management System for TurboSnail
 * 
 * Provides comprehensive user workflow optimization including:
 * - Recent Files management
 * - Preset system
 * - User preferences
 * - Keyboard shortcuts
 * - Help system
 * - Onboarding experience
 */

#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include <chrono>
#include <memory>
#include <imgui.h>

namespace turbo_snail {
namespace gui {
namespace workflow {

// ═══════════════════════════════════════════════════════════════════════════
// Recent Files Management
// ═══════════════════════════════════════════════════════════════════════════

struct RecentFileEntry {
    std::string file_path;
    std::string display_name;
    std::chrono::system_clock::time_point last_accessed;
    std::string file_type;    // "STL", "OBJ", "3MF", etc.
    size_t file_size = 0;
    bool exists = true;       // Check if file still exists
    
    // Project-specific data
    std::string last_used_preset;
    std::string thumbnail_path;  // For future thumbnail support
};

class RecentFilesManager {
public:
    RecentFilesManager(size_t max_files = 20);
    
    // File management
    void add_file(const std::string& file_path);
    void remove_file(const std::string& file_path);
    void clear_all();
    
    // Access
    const std::vector<RecentFileEntry>& get_recent_files() const { return recent_files_; }
    std::vector<RecentFileEntry> get_by_type(const std::string& type) const;
    
    // UI rendering
    void render_recent_files_menu();
    void render_recent_files_sidebar();
    bool render_quick_access_buttons();
    
    // Persistence
    void save_to_file(const std::string& config_path);
    void load_from_file(const std::string& config_path);
    
    // Events
    void set_file_selected_callback(std::function<void(const std::string&)> callback) {
        on_file_selected_ = callback;
    }
    
private:
    std::vector<RecentFileEntry> recent_files_;
    size_t max_files_;
    std::function<void(const std::string&)> on_file_selected_;
    
    void validate_files();  // Check if files still exist
    void sort_by_last_accessed();
    std::string get_file_type(const std::string& path) const;
};

// ═══════════════════════════════════════════════════════════════════════════
// Print Settings Preset Management
// ═══════════════════════════════════════════════════════════════════════════

struct PrintPreset {
    std::string name;
    std::string description;
    std::string category;  // "Quality", "Speed", "Material", "Custom"
    
    // Basic settings
    float layer_height = 0.2f;
    int perimeter_count = 3;
    float infill_density = 20.0f;
    
    // Advanced settings
    float print_speed = 50.0f;
    float travel_speed = 120.0f;
    bool support_enabled = false;
    
    // Material settings
    float nozzle_temp = 210.0f;
    float bed_temp = 60.0f;
    
    // Metadata
    std::chrono::system_clock::time_point created;
    std::chrono::system_clock::time_point last_used;
    bool is_built_in = false;
    bool is_favorite = false;
};

class PresetManager {
public:
    PresetManager();
    
    // Preset management
    void add_preset(const PrintPreset& preset);
    void remove_preset(const std::string& name);
    void update_preset(const std::string& name, const PrintPreset& preset);
    
    // Access
    std::vector<PrintPreset> get_presets_by_category(const std::string& category) const;
    PrintPreset* get_preset(const std::string& name);
    std::vector<PrintPreset> get_favorites() const;
    
    // UI rendering
    void render_preset_selector();
    void render_preset_manager();
    bool render_quick_presets();
    
    // Import/Export
    void export_preset(const std::string& name, const std::string& file_path);
    bool import_preset(const std::string& file_path);
    
    // Events
    void set_preset_selected_callback(std::function<void(const PrintPreset&)> callback) {
        on_preset_selected_ = callback;
    }
    
    // Persistence
    void save_presets(const std::string& config_path);
    void load_presets(const std::string& config_path);
    
private:
    std::vector<PrintPreset> presets_;
    std::function<void(const PrintPreset&)> on_preset_selected_;
    
    void create_default_presets();
    void sort_presets();
};

// ═══════════════════════════════════════════════════════════════════════════
// User Preferences System
// ═══════════════════════════════════════════════════════════════════════════

struct UserPreferences {
    // Interface preferences
    int theme_index = 0;
    bool dark_mode = true;
    float ui_scale = 1.0f;
    bool show_tooltips = true;
    bool auto_save_projects = true;
    
    // Workflow preferences
    bool auto_slice_on_load = false;
    bool show_recent_files_on_start = true;
    bool remember_window_layout = true;
    std::string default_output_directory;
    std::string default_project_directory;
    
    // Performance preferences
    bool enable_gpu_acceleration = true;
    bool enable_multi_threading = true;
    int max_recent_files = 20;
    
    // Notifications
    bool show_slice_complete_notification = true;
    bool show_error_notifications = true;
    bool play_notification_sounds = false;
};

class UserPreferencesManager {
public:
    UserPreferencesManager();
    
    // Preferences access
    UserPreferences& get_preferences() { return preferences_; }
    const UserPreferences& get_preferences() const { return preferences_; }
    
    // UI rendering
    void render_preferences_dialog();
    
    // Persistence
    void save_preferences(const std::string& config_path);
    void load_preferences(const std::string& config_path);
    
    // Events
    void set_preferences_changed_callback(std::function<void()> callback) {
        on_preferences_changed_ = callback;
    }
    
private:
    UserPreferences preferences_;
    std::function<void()> on_preferences_changed_;
    
    void render_interface_preferences();
    void render_workflow_preferences();
    void render_performance_preferences();
};

// ═══════════════════════════════════════════════════════════════════════════
// Keyboard Shortcuts System
// ═══════════════════════════════════════════════════════════════════════════

enum class ShortcutAction {
    FILE_NEW,
    FILE_OPEN,
    FILE_SAVE,
    FILE_EXPORT_GCODE,
    EDIT_UNDO,
    EDIT_REDO,
    VIEW_ZOOM_FIT,
    VIEW_ZOOM_IN,
    VIEW_ZOOM_OUT,
    SLICE_MODEL,
    TOGGLE_WIREFRAME,
    TOGGLE_SUPPORT,
    QUICK_SLICE_DRAFT,
    QUICK_SLICE_QUALITY
};

struct KeyboardShortcut {
    ShortcutAction action;
    int key;                    // ImGuiKey
    bool ctrl = false;
    bool shift = false;
    bool alt = false;
    std::string description;
    std::function<void()> callback;
};

class KeyboardShortcutManager {
public:
    KeyboardShortcutManager();
    
    // Shortcut management
    void register_shortcut(const KeyboardShortcut& shortcut);
    void unregister_shortcut(ShortcutAction action);
    
    // Input handling
    void process_input();
    bool is_shortcut_pressed(ShortcutAction action) const;
    
    // UI
    void render_shortcuts_help();
    void render_shortcuts_customization();
    
    // Get shortcuts for display
    std::string get_shortcut_text(ShortcutAction action) const;
    
private:
    std::unordered_map<ShortcutAction, KeyboardShortcut> shortcuts_;
    
    void setup_default_shortcuts();
    bool check_shortcut_match(const KeyboardShortcut& shortcut) const;
    std::string format_shortcut_text(const KeyboardShortcut& shortcut) const;
};

// ═══════════════════════════════════════════════════════════════════════════
// Help System
// ═══════════════════════════════════════════════════════════════════════════

struct HelpTopic {
    std::string title;
    std::string content;
    std::string category;
    std::vector<std::string> keywords;
    std::string icon;
};

class HelpSystem {
public:
    HelpSystem();
    
    // Help content
    void add_help_topic(const HelpTopic& topic);
    std::vector<HelpTopic> search_help(const std::string& query) const;
    
    // UI rendering
    void render_help_window();
    void render_context_help();
    void render_tooltip_help(const std::string& topic_id, const std::string& default_text);
    
    // Quick help
    bool show_help_for_current_context();
    void set_current_context(const std::string& context) { current_context_ = context; }
    
private:
    std::vector<HelpTopic> help_topics_;
    std::string current_context_;
    std::string search_query_;
    
    void create_default_help_topics();
    void render_help_topic(const HelpTopic& topic);
};

// ═══════════════════════════════════════════════════════════════════════════
// New User Onboarding
// ═══════════════════════════════════════════════════════════════════════════

enum class OnboardingStep {
    WELCOME,
    FIRST_MODEL_LOAD,
    BASIC_SETTINGS,
    FIRST_SLICE,
    WORKFLOW_OVERVIEW,
    COMPLETED
};

struct OnboardingState {
    OnboardingStep current_step = OnboardingStep::WELCOME;
    bool show_onboarding = true;
    bool skip_onboarding = false;
    std::chrono::system_clock::time_point started;
    std::vector<OnboardingStep> completed_steps;
};

class OnboardingManager {
public:
    OnboardingManager();
    
    // Onboarding control
    void start_onboarding();
    void complete_step(OnboardingStep step);
    void skip_onboarding();
    bool is_onboarding_active() const { return state_.show_onboarding && !state_.skip_onboarding; }
    
    // UI rendering
    void render_onboarding_overlay();
    void render_step_indicator();
    
    // Progress tracking
    float get_progress() const;
    bool is_step_completed(OnboardingStep step) const;
    
    // Events
    void set_step_completed_callback(std::function<void(OnboardingStep)> callback) {
        on_step_completed_ = callback;
    }
    
private:
    OnboardingState state_;
    std::function<void(OnboardingStep)> on_step_completed_;
    
    void render_welcome_step();
    void render_first_model_step();
    void render_basic_settings_step();
    void render_first_slice_step();
    void render_workflow_overview_step();
};

// ═══════════════════════════════════════════════════════════════════════════
// Main Workflow Manager - Coordinates All Systems
// ═══════════════════════════════════════════════════════════════════════════

class WorkflowManager {
public:
    WorkflowManager();
    ~WorkflowManager();
    
    // Initialize all subsystems
    void initialize(const std::string& config_directory);
    void shutdown();
    
    // Access to subsystems
    RecentFilesManager& get_recent_files() { return *recent_files_; }
    PresetManager& get_presets() { return *preset_manager_; }
    UserPreferencesManager& get_preferences() { return *preferences_; }
    KeyboardShortcutManager& get_shortcuts() { return *shortcuts_; }
    HelpSystem& get_help() { return *help_system_; }
    OnboardingManager& get_onboarding() { return *onboarding_; }
    
    // Main UI rendering
    void render_workflow_enhancements();
    void process_input();
    
    // Configuration
    void save_all_config();
    void load_all_config();
    
    // Events - connect to main application
    void set_model_load_callback(std::function<void(const std::string&)> callback);
    void set_settings_changed_callback(std::function<void()> callback);
    
private:
    std::string config_directory_;
    
    // Subsystem managers
    std::unique_ptr<RecentFilesManager> recent_files_;
    std::unique_ptr<PresetManager> preset_manager_;
    std::unique_ptr<UserPreferencesManager> preferences_;
    std::unique_ptr<KeyboardShortcutManager> shortcuts_;
    std::unique_ptr<HelpSystem> help_system_;
    std::unique_ptr<OnboardingManager> onboarding_;
    
    // State
    bool show_preferences_dialog_ = false;
    bool show_help_window_ = false;
    bool show_preset_manager_ = false;
    
    // Callbacks
    std::function<void(const std::string&)> on_model_load_;
    std::function<void()> on_settings_changed_;
    
    void setup_event_connections();
};

} // namespace workflow
} // namespace gui
} // namespace turbo_snail