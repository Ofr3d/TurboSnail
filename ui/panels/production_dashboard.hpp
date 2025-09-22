/**
 * @file production_dashboard.hpp
 * @brief Industrial-grade production dashboard UI with comprehensive metrics and monitoring
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <chrono>

#include "imgui.h"
#include "engine/production/time_estimator.hpp"
#include "engine/production/material_calculator.hpp"
#include "engine/production/batch_processor.hpp"
#include "engine/monitoring/real_time_monitor.hpp"

namespace turbo_snail {
namespace ui {

/**
 * @brief Dashboard panel types
 */
enum class DashboardPanel {
    OVERVIEW,
    TIME_ANALYSIS,
    MATERIAL_USAGE,
    BATCH_QUEUE,
    REAL_TIME_MONITORING,
    PRODUCTION_ANALYTICS,
    SCHEDULING,
    ALERTS,
    SETTINGS
};

/**
 * @brief Dashboard configuration
 */
struct DashboardConfig {
    // Display settings
    bool show_real_time_updates = true;
    double update_interval_seconds = 1.0;
    bool enable_animations = true;
    bool compact_mode = false;

    // Theme settings
    ImVec4 primary_color = ImVec4(0.26f, 0.59f, 0.98f, 1.0f);  // Blue
    ImVec4 success_color = ImVec4(0.18f, 0.80f, 0.44f, 1.0f);  // Green
    ImVec4 warning_color = ImVec4(1.0f, 0.64f, 0.0f, 1.0f);    // Orange
    ImVec4 error_color = ImVec4(0.86f, 0.08f, 0.24f, 1.0f);    // Red

    // Layout settings
    int sidebar_width = 300;
    int main_panel_width = 800;
    bool auto_resize_panels = true;

    // Data settings
    int history_hours = 24;
    int max_displayed_items = 50;
    bool show_detailed_tooltips = true;

    // Notification settings
    bool enable_sound_notifications = true;
    bool enable_visual_alerts = true;
    int alert_display_duration_seconds = 10;
};

/**
 * @brief Production metrics display
 */
struct ProductionMetrics {
    // Current production
    int active_jobs = 0;
    int completed_jobs_today = 0;
    int failed_jobs_today = 0;
    double success_rate_percent = 0.0;

    // Time metrics
    double avg_print_time_hours = 0.0;
    double total_print_time_today_hours = 0.0;
    double estimated_completion_time_hours = 0.0;

    // Material metrics
    double material_used_today_g = 0.0;
    double material_cost_today_usd = 0.0;
    double material_efficiency_percent = 0.0;

    // Performance metrics
    double throughput_jobs_per_hour = 0.0;
    double printer_utilization_percent = 0.0;
    double system_efficiency_percent = 0.0;

    // Quality metrics
    double avg_quality_score = 0.0;
    int quality_issues_today = 0;
    double dimensional_accuracy_percent = 0.0;
};

/**
 * @brief Industrial-grade production dashboard UI
 *
 * Features:
 * - Real-time production metrics and monitoring
 * - Interactive charts and data visualization
 * - Job queue management and scheduling
 * - Alert system with visual notifications
 * - Production analytics and reporting
 * - Resource management and optimization
 * - Remote monitoring capabilities
 */
class ProductionDashboard {
public:
    ProductionDashboard(const DashboardConfig& config = DashboardConfig());
    ~ProductionDashboard();

    /**
     * @brief Initialize dashboard with production systems
     * @param time_estimator Time estimation system
     * @param material_calculator Material calculation system
     * @param batch_processor Batch processing system
     * @param monitor Real-time monitoring system
     */
    void initialize(std::shared_ptr<production::TimeEstimator> time_estimator,
                   std::shared_ptr<production::MaterialCalculator> material_calculator,
                   std::shared_ptr<production::BatchProcessor> batch_processor,
                   std::shared_ptr<monitoring::RealTimeMonitor> monitor);

    /**
     * @brief Render the dashboard
     */
    void render();

    /**
     * @brief Update dashboard data
     */
    void update();

    /**
     * @brief Set current panel to display
     */
    void set_current_panel(DashboardPanel panel);

    /**
     * @brief Get current production metrics
     */
    ProductionMetrics get_current_metrics() const;

    /**
     * @brief Handle user input events
     */
    void handle_events();

    /**
     * @brief Export dashboard data
     * @param format Export format
     * @return Exported data string
     */
    std::string export_data(const std::string& format = "json") const;

    /**
     * @brief Show alert popup
     */
    void show_alert(const std::string& title, const std::string& message, const std::string& type = "info");

    /**
     * @brief Configure dashboard settings
     */
    void configure(const DashboardConfig& config);

private:
    DashboardConfig config_;
    DashboardPanel current_panel_ = DashboardPanel::OVERVIEW;

    // Production systems
    std::shared_ptr<production::TimeEstimator> time_estimator_;
    std::shared_ptr<production::MaterialCalculator> material_calculator_;
    std::shared_ptr<production::BatchProcessor> batch_processor_;
    std::shared_ptr<monitoring::RealTimeMonitor> monitor_;

    // UI state
    ProductionMetrics current_metrics_;
    std::vector<std::string> notification_queue_;
    std::chrono::system_clock::time_point last_update_time_;
    bool show_settings_popup_ = false;
    bool show_alert_popup_ = false;
    std::string current_alert_title_;
    std::string current_alert_message_;
    std::string current_alert_type_;
    std::chrono::system_clock::time_point alert_popup_time_;

    // Chart data
    std::vector<float> time_history_;
    std::vector<float> material_history_;
    std::vector<float> quality_history_;
    std::vector<std::string> time_labels_;

    // Rendering methods
    void render_sidebar();
    void render_main_panel();
    void render_overview_panel();
    void render_time_analysis_panel();
    void render_material_usage_panel();
    void render_batch_queue_panel();
    void render_real_time_monitoring_panel();
    void render_production_analytics_panel();
    void render_scheduling_panel();
    void render_alerts_panel();
    void render_settings_panel();

    // Metric widgets
    void render_metric_card(const std::string& title, const std::string& value,
                           const std::string& unit, const ImVec4& color,
                           const std::string& trend = "");
    void render_progress_bar(float progress, const std::string& label, const ImVec4& color);
    void render_mini_chart(const std::vector<float>& data, const ImVec2& size, const ImVec4& color);
    void render_alert_item(const monitoring::Alert& alert);

    // Chart rendering
    void render_time_chart();
    void render_material_usage_chart();
    void render_quality_chart();
    void render_throughput_chart();

    // Panel helpers
    void render_panel_header(const std::string& title);
    void render_panel_footer();
    void render_filter_controls();
    void render_export_controls();

    // Data management
    void update_metrics();
    void update_charts();
    void process_notifications();

    // User interactions
    void handle_job_interactions();
    void handle_alert_interactions();
    void handle_scheduling_interactions();

    // Settings
    void render_settings_popup();
    void apply_settings();

    // Utility methods
    ImVec4 get_metric_color(double value, double threshold_good, double threshold_warning) const;
    std::string format_duration(double hours) const;
    std::string format_metric(double value, const std::string& unit) const;
    bool should_show_alert_popup() const;
};

/**
 * @brief Widget components for dashboard
 */
namespace widgets {

/**
 * @brief Metric card widget
 */
void render_metric_card(const std::string& title, const std::string& value,
                        const std::string& unit, const ImVec4& color,
                        const std::string& trend = "");

/**
 * @brief Progress bar widget
 */
void render_progress_bar(float progress, const std::string& label, const ImVec4& color);

/**
 * @brief Mini chart widget
 */
void render_mini_chart(const std::vector<float>& data, const ImVec2& size, const ImVec4& color);

/**
 * @brief Job queue item widget
 */
void render_job_queue_item(const production::BatchJob& job, std::function<void(const std::string&)> on_action);

/**
 * @brief Alert notification widget
 */
void render_alert_notification(const monitoring::Alert& alert, std::function<void(const std::string&)> on_action);

/**
 * @brief Real-time monitoring widget
 */
void render_real_time_monitor(const monitoring::RealTimeMonitor::MonitoringState& state);

/**
 * @brief Production analytics widget
 */
void render_production_analytics(const ProductionMetrics& metrics);

} // namespace widgets

} // namespace ui
} // namespace turbo_snail