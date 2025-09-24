#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>

#include <imgui.h>
#include "../../output/printer/monitoring/live_monitoring_system.hpp"
#include "../../output/printer/control/remote_control_system.hpp"
#include "../../output/printer/queue/print_queue_manager.hpp"

namespace turbo_snail::ui {

// GUI configuration for monitoring
struct MonitoringPanelConfig {
    // Display settings
    bool show_temperature_graphs = true;
    bool show_progress_indicators = true;
    bool show_webcam_feed = true;
    bool show_metrics_dashboard = true;
    bool show_alerts_panel = true;
    bool show_queue_status = true;

    // Graph settings
    int temperature_history_hours = 2;
    int metrics_history_minutes = 30;
    bool show_grid_lines = true;
    bool show_legend = true;
    float graph_update_interval = 1.0f; // seconds

    // Webcam settings
    int webcam_width = 320;
    int webcam_height = 240;
    float webcam_aspect_ratio = 4.0f / 3.0f;
    bool enable_webcam_controls = true;

    // Layout
    float panel_width = 400.0f;
    float panel_height = 600.0f;
    bool auto_resize = true;
    bool enable_docking = true;

    // Colors
    ImColor temp_nozzle_color = ImColor(255, 107, 107);  // Red
    ImColor temp_bed_color = ImColor(78, 205, 196);       // Teal
    ImColor temp_chamber_color = ImColor(150, 111, 214);  // Purple
    ImColor progress_color = ImColor(76, 175, 80);        // Green
    ImColor warning_color = ImColor(255, 193, 7);         // Amber
    ImColor error_color = ImColor(244, 67, 54);          // Red
    ImColor success_color = ImColor(76, 175, 80);         // Green

    // Refresh rates
    float status_refresh_rate = 1.0f;    // seconds
    float temperature_refresh_rate = 0.5f; // seconds
    float metrics_refresh_rate = 5.0f;    // seconds
    float webcam_refresh_rate = 1.0f;     // seconds
};

// Live monitoring panel
class LiveMonitoringPanel {
public:
    static LiveMonitoringPanel& instance();

    // Initialization
    void initialize(const MonitoringPanelConfig& config = MonitoringPanelConfig{});
    void shutdown();

    // Main rendering
    void render();
    void render_docked();
    void render_window();

    // Printer management
    void set_current_printer(const std::string& printer_id);
    void add_monitoring_printer(const std::string& printer_id);
    void remove_monitoring_printer(const std::string& printer_id);
    std::vector<std::string> get_monitored_printers() const;

    // Configuration
    const MonitoringPanelConfig& get_config() const;
    void set_config(const MonitoringPanelConfig& config);

    // Event callbacks
    using PrinterSelectedCallback = std::function<void(const std::string&)>;
    using ControlCommandCallback = std::function<void(const std::string&, const std::string&)>;
    using AlertActionCallback = std::function<void(const std::string&, int)>;

    void set_printer_selected_callback(PrinterSelectedCallback callback);
    void set_control_command_callback(ControlCommandCallback callback);
    void set_alert_action_callback(AlertActionCallback callback);

private:
    LiveMonitoringPanel() = default;
    ~LiveMonitoringPanel();

    // Configuration
    MonitoringPanelConfig config_;
    mutable std::mutex config_mutex_;

    // Current state
    std::string current_printer_id_;
    std::vector<std::string> monitored_printers_;
    bool is_visible_ = true;
    bool is_docked_ = false;
    ImVec2 last_window_size_;
    ImVec2 last_window_pos_;

    // Monitoring data
    mutable std::map<std::string, monitoring::TemperatureData> current_temperatures_;
    mutable std::map<std::string, monitoring::PrintProgress> current_progress_;
    mutable std::map<std::string, monitoring::PrinterMetrics> current_metrics_;
    mutable std::map<std::string, std::vector<monitoring::TemperatureData>> temperature_history_;
    mutable std::map<std::string, std::vector<monitoring::Alert>> active_alerts_;

    // Timing
    std::chrono::steady_clock::time_point last_status_update_;
    std::chrono::steady_clock::time_point last_temperature_update_;
    std::chrono::steady_clock::time_point last_metrics_update_;
    std::chrono::steady_clock::time_point last_webcam_update_;

    // Event callbacks
    PrinterSelectedCallback printer_selected_callback_;
    ControlCommandCallback control_command_callback_;
    AlertActionCallback alert_action_callback_;

    // Webcam texture (simplified - in real implementation would use proper texture management)
    ImTextureID webcam_texture_id_ = nullptr;
    bool webcam_loaded_ = false;

    // Private methods
    void update_monitoring_data();
    void render_header();
    void render_printer_selector();
    void render_status_overview();
    void render_temperature_graphs();
    void render_progress_section();
    void render_webcam_feed();
    void render_metrics_dashboard();
    void render_alerts_panel();
    void render_control_panel();
    void render_queue_status();

    // Graph rendering helpers
    void render_temperature_graph(const std::string& printer_id);
    void render_mini_graph(const std::vector<float>& data, const ImColor& color, const std::string& label);
    void render_progress_bar(float progress, const std::string& label, const ImVec2& size);
    void render_circular_progress(float progress, float radius, const ImColor& color);

    // Status helpers
    ImColor get_status_color(const std::string& status) const;
    std::string format_duration(std::chrono::seconds duration) const;
    std::string format_temperature(double temp) const;
    std::string format_percentage(double value) const;

    // Webcam helpers
    void update_webcam_texture();
    void render_webcam_controls();
    void render_webcam_placeholder();

    // Alert helpers
    void render_alert_item(const monitoring::Alert& alert, int index);
    ImColor get_alert_color(monitoring::Alert::Severity severity) const;
    std::string get_alert_icon(monitoring::Alert::Severity severity) const;

    // Control helpers
    void render_control_button(const std::string& label, const std::string& command,
                              const ImVec2& size, bool enabled = true);
    void render_temperature_control(const std::string& label, double current_temp, double target_temp,
                                   const std::string& command_prefix);
    void render_speed_control(const std::string& label, double current_value, const std::string& command);

    // Layout helpers
    void begin_section(const std::string& title);
    void end_section();
    ImVec2 get_content_region_available() const;
    bool is_horizontal_layout_floating() const;

    // Data management
    void cleanup_old_data();
    void load_configuration();
    void save_configuration() const;
};

// Advanced monitoring dashboard
class AdvancedMonitoringDashboard {
public:
    struct DashboardLayout {
        bool show_multiple_printers = true;
        int max_printers_per_row = 3;
        bool show_printer_overview = true;
        bool show_detailed_metrics = true;
        bool show_historical_trends = true;
        bool show_performance_comparison = true;
        bool enable_real_time_updates = true;
        float update_interval = 1.0f;
    };

    static AdvancedMonitoringDashboard& instance();

    void initialize(const DashboardLayout& layout = DashboardLayout{});
    void render();
    void render_overview();

private:
    AdvancedMonitoringDashboard() = default;
    ~AdvancedMonitoringDashboard();

    DashboardLayout layout_;
    std::vector<std::string> selected_printers_;
    std::chrono::steady_clock::time_point last_update_;

    void render_printer_grid();
    void render_overview_panel();
    void render_comparison_charts();
    void render_system_health();
    void render_performance_metrics();
};

// Real-time graph renderer
class RealTimeGraphRenderer {
public:
    struct GraphConfig {
        int max_data_points = 100;
        float line_thickness = 2.0f;
        bool show_points = true;
        bool show_grid = true;
        bool auto_scale = true;
        float y_min = 0.0f;
        float y_max = 100.0f;
        ImColor line_color = ImColor(76, 175, 80);
        ImColor fill_color = ImColor(76, 175, 80, 50);
        std::string y_label;
        std::string x_label;
    };

    static void render_line_graph(const std::vector<float>& data, const GraphConfig& config, const ImVec2& size);
    static void render_multi_line_graph(const std::map<std::string, std::vector<float>>& data_sets,
                                        const std::map<std::string, ImColor>& colors,
                                        const GraphConfig& config, const ImVec2& size);
    static void render_bar_graph(const std::map<std::string, float>& data,
                                const std::map<std::string, ImColor>& colors,
                                const ImVec2& size);
    static void render_pie_chart(const std::map<std::string, float>& data,
                               const std::map<std::string, ImColor>& colors,
                               const ImVec2& size);
    static void render_gauge_chart(float value, float min, float max, const std::string& label,
                                  const ImVec2& size, const ImColor& color);

private:
    static void draw_grid_lines(const ImVec2& min, const ImVec2& max, int divisions);
    static void draw_axes_labels(const ImVec2& min, const ImVec2& max,
                               const std::string& x_label, const std::string& y_label);
    static float calculate_scale(const std::vector<float>& data, float& y_min, float& y_max);
};

// Monitoring popup dialogs
class MonitoringDialogs {
public:
    static void show_printer_details(const std::string& printer_id);
    static void show_alert_details(const monitoring::Alert& alert);
    static void show_temperature_settings(const std::string& printer_id);
    static void show_webcam_settings(const std::string& printer_id);
    static void show_monitoring_settings();
    static void show_export_dialog(const std::string& printer_id);
    static void show_calibration_wizard(const std::string& printer_id);

private:
    static void render_printer_details_dialog(const std::string& printer_id);
    static void render_alert_details_dialog(const monitoring::Alert& alert);
    static void render_temperature_settings_dialog(const std::string& printer_id);
    static void render_webcam_settings_dialog(const std::string& printer_id);
    static void render_monitoring_settings_dialog();
    static void render_export_dialog(const std::string& printer_id);
    static void render_calibration_wizard_dialog(const std::string& printer_id);
};

} // namespace turbo_snail::ui