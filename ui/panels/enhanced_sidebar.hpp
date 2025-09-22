/**
 * @file enhanced_sidebar.hpp
 * @brief Enhanced Sidebar with User Workflow Optimizations
 * 
 * This enhanced sidebar integrates all workflow improvements:
 * - Recent Files with quick access
 * - Preset management
 * - Drag & drop support
 * - Progress indicators
 * - Context-sensitive help
 * - Keyboard shortcut hints
 */

#pragma once

#include "user_workflow.hpp"
#include "minimal_settings.hpp"
#include "../../engine/config/print_config.hpp"
#include <imgui.h>
#include <functional>
#include <memory>
#include <string>

namespace turbo_snail {
namespace gui {

// ═══════════════════════════════════════════════════════════════════════════
// Enhanced Sidebar State
// ═══════════════════════════════════════════════════════════════════════════

struct SidebarState {
    // Layout
    float width = 280.0f;
    float min_width = 250.0f;
    float max_width = 400.0f;
    
    // Section visibility
    bool show_recent_files = true;
    bool show_quick_presets = true;
    bool show_project_info = true;
    bool show_progress = true;
    bool show_help_hints = true;
    
    // Interaction state
    bool is_dragging_files = false;
    std::string drag_drop_preview;
    
    // Current operation state
    bool is_slicing = false;
    float slice_progress = 0.0f;
    std::string current_operation;
    
    // Section expand/collapse state
    bool recent_files_expanded = true;
    bool presets_expanded = true;
    bool settings_expanded = true;
    bool project_info_expanded = false;
};

// ═══════════════════════════════════════════════════════════════════════════
// Progress Tracking for User Feedback
// ═══════════════════════════════════════════════════════════════════════════

struct OperationProgress {
    std::string operation_name;
    float progress = 0.0f;        // 0.0 to 1.0
    std::string status_text;
    bool is_active = false;
    bool show_cancel_button = false;
    std::function<void()> on_cancel;
    
    // Time tracking
    std::chrono::steady_clock::time_point start_time;
    std::chrono::seconds estimated_time_remaining{0};
};

// ═══════════════════════════════════════════════════════════════════════════
// Enhanced Sidebar Class
// ═══════════════════════════════════════════════════════════════════════════

class EnhancedSidebar {
public:
    EnhancedSidebar();
    ~EnhancedSidebar();
    
    // Main rendering
    void render(std::unique_ptr<MinimalSettingsManager>& settings_manager,
                HWND hwnd,
                std::function<void(const std::string&)> on_model_loaded);
    
    // Workflow integration
    void set_workflow_manager(std::shared_ptr<workflow::WorkflowManager> workflow) {
        workflow_manager_ = workflow;
    }
    
    // Progress tracking
    void start_operation(const std::string& name, bool can_cancel = false);
    void update_progress(float progress, const std::string& status = "");
    void complete_operation(const std::string& result_message = "");
    void cancel_operation();
    
    // File operations
    void on_file_loaded(const std::string& file_path);
    void on_file_dropped(const std::vector<std::string>& files);
    
    // Configuration
    SidebarState& get_state() { return state_; }
    void save_layout_config(const std::string& config_path);
    void load_layout_config(const std::string& config_path);
    
    // Callbacks
    void set_slice_callback(std::function<void()> callback) { on_slice_ = callback; }
    void set_export_callback(std::function<void()> callback) { on_export_ = callback; }
    void set_help_callback(std::function<void(const std::string&)> callback) { on_help_ = callback; }
    
private:
    SidebarState state_;
    std::shared_ptr<workflow::WorkflowManager> workflow_manager_;
    OperationProgress current_progress_;
    
    // Current loaded model info
    struct LoadedModelInfo {
        std::string file_path;
        std::string file_name;
        std::string file_type;
        size_t triangle_count = 0;
        float file_size_mb = 0.0f;
        bool is_loaded = false;
    } current_model_;
    
    // Callbacks
    std::function<void()> on_slice_;
    std::function<void()> on_export_;
    std::function<void(const std::string&)> on_help_;
    
    // UI Rendering Methods
    void render_header();
    void render_file_loading_section(HWND hwnd, std::function<void(const std::string&)> on_model_loaded);
    void render_recent_files_section();
    void render_quick_presets_section();
    void render_model_info_section();
    void render_progress_section();
    void render_settings_section(std::unique_ptr<MinimalSettingsManager>& settings_manager);
    void render_action_buttons();
    void render_help_hints();
    void render_drag_drop_overlay();
    
    // Helper methods
    void handle_file_drag_drop();
    void show_context_help(const std::string& topic);
    std::string format_file_size(size_t bytes);
    std::string format_time_remaining(std::chrono::seconds seconds);
    void update_model_info(const std::string& file_path);
    
    // Drag & drop support
    bool is_valid_model_file(const std::string& file_path);
    void process_dropped_files(const std::vector<std::string>& files);
    
    // UI state management
    void save_section_states();
    void load_section_states();
};

// ═══════════════════════════════════════════════════════════════════════════
// Drag & Drop File Handler
// ═══════════════════════════════════════════════════════════════════════════

class DragDropHandler {
public:
    static void enable_drag_drop(HWND hwnd);
    static void disable_drag_drop(HWND hwnd);
    static bool is_dragging();
    static std::vector<std::string> get_dropped_files();
    
private:
    static bool drag_drop_enabled_;
    static std::vector<std::string> dropped_files_;
};

// ═══════════════════════════════════════════════════════════════════════════
// Context-Sensitive Help System
// ═══════════════════════════════════════════════════════════════════════════

class ContextHelp {
public:
    static void show_tooltip(const char* text, const char* shortcut = nullptr);
    static void show_help_marker(const char* desc);
    static void show_operation_help(const char* operation);
    static void render_help_overlay();
    
    // Context-aware help
    static void set_current_context(const std::string& context);
    static void show_context_help();
    
private:
    static std::string current_context_;
    static bool show_help_overlay_;
};

// ═══════════════════════════════════════════════════════════════════════════
// Keyboard Shortcut Integration
// ═══════════════════════════════════════════════════════════════════════════

class SidebarShortcuts {
public:
    static void setup_shortcuts(std::shared_ptr<workflow::KeyboardShortcutManager> shortcuts);
    static void render_shortcut_hints();
    static std::string get_shortcut_hint(const std::string& action);
    
private:
    static std::shared_ptr<workflow::KeyboardShortcutManager> shortcuts_manager_;
};

// ═══════════════════════════════════════════════════════════════════════════
// Enhanced File Browser with Thumbnails (Future Enhancement)
// ═══════════════════════════════════════════════════════════════════════════

struct FileInfo {
    std::string path;
    std::string name;
    std::string type;
    size_t size;
    std::chrono::system_clock::time_point modified;
    bool has_thumbnail = false;
    // TODO: Add thumbnail texture ID when implemented
};

class EnhancedFileBrowser {
public:
    void render(const std::string& title, bool* open);
    void set_current_directory(const std::string& path);
    void set_file_selected_callback(std::function<void(const std::string&)> callback);
    
private:
    std::string current_directory_;
    std::vector<FileInfo> current_files_;
    std::function<void(const std::string&)> on_file_selected_;
    
    void refresh_file_list();
    void render_file_list();
    void render_file_item(const FileInfo& file);
};

} // namespace gui
} // namespace turbo_snail