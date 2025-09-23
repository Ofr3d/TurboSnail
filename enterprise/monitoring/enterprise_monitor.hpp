#pragma once

#include "../enterprise_core.hpp"
#include "../logging/enterprise_logger.hpp"
#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <chrono>
#include <atomic>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <condition_variable>
#include <queue>
#include <functional>
#include <variant>
#include <json/json.h>
#include <unordered_map>
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace enterprise {
namespace monitoring {

// Metric types
enum class MetricType {
    COUNTER,        // Monotonically increasing counter
    GAUGE,          // Current value that can go up or down
    HISTOGRAM,      // Distribution of values
    TIMER,          // Time duration measurements
    PERCENTAGE,     // Percentage values (0-100)
    THROUGHPUT,     // Operations per time unit
    RATE,           // Rate of change
    CUSTOM          // Custom metric type
};

// Data types for metric values
using MetricValue = std::variant<int64_t, double, bool, std::string>;
using MetricTags = std::map<std::string, std::string>;

// Alert severity levels
enum class AlertSeverity {
    INFO,
    WARNING,
    ERROR,
    CRITICAL,
    EMERGENCY
};

// Alert states
enum class AlertState {
    ACTIVE,
    RESOLVED,
    SUPPRESSED,
    ACKNOWLEDGED,
    ESCALATED
};

// Health status
enum class HealthStatus {
    HEALTHY,
    DEGRADED,
    UNHEALTHY,
    UNKNOWN
};

// Metric definition
struct MetricDefinition {
    std::string name;
    std::string description;
    MetricType type;
    std::string unit;
    MetricValue default_value;
    std::vector<std::string> tags;
    bool enabled;
    std::chrono::seconds retention_period;
    int sample_rate;
    std::vector<std::string> aggregations;

    MetricDefinition() : type(MetricType::GAUGE), enabled(true),
                        retention_period(std::chrono::hours(24)),
                        sample_rate(100) {}
};

// Metric data point
struct MetricDataPoint {
    std::chrono::system_clock::time_point timestamp;
    MetricValue value;
    MetricTags tags;
    std::string source;
    double quality_score;  // 0.0 to 1.0, data quality assessment
};

// Time series data
struct TimeSeries {
    std::string metric_name;
    std::vector<MetricDataPoint> data_points;
    MetricDefinition definition;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_updated;
    size_t max_points;
    bool is_sparse;

    TimeSeries() : max_points(10000), is_sparse(false) {}
};

// Alert condition
struct AlertCondition {
    std::string condition_id;
    std::string metric_name;
    std::string operator_;  // >, <, >=, <=, ==, !=
    MetricValue threshold;
    std::chrono::seconds duration;
    int consecutive_failures;
    std::vector<std::string> required_tags;
    bool enabled;
    AlertSeverity severity;
    std::string description;
    std::vector<std::string> notification_channels;

    AlertCondition() : duration(std::chrono::seconds(0)), consecutive_failures(1),
                      enabled(true), severity(AlertSeverity::WARNING) {}
};

// Alert definition
struct AlertDefinition {
    std::string alert_id;
    std::string name;
    std::string description;
    std::vector<AlertCondition> conditions;
    std::vector<std::string> notification_channels;
    AlertSeverity severity;
    bool enabled;
    std::chrono::minutes cooldown_period;
    std::map<std::string, std::string> metadata;
    std::string escalation_policy;

    AlertDefinition() : enabled(true), cooldown_period(std::chrono::minutes(5)) {}
};

// Alert instance
struct AlertInstance {
    std::string alert_id;
    std::string instance_id;
    AlertSeverity severity;
    AlertState state;
    std::chrono::system_clock::time_point triggered_at;
    std::chrono::system_clock::time_point last_updated;
    std::string description;
    std::map<std::string, std::string> context;
    std::vector<std::string> triggered_conditions;
    std::string acknowledged_by;
    std::chrono::system_clock::time_point acknowledged_at;
    std::string resolution_notes;
    int escalation_level;

    AlertInstance() : state(AlertState::ACTIVE), escalation_level(0) {}
};

// Notification channel
struct NotificationChannel {
    std::string channel_id;
    std::string name;
    std::string type;  // email, slack, pagerduty, webhook, sms
    Json::Value config;
    bool enabled;
    std::vector<AlertSeverity> severities;
    std::chrono::hours quiet_hours_start;
    std::chrono::hours quiet_hours_end;

    NotificationChannel() : enabled(true),
                          quiet_hours_start(std::chrono::hours(22)),
                          quiet_hours_end(std::chrono::hours(8)) {}
};

// Health check definition
struct HealthCheckDefinition {
    std::string check_id;
    std::string name;
    std::string description;
    std::function<HealthStatus()> check_function;
    std::chrono::seconds check_interval;
    int timeout_seconds;
    int max_retries;
    bool enabled;
    std::vector<std::string> dependencies;
    std::map<std::string, std::string> tags;

    HealthCheckDefinition() : check_interval(std::chrono::seconds(60)),
                              timeout_seconds(30), max_retries(3),
                              enabled(true) {}
};

// Health check result
struct HealthCheckResult {
    std::string check_id;
    HealthStatus status;
    std::chrono::system_clock::time_point checked_at;
    std::chrono::milliseconds duration;
    std::string message;
    std::map<std::string, std::string> metrics;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
};

// System resource metrics
struct SystemResourceMetrics {
    double cpu_usage_percent;
    double memory_usage_percent;
    double disk_usage_percent;
    double network_io_mbps;
    double disk_io_mbps;
    int active_connections;
    int thread_count;
    int process_count;
    std::chrono::system_clock::time_point timestamp;

    SystemResourceMetrics() : cpu_usage_percent(0.0), memory_usage_percent(0.0),
                              disk_usage_percent(0.0), network_io_mbps(0.0),
                              disk_io_mbps(0.0), active_connections(0),
                              thread_count(0), process_count(0) {}
};

// Application metrics
struct ApplicationMetrics {
    double request_rate_rps;
    double error_rate_percent;
    double average_response_time_ms;
    double p95_response_time_ms;
    double p99_response_time_ms;
    int active_users;
    int active_sessions;
    int database_connections;
    int cache_hit_rate_percent;
    std::chrono::system_clock::time_point timestamp;

    ApplicationMetrics() : request_rate_rps(0.0), error_rate_percent(0.0),
                          average_response_time_ms(0.0), p95_response_time_ms(0.0),
                          p99_response_time_ms(0.0), active_users(0),
                          active_sessions(0), database_connections(0),
                          cache_hit_rate_percent(0.0) {}
};

// Business metrics
struct BusinessMetrics {
    int prints_completed;
    int prints_failed;
    int users_active;
    int new_users_today;
    double average_print_time_minutes;
    double material_used_kg;
    double revenue_generated;
    std::map<std::string, int> feature_usage;
    std::chrono::system_clock::time_point timestamp;

    BusinessMetrics() : prints_completed(0), prints_failed(0), users_active(0),
                        new_users_today(0), average_print_time_minutes(0.0),
                        material_used_kg(0.0), revenue_generated(0.0) {}
};

// User behavior analytics
struct UserBehaviorAnalytics {
    std::string user_id;
    std::string session_id;
    std::vector<std::string> actions;
    std::map<std::string, int> feature_usage;
    std::map<std::string, double> time_spent_by_feature;
    std::chrono::system_clock::time_point session_start;
    std::chrono::system_clock::time_point last_activity;
    std::string device_type;
    std::string location;
    std::string ip_address;
    double satisfaction_score;  // 0.0 to 1.0
    std::vector<std::string> errors_encountered;

    UserBehaviorAnalytics() : satisfaction_score(0.0) {}
};

// Performance benchmark
struct PerformanceBenchmark {
    std::string benchmark_id;
    std::string name;
    std::string description;
    std::map<std::string, double> metrics;
    std::map<std::string, std::string> metadata;
    std::chrono::system_clock::time_point timestamp;
    std::string environment;
    std::map<std::string, double> thresholds;
    std::map<std::string, bool> threshold_results;

    PerformanceBenchmark() : environment("production") {}
};

// Analytics data
struct AnalyticsData {
    std::vector<SystemResourceMetrics> system_metrics;
    std::vector<ApplicationMetrics> application_metrics;
    std::vector<BusinessMetrics> business_metrics;
    std::vector<UserBehaviorAnalytics> user_analytics;
    std::vector<PerformanceBenchmark> benchmarks;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;

    AnalyticsData() {
        start_time = std::chrono::system_clock::now();
        end_time = std::chrono::system_clock::now();
    }
};

// Monitoring interface
class EnterpriseMonitor {
public:
    virtual ~EnterpriseMonitor() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;
    virtual bool is_initialized() const = 0;

    // Metric management
    virtual void define_metric(const MetricDefinition& definition) = 0;
    virtual void record_metric(const std::string& metric_name, const MetricValue& value,
                            const MetricTags& tags = {}) = 0;
    virtual void increment_counter(const std::string& metric_name, int64_t increment = 1,
                                 const MetricTags& tags = {}) = 0;
    virtual void record_gauge(const std::string& metric_name, double value,
                            const MetricTags& tags = {}) = 0;
    virtual void record_timer(const std::string& metric_name,
                            std::chrono::milliseconds duration,
                            const MetricTags& tags = {}) = 0;
    virtual void record_histogram(const std::string& metric_name, double value,
                                const MetricTags& tags = {}) = 0;

    // Time series queries
    virtual std::vector<MetricDataPoint> query_time_series(
        const std::string& metric_name,
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time,
        const MetricTags& tags = {}) = 0;
    virtual MetricValue get_latest_value(const std::string& metric_name,
                                        const MetricTags& tags = {}) = 0;
    virtual std::map<std::string, MetricValue> get_aggregated_values(
        const std::string& metric_name,
        const std::string& aggregation,
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time,
        const MetricTags& tags = {}) = 0;

    // Alert management
    virtual void define_alert(const AlertDefinition& alert) = 0;
    virtual void update_alert(const std::string& alert_id, const AlertDefinition& alert) = 0;
    virtual void delete_alert(const std::string& alert_id) = 0;
    virtual std::vector<AlertInstance> get_active_alerts() = 0;
    virtual void acknowledge_alert(const std::string& alert_id,
                                 const std::string& acknowledged_by,
                                 const std::string& notes = "") = 0;
    virtual void resolve_alert(const std::string& alert_id,
                             const std::string& resolved_by,
                             const std::string& resolution_notes = "") = 0;
    virtual void suppress_alert(const std::string& alert_id,
                              const std::chrono::seconds& duration) = 0;

    // Notification management
    virtual void add_notification_channel(const NotificationChannel& channel) = 0;
    virtual void remove_notification_channel(const std::string& channel_id) = 0;
    virtual void send_notification(const std::string& channel_id,
                                const std::string& message,
                                AlertSeverity severity) = 0;

    // Health checks
    virtual void register_health_check(const HealthCheckDefinition& check) = 0;
    virtual void unregister_health_check(const std::string& check_id) = 0;
    virtual std::map<std::string, HealthCheckResult> get_health_status() = 0;
    virtual HealthStatus get_overall_health_status() = 0;

    // Analytics and reporting
    virtual void record_system_metrics(const SystemResourceMetrics& metrics) = 0;
    virtual void record_application_metrics(const ApplicationMetrics& metrics) = 0;
    virtual void record_business_metrics(const BusinessMetrics& metrics) = 0;
    virtual void record_user_behavior(const UserBehaviorAnalytics& analytics) = 0;
    virtual void record_performance_benchmark(const PerformanceBenchmark& benchmark) = 0;

    virtual AnalyticsData get_analytics_data(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) = 0;

    virtual std::string generate_performance_report(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) = 0;

    virtual std::string generate_health_report() = 0;
    virtual std::string generate_alert_report() = 0;

    // Dashboard and visualization
    virtual Json::Value get_dashboard_data() = 0;
    virtual std::map<std::string, std::vector<MetricDataPoint>> get_chart_data(
        const std::vector<std::string>& metric_names,
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) = 0;

    // Configuration and management
    virtual void set_monitoring_config(const Json::Value& config) = 0;
    virtual Json::Value get_monitoring_config() const = 0;
    virtual void export_metrics(const std::string& format, const std::string& output_path) = 0;
    virtual void import_metrics(const std::string& format, const std::string& input_path) = 0;

    // Monitoring control
    virtual void start_monitoring() = 0;
    virtual void stop_monitoring() = 0;
    virtual void pause_monitoring() = 0;
    virtual void resume_monitoring() = 0;
    virtual bool is_monitoring_active() const = 0;

    // Performance optimization
    virtual void optimize_metric_storage() = 0;
    virtual void cleanup_old_data(const std::chrono::system_clock::time_point& cutoff_time) = 0;
    virtual void compress_data() = 0;
    virtual std::map<std::string, double> get_performance_metrics() = 0;
};

// Factory function
std::unique_ptr<EnterpriseMonitor> create_enterprise_monitor();

// Convenience functions for common monitoring scenarios
void monitor_performance_operation(const std::string& operation_name,
                                 std::function<void()> operation,
                                 const std::shared_ptr<EnterpriseMonitor>& monitor);

void monitor_system_resources(std::shared_ptr<EnterpriseMonitor> monitor,
                            std::chrono::seconds interval);

void monitor_application_health(std::shared_ptr<EnterpriseMonitor> monitor,
                              std::chrono::seconds interval);

void track_user_session(const std::string& user_id, const std::string& session_id,
                       const std::shared_ptr<EnterpriseMonitor>& monitor);

// Performance monitoring macros
#define TURBOSNAIL_MONITOR_OPERATION(monitor, name, operation) \
    monitor_performance_operation(name, operation, monitor)

#define TURBOSNAIL_MONITOR_TIMER(monitor, name, duration) \
    monitor->record_timer(name, duration)

#define TURBOSNAIL_MONITOR_COUNTER(monitor, name, increment) \
    monitor->increment_counter(name, increment)

#define TURBOSNAIL_MONITOR_GAUGE(monitor, name, value) \
    monitor->record_gauge(name, value)

// Analytics tracking macros
#define TURBOSNAIL_TRACK_USER_ACTION(monitor, user_id, session_id, action) \
    { \
        UserBehaviorAnalytics analytics; \
        analytics.user_id = user_id; \
        analytics.session_id = session_id; \
        analytics.actions.push_back(action); \
        analytics.last_activity = std::chrono::system_clock::now(); \
        monitor->record_user_behavior(analytics); \
    }

} // namespace monitoring
} // namespace enterprise
} // namespace turbo_snail