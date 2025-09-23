#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <chrono>
#include <functional>

#include "../../printer/management/printer_manager.hpp"
#include "../imgui/imgui.h"
#include "../imgui/imgui_stdlib.h"

namespace turbo_snail::ui {

// Dashboard view modes
enum class DashboardViewMode {
    OVERVIEW,
    DETAILED,
    ANALYTICS,
    ALERTS
};

// Health metric types
enum class HealthMetricType {
    TEMPERATURE,
    VIBRATION,
    BELT_TENSION,
    NOZZLE_WEAR,
    BED_LEVELING,
    FILAMENT_FLOW,
    POWER_STABILITY,
    NETWORK_LATENCY
};

// Health metric data point
struct HealthMetricData {
    HealthMetricType type;
    std::string name;
    double current_value = 0.0;
    double min_value = 0.0;
    double max_value = 0.0;
    double target_value = 0.0;
    std::string unit;

    // Status
    bool is_healthy = true;
    bool is_warning = false;
    bool is_critical = false;
    double health_score = 1.0; // 0.0 - 1.0

    // Historical data (last 24 hours)
    std::vector<std::pair<std::chrono::system_clock::time_point, double>> historical_data;

    // Recommendations
    std::vector<std::string> recommendations;
    std::string action_required;

    // Visual
    ImVec4 status_color;
    std::string status_text;
};

// Printer health overview
struct PrinterHealthOverview {
    std::string printer_id;
    std::string printer_name;
    turbo_snail::printer::management::PrinterHealth overall_health = turbo_snail::printer::management::PrinterHealth::UNKNOWN;
    double health_score = 0.0; // 0.0 - 1.0

    // Component health
    double mechanical_health = 0.0;
    double electronic_health = 0.0;
    double software_health = 0.0;
    double connectivity_health = 0.0;

    // Issues
    int critical_issues = 0;
    int warning_issues = 0;
    int info_issues = 0;

    // Last update
    std::chrono::system_clock::time_point last_update;
    bool is_online = false;
    bool is_printing = false;
};

// Health trend data
struct HealthTrend {
    std::string metric_name;
    std::vector<std::pair<std::chrono::system_clock::time_point, double>> data_points;
    double trend_slope = 0.0; // positive = improving, negative = degrading
    double trend_confidence = 0.0; // 0.0 - 1.0
    std::string trend_description;
    std::vector<std::string> trend_analysis;
};

// Main printer health dashboard
class PrinterHealthDashboard {
public:
    PrinterHealthDashboard();
    ~PrinterHealthDashboard();

    void render();
    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

    // View management
    void set_view_mode(DashboardViewMode mode);
    DashboardViewMode get_view_mode() const;
    void set_selected_printer(const std::string& printer_id);
    std::string get_selected_printer() const;

    // Event callbacks
    using PrinterSelectedCallback = std::function<void(const std::string&)>;
    using MetricClickedCallback = std::function<void(const std::string&, HealthMetricType)>;
    using AlertActionCallback = std::function<void(const std::string&, const std::string&)>;

    void set_printer_selected_callback(PrinterSelectedCallback callback);
    void set_metric_clicked_callback(MetricClickedCallback callback);
    void set_alert_action_callback(AlertActionCallback callback);

private:
    // UI state
    bool visible_ = false;
    DashboardViewMode view_mode_ = DashboardViewMode::OVERVIEW;
    std::string selected_printer_id_;

    // Data
    std::vector<PrinterHealthOverview> printer_health_overviews_;
    std::map<std::string, std::vector<HealthMetricData>> printer_metrics_;
    std::vector<turbo_snail::printer::management::PrinterAlert> active_alerts_;

    // Filter options
    bool show_online_only_ = true;
    bool show_issues_only_ = false;
    std::string health_filter_; // "all", "excellent", "good", "fair", "poor", "critical"

    // Time range for historical data
    enum class TimeRange {
        LAST_24H,
        LAST_7D,
        LAST_30D,
        ALL_TIME
    };
    TimeRange time_range_ = TimeRange::LAST_24H;

    // UI layout
    ImVec2 metric_card_size_{200, 150};
    float card_spacing_ = 10.0f;
    bool show_historical_charts_ = true;
    bool show_recommendations_ = true;
    bool show_predictions_ = false;

    // Refresh and timing
    double last_refresh_time_ = 0.0;
    double refresh_interval_ = 10.0; // seconds
    bool auto_refresh_ = true;

    // Event callbacks
    PrinterSelectedCallback printer_selected_callback_;
    MetricClickedCallback metric_clicked_callback_;
    AlertActionCallback alert_action_callback_;

    // Printer manager reference
    turbo_snail::printer::management::PrinterManager& printer_manager_;

    // UI rendering methods
    void render_header();
    void render_toolbar();
    void render_view_mode_selector();
    void render_printer_selector();
    void render_time_range_selector();
    void render_filter_options();

    void render_main_content();
    void render_overview_view();
    void render_detailed_view();
    void render_analytics_view();
    void render_alerts_view();

    // Overview view components
    void render_health_summary();
    void render_printer_health_grid();
    void render_alert_summary();
    void render_system_health_overview();

    // Detailed view components
    void render_printer_detailed_health();
    void render_metric_cards();
    void render_historical_charts();
    void render_component_health_breakdown();
    void render_maintenance_schedule();

    // Analytics view components
    void render_health_trends();
    void render_correlation_analysis();
    void render_predictive_analysis();
    void render_performance_metrics();
    void render_health_recommendations();

    // Alerts view components
    void render_alert_list();
    void render_alert_details();
    void render_alert_statistics();
    void render_alert_actions();

    // Individual component rendering
    void render_health_overview_card(const PrinterHealthOverview& overview);
    void render_metric_card(const HealthMetricData& metric);
    void render_alert_card(const turbo_snail::printer::management::PrinterAlert& alert);
    void render_health_gauge(double health_score, const ImVec2& size);
    void render_mini_chart(const std::vector<std::pair<std::chrono::system_clock::time_point, double>>& data,
                          const ImVec2& size, const ImVec4& color);

    void render_component_health_bar(const std::string& component, double health, const ImVec2& size);
    void render_maintenance_timeline(const std::vector<std::pair<std::chrono::system_clock::time_point, std::string>>& events);
    void render_correlation_matrix(const std::map<std::string, std::map<std::string, double>>& correlations);
    void render_prediction_card(const std::string& metric, double confidence, const std::string& prediction);

    // Data processing
    void update_health_data();
    PrinterHealthOverview create_health_overview(const turbo_snail::printer::management::ManagedPrinter& printer) const;
    std::vector<HealthMetricData> get_printer_metrics(const std::string& printer_id) const;
    HealthTrend calculate_health_trend(const std::vector<std::pair<std::chrono::system_clock::time_point, double>>& data) const;

    // Alert management
    void update_alerts();
    void render_alert_actions(const turbo_snail::printer::management::PrinterAlert& alert);
    void acknowledge_alert(const std::string& alert_id);
    void resolve_alert(const std::string& alert_id);
    void dismiss_alert(const std::string& alert_id);

    // Interaction handling
    void handle_metric_click(const std::string& printer_id, HealthMetricType metric_type);
    void handle_alert_action(const std::string& alert_id, const std::string& action);
    void handle_printer_selection(const std::string& printer_id);

    // Chart rendering
    void render_line_chart(const std::vector<std::pair<std::chrono::system_clock::time_point, double>>& data,
                          const ImVec2& size, const ImVec4& color, const std::string& label);
    void render_bar_chart(const std::map<std::string, double>& data,
                         const ImVec2& size, const ImVec4& color, const std::string& label);
    void render_pie_chart(const std::map<std::string, double>& data,
                         const ImVec2& size, const std::map<std::string, ImVec4>& colors);

    // UI helpers
    ImVec4 get_health_color(double health_score) const;
    ImVec4 get_alert_color(turbo_snail::printer::management::AlertLevel level) const;
    std::string get_health_text(double health_score) const;
    std::string get_metric_icon(HealthMetricType type) const;
    std::string format_time_point(const std::chrono::system_clock::time_point& time) const;

    void render_tooltip(const std::string& text);
    void render_help_marker(const std::string& tooltip);
    void render_badge(const std::string& text, const ImVec4& color);

    // Layout calculations
    ImVec2 calculate_grid_layout(int count, const ImVec2& card_size, float spacing) const;
    ImVec2 get_chart_size() const;

    // Filter and search
    std::vector<PrinterHealthOverview> get_filtered_overviews() const;
    bool matches_health_filter(const PrinterHealthOverview& overview) const;
    std::vector<turbo_snail::printer::management::PrinterAlert> get_filtered_alerts() const;

    // Historical data management
    void load_historical_data(const std::string& printer_id);
    void save_historical_data(const std::string& printer_id, const HealthMetricData& metric);
    std::vector<std::pair<std::chrono::system_clock::time_point, double>> get_historical_data(
        const std::string& printer_id, HealthMetricType type, TimeRange range) const;

    // Predictive analysis
    std::vector<std::string> generate_health_predictions(const std::string& printer_id) const;
    double calculate_failure_probability(const std::string& printer_id) const;
    std::vector<std::string> get_recommendation_actions(const std::string& printer_id) const;
};

// Health metric editor (for advanced configuration)
class HealthMetricEditor {
public:
    static void render(HealthMetricData& metric);
    static void render_threshold_editor(HealthMetricData& metric);
    static void render_recommendation_editor(std::vector<std::string>& recommendations);

private:
    static void render_metric_type_selector(HealthMetricType& type);
    static void render_range_editor(double& min, double& max, double& target, const std::string& unit);
    static void render_recommendation_input(std::string& recommendation);
};

// Health report generator
class HealthReportGenerator {
public:
    struct ReportConfig {
        std::string printer_id;
        TimeRange time_range;
        bool include_charts = true;
        bool include_recommendations = true;
        bool include_predictions = true;
        std::string export_format = "pdf"; // pdf, html, json
    };

    static void render_report_dialog();
    static void generate_report(const ReportConfig& config);
    static void preview_report(const ReportConfig& config);

private:
    static ReportConfig current_config_;
    static bool show_preview_;
    static std::string report_content_;

    static void render_config_editor(ReportConfig& config);
    static void render_format_selector(std::string& format);
    static void render_time_range_selector(TimeRange& range);
};

// Health notification system
class HealthNotificationSystem {
public:
    static void update_notifications();
    static void render_notification_toast();
    static void check_health_thresholds();
    static void schedule_health_check(const std::string& printer_id);

private:
    static void send_notification(const std::string& title, const std::string& message, const ImVec4& color);
    static bool should_notify(const std::string& printer_id, const HealthMetricData& metric);
    static std::string format_health_notification(const std::string& printer_id, const HealthMetricData& metric);
};

} // namespace turbo_snail::ui