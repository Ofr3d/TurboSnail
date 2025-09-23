#pragma once

#include "../enterprise_core.hpp"
#include "../monitoring/enterprise_monitor.hpp"
#include "../logging/enterprise_logger.hpp"
#include "../security/security_manager.hpp"
#include "../user_management.hpp"
#include "../compliance/compliance_framework.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>
#include <imgui.h>

namespace turbo_snail {
namespace enterprise {
namespace admin {

// Dashboard widget types
enum class DashboardWidgetType {
    METRIC_CHART,
    ALERT_PANEL,
    HEALTH_STATUS,
    SYSTEM_OVERVIEW,
    USER_ACTIVITY,
    PERFORMANCE_METRICS,
    BUSINESS_INTELLIGENCE,
    LOG_VIEWER,
    SECURITY_MONITOR,
    COMPLIANCE_STATUS,
    RESOURCE_USAGE,
    NETWORK_TRAFFIC,
    DATABASE_METRICS,
    APPLICATION_METRICS,
    CUSTOM_WIDGET
};

// Dashboard layout types
enum class DashboardLayout {
    GRID_2X2,
    GRID_3X3,
    GRID_4X4,
    SINGLE_COLUMN,
    DOUBLE_COLUMN,
    TRIPLE_COLUMN,
    CUSTOM_LAYOUT
};

// Dashboard themes
enum class DashboardTheme {
    LIGHT,
    DARK,
    BLUE,
    GREEN,
    RED,
    PURPLE,
    CUSTOM
};

// Dashboard widget definition
struct DashboardWidget {
    std::string widget_id;
    std::string title;
    DashboardWidgetType type;
    std::string data_source;
    ImVec2 size;
    ImVec2 position;
    bool visible;
    bool draggable;
    bool resizable;
    int refresh_interval_seconds;
    std::map<std::string, std::string> config;
    std::vector<std::string> tags;
    int z_order;

    DashboardWidget() : size(ImVec2(300, 200)), position(ImVec2(0, 0)),
                       visible(true), draggable(true), resizable(true),
                       refresh_interval_seconds(5), z_order(0) {}
};

// Dashboard definition
struct DashboardDefinition {
    std::string dashboard_id;
    std::string name;
    std::string description;
    DashboardLayout layout;
    DashboardTheme theme;
    std::vector<DashboardWidget> widgets;
    std::vector<std::string> allowed_roles;
    bool is_public;
    std::string owner_id;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_modified;
    std::map<std::string, std::string> metadata;

    DashboardDefinition() : layout(DashboardLayout::GRID_3X3), theme(DashboardTheme::DARK),
                           is_public(false) {}
};

// Alert panel data
struct AlertPanelData {
    int critical_count;
    int warning_count;
    int info_count;
    std::vector<std::string> recent_alerts;
    std::chrono::system_clock::time_point last_updated;

    AlertPanelData() : critical_count(0), warning_count(0), info_count(0) {}
};

// Health status data
struct HealthStatusData {
    HealthStatus overall_status;
    std::map<std::string, HealthStatus> component_status;
    std::map<std::string, std::string> status_messages;
    int healthy_components;
    int degraded_components;
    int unhealthy_components;
    std::chrono::system_clock::time_point last_checked;

    HealthStatusData() : overall_status(HealthStatus::HEALTHY),
                        healthy_components(0), degraded_components(0),
                        unhealthy_components(0) {}
};

// System overview data
struct SystemOverviewData {
    double cpu_usage_percent;
    double memory_usage_percent;
    double disk_usage_percent;
    double network_usage_mbps;
    int active_users;
    int active_sessions;
    int total_requests;
    double error_rate_percent;
    double response_time_ms;
    std::chrono::system_clock::time_point last_updated;

    SystemOverviewData() : cpu_usage_percent(0.0), memory_usage_percent(0.0),
                          disk_usage_percent(0.0), network_usage_mbps(0.0),
                          active_users(0), active_sessions(0), total_requests(0),
                          error_rate_percent(0.0), response_time_ms(0.0) {}
};

// User activity data
struct UserActivityData {
    int total_users;
    int active_users_today;
    int new_users_today;
    int concurrent_users;
    std::map<std::string, int> user_activity_by_hour;
    std::map<std::string, int> feature_usage;
    std::vector<std::string> top_active_users;
    std::chrono::system_clock::time_point last_updated;

    UserActivityData() : total_users(0), active_users_today(0),
                        new_users_today(0), concurrent_users(0) {}
};

// Performance metrics data
struct PerformanceMetricsData {
    double requests_per_second;
    double average_response_time_ms;
    double p95_response_time_ms;
    double p99_response_time_ms;
    double throughput_mbps;
    double cpu_efficiency_percent;
    double memory_efficiency_percent;
    std::map<std::string, double> service_metrics;
    std::chrono::system_clock::time_point last_updated;

    PerformanceMetricsData() : requests_per_second(0.0), average_response_time_ms(0.0),
                              p95_response_time_ms(0.0), p99_response_time_ms(0.0),
                              throughput_mbps(0.0), cpu_efficiency_percent(0.0),
                              memory_efficiency_percent(0.0) {}
};

// Business intelligence data
struct BusinessIntelligenceData {
    int prints_completed_today;
    int prints_completed_week;
    int prints_completed_month;
    double revenue_today;
    double revenue_week;
    double revenue_month;
    double material_used_kg_today;
    double average_print_time_minutes;
    double success_rate_percent;
    std::map<std::string, double> product_metrics;
    std::chrono::system_clock::time_point last_updated;

    BusinessIntelligenceData() : prints_completed_today(0), prints_completed_week(0),
                                prints_completed_month(0), revenue_today(0.0),
                                revenue_week(0.0), revenue_month(0.0),
                                material_used_kg_today(0.0), average_print_time_minutes(0.0),
                                success_rate_percent(0.0) {}
};

// Chart data point
struct ChartDataPoint {
    std::chrono::system_clock::time_point timestamp;
    double value;
    std::string series_name;
    std::map<std::string, std::string> metadata;

    ChartDataPoint() : value(0.0) {}
};

// Chart data series
struct ChartDataSeries {
    std::string series_name;
    std::vector<ChartDataPoint> data_points;
    std::string color;
    std::string chart_type;  // line, bar, area, scatter
    bool visible;
    std::map<std::string, std::string> style_config;

    ChartDataSeries() : color("#4CAF50"), chart_type("line"), visible(true) {}
};

// Dashboard chart widget
struct DashboardChart {
    std::string chart_id;
    std::string title;
    std::vector<ChartDataSeries> series;
    std::string x_axis_label;
    std::string y_axis_label;
    std::string chart_type;
    bool show_legend;
    bool show_grid;
    bool interactive;
    int max_data_points;
    std::chrono::seconds time_range;
    std::chrono::seconds update_interval;

    DashboardChart() : show_legend(true), show_grid(true), interactive(true),
                      max_data_points(100), time_range(std::chrono::hours(1)),
                      update_interval(std::chrono::seconds(5)) {}
};

// Dashboard interface
class EnterpriseDashboard {
public:
    virtual ~EnterpriseDashboard() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;
    virtual bool is_initialized() const = 0;

    // Dashboard management
    virtual void create_dashboard(const DashboardDefinition& dashboard) = 0;
    virtual void update_dashboard(const std::string& dashboard_id, const DashboardDefinition& dashboard) = 0;
    virtual void delete_dashboard(const std::string& dashboard_id) = 0;
    virtual std::vector<DashboardDefinition> get_dashboards() const = 0;
    virtual DashboardDefinition get_dashboard(const std::string& dashboard_id) const = 0;

    // Widget management
    virtual void add_widget(const std::string& dashboard_id, const DashboardWidget& widget) = 0;
    virtual void update_widget(const std::string& dashboard_id, const std::string& widget_id, const DashboardWidget& widget) = 0;
    virtual void remove_widget(const std::string& dashboard_id, const std::string& widget_id) = 0;
    virtual void move_widget(const std::string& dashboard_id, const std::string& widget_id, const ImVec2& new_position) = 0;
    virtual void resize_widget(const std::string& dashboard_id, const std::string& widget_id, const ImVec2& new_size) = 0;

    // Data source management
    virtual void register_data_source(const std::string& source_name,
                                    std::function<Json::Value()> data_provider) = 0;
    virtual void unregister_data_source(const std::string& source_name) = 0;
    virtual Json::Value get_data_source(const std::string& source_name) const = 0;

    // Real-time data updates
    virtual void update_dashboard_data(const std::string& dashboard_id) = 0;
    virtual void set_update_interval(const std::string& dashboard_id, std::chrono::seconds interval) = 0;
    virtual void start_auto_update(const std::string& dashboard_id) = 0;
    virtual void stop_auto_update(const std::string& dashboard_id) = 0;

    // Rendering
    virtual void render_dashboard(const std::string& dashboard_id) = 0;
    virtual void render_widget(const DashboardWidget& widget) = 0;
    virtual void render_chart(const DashboardChart& chart) = 0;
    virtual void render_alert_panel(const AlertPanelData& data) = 0;
    virtual void render_health_status(const HealthStatusData& data) = 0;
    virtual void render_system_overview(const SystemOverviewData& data) = 0;
    virtual void render_user_activity(const UserActivityData& data) = 0;
    virtual void render_performance_metrics(const PerformanceMetricsData& data) = 0;
    virtual void render_business_intelligence(const BusinessIntelligenceData& data) = 0;

    // User interaction
    virtual void handle_widget_interaction(const std::string& widget_id, const std::string& action) = 0;
    virtual void handle_chart_interaction(const std::string& chart_id, const std::string& action) = 0;
    virtual void handle_alert_interaction(const std::string& alert_id, const std::string& action) = 0;

    // Data export
    virtual void export_dashboard(const std::string& dashboard_id, const std::string& format, const std::string& output_path) = 0;
    virtual void export_widget_data(const std::string& widget_id, const std::string& format, const std::string& output_path) = 0;

    // Configuration
    virtual void set_dashboard_theme(const std::string& dashboard_id, DashboardTheme theme) = 0;
    virtual void set_dashboard_layout(const std::string& dashboard_id, DashboardLayout layout) = 0;
    virtual void set_widget_refresh_interval(const std::string& widget_id, int seconds) = 0;

    // Permissions and access
    virtual bool can_access_dashboard(const std::string& dashboard_id, const EnterpriseContext& context) = 0;
    virtual bool can_modify_dashboard(const std::string& dashboard_id, const EnterpriseContext& context) = 0;
    virtual void set_dashboard_permissions(const std::string& dashboard_id, const std::vector<std::string>& allowed_roles) = 0;

    // Templates and presets
    virtual void create_dashboard_from_template(const std::string& template_name, const std::string& dashboard_id) = 0;
    virtual void save_dashboard_as_template(const std::string& dashboard_id, const std::string& template_name) = 0;
    virtual std::vector<std::string> get_available_templates() const = 0;

    // Performance optimization
    virtual void optimize_dashboard_performance() = 0;
    virtual void cache_widget_data(const std::string& widget_id, const Json::Value& data) = 0;
    virtual Json::Value get_cached_widget_data(const std::string& widget_id) const = 0;
    virtual void clear_cache() = 0;

    // Integration with other enterprise systems
    virtual void integrate_with_monitoring(std::shared_ptr<monitoring::EnterpriseMonitor> monitor) = 0;
    virtual void integrate_with_logging(std::shared_ptr<logging::EnterpriseLogger> logger) = 0;
    virtual void integrate_with_security(std::shared_ptr<SecurityManager> security) = 0;
    virtual void integrate_with_user_management(std::shared_ptr<UserManager> user_manager) = 0;
};

// Factory function
std::unique_ptr<EnterpriseDashboard> create_enterprise_dashboard();

// Dashboard templates
namespace dashboard_templates {

DashboardDefinition create_operations_dashboard();
DashboardDefinition create_security_dashboard();
DashboardDefinition create_performance_dashboard();
DashboardDefinition create_business_dashboard();
DashboardDefinition create_system_health_dashboard();
DashboardDefinition create_user_activity_dashboard();
DashboardDefinition create_compliance_dashboard();

} // namespace dashboard_templates

} // namespace admin
} // namespace enterprise
} // namespace turbo_snail