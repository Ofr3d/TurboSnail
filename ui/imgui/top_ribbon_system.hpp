/**
 * @file top_ribbon_system.hpp
 * @brief Top ribbon system with system info bar and action toolbar
 *
 * Provides a comprehensive top ribbon interface with system monitoring,
 * file operations, view controls, and quick action buttons.
 */

#pragma once

#include <imgui.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <chrono>
#include <windows.h>

namespace turbo_snail {
namespace gui {
namespace ribbon {

/**
 * @brief System information and status
 */
struct SystemInfo {
    // Hardware info
    std::string cpu_name;
    std::string gpu_name;
    size_t total_memory_mb = 0;
    size_t available_memory_mb = 0;
    float cpu_usage = 0.0f;
    float gpu_usage = 0.0f;
    float memory_usage = 0.0f;

    // Application info
    std::string app_version = "1.0.0";
    std::string build_date = __DATE__;
    int uptime_seconds = 0;

    // Performance metrics
    float fps = 0.0f;
    float frame_time = 0.0f;
    int triangle_count = 0;
    int vertex_count = 0;

    // Status indicators
    bool is_model_loaded = false;
    bool is_slicing = false;
    bool is_slicing_complete = false;
    bool has_unsaved_changes = false;
    bool is_connected_to_printer = false;
    std::string current_status = "Ready";
};

/**
 * @brief Quick action button
 */
struct QuickAction {
    std::string id;
    std::string label;
    std::string tooltip;
    std::string icon;
    ImVec4 icon_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    bool enabled = true;
    bool highlighted = false;
    std::function<void()> on_click;
};

/**
 * @brief View control option
 */
struct ViewControl {
    std::string id;
    std::string label;
    std::string icon;
    bool is_active = false;
    std::function<void()> on_toggle;
};

/**
 * @brief System notification
 */
struct SystemNotification {
    enum class Type {
        INFO,
        WARNING,
        ERROR,
        SUCCESS
    };

    std::string message;
    Type type = Type::INFO;
    std::chrono::system_clock::time_point timestamp;
    int duration_seconds = 5;
    bool is_persistent = false;
};

/**
 * @brief Top ribbon system
 */
class TopRibbonSystem {
public:
    TopRibbonSystem();
    ~TopRibbonSystem();

    // Main rendering
    void render(HWND hwnd, float window_width);

    // System info updates
    void update_system_info();
    void update_performance_metrics(float fps, float frame_time);
    void set_model_status(bool loaded, int triangles, int vertices);
    void set_slicing_status(bool is_slicing, bool is_complete);
    void set_connection_status(bool connected);

    // Quick actions management
    void add_quick_action(const QuickAction& action);
    void remove_quick_action(const std::string& id);
    void enable_quick_action(const std::string& id, bool enabled);
    void highlight_quick_action(const std::string& id, bool highlighted);

    // View controls management
    void add_view_control(const ViewControl& control);
    void set_view_control_active(const std::string& id, bool active);
    void toggle_view_control(const std::string& id);

    // Notifications
    void add_notification(const std::string& message, SystemNotification::Type type = SystemNotification::Type::INFO);
    void add_persistent_notification(const std::string& message, SystemNotification::Type type = SystemNotification::Type::WARNING);
    void clear_notifications();
    void remove_notification(size_t index);

    // File operations
    void set_file_callbacks(std::function<void()> on_new,
                           std::function<void()> on_open,
                           std::function<void()> on_save,
                           std::function<void()> on_save_as,
                           std::function<void()> on_export);

    // View operations
    void set_view_callbacks(std::function<void()> on_reset_view,
                           std::function<void()> on_zoom_fit,
                           std::function<void()> on_zoom_in,
                           std::function<void()> on_zoom_out,
                           std::function<void()> on_toggle_wireframe,
                           std::function<void()> on_toggle_axes);

    // Settings callbacks
    void set_settings_callback(std::function<void()> on_settings) { on_settings_ = on_settings; }
    void set_help_callback(std::function<void()> on_help) { on_help_ = on_help; }
    void set_about_callback(std::function<void()> on_about) { on_about_ = on_about; }

    // Configuration
    void set_update_interval(std::chrono::milliseconds interval) { update_interval_ = interval; }
    void set_show_system_info(bool show) { show_system_info_ = show; }
    void set_show_performance_monitor(bool show) { show_performance_monitor_ = show; }
    void set_show_notifications(bool show) { show_notifications_ = show; }
    void set_compact_mode(bool compact) { compact_mode_ = compact; }

    // Data access
    const SystemInfo& get_system_info() const { return system_info_; }
    const std::vector<QuickAction>& get_quick_actions() const { return quick_actions_; }
    const std::vector<ViewControl>& get_view_controls() const { return view_controls_; }
    const std::vector<SystemNotification>& get_notifications() const { return notifications_; }

    // Quick action access
    QuickAction* get_quick_action(const std::string& id);
    ViewControl* get_view_control(const std::string& id);

private:
    // Core data
    SystemInfo system_info_;
    std::vector<QuickAction> quick_actions_;
    std::vector<ViewControl> view_controls_;
    std::vector<SystemNotification> notifications_;

    // UI state
    bool show_system_info_ = true;
    bool show_performance_monitor_ = true;
    bool show_notifications_ = true;
    bool compact_mode_ = false;
    std::chrono::milliseconds update_interval_{1000};
    std::chrono::steady_clock::time_point last_update_;

    // Callbacks
    std::function<void()> on_new_;
    std::function<void()> on_open_;
    std::function<void()> on_save_;
    std::function<void()> on_save_as_;
    std::function<void()> on_export_;
    std::function<void()> on_reset_view_;
    std::function<void()> on_zoom_fit_;
    std::function<void()> on_zoom_in_;
    std::function<void()> on_zoom_out_;
    std::function<void()> on_toggle_wireframe_;
    std::function<void()> on_toggle_axes_;
    std::function<void()> on_settings_;
    std::function<void()> on_help_;
    std::function<void()> on_about_;

    // Rendering methods
    void render_system_info_bar();
    void render_file_operations();
    void render_quick_actions();
    void render_view_controls();
    void render_performance_monitor();
    void render_notifications();
    void render_status_bar();

    // Section rendering
    void render_file_menu();
    void render_edit_menu();
    void render_view_menu();
    void render_settings_menu();
    void render_help_menu();

    // System monitoring
    void collect_system_info();
    void update_memory_usage();
    void update_cpu_usage();
    void update_uptime();
    void cleanup_expired_notifications();

    // Helper methods
    std::string format_memory_size(size_t bytes);
    std::string format_uptime(int seconds);
    ImVec4 get_notification_color(SystemNotification::Type type);
    std::string get_notification_icon(SystemNotification::Type type);
    void setup_default_quick_actions();
    void setup_default_view_controls();
};

/**
 * @brief Performance monitor widget
 */
class PerformanceMonitor {
public:
    struct FrameMetrics {
        float fps = 0.0f;
        float frame_time = 0.0f;
        float cpu_usage = 0.0f;
        float memory_usage = 0.0f;
        std::chrono::steady_clock::time_point timestamp;
    };

    PerformanceMonitor();
    ~PerformanceMonitor();

    void update(float frame_time);
    void render(const ImVec2& size);
    const FrameMetrics& get_current_metrics() const { return current_metrics_; }
    const std::vector<FrameMetrics>& get_history() const { return history_; }

private:
    FrameMetrics current_metrics_;
    std::vector<FrameMetrics> history_;
    static const size_t MAX_HISTORY_SIZE = 60; // 60 frames = 1 second at 60fps

    void render_performance_chart(const ImVec2& size);
    void render_metrics_table();
};

/**
 * @brief Notification system
 */
class NotificationSystem {
public:
    NotificationSystem();
    ~NotificationSystem();

    void add_notification(const std::string& message, SystemNotification::Type type, int duration = 5);
    void add_persistent_notification(const std::string& message, SystemNotification::Type type);
    void remove_notification(size_t index);
    void clear_notifications();
    void render_notifications();

private:
    std::vector<SystemNotification> notifications_;
    std::mutex notifications_mutex_;

    void cleanup_expired_notifications();
    void render_notification(const SystemNotification& notification, size_t index);
};

/**
 * @brief Quick action toolbar
 */
class QuickActionToolbar {
public:
    QuickActionToolbar();
    ~QuickActionToolbar();

    void add_action(const QuickAction& action);
    void remove_action(const std::string& id);
    void render_actions();
    void set_compact_mode(bool compact) { compact_mode_ = compact; }

private:
    std::vector<QuickAction> actions_;
    bool compact_mode_ = false;

    void render_action(const QuickAction& action);
};

/**
 * @brief View control panel
 */
class ViewControlPanel {
public:
    ViewControlPanel();
    ~ViewControlPanel();

    void add_control(const ViewControl& control);
    void remove_control(const std::string& id);
    void set_control_active(const std::string& id, bool active);
    void render_controls();

private:
    std::vector<ViewControl> controls_;

    void render_control(const ViewControl& control);
};

/**
 * @ribbon styling utilities
 */
class RibbonStyles {
public:
    static void apply_ribbon_style();
    static void apply_button_style();
    static void apply_notification_style();

    // Color helpers
    static ImVec4 get_status_color(const std::string& status);
    static ImVec4 get_action_color(bool enabled, bool highlighted);
    static ImVec4 get_view_control_color(bool active);

private:
    static bool styles_initialized_;
    static void initialize_styles();
};

} // namespace ribbon
} // namespace gui
} // namespace turbo_snail