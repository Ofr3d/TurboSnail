#pragma once

#include "../enterprise_core.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace enterprise {

// Analytics types
enum class AnalyticsType {
    DESCRIPTIVE,
    DIAGNOSTIC,
    PREDICTIVE,
    PRESCRIPTIVE,
    COGNITIVE
};

// Metric types
enum class MetricType {
    COUNTER,
    GAUGE,
    HISTOGRAM,
    PERCENTILE,
    RATE,
    RATIO,
    AVERAGE,
    SUM,
    MIN,
    MAX,
    CUSTOM
};

// Data sources
enum class DataSource {
    PRODUCTION_DATA,
    USER_ACTIVITY,
    SYSTEM_METRICS,
    FINANCIAL_DATA,
    QUALITY_METRICS,
    MAINTENANCE_DATA,
    INVENTORY_DATA,
    SALES_DATA,
    CUSTOMER_DATA,
    EMPLOYEE_DATA,
    EXTERNAL_DATA,
    IOT_DEVICES,
    SENSORS,
    CUSTOM_SOURCE
};

// Report formats
enum class ReportFormat {
    PDF,
    HTML,
    XLSX,
    CSV,
    JSON,
    XML,
    DASHBOARD,
    EMAIL,
    POWERPOINT,
    CUSTOM_FORMAT
};

// Visualization types
enum class VisualizationType {
    LINE_CHART,
    BAR_CHART,
    PIE_CHART,
    SCATTER_PLOT,
    HEATMAP,
    TABLE,
    GAUGE,
    MAP,
    FUNNEL,
    TREEMAP,
    SANKEY,
    RADAR,
    CUSTOM_VIZ
};

// Alert conditions
enum class AlertCondition {
    GREATER_THAN,
    LESS_THAN,
    EQUAL_TO,
    NOT_EQUAL_TO,
    BETWEEN,
    OUTSIDE_RANGE,
    TREND_UP,
    TREND_DOWN,
    ANOMALY_DETECTED,
    CUSTOM_CONDITION
};

// Analytics dashboard
struct AnalyticsDashboard {
    std::string dashboard_id;
    std::string title;
    std::string description;
    std::vector<std::string> widget_ids;
    std::string owner;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
    bool is_public = false;
    std::vector<std::string> shared_with;
    std::map<std::string, std::string> layout_config;
    std::string refresh_interval;
};

// Analytics widget
struct AnalyticsWidget {
    std::string widget_id;
    std::string title;
    VisualizationType type;
    std::string data_source_query;
    std::map<std::string, std::string> configuration;
    std::string position;
    int width;
    int height;
    bool is_visible = true;
    std::string refresh_rate;
};

// Data metric
struct DataMetric {
    std::string metric_id;
    std::string name;
    std::string description;
    MetricType type;
    std::string data_source;
    std::string aggregation_function;
    std::map<std::string, std::string> parameters;
    std::string unit;
    std::vector<std::string> tags;
    bool is_active = true;
    std::chrono::system_clock::time_point last_updated;
};

// Analytics report
struct AnalyticsReport {
    std::string report_id;
    std::string title;
    std::string description;
    std::string query;
    ReportFormat format;
    std::string generated_by;
    std::chrono::system_clock::time_point generated_at;
    std::chrono::system_clock::time_point data_start_date;
    std::chrono::system_clock::time_point data_end_date;
    std::string file_path;
    int file_size_bytes = 0;
    std::map<std::string, std::string> metadata;
};

// Alert rule
struct AlertRule {
    std::string rule_id;
    std::string name;
    std::string description;
    std::string metric_id;
    AlertCondition condition;
    double threshold_value;
    double threshold_value2; // For range conditions
    std::string severity;
    std::vector<std::string> notification_channels;
    std::chrono::seconds evaluation_interval;
    bool is_active = true;
    std::chrono::system_clock::time_point created_at;
    std::string last_triggered;
    int trigger_count = 0;
};

// Analytics query
struct AnalyticsQuery {
    std::string query_id;
    std::string name;
    std::string query_string;
    std::vector<DataSource> data_sources;
    std::chrono::system_clock::time_point time_range_start;
    std::chrono::system_clock::time_point time_range_end;
    std::map<std::string, std::string> parameters;
    std::vector<std::string> group_by;
    std::vector<std::string> order_by;
    int limit = 1000;
    std::chrono::system_clock::time_point last_executed;
    double execution_time_ms = 0;
    int result_count = 0;
};

// Data insight
struct DataInsight {
    std::string insight_id;
    std::string title;
    std::string description;
    AnalyticsType type;
    std::string metric_id;
    double value;
    double trend_percentage;
    std::string trend_direction;
    std::string recommendation;
    std::chrono::system_clock::time_point generated_at;
    std::map<std::string, std::string> supporting_data;
    double confidence_score = 0.0;
    bool is_actionable = true;
};

// Analytics manager interface
class AnalyticsManager {
public:
    virtual ~AnalyticsManager() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;

    // Data collection
    virtual bool collect_metrics(const std::vector<std::string>& metric_ids) = 0;
    virtual bool schedule_data_collection(const std::string& schedule_config) = 0;
    virtual std::vector<json> query_data(const AnalyticsQuery& query) = 0;
    virtual bool stream_real_time_data(const std::string& data_source,
                                     std::function<void(const json&)> callback) = 0;

    // Metrics management
    virtual std::string create_metric(const DataMetric& metric) = 0;
    virtual bool update_metric(const std::string& metric_id, const DataMetric& metric) = 0;
    virtual bool delete_metric(const std::string& metric_id) = 0;
    virtual std::optional<DataMetric> get_metric(const std::string& metric_id) const = 0;
    virtual std::vector<DataMetric> get_metrics_by_source(DataSource source) const = 0;
    virtual std::vector<DataMetric> get_metrics_by_tag(const std::string& tag) const = 0;

    // Analytics and insights
    virtual std::vector<DataInsight> generate_insights(const std::string& metric_id,
                                                       AnalyticsType type = AnalyticsType::DESCRIPTIVE) = 0;
    virtual bool perform_predictive_analysis(const std::string& metric_id,
                                           std::map<std::string, double>& predictions) = 0;
    virtual bool detect_anomalies(const std::string& metric_id,
                                std::vector<std::map<std::string, double>>& anomalies) = 0;
    virtual bool perform_root_cause_analysis(const std::string& issue_id,
                                           std::map<std::string, double>& root_causes) = 0;

    // Dashboards and visualization
    virtual std::string create_dashboard(const AnalyticsDashboard& dashboard) = 0;
    virtual bool update_dashboard(const std::string& dashboard_id, const AnalyticsDashboard& dashboard) = 0;
    virtual bool delete_dashboard(const std::string& dashboard_id) = 0;
    virtual std::optional<AnalyticsDashboard> get_dashboard(const std::string& dashboard_id) const = 0;
    virtual std::vector<AnalyticsDashboard> get_dashboards_by_user(const std::string& user_id) const = 0;
    virtual std::string generate_dashboard_link(const std::string& dashboard_id) const = 0;

    // Widget management
    virtual std::string create_widget(const AnalyticsWidget& widget) = 0;
    virtual bool update_widget(const std::string& widget_id, const AnalyticsWidget& widget) = 0;
    virtual bool delete_widget(const std::string& widget_id) = 0;
    virtual std::optional<AnalyticsWidget> get_widget(const std::string& widget_id) const = 0;

    // Reporting
    virtual std::string generate_report(const AnalyticsReport& report_config) = 0;
    virtual bool schedule_report_generation(const std::string& schedule_config) = 0;
    virtual std::vector<AnalyticsReport> get_reports_by_user(const std::string& user_id) const = 0;
    virtual bool email_report(const std::string& report_id, const std::vector<std::string>& recipients) = 0;

    // Alerts and notifications
    virtual std::string create_alert_rule(const AlertRule& rule) = 0;
    virtual bool update_alert_rule(const std::string& rule_id, const AlertRule& rule) = 0;
    virtual bool delete_alert_rule(const std::string& rule_id) = 0;
    virtual std::vector<AlertRule> get_active_alert_rules() const = 0;
    virtual bool trigger_alert(const std::string& rule_id, const std::map<std::string, std::string>& alert_data) = 0;

    // Performance benchmarking
    virtual std::map<std::string, double> benchmark_performance(const std::string& metric_id,
                                                              const std::vector<std::string>& peer_ids) = 0;
    virtual std::vector<std::map<std::string, double>> get_historical_performance(const std::string& metric_id,
                                                                              const std::chrono::system_clock::time_point& start_date,
                                                                              const std::chrono::system_clock::time_point& end_date) = 0;

    // Cost analysis
    virtual std::map<std::string, double> analyze_costs(const std::string& cost_center_id) = 0;
    virtual bool identify_cost_savings_opportunities(std::vector<std::map<std::string, std::string>>& opportunities) = 0;
    virtual bool calculate_roi(const std::string& investment_id, std::map<std::string, double>& roi_metrics) = 0;

    // Resource utilization
    virtual std::map<std::string, double> get_resource_utilization(const std::string& resource_type) = 0;
    virtual bool optimize_resource_allocation(std::map<std::string, std::string>& recommendations) = 0;
    virtual std::vector<std::map<std::string, double>> get_capacity_planning_data(const std::string& resource_type) = 0;

    // Business intelligence
    virtual std::map<std::string, double> get_kpi_metrics(const std::string& department_id) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_trend_analysis(const std::string& metric_id) = 0;
    virtual bool perform_what_if_analysis(const std::map<std::string, double>& parameters,
                                         std::map<std::string, double>& outcomes) = 0;

    // Data quality
    virtual std::map<std::string, double> assess_data_quality(const std::string& data_source) = 0;
    virtual bool identify_data_issues(const std::string& data_source,
                                    std::vector<std::map<std::string, std::string>>& issues) = 0;
    virtual bool clean_data_issues(const std::vector<std::string>& issue_ids) = 0;

    // Advanced analytics
    virtual bool perform_machine_learning_analysis(const std::string& model_id,
                                                 const std::map<std::string, std::string>& parameters,
                                                 std::map<std::string, double>& results) = 0;
    virtual bool train_prediction_model(const std::string& model_id,
                                       const std::map<std::string, std::string>& training_data) = 0;
    virtual std::vector<std::map<std::string, double>> get_forecast_data(const std::string& metric_id,
                                                                         int forecast_periods) = 0;

    // Export and integration
    virtual bool export_data(const std::string& export_config, const std::string& output_path) = 0;
    virtual bool integrate_with_external_bi_tool(const std::string& tool_name,
                                                 const std::map<std::string, std::string>& config) = 0;
    virtual std::string generate_api_key_for_data_access() const = 0;

    // Security and compliance
    virtual bool encrypt_sensitive_data(const std::string& data_field) = 0;
    virtual bool log_analytics_access(const std::string& user_id, const std::string& action) = 0;
    virtual bool ensure_data_privacy_compliance(const std::string& data_request) = 0;

    // Performance optimization
    virtual bool optimize_query_performance(const std::string& query_id) = 0;
    virtual bool enable_data_caching(const std::string& cache_config) = 0;
    virtual std::map<std::string, double> get_system_performance_metrics() const = 0;
};

// Analytics manager factory
std::unique_ptr<AnalyticsManager> create_analytics_manager();

} // namespace enterprise
} // namespace turbo_snail