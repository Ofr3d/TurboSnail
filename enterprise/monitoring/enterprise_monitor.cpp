#include "enterprise_monitor.hpp"
#include <thread>
#include <chrono>
#include <random>
#include <algorithm>
#include <numeric>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <curl/curl.h>
#include <atomic>

namespace turbo_snail {
namespace enterprise {
namespace monitoring {

// Helper functions
std::string severity_to_string(AlertSeverity severity) {
    switch (severity) {
        case AlertSeverity::INFO:      return "INFO";
        case AlertSeverity::WARNING:   return "WARNING";
        case AlertSeverity::ERROR:     return "ERROR";
        case AlertSeverity::CRITICAL:  return "CRITICAL";
        case AlertSeverity::EMERGENCY: return "EMERGENCY";
        default:                       return "UNKNOWN";
    }
}

std::string state_to_string(AlertState state) {
    switch (state) {
        case AlertState::ACTIVE:       return "ACTIVE";
        case AlertState::RESOLVED:     return "RESOLVED";
        case AlertState::SUPPRESSED:   return "SUPPRESSED";
        case AlertState::ACKNOWLEDGED: return "ACKNOWLEDGED";
        case AlertState::ESCALATED:    return "ESCALATED";
        default:                       return "UNKNOWN";
    }
}

std::string health_status_to_string(HealthStatus status) {
    switch (status) {
        case HealthStatus::HEALTHY:   return "HEALTHY";
        case HealthStatus::DEGRADED:  return "DEGRADED";
        case HealthStatus::UNHEALTHY: return "UNHEALTHY";
        case HealthStatus::UNKNOWN:   return "UNKNOWN";
        default:                      return "UNKNOWN";
    }
}

std::string metric_type_to_string(MetricType type) {
    switch (type) {
        case MetricType::COUNTER:    return "COUNTER";
        case MetricType::GAUGE:      return "GAUGE";
        case MetricType::HISTOGRAM:  return "HISTOGRAM";
        case MetricType::TIMER:      return "TIMER";
        case MetricType::PERCENTAGE: return "PERCENTAGE";
        case MetricType::THROUGHPUT: return "THROUGHPUT";
        case MetricType::RATE:       return "RATE";
        case MetricType::CUSTOM:     return "CUSTOM";
        default:                     return "UNKNOWN";
    }
}

Json::Value metric_value_to_json(const MetricValue& value) {
    Json::Value json_value;
    std::visit([&json_value](const auto& v) {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, int64_t>) {
            json_value = v;
        } else if constexpr (std::is_same_v<T, double>) {
            json_value = v;
        } else if constexpr (std::is_same_v<T, bool>) {
            json_value = v;
        } else if constexpr (std::is_same_v<T, std::string>) {
            json_value = v;
        }
    }, value);
    return json_value;
}

MetricValue json_to_metric_value(const Json::Value& json_value) {
    if (json_value.isInt64()) {
        return json_value.asInt64();
    } else if (json_value.isDouble()) {
        return json_value.asDouble();
    } else if (json_value.isBool()) {
        return json_value.asBool();
    } else if (json_value.isString()) {
        return json_value.asString();
    }
    return int64_t(0);
}

// Enterprise monitor implementation
class EnterpriseMonitorImpl : public EnterpriseMonitor {
public:
    EnterpriseMonitorImpl();
    ~EnterpriseMonitorImpl();

    // Initialization
    bool initialize(const EnterpriseConfig& config) override;
    void shutdown() override;
    bool is_initialized() const override { return initialized_; }

    // Metric management
    void define_metric(const MetricDefinition& definition) override;
    void record_metric(const std::string& metric_name, const MetricValue& value,
                      const MetricTags& tags = {}) override;
    void increment_counter(const std::string& metric_name, int64_t increment = 1,
                         const MetricTags& tags = {}) override;
    void record_gauge(const std::string& metric_name, double value,
                     const MetricTags& tags = {}) override;
    void record_timer(const std::string& metric_name,
                     std::chrono::milliseconds duration,
                     const MetricTags& tags = {}) override;
    void record_histogram(const std::string& metric_name, double value,
                         const MetricTags& tags = {}) override;

    // Time series queries
    std::vector<MetricDataPoint> query_time_series(
        const std::string& metric_name,
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time,
        const MetricTags& tags = {}) override;

    MetricValue get_latest_value(const std::string& metric_name,
                                const MetricTags& tags = {}) override;

    std::map<std::string, MetricValue> get_aggregated_values(
        const std::string& metric_name,
        const std::string& aggregation,
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time,
        const MetricTags& tags = {}) override;

    // Alert management
    void define_alert(const AlertDefinition& alert) override;
    void update_alert(const std::string& alert_id, const AlertDefinition& alert) override;
    void delete_alert(const std::string& alert_id) override;
    std::vector<AlertInstance> get_active_alerts() override;
    void acknowledge_alert(const std::string& alert_id,
                          const std::string& acknowledged_by,
                          const std::string& notes = "") override;
    void resolve_alert(const std::string& alert_id,
                      const std::string& resolved_by,
                      const std::string& resolution_notes = "") override;
    void suppress_alert(const std::string& alert_id,
                       const std::chrono::seconds& duration) override;

    // Notification management
    void add_notification_channel(const NotificationChannel& channel) override;
    void remove_notification_channel(const std::string& channel_id) override;
    void send_notification(const std::string& channel_id,
                         const std::string& message,
                         AlertSeverity severity) override;

    // Health checks
    void register_health_check(const HealthCheckDefinition& check) override;
    void unregister_health_check(const std::string& check_id) override;
    std::map<std::string, HealthCheckResult> get_health_status() override;
    HealthStatus get_overall_health_status() override;

    // Analytics and reporting
    void record_system_metrics(const SystemResourceMetrics& metrics) override;
    void record_application_metrics(const ApplicationMetrics& metrics) override;
    void record_business_metrics(const BusinessMetrics& metrics) override;
    void record_user_behavior(const UserBehaviorAnalytics& analytics) override;
    void record_performance_benchmark(const PerformanceBenchmark& benchmark) override;

    AnalyticsData get_analytics_data(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) override;

    std::string generate_performance_report(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) override;

    std::string generate_health_report() override;
    std::string generate_alert_report() override;

    // Dashboard and visualization
    Json::Value get_dashboard_data() override;
    std::map<std::string, std::vector<MetricDataPoint>> get_chart_data(
        const std::vector<std::string>& metric_names,
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) override;

    // Configuration and management
    void set_monitoring_config(const Json::Value& config) override;
    Json::Value get_monitoring_config() const override;
    void export_metrics(const std::string& format, const std::string& output_path) override;
    void import_metrics(const std::string& format, const std::string& input_path) override;

    // Monitoring control
    void start_monitoring() override;
    void stop_monitoring() override;
    void pause_monitoring() override;
    void resume_monitoring() override;
    bool is_monitoring_active() const override { return monitoring_active_; }

    // Performance optimization
    void optimize_metric_storage() override;
    void cleanup_old_data(const std::chrono::system_clock::time_point& cutoff_time) override;
    void compress_data() override;
    std::map<std::string, double> get_performance_metrics() override;

private:
    // Core state
    bool initialized_;
    bool monitoring_active_;
    bool monitoring_paused_;
    std::atomic<bool> shutdown_requested_;

    // Metric storage
    std::unordered_map<std::string, MetricDefinition> metric_definitions_;
    std::unordered_map<std::string, TimeSeries> time_series_data_;
    std::mutex metrics_mutex_;

    // Alert management
    std::unordered_map<std::string, AlertDefinition> alert_definitions_;
    std::unordered_map<std::string, AlertInstance> active_alerts_;
    std::unordered_map<std::string, std::chrono::system_clock::time_point> alert_suppressions_;
    std::mutex alerts_mutex_;

    // Notification channels
    std::unordered_map<std::string, NotificationChannel> notification_channels_;
    std::mutex notifications_mutex_;

    // Health checks
    std::unordered_map<std::string, HealthCheckDefinition> health_checks_;
    std::unordered_map<std::string, HealthCheckResult> health_results_;
    std::mutex health_mutex_;

    // Analytics data
    std::vector<SystemResourceMetrics> system_metrics_history_;
    std::vector<ApplicationMetrics> application_metrics_history_;
    std::vector<BusinessMetrics> business_metrics_history_;
    std::vector<UserBehaviorAnalytics> user_analytics_history_;
    std::vector<PerformanceBenchmark> performance_benchmarks_;
    std::mutex analytics_mutex_;

    // Background threads
    std::thread alert_evaluation_thread_;
    std::thread health_check_thread_;
    std::thread analytics_processing_thread_;
    std::thread system_metrics_thread_;

    // Configuration
    Json::Value config_;
    std::chrono::seconds alert_evaluation_interval_;
    std::chrono::seconds health_check_interval_;
    std::chrono::seconds analytics_processing_interval_;
    std::chrono::seconds system_metrics_interval_;

    // Performance metrics
    std::atomic<uint64_t> metrics_recorded_count_;
    std::atomic<uint64_t> alerts_generated_count_;
    std::atomic<uint64_t> notifications_sent_count_;
    std::chrono::system_clock::time_point startup_time_;

    // Internal methods
    void alert_evaluation_loop();
    void health_check_loop();
    void analytics_processing_loop();
    void system_metrics_loop();

    void evaluate_alerts();
    void process_alert(const AlertDefinition& alert_definition);
    bool check_alert_condition(const AlertCondition& condition);
    void trigger_alert(const AlertDefinition& alert_definition,
                      const std::vector<std::string>& triggered_conditions);

    void run_health_checks();
    HealthCheckResult run_health_check(const HealthCheckDefinition& check);

    void process_analytics();
    void generate_analytics_insights();

    void collect_system_metrics();
    SystemResourceMetrics get_current_system_metrics();

    void send_email_notification(const NotificationChannel& channel,
                                const std::string& message,
                                AlertSeverity severity);

    void send_slack_notification(const NotificationChannel& channel,
                                const std::string& message,
                                AlertSeverity severity);

    void send_webhook_notification(const NotificationChannel& channel,
                                 const std::string& message,
                                 AlertSeverity severity);

    bool should_suppress_alert(const std::string& alert_id) const;
    void update_alert_instance(AlertInstance& instance);

    MetricValue aggregate_metric_values(const std::vector<MetricDataPoint>& data_points,
                                      const std::string& aggregation);

    std::vector<MetricDataPoint> filter_data_points(
        const std::vector<MetricDataPoint>& data_points,
        const MetricTags& tags) const;

    void cleanup_expired_data();
    void log_performance_metrics();

    // Helper functions
    static std::string generate_id(const std::string& prefix);
    static double calculate_percentage(double value, double total);
    static double calculate_average(const std::vector<double>& values);
    static double calculate_percentile(const std::vector<double>& values, double percentile);
    static std::string format_duration(std::chrono::milliseconds duration);
    static std::string format_timestamp(std::chrono::system_clock::time_point timestamp);
};

EnterpriseMonitorImpl::EnterpriseMonitorImpl()
    : initialized_(false), monitoring_active_(false), monitoring_paused_(false),
      shutdown_requested_(false), alert_evaluation_interval_(std::chrono::seconds(30)),
      health_check_interval_(std::chrono::seconds(60)),
      analytics_processing_interval_(std::chrono::seconds(300)),
      system_metrics_interval_(std::chrono::seconds(10)),
      metrics_recorded_count_(0), alerts_generated_count_(0),
      notifications_sent_count_(0), startup_time_(std::chrono::system_clock::now()) {}

EnterpriseMonitorImpl::~EnterpriseMonitorImpl() {
    shutdown();
}

bool EnterpriseMonitorImpl::initialize(const EnterpriseConfig& config) {
    if (initialized_) {
        return true;
    }

    // Set up basic configuration
    config_["enterprise_id"] = "turbo-snail-monitoring";
    config_["version"] = "1.0.0";
    config_["enabled"] = true;
    config_["alert_evaluation_interval_seconds"] = 30;
    config_["health_check_interval_seconds"] = 60;
    config_["analytics_processing_interval_seconds"] = 300;
    config_["system_metrics_interval_seconds"] = 10;

    // Initialize default metrics
    std::vector<MetricDefinition> default_metrics = {
        {"system.cpu_usage_percent", "CPU usage percentage", MetricType::GAUGE, "%", 0.0, {}, true, std::chrono::hours(24), 100, {"avg", "max", "min"}},
        {"system.memory_usage_percent", "Memory usage percentage", MetricType::GAUGE, "%", 0.0, {}, true, std::chrono::hours(24), 100, {"avg", "max", "min"}},
        {"system.disk_usage_percent", "Disk usage percentage", MetricType::GAUGE, "%", 0.0, {}, true, std::chrono::hours(24), 100, {"avg", "max", "min"}},
        {"application.requests_per_second", "Requests per second", MetricType::THROUGHPUT, "req/s", 0.0, {}, true, std::chrono::hours(24), 100, {"sum", "avg"}},
        {"application.response_time_ms", "Response time in milliseconds", MetricType::TIMER, "ms", 0.0, {}, true, std::chrono::hours(24), 100, {"avg", "p95", "p99"}},
        {"application.error_rate_percent", "Error rate percentage", MetricType::PERCENTAGE, "%", 0.0, {}, true, std::chrono::hours(24), 100, {"avg", "max"}},
        {"business.prints_completed", "Number of prints completed", MetricType::COUNTER, "count", int64_t(0), {}, true, std::chrono::days(30), 100, {"sum", "rate"}},
        {"business.active_users", "Number of active users", MetricType::GAUGE, "users", int64_t(0), {}, true, std::chrono::hours(24), 100, {"avg", "max"}},
        {"business.material_used_kg", "Material used in kilograms", MetricType::COUNTER, "kg", 0.0, {}, true, std::chrono::days(30), 100, {"sum", "rate"}},
        {"monitoring.alerts_generated", "Number of alerts generated", MetricType::COUNTER, "count", int64_t(0), {}, true, std::chrono::days(7), 100, {"sum", "rate"}},
        {"monitoring.notifications_sent", "Number of notifications sent", MetricType::COUNTER, "count", int64_t(0), {}, true, std::chrono::days(7), 100, {"sum", "rate"}}
    };

    for (const auto& metric : default_metrics) {
        define_metric(metric);
    }

    // Initialize default health checks
    std::vector<HealthCheckDefinition> default_health_checks = {
        {"system_disk_space", "Disk Space Check", "Check if system has sufficient disk space",
         []() -> HealthStatus {
             // Implementation would check actual disk space
             return HealthStatus::HEALTHY;
         }, std::chrono::seconds(300), 30, 3, true, {}},

        {"system_memory", "Memory Check", "Check if system has sufficient memory",
         []() -> HealthStatus {
             // Implementation would check actual memory
             return HealthStatus::HEALTHY;
         }, std::chrono::seconds(300), 30, 3, true, {}},

        {"database_connectivity", "Database Connectivity", "Check database connectivity",
         []() -> HealthStatus {
             // Implementation would check database connectivity
             return HealthStatus::HEALTHY;
         }, std::chrono::seconds(60), 30, 3, true, {}},

        {"api_endpoints", "API Endpoints", "Check critical API endpoints",
         []() -> HealthStatus {
             // Implementation would check API endpoints
             return HealthStatus::HEALTHY;
         }, std::chrono::seconds(60), 30, 3, true, {}}
    };

    for (const auto& check : default_health_checks) {
        register_health_check(check);
    }

    initialized_ = true;
    return true;
}

void EnterpriseMonitorImpl::shutdown() {
    if (!initialized_) {
        return;
    }

    shutdown_requested_ = true;
    monitoring_active_ = false;

    // Stop background threads
    if (alert_evaluation_thread_.joinable()) {
        alert_evaluation_thread_.join();
    }
    if (health_check_thread_.joinable()) {
        health_check_thread_.join();
    }
    if (analytics_processing_thread_.joinable()) {
        analytics_processing_thread_.join();
    }
    if (system_metrics_thread_.joinable()) {
        system_metrics_thread_.join();
    }

    // Flush remaining data
    cleanup_expired_data();
    log_performance_metrics();

    initialized_ = false;
}

void EnterpriseMonitorImpl::define_metric(const MetricDefinition& definition) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    metric_definitions_[definition.name] = definition;

    // Initialize time series for the metric
    TimeSeries series;
    series.metric_name = definition.name;
    series.definition = definition;
    series.created_at = std::chrono::system_clock::now();
    series.last_updated = std::chrono::system_clock::now();
    series.max_points = 10000;
    series.is_sparse = definition.type == MetricType::COUNTER;

    time_series_data_[definition.name] = series;
}

void EnterpriseMonitorImpl::record_metric(const std::string& metric_name, const MetricValue& value,
                                         const MetricTags& tags) {
    if (!initialized_ || monitoring_paused_) {
        return;
    }

    std::lock_guard<std::mutex> lock(metrics_mutex_);

    auto it = time_series_data_.find(metric_name);
    if (it == time_series_data_.end()) {
        // Auto-create metric if not defined
        MetricDefinition def;
        def.name = metric_name;
        def.type = MetricType::GAUGE;
        def.enabled = true;
        define_metric(def);
        it = time_series_data_.find(metric_name);
    }

    TimeSeries& series = it->second;
    if (!series.definition.enabled) {
        return;
    }

    // Create data point
    MetricDataPoint data_point;
    data_point.timestamp = std::chrono::system_clock::now();
    data_point.value = value;
    data_point.tags = tags;
    data_point.source = "turbo-snail";
    data_point.quality_score = 1.0; // Assume good quality for now

    // Add to time series
    series.data_points.push_back(data_point);
    series.last_updated = data_point.timestamp;

    // Enforce max points limit
    if (series.data_points.size() > series.max_points) {
        series.data_points.erase(series.data_points.begin(),
                               series.data_points.begin() + (series.data_points.size() - series.max_points));
    }

    metrics_recorded_count_++;
}

void EnterpriseMonitorImpl::increment_counter(const std::string& metric_name, int64_t increment,
                                            const MetricTags& tags) {
    record_metric(metric_name, MetricValue(increment), tags);
}

void EnterpriseMonitorImpl::record_gauge(const std::string& metric_name, double value,
                                         const MetricTags& tags) {
    record_metric(metric_name, MetricValue(value), tags);
}

void EnterpriseMonitorImpl::record_timer(const std::string& metric_name,
                                        std::chrono::milliseconds duration,
                                        const MetricTags& tags) {
    record_metric(metric_name, MetricValue(duration.count()), tags);
}

void EnterpriseMonitorImpl::record_histogram(const std::string& metric_name, double value,
                                             const MetricTags& tags) {
    record_metric(metric_name, MetricValue(value), tags);
}

std::vector<MetricDataPoint> EnterpriseMonitorImpl::query_time_series(
    const std::string& metric_name,
    const std::chrono::system_clock::time_point& start_time,
    const std::chrono::system_clock::time_point& end_time,
    const MetricTags& tags) {

    std::vector<MetricDataPoint> result;

    std::lock_guard<std::mutex> lock(metrics_mutex_);
    auto it = time_series_data_.find(metric_name);
    if (it == time_series_data_.end()) {
        return result;
    }

    const TimeSeries& series = it->second;
    for (const auto& data_point : series.data_points) {
        if (data_point.timestamp >= start_time && data_point.timestamp <= end_time) {
            if (tags.empty() || std::includes(data_point.tags.begin(), data_point.tags.end(),
                                             tags.begin(), tags.end())) {
                result.push_back(data_point);
            }
        }
    }

    return result;
}

MetricValue EnterpriseMonitorImpl::get_latest_value(const std::string& metric_name,
                                                   const MetricTags& tags) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    auto it = time_series_data_.find(metric_name);
    if (it == time_series_data_.end() || it->second.data_points.empty()) {
        return int64_t(0);
    }

    const TimeSeries& series = it->second;
    const auto& data_points = series.data_points;

    if (tags.empty()) {
        return data_points.back().value;
    }

    // Find latest data point matching tags
    for (auto it = data_points.rbegin(); it != data_points.rend(); ++it) {
        if (std::includes(it->tags.begin(), it->tags.end(), tags.begin(), tags.end())) {
            return it->value;
        }
    }

    return int64_t(0);
}

std::map<std::string, MetricValue> EnterpriseMonitorImpl::get_aggregated_values(
    const std::string& metric_name,
    const std::string& aggregation,
    const std::chrono::system_clock::time_point& start_time,
    const std::chrono::system_clock::time_point& end_time,
    const MetricTags& tags) {

    std::map<std::string, MetricValue> result;

    auto data_points = query_time_series(metric_name, start_time, end_time, tags);
    if (data_points.empty()) {
        return result;
    }

    if (aggregation == "avg" || aggregation == "all") {
        result["avg"] = aggregate_metric_values(data_points, "avg");
    }
    if (aggregation == "sum" || aggregation == "all") {
        result["sum"] = aggregate_metric_values(data_points, "sum");
    }
    if (aggregation == "min" || aggregation == "all") {
        result["min"] = aggregate_metric_values(data_points, "min");
    }
    if (aggregation == "max" || aggregation == "all") {
        result["max"] = aggregate_metric_values(data_points, "max");
    }
    if (aggregation == "count" || aggregation == "all") {
        result["count"] = MetricValue(static_cast<int64_t>(data_points.size()));
    }

    return result;
}

void EnterpriseMonitorImpl::define_alert(const AlertDefinition& alert) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);
    alert_definitions_[alert.alert_id] = alert;
}

void EnterpriseMonitorImpl::update_alert(const std::string& alert_id, const AlertDefinition& alert) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);
    alert_definitions_[alert_id] = alert;
}

void EnterpriseMonitorImpl::delete_alert(const std::string& alert_id) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);
    alert_definitions_.erase(alert_id);
    active_alerts_.erase(alert_id);
}

std::vector<AlertInstance> EnterpriseMonitorImpl::get_active_alerts() {
    std::lock_guard<std::mutex> lock(alerts_mutex_);
    std::vector<AlertInstance> result;

    for (const auto& [alert_id, instance] : active_alerts_) {
        if (instance.state == AlertState::ACTIVE && !should_suppress_alert(alert_id)) {
            result.push_back(instance);
        }
    }

    return result;
}

void EnterpriseMonitorImpl::acknowledge_alert(const std::string& alert_id,
                                            const std::string& acknowledged_by,
                                            const std::string& notes) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);
    auto it = active_alerts_.find(alert_id);
    if (it != active_alerts_.end()) {
        it->second.state = AlertState::ACKNOWLEDGED;
        it->second.acknowledged_by = acknowledged_by;
        it->second.acknowledged_at = std::chrono::system_clock::now();
        if (!notes.empty()) {
            it->second.resolution_notes = notes;
        }
    }
}

void EnterpriseMonitorImpl::resolve_alert(const std::string& alert_id,
                                          const std::string& resolved_by,
                                          const std::string& resolution_notes) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);
    auto it = active_alerts_.find(alert_id);
    if (it != active_alerts_.end()) {
        it->second.state = AlertState::RESOLVED;
        it->second.resolution_notes = resolution_notes;
        update_alert_instance(it->second);
    }
}

void EnterpriseMonitorImpl::suppress_alert(const std::string& alert_id,
                                          const std::chrono::seconds& duration) {
    std::lock_guard<std::mutex> lock(alerts_mutex_);
    alert_suppressions_[alert_id] = std::chrono::system_clock::now() + duration;
}

void EnterpriseMonitorImpl::add_notification_channel(const NotificationChannel& channel) {
    std::lock_guard<std::mutex> lock(notifications_mutex_);
    notification_channels_[channel.channel_id] = channel;
}

void EnterpriseMonitorImpl::remove_notification_channel(const std::string& channel_id) {
    std::lock_guard<std::mutex> lock(notifications_mutex_);
    notification_channels_.erase(channel_id);
}

void EnterpriseMonitorImpl::send_notification(const std::string& channel_id,
                                             const std::string& message,
                                             AlertSeverity severity) {
    std::lock_guard<std::mutex> lock(notifications_mutex_);
    auto it = notification_channels_.find(channel_id);
    if (it == notification_channels_.end() || !it->second.enabled) {
        return;
    }

    const NotificationChannel& channel = it->second;

    // Check if severity is within channel's configured severities
    if (!channel.severities.empty() &&
        std::find(channel.severities.begin(), channel.severities.end(), severity) == channel.severities.end()) {
        return;
    }

    // Check quiet hours
    auto now = std::chrono::system_clock::now();
    auto time_now = std::chrono::system_clock::to_time_t(now);
    struct tm* tm_now = std::localtime(&time_now);
    auto current_hour = std::chrono::hours(tm_now->tm_hour);

    if (current_hour >= channel.quiet_hours_start || current_hour < channel.quiet_hours_end) {
        return; // During quiet hours
    }

    // Send notification based on channel type
    if (channel.type == "email") {
        send_email_notification(channel, message, severity);
    } else if (channel.type == "slack") {
        send_slack_notification(channel, message, severity);
    } else if (channel.type == "webhook") {
        send_webhook_notification(channel, message, severity);
    }

    notifications_sent_count_++;
}

void EnterpriseMonitorImpl::register_health_check(const HealthCheckDefinition& check) {
    std::lock_guard<std::mutex> lock(health_mutex_);
    health_checks_[check.check_id] = check;
}

void EnterpriseMonitorImpl::unregister_health_check(const std::string& check_id) {
    std::lock_guard<std::mutex> lock(health_mutex_);
    health_checks_.erase(check_id);
    health_results_.erase(check_id);
}

std::map<std::string, HealthCheckResult> EnterpriseMonitorImpl::get_health_status() {
    std::lock_guard<std::mutex> lock(health_mutex_);
    return health_results_;
}

HealthStatus EnterpriseMonitorImpl::get_overall_health_status() {
    auto health_results = get_health_status();
    if (health_results.empty()) {
        return HealthStatus::UNKNOWN;
    }

    bool has_unhealthy = false;
    bool has_degraded = false;
    bool has_healthy = false;

    for (const auto& [check_id, result] : health_results) {
        if (result.status == HealthStatus::UNHEALTHY) {
            has_unhealthy = true;
        } else if (result.status == HealthStatus::DEGRADED) {
            has_degraded = true;
        } else if (result.status == HealthStatus::HEALTHY) {
            has_healthy = true;
        }
    }

    if (has_unhealthy) {
        return HealthStatus::UNHEALTHY;
    } else if (has_degraded) {
        return HealthStatus::DEGRADED;
    } else if (has_healthy) {
        return HealthStatus::HEALTHY;
    } else {
        return HealthStatus::UNKNOWN;
    }
}

void EnterpriseMonitorImpl::record_system_metrics(const SystemResourceMetrics& metrics) {
    std::lock_guard<std::mutex> lock(analytics_mutex_);
    system_metrics_history_.push_back(metrics);

    // Keep only recent data (last 24 hours)
    auto cutoff = std::chrono::system_clock::now() - std::chrono::hours(24);
    system_metrics_history_.erase(
        std::remove_if(system_metrics_history_.begin(), system_metrics_history_.end(),
                      [cutoff](const SystemResourceMetrics& m) {
                          return m.timestamp < cutoff;
                      }),
        system_metrics_history_.end());

    // Record individual metrics
    record_gauge("system.cpu_usage_percent", metrics.cpu_usage_percent);
    record_gauge("system.memory_usage_percent", metrics.memory_usage_percent);
    record_gauge("system.disk_usage_percent", metrics.disk_usage_percent);
    record_gauge("system.network_io_mbps", metrics.network_io_mbps);
    record_gauge("system.disk_io_mbps", metrics.disk_io_mbps);
    record_gauge("system.active_connections", static_cast<double>(metrics.active_connections));
    record_gauge("system.thread_count", static_cast<double>(metrics.thread_count));
    record_gauge("system.process_count", static_cast<double>(metrics.process_count));
}

void EnterpriseMonitorImpl::record_application_metrics(const ApplicationMetrics& metrics) {
    std::lock_guard<std::mutex> lock(analytics_mutex_);
    application_metrics_history_.push_back(metrics);

    // Keep only recent data (last 24 hours)
    auto cutoff = std::chrono::system_clock::now() - std::chrono::hours(24);
    application_metrics_history_.erase(
        std::remove_if(application_metrics_history_.begin(), application_metrics_history_.end(),
                      [cutoff](const ApplicationMetrics& m) {
                          return m.timestamp < cutoff;
                      }),
        application_metrics_history_.end());

    // Record individual metrics
    record_gauge("application.requests_per_second", metrics.request_rate_rps);
    record_gauge("application.error_rate_percent", metrics.error_rate_percent);
    record_gauge("application.response_time_ms", metrics.average_response_time_ms);
    record_gauge("application.p95_response_time_ms", metrics.p95_response_time_ms);
    record_gauge("application.p99_response_time_ms", metrics.p99_response_time_ms);
    record_gauge("application.active_users", static_cast<double>(metrics.active_users));
    record_gauge("application.active_sessions", static_cast<double>(metrics.active_sessions));
    record_gauge("application.database_connections", static_cast<double>(metrics.database_connections));
    record_gauge("application.cache_hit_rate_percent", metrics.cache_hit_rate_percent);
}

void EnterpriseMonitorImpl::record_business_metrics(const BusinessMetrics& metrics) {
    std::lock_guard<std::mutex> lock(analytics_mutex_);
    business_metrics_history_.push_back(metrics);

    // Keep only recent data (last 30 days)
    auto cutoff = std::chrono::system_clock::now() - std::chrono::days(30);
    business_metrics_history_.erase(
        std::remove_if(business_metrics_history_.begin(), business_metrics_history_.end(),
                      [cutoff](const BusinessMetrics& m) {
                          return m.timestamp < cutoff;
                      }),
        business_metrics_history_.end());

    // Record individual metrics
    increment_counter("business.prints_completed", metrics.prints_completed);
    increment_counter("business.prints_failed", metrics.prints_failed);
    record_gauge("business.active_users", static_cast<double>(metrics.users_active));
    increment_counter("business.new_users_today", metrics.new_users_today);
    record_gauge("business.average_print_time_minutes", metrics.average_print_time_minutes);
    increment_counter("business.material_used_kg", static_cast<int64_t>(metrics.material_used_kg));
    record_gauge("business.revenue_generated", metrics.revenue_generated);
}

void EnterpriseMonitorImpl::record_user_behavior(const UserBehaviorAnalytics& analytics) {
    std::lock_guard<std::mutex> lock(analytics_mutex_);
    user_analytics_history_.push_back(analytics);

    // Keep only recent data (last 7 days)
    auto cutoff = std::chrono::system_clock::now() - std::chrono::days(7);
    user_analytics_history_.erase(
        std::remove_if(user_analytics_history_.begin(), user_analytics_history_.end(),
                      [cutoff](const UserBehaviorAnalytics& a) {
                          return a.session_start < cutoff;
                      }),
        user_analytics_history_.end());

    // Record individual metrics
    increment_counter("analytics.user_sessions", 1);
    record_gauge("analytics.active_sessions", static_cast<double>(user_analytics_history_.size()));
    record_gauge("analytics.user_satisfaction", analytics.satisfaction_score);
}

void EnterpriseMonitorImpl::record_performance_benchmark(const PerformanceBenchmark& benchmark) {
    std::lock_guard<std::mutex> lock(analytics_mutex_);
    performance_benchmarks_.push_back(benchmark);

    // Keep only recent data (last 30 days)
    auto cutoff = std::chrono::system_clock::now() - std::chrono::days(30);
    performance_benchmarks_.erase(
        std::remove_if(performance_benchmarks_.begin(), performance_benchmarks_.end(),
                      [cutoff](const PerformanceBenchmark& b) {
                          return b.timestamp < cutoff;
                      }),
        performance_benchmarks_.end());

    // Record individual metrics
    for (const auto& [metric_name, value] : benchmark.metrics) {
        record_gauge("benchmark." + benchmark.benchmark_id + "." + metric_name, value);
    }
}

AnalyticsData EnterpriseMonitorImpl::get_analytics_data(
    const std::chrono::system_clock::time_point& start_time,
    const std::chrono::system_clock::time_point& end_time) {

    AnalyticsData data;
    data.start_time = start_time;
    data.end_time = end_time;

    std::lock_guard<std::mutex> lock(analytics_mutex_);

    // Filter system metrics
    for (const auto& metrics : system_metrics_history_) {
        if (metrics.timestamp >= start_time && metrics.timestamp <= end_time) {
            data.system_metrics.push_back(metrics);
        }
    }

    // Filter application metrics
    for (const auto& metrics : application_metrics_history_) {
        if (metrics.timestamp >= start_time && metrics.timestamp <= end_time) {
            data.application_metrics.push_back(metrics);
        }
    }

    // Filter business metrics
    for (const auto& metrics : business_metrics_history_) {
        if (metrics.timestamp >= start_time && metrics.timestamp <= end_time) {
            data.business_metrics.push_back(metrics);
        }
    }

    // Filter user analytics
    for (const auto& analytics : user_analytics_history_) {
        if (analytics.session_start >= start_time && analytics.session_start <= end_time) {
            data.user_analytics.push_back(analytics);
        }
    }

    // Filter performance benchmarks
    for (const auto& benchmark : performance_benchmarks_) {
        if (benchmark.timestamp >= start_time && benchmark.timestamp <= end_time) {
            data.benchmarks.push_back(benchmark);
        }
    }

    return data;
}

std::string EnterpriseMonitorImpl::generate_performance_report(
    const std::chrono::system_clock::time_point& start_time,
    const std::chrono::system_clock::time_point& end_time) {

    AnalyticsData data = get_analytics_data(start_time, end_time);

    std::stringstream report;
    report << "=== TurboSnail Performance Report ===\n";
    report << "Period: " << format_timestamp(start_time) << " to " << format_timestamp(end_time) << "\n\n";

    // System Performance
    report << "System Performance:\n";
    if (!data.system_metrics.empty()) {
        double avg_cpu = 0.0, avg_memory = 0.0, avg_disk = 0.0;
        for (const auto& metrics : data.system_metrics) {
            avg_cpu += metrics.cpu_usage_percent;
            avg_memory += metrics.memory_usage_percent;
            avg_disk += metrics.disk_usage_percent;
        }
        avg_cpu /= data.system_metrics.size();
        avg_memory /= data.system_metrics.size();
        avg_disk /= data.system_metrics.size();

        report << "  Average CPU Usage: " << std::fixed << std::setprecision(2) << avg_cpu << "%\n";
        report << "  Average Memory Usage: " << std::fixed << std::setprecision(2) << avg_memory << "%\n";
        report << "  Average Disk Usage: " << std::fixed << std::setprecision(2) << avg_disk << "%\n";
    }
    report << "\n";

    // Application Performance
    report << "Application Performance:\n";
    if (!data.application_metrics.empty()) {
        double avg_response_time = 0.0, avg_error_rate = 0.0;
        for (const auto& metrics : data.application_metrics) {
            avg_response_time += metrics.average_response_time_ms;
            avg_error_rate += metrics.error_rate_percent;
        }
        avg_response_time /= data.application_metrics.size();
        avg_error_rate /= data.application_metrics.size();

        report << "  Average Response Time: " << std::fixed << std::setprecision(2) << avg_response_time << " ms\n";
        report << "  Average Error Rate: " << std::fixed << std::setprecision(2) << avg_error_rate << "%\n";
    }
    report << "\n";

    // Business Metrics
    report << "Business Metrics:\n";
    if (!data.business_metrics.empty()) {
        int total_prints = 0, total_failed = 0;
        double total_material = 0.0, total_revenue = 0.0;
        for (const auto& metrics : data.business_metrics) {
            total_prints += metrics.prints_completed;
            total_failed += metrics.prints_failed;
            total_material += metrics.material_used_kg;
            total_revenue += metrics.revenue_generated;
        }

        report << "  Total Prints Completed: " << total_prints << "\n";
        report << "  Total Prints Failed: " << total_failed << "\n";
        report << "  Success Rate: " << (total_prints > 0 ? calculate_percentage(total_prints - total_failed, total_prints) : 100.0) << "%\n";
        report << "  Total Material Used: " << std::fixed << std::setprecision(2) << total_material << " kg\n";
        report << "  Total Revenue: $" << std::fixed << std::setprecision(2) << total_revenue << "\n";
    }
    report << "\n";

    // Alert Summary
    report << "Alert Summary:\n";
    auto active_alerts = get_active_alerts();
    report << "  Active Alerts: " << active_alerts.size() << "\n";
    for (const auto& alert : active_alerts) {
        report << "    - " << alert.description << " (" << severity_to_string(alert.severity) << ")\n";
    }
    report << "\n";

    // Recommendations
    report << "Recommendations:\n";
    if (data.system_metrics.empty()) {
        report << "  - No system metrics data available for the selected period\n";
    }
    if (data.application_metrics.empty()) {
        report << "  - No application metrics data available for the selected period\n";
    }
    if (!active_alerts.empty()) {
        report << "  - " << active_alerts.size() << " active alerts require attention\n";
    }

    return report.str();
}

std::string EnterpriseMonitorImpl::generate_health_report() {
    std::stringstream report;
    report << "=== TurboSnail Health Report ===\n";
    report << "Generated: " << format_timestamp(std::chrono::system_clock::now()) << "\n\n";

    auto overall_status = get_overall_health_status();
    report << "Overall System Health: " << health_status_to_string(overall_status) << "\n\n";

    auto health_results = get_health_status();
    report << "Health Checks:\n";
    for (const auto& [check_id, result] : health_results) {
        report << "  " << check_id << ": " << health_status_to_string(result.status);
        if (!result.message.empty()) {
            report << " - " << result.message;
        }
        report << " (" << format_duration(result.duration) << ")\n";

        if (!result.errors.empty()) {
            report << "    Errors:\n";
            for (const auto& error : result.errors) {
                report << "      - " << error << "\n";
            }
        }

        if (!result.warnings.empty()) {
            report << "    Warnings:\n";
            for (const auto& warning : result.warnings) {
                report << "      - " << warning << "\n";
            }
        }
    }
    report << "\n";

    // System metrics
    report << "Current System Metrics:\n";
    auto current_system = get_current_system_metrics();
    report << "  CPU Usage: " << std::fixed << std::setprecision(2) << current_system.cpu_usage_percent << "%\n";
    report << "  Memory Usage: " << std::fixed << std::setprecision(2) << current_system.memory_usage_percent << "%\n";
    report << "  Disk Usage: " << std::fixed << std::setprecision(2) << current_system.disk_usage_percent << "%\n";
    report << "  Active Connections: " << current_system.active_connections << "\n";
    report << "  Thread Count: " << current_system.thread_count << "\n";

    return report.str();
}

std::string EnterpriseMonitorImpl::generate_alert_report() {
    std::stringstream report;
    report << "=== TurboSnail Alert Report ===\n";
    report << "Generated: " << format_timestamp(std::chrono::system_clock::now()) << "\n\n";

    auto active_alerts = get_active_alerts();
    report << "Active Alerts (" << active_alerts.size() << "):\n";

    for (const auto& alert : active_alerts) {
        report << "  Alert ID: " << alert.alert_id << "\n";
        report << "  Severity: " << severity_to_string(alert.severity) << "\n";
        report << "  State: " << state_to_string(alert.state) << "\n";
        report << "  Description: " << alert.description << "\n";
        report << "  Triggered: " << format_timestamp(alert.triggered_at) << "\n";
        report << "  Escalation Level: " << alert.escalation_level << "\n";

        if (!alert.triggered_conditions.empty()) {
            report << "  Triggered Conditions:\n";
            for (const auto& condition : alert.triggered_conditions) {
                report << "    - " << condition << "\n";
            }
        }

        if (!alert.context.empty()) {
            report << "  Context:\n";
            for (const auto& [key, value] : alert.context) {
                report << "    " << key << ": " << value << "\n";
            }
        }
        report << "\n";
    }

    if (active_alerts.empty()) {
        report << "No active alerts.\n";
    }

    return report.str();
}

Json::Value EnterpriseMonitorImpl::get_dashboard_data() {
    Json::Value dashboard_data;

    // System overview
    Json::Value system_overview;
    auto current_system = get_current_system_metrics();
    system_overview["cpu_usage_percent"] = current_system.cpu_usage_percent;
    system_overview["memory_usage_percent"] = current_system.memory_usage_percent;
    system_overview["disk_usage_percent"] = current_system.disk_usage_percent;
    system_overview["active_connections"] = current_system.active_connections;
    system_overview["thread_count"] = current_system.thread_count;
    dashboard_data["system_overview"] = system_overview;

    // Application metrics
    Json::Value app_metrics;
    auto latest_requests = get_latest_value("application.requests_per_second");
    auto latest_response_time = get_latest_value("application.response_time_ms");
    auto latest_error_rate = get_latest_value("application.error_rate_percent");

    app_metrics["requests_per_second"] = metric_value_to_json(latest_requests);
    app_metrics["average_response_time_ms"] = metric_value_to_json(latest_response_time);
    app_metrics["error_rate_percent"] = metric_value_to_json(latest_error_rate);
    dashboard_data["application_metrics"] = app_metrics;

    // Business metrics
    Json::Value business_metrics;
    auto latest_prints = get_latest_value("business.prints_completed");
    auto latest_users = get_latest_value("business.active_users");
    auto latest_material = get_latest_value("business.material_used_kg");

    business_metrics["prints_completed"] = metric_value_to_json(latest_prints);
    business_metrics["active_users"] = metric_value_to_json(latest_users);
    business_metrics["material_used_kg"] = metric_value_to_json(latest_material);
    dashboard_data["business_metrics"] = business_metrics;

    // Alert status
    Json::Value alert_status;
    auto active_alerts = get_active_alerts();
    alert_status["active_alerts_count"] = static_cast<int>(active_alerts.size());
    alert_status["critical_alerts_count"] = std::count_if(active_alerts.begin(), active_alerts.end(),
                                                         [](const AlertInstance& a) {
                                                             return a.severity == AlertSeverity::CRITICAL;
                                                         });
    alert_status["warning_alerts_count"] = std::count_if(active_alerts.begin(), active_alerts.end(),
                                                        [](const AlertInstance& a) {
                                                            return a.severity == AlertSeverity::WARNING;
                                                        });
    dashboard_data["alert_status"] = alert_status;

    // Health status
    Json::Value health_status;
    auto overall_health = get_overall_health_status();
    health_status["overall_status"] = health_status_to_string(overall_health);
    health_status["health_checks_count"] = static_cast<int>(health_results_.size());
    dashboard_data["health_status"] = health_status;

    // Performance metrics
    Json::Value perf_metrics;
    perf_metrics["metrics_recorded_count"] = static_cast<Json::Int64>(metrics_recorded_count_.load());
    perf_metrics["alerts_generated_count"] = static_cast<Json::Int64>(alerts_generated_count_.load());
    perf_metrics["notifications_sent_count"] = static_cast<Json::Int64>(notifications_sent_count_.load());

    auto uptime = std::chrono::system_clock::now() - startup_time_;
    perf_metrics["uptime_seconds"] = static_cast<Json::Int64>(
        std::chrono::duration_cast<std::chrono::seconds>(uptime).count());

    dashboard_data["performance_metrics"] = perf_metrics;

    return dashboard_data;
}

std::map<std::string, std::vector<MetricDataPoint>> EnterpriseMonitorImpl::get_chart_data(
    const std::vector<std::string>& metric_names,
    const std::chrono::system_clock::time_point& start_time,
    const std::chrono::system_clock::time_point& end_time) {

    std::map<std::string, std::vector<MetricDataPoint>> chart_data;

    for (const auto& metric_name : metric_names) {
        auto data_points = query_time_series(metric_name, start_time, end_time);
        chart_data[metric_name] = data_points;
    }

    return chart_data;
}

void EnterpriseMonitorImpl::set_monitoring_config(const Json::Value& config) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    config_ = config;

    if (config.isMember("alert_evaluation_interval_seconds")) {
        alert_evaluation_interval_ = std::chrono::seconds(config["alert_evaluation_interval_seconds"].asInt());
    }
    if (config.isMember("health_check_interval_seconds")) {
        health_check_interval_ = std::chrono::seconds(config["health_check_interval_seconds"].asInt());
    }
    if (config.isMember("analytics_processing_interval_seconds")) {
        analytics_processing_interval_ = std::chrono::seconds(config["analytics_processing_interval_seconds"].asInt());
    }
    if (config.isMember("system_metrics_interval_seconds")) {
        system_metrics_interval_ = std::chrono::seconds(config["system_metrics_interval_seconds"].asInt());
    }
}

Json::Value EnterpriseMonitorImpl::get_monitoring_config() const {
    return config_;
}

void EnterpriseMonitorImpl::export_metrics(const std::string& format, const std::string& output_path) {
    if (format == "json") {
        Json::Value export_data;

        // Export time series data
        for (const auto& [metric_name, series] : time_series_data_) {
            Json::Value metric_data;
            metric_data["name"] = metric_name;
            metric_data["type"] = metric_type_to_string(series.definition.type);
            metric_data["description"] = series.definition.description;
            metric_data["unit"] = series.definition.unit;

            Json::Value data_points;
            for (const auto& data_point : series.data_points) {
                Json::Value point;
                point["timestamp"] = static_cast<Json::Int64>(
                    std::chrono::system_clock::to_time_t(data_point.timestamp));
                point["value"] = metric_value_to_json(data_point.value);

                Json::Value tags;
                for (const auto& [key, value] : data_point.tags) {
                    tags[key] = value;
                }
                point["tags"] = tags;

                data_points.append(point);
            }
            metric_data["data_points"] = data_points;
            export_data["metrics"].append(metric_data);
        }

        std::ofstream output_file(output_path);
        Json::StreamWriterBuilder builder;
        builder["commentStyle"] = "None";
        builder["indentation"] = "  ";
        std::string json_data = Json::writeString(builder, export_data);
        output_file << json_data;
        output_file.close();
    }
}

void EnterpriseMonitorImpl::import_metrics(const std::string& format, const std::string& input_path) {
    if (format == "json") {
        std::ifstream input_file(input_path);
        Json::Value import_data;
        Json::Reader reader;

        if (!reader.parse(input_file, import_data)) {
            return;
        }

        for (const auto& metric_data : import_data["metrics"]) {
            std::string metric_name = metric_data["name"].asString();

            // Ensure metric definition exists
            if (time_series_data_.find(metric_name) == time_series_data_.end()) {
                MetricDefinition def;
                def.name = metric_name;
                def.type = MetricType::GAUGE;
                def.enabled = true;
                define_metric(def);
            }

            // Import data points
            for (const auto& point_data : metric_data["data_points"]) {
                MetricDataPoint data_point;
                data_point.timestamp = std::chrono::system_clock::from_time_t(
                    static_cast<time_t>(point_data["timestamp"].asInt64()));
                data_point.value = json_to_metric_value(point_data["value"]);
                data_point.source = "imported";

                // Import tags
                for (const auto& tag_name : point_data["tags"].getMemberNames()) {
                    data_point.tags[tag_name] = point_data["tags"][tag_name].asString();
                }

                record_metric(metric_name, data_point.value, data_point.tags);
            }
        }
    }
}

void EnterpriseMonitorImpl::start_monitoring() {
    if (monitoring_active_) {
        return;
    }

    monitoring_active_ = true;
    monitoring_paused_ = false;

    // Start background threads
    alert_evaluation_thread_ = std::thread(&EnterpriseMonitorImpl::alert_evaluation_loop, this);
    health_check_thread_ = std::thread(&EnterpriseMonitorImpl::health_check_loop, this);
    analytics_processing_thread_ = std::thread(&EnterpriseMonitorImpl::analytics_processing_loop, this);
    system_metrics_thread_ = std::thread(&EnterpriseMonitorImpl::system_metrics_loop, this);

    // Record startup
    record_gauge("monitoring.status", 1.0, {{"state", "running"}});
}

void EnterpriseMonitorImpl::stop_monitoring() {
    monitoring_active_ = false;
    monitoring_paused_ = false;

    // Background threads will stop automatically due to monitoring_active_ flag
}

void EnterpriseMonitorImpl::pause_monitoring() {
    monitoring_paused_ = true;
    record_gauge("monitoring.status", 0.5, {{"state", "paused"}});
}

void EnterpriseMonitorImpl::resume_monitoring() {
    monitoring_paused_ = false;
    record_gauge("monitoring.status", 1.0, {{"state", "running"}});
}

void EnterpriseMonitorImpl::optimize_metric_storage() {
    std::lock_guard<std::mutex> lock(metrics_mutex_);

    for (auto& [metric_name, series] : time_series_data_) {
        // Implement storage optimization based on metric type
        if (series.definition.type == MetricType::COUNTER) {
            // For counters, we can keep fewer data points as only the latest values matter
            if (series.data_points.size() > 1000) {
                // Keep only last 1000 points
                series.data_points.erase(series.data_points.begin(),
                                       series.data_points.begin() + (series.data_points.size() - 1000));
            }
        } else if (series.definition.type == MetricType::GAUGE) {
            // For gauges, implement downsampling for older data
            if (series.data_points.size() > 5000) {
                // Downsample older data points
                auto cutoff = std::chrono::system_clock::now() - std::chrono::hours(6);
                auto it = std::partition(series.data_points.begin(), series.data_points.end(),
                                        [cutoff](const MetricDataPoint& point) {
                                            return point.timestamp >= cutoff;
                                        });

                // Keep recent data at full resolution
                std::vector<MetricDataPoint> recent_data(series.data_points.begin(), it);

                // Downsample older data (keep every 10th point)
                std::vector<MetricDataPoint> downsampled_data;
                for (auto old_it = it; old_it != series.data_points.end(); old_it += 10) {
                    if (old_it != series.data_points.end()) {
                        downsampled_data.push_back(*old_it);
                    }
                }

                series.data_points = recent_data;
                series.data_points.insert(series.data_points.end(),
                                       downsampled_data.begin(), downsampled_data.end());
            }
        }
    }
}

void EnterpriseMonitorImpl::cleanup_old_data(const std::chrono::system_clock::time_point& cutoff_time) {
    std::lock_guard<std::mutex> lock(metrics_mutex_);

    for (auto& [metric_name, series] : time_series_data_) {
        auto retention = series.definition.retention_period;
        auto actual_cutoff = std::min(cutoff_time, std::chrono::system_clock::now() - retention);

        series.data_points.erase(
            std::remove_if(series.data_points.begin(), series.data_points.end(),
                          [actual_cutoff](const MetricDataPoint& point) {
                              return point.timestamp < actual_cutoff;
                          }),
            series.data_points.end());
    }

    cleanup_expired_data();
}

void EnterpriseMonitorImpl::compress_data() {
    // This would implement data compression for long-term storage
    // For now, we'll just clean up old data
    cleanup_old_data(std::chrono::system_clock::now() - std::chrono::days(7));
}

std::map<std::string, double> EnterpriseMonitorImpl::get_performance_metrics() {
    std::map<std::string, double> metrics;

    // Basic performance metrics
    metrics["metrics_recorded_count"] = static_cast<double>(metrics_recorded_count_.load());
    metrics["alerts_generated_count"] = static_cast<double>(alerts_generated_count_.load());
    metrics["notifications_sent_count"] = static_cast<double>(notifications_sent_count_.load());

    // System metrics
    auto current_system = get_current_system_metrics();
    metrics["cpu_usage_percent"] = current_system.cpu_usage_percent;
    metrics["memory_usage_percent"] = current_system.memory_usage_percent;
    metrics["disk_usage_percent"] = current_system.disk_usage_percent;

    // Application metrics
    auto latest_requests = get_latest_value("application.requests_per_second");
    auto latest_response_time = get_latest_value("application.response_time_ms");
    auto latest_error_rate = get_latest_value("application.error_rate_percent");

    metrics["requests_per_second"] = std::visit([](const auto& v) -> double {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, int64_t>) return static_cast<double>(v);
        else if constexpr (std::is_same_v<T, double>) return v;
        else return 0.0;
    }, latest_requests);

    metrics["average_response_time_ms"] = std::visit([](const auto& v) -> double {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, int64_t>) return static_cast<double>(v);
        else if constexpr (std::is_same_v<T, double>) return v;
        else return 0.0;
    }, latest_response_time);

    metrics["error_rate_percent"] = std::visit([](const auto& v) -> double {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, int64_t>) return static_cast<double>(v);
        else if constexpr (std::is_same_v<T, double>) return v;
        else return 0.0;
    }, latest_error_rate);

    return metrics;
}

// Internal method implementations
void EnterpriseMonitorImpl::alert_evaluation_loop() {
    while (monitoring_active_ && !shutdown_requested_) {
        try {
            evaluate_alerts();
        } catch (const std::exception& e) {
            // Log error but continue running
            record_gauge("monitoring.alert_evaluation_errors", 1.0, {{"error", e.what()}});
        }

        std::this_thread::sleep_for(alert_evaluation_interval_);
    }
}

void EnterpriseMonitorImpl::health_check_loop() {
    while (monitoring_active_ && !shutdown_requested_) {
        try {
            run_health_checks();
        } catch (const std::exception& e) {
            // Log error but continue running
            record_gauge("monitoring.health_check_errors", 1.0, {{"error", e.what()}});
        }

        std::this_thread::sleep_for(health_check_interval_);
    }
}

void EnterpriseMonitorImpl::analytics_processing_loop() {
    while (monitoring_active_ && !shutdown_requested_) {
        try {
            process_analytics();
        } catch (const std::exception& e) {
            // Log error but continue running
            record_gauge("monitoring.analytics_errors", 1.0, {{"error", e.what()}});
        }

        std::this_thread::sleep_for(analytics_processing_interval_);
    }
}

void EnterpriseMonitorImpl::system_metrics_loop() {
    while (monitoring_active_ && !shutdown_requested_) {
        try {
            collect_system_metrics();
        } catch (const std::exception& e) {
            // Log error but continue running
            record_gauge("monitoring.system_metrics_errors", 1.0, {{"error", e.what()}});
        }

        std::this_thread::sleep_for(system_metrics_interval_);
    }
}

void EnterpriseMonitorImpl::evaluate_alerts() {
    std::lock_guard<std::mutex> lock(alerts_mutex_);

    for (const auto& [alert_id, alert_definition] : alert_definitions_) {
        if (!alert_definition.enabled || should_suppress_alert(alert_id)) {
            continue;
        }

        process_alert(alert_definition);
    }
}

void EnterpriseMonitorImpl::process_alert(const AlertDefinition& alert_definition) {
    std::vector<std::string> triggered_conditions;

    for (const auto& condition : alert_definition.conditions) {
        if (!condition.enabled) {
            continue;
        }

        if (check_alert_condition(condition)) {
            triggered_conditions.push_back(condition.condition_id);
        }
    }

    // Check if enough conditions are triggered
    if (!triggered_conditions.empty()) {
        // Check if alert is already active
        auto it = active_alerts_.find(alert_definition.alert_id);
        if (it == active_alerts_.end()) {
            // New alert
            trigger_alert(alert_definition, triggered_conditions);
        } else {
            // Update existing alert
            update_alert_instance(it->second);
        }
    } else {
        // No conditions triggered, resolve alert if active
        auto it = active_alerts_.find(alert_definition.alert_id);
        if (it != active_alerts_.end()) {
            it->second.state = AlertState::RESOLVED;
            update_alert_instance(it->second);
        }
    }
}

bool EnterpriseMonitorImpl::check_alert_condition(const AlertCondition& condition) {
    // Get current metric value
    auto current_value = get_latest_value(condition.metric_name, {});

    // Convert threshold to same type as current value for comparison
    double threshold_value = 0.0;
    std::visit([&threshold_value](const auto& v) {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, int64_t>) {
            threshold_value = static_cast<double>(v);
        } else if constexpr (std::is_same_v<T, double>) {
            threshold_value = v;
        }
    }, condition.threshold);

    double current_numeric = 0.0;
    std::visit([&current_numeric](const auto& v) {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, int64_t>) {
            current_numeric = static_cast<double>(v);
        } else if constexpr (std::is_same_v<T, double>) {
            current_numeric = v;
        }
    }, current_value);

    // Perform comparison
    if (condition.operator_ == ">") {
        return current_numeric > threshold_value;
    } else if (condition.operator_ == ">=") {
        return current_numeric >= threshold_value;
    } else if (condition.operator_ == "<") {
        return current_numeric < threshold_value;
    } else if (condition.operator_ == "<=") {
        return current_numeric <= threshold_value;
    } else if (condition.operator_ == "==") {
        return current_numeric == threshold_value;
    } else if (condition.operator_ == "!=") {
        return current_numeric != threshold_value;
    }

    return false;
}

void EnterpriseMonitorImpl::trigger_alert(const AlertDefinition& alert_definition,
                                         const std::vector<std::string>& triggered_conditions) {
    AlertInstance instance;
    instance.alert_id = alert_definition.alert_id;
    instance.instance_id = generate_id("alert-instance");
    instance.severity = alert_definition.severity;
    instance.state = AlertState::ACTIVE;
    instance.triggered_at = std::chrono::system_clock::now();
    instance.last_updated = instance.triggered_at;
    instance.description = alert_definition.description;
    instance.triggered_conditions = triggered_conditions;
    instance.escalation_level = 0;

    active_alerts_[alert_definition.alert_id] = instance;
    alerts_generated_count_++;

    // Send notifications
    for (const auto& channel_id : alert_definition.notification_channels) {
        std::stringstream message;
        message << "Alert triggered: " << alert_definition.name << "\n";
        message << "Severity: " << severity_to_string(alert_definition.severity) << "\n";
        message << "Description: " << alert_definition.description;

        send_notification(channel_id, message.str(), alert_definition.severity);
    }

    // Record alert metric
    increment_counter("monitoring.alerts_generated");
    record_gauge("monitoring.active_alerts", static_cast<double>(active_alerts_.size()));
}

void EnterpriseMonitorImpl::run_health_checks() {
    std::lock_guard<std::mutex> lock(health_mutex_);

    for (const auto& [check_id, check_definition] : health_checks_) {
        if (!check_definition.enabled) {
            continue;
        }

        auto result = run_health_check(check_definition);
        health_results_[check_id] = result;

        // Record health check metrics
        record_gauge("health_check." + check_id + ".status",
                    result.status == HealthStatus::HEALTHY ? 1.0 :
                    result.status == HealthStatus::DEGRADED ? 0.5 : 0.0);
        record_timer("health_check." + check_id + ".duration", result.duration);
    }
}

HealthCheckResult EnterpriseMonitorImpl::run_health_check(const HealthCheckDefinition& check) {
    HealthCheckResult result;
    result.check_id = check.check_id;
    result.checked_at = std::chrono::system_clock::now();

    auto start_time = std::chrono::steady_clock::now();

    try {
        result.status = check.check_function();
        result.message = "Health check completed successfully";
    } catch (const std::exception& e) {
        result.status = HealthStatus::UNHEALTHY;
        result.message = std::string("Health check failed: ") + e.what();
        result.errors.push_back(e.what());
    }

    auto end_time = std::chrono::steady_clock::now();
    result.duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    return result;
}

void EnterpriseMonitorImpl::process_analytics() {
    generate_analytics_insights();

    // Process user behavior analytics
    {
        std::lock_guard<std::mutex> lock(analytics_mutex_);

        // Calculate user satisfaction trends
        if (!user_analytics_history_.empty()) {
            double total_satisfaction = 0.0;
            int user_count = 0;

            for (const auto& analytics : user_analytics_history_) {
                if (analytics.satisfaction_score > 0.0) {
                    total_satisfaction += analytics.satisfaction_score;
                    user_count++;
                }
            }

            if (user_count > 0) {
                double avg_satisfaction = total_satisfaction / user_count;
                record_gauge("analytics.user_satisfaction_average", avg_satisfaction);
            }
        }

        // Analyze feature usage
        std::map<std::string, int> total_feature_usage;
        for (const auto& analytics : user_analytics_history_) {
            for (const auto& [feature, count] : analytics.feature_usage) {
                total_feature_usage[feature] += count;
            }
        }

        for (const auto& [feature, total_count] : total_feature_usage) {
            record_gauge("analytics.feature_usage." + feature, static_cast<double>(total_count));
        }
    }
}

void EnterpriseMonitorImpl::generate_analytics_insights() {
    // Generate various analytics insights

    // System performance insights
    {
        std::lock_guard<std::mutex> lock(analytics_mutex_);

        if (!system_metrics_history_.empty()) {
            // Calculate trends
            std::vector<double> cpu_values, memory_values, disk_values;

            for (const auto& metrics : system_metrics_history_) {
                cpu_values.push_back(metrics.cpu_usage_percent);
                memory_values.push_back(metrics.memory_usage_percent);
                disk_values.push_back(metrics.disk_usage_percent);
            }

            if (!cpu_values.empty()) {
                double avg_cpu = calculate_average(cpu_values);
                double max_cpu = *std::max_element(cpu_values.begin(), cpu_values.end());
                double cpu_trend = 0.0;

                if (cpu_values.size() > 1) {
                    // Simple trend calculation
                    double recent_avg = calculate_average(std::vector<double>(cpu_values.end() - 10, cpu_values.end()));
                    double older_avg = calculate_average(std::vector<double>(cpu_values.begin(), cpu_values.begin() + 10));
                    cpu_trend = recent_avg - older_avg;
                }

                record_gauge("analytics.system_cpu_trend", cpu_trend);
                record_gauge("analytics.system_cpu_efficiency", std::max(0.0, 100.0 - avg_cpu));
            }
        }
    }

    // Business insights
    {
        std::lock_guard<std::mutex> lock(analytics_mutex_);

        if (!business_metrics_history_.empty()) {
            // Calculate print success rate
            int total_prints = 0, successful_prints = 0;

            for (const auto& metrics : business_metrics_history_) {
                total_prints += metrics.prints_completed + metrics.prints_failed;
                successful_prints += metrics.prints_completed;
            }

            if (total_prints > 0) {
                double success_rate = calculate_percentage(successful_prints, total_prints);
                record_gauge("analytics.print_success_rate", success_rate);
            }

            // Calculate material efficiency
            double total_material_used = 0.0;
            for (const auto& metrics : business_metrics_history_) {
                total_material_used += metrics.material_used_kg;
            }

            if (total_material_used > 0.0) {
                // This would need actual print volume data for accurate efficiency calculation
                record_gauge("analytics.material_efficiency", 85.0); // Placeholder
            }
        }
    }
}

void EnterpriseMonitorImpl::collect_system_metrics() {
    auto metrics = get_current_system_metrics();
    record_system_metrics(metrics);
}

SystemResourceMetrics EnterpriseMonitorImpl::get_current_system_metrics() {
    SystemResourceMetrics metrics;
    metrics.timestamp = std::chrono::system_clock::now();

    // Placeholder implementations - in a real system, these would use platform-specific APIs
    metrics.cpu_usage_percent = 25.0 + (rand() % 20); // Simulated CPU usage
    metrics.memory_usage_percent = 45.0 + (rand() % 15); // Simulated memory usage
    metrics.disk_usage_percent = 60.0 + (rand() % 10); // Simulated disk usage
    metrics.network_io_mbps = 5.0 + (rand() % 10); // Simulated network I/O
    metrics.disk_io_mbps = 2.0 + (rand() % 5); // Simulated disk I/O
    metrics.active_connections = 50 + (rand() % 100); // Simulated connections
    metrics.thread_count = std::thread::hardware_concurrency() + 10; // Simulated thread count
    metrics.process_count = 100 + (rand() % 50); // Simulated process count

    return metrics;
}

void EnterpriseMonitorImpl::send_email_notification(const NotificationChannel& channel,
                                                  const std::string& message,
                                                  AlertSeverity severity) {
    // Implementation would use email library or SMTP to send emails
    // For now, just log the notification attempt
    record_gauge("notifications.email_attempted", 1.0,
                {{"channel_id", channel.channel_id}, {"severity", severity_to_string(severity)}});
}

void EnterpriseMonitorImpl::send_slack_notification(const NotificationChannel& channel,
                                                   const std::string& message,
                                                   AlertSeverity severity) {
    // Implementation would use Slack API to send notifications
    record_gauge("notifications.slack_attempted", 1.0,
                {{"channel_id", channel.channel_id}, {"severity", severity_to_string(severity)}});
}

void EnterpriseMonitorImpl::send_webhook_notification(const NotificationChannel& channel,
                                                     const std::string& message,
                                                     AlertSeverity severity) {
    // Implementation would send HTTP POST to webhook URL
    record_gauge("notifications.webhook_attempted", 1.0,
                {{"channel_id", channel.channel_id}, {"severity", severity_to_string(severity)}});
}

bool EnterpriseMonitorImpl::should_suppress_alert(const std::string& alert_id) const {
    auto it = alert_suppressions_.find(alert_id);
    if (it == alert_suppressions_.end()) {
        return false;
    }

    return std::chrono::system_clock::now() < it->second;
}

void EnterpriseMonitorImpl::update_alert_instance(AlertInstance& instance) {
    instance.last_updated = std::chrono::system_clock::now();

    // Check for escalation
    if (instance.state == AlertState::ACTIVE) {
        auto escalation_duration = instance.last_updated - instance.triggered_at;
        if (std::chrono::duration_cast<std::chrono::minutes>(escalation_duration).count() > 30) {
            instance.escalation_level++;
        }
    }

    // Record alert state metric
    record_gauge("monitoring.alert_instance." + instance.alert_id + ".state",
                instance.state == AlertState::ACTIVE ? 1.0 : 0.0,
                {{"severity", severity_to_string(instance.severity)}});
}

MetricValue EnterpriseMonitorImpl::aggregate_metric_values(const std::vector<MetricDataPoint>& data_points,
                                                          const std::string& aggregation) {
    if (data_points.empty()) {
        return int64_t(0);
    }

    std::vector<double> values;
    for (const auto& data_point : data_points) {
        std::visit([&values](const auto& v) {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, int64_t>) {
                values.push_back(static_cast<double>(v));
            } else if constexpr (std::is_same_v<T, double>) {
                values.push_back(v);
            }
        }, data_point.value);
    }

    if (values.empty()) {
        return int64_t(0);
    }

    if (aggregation == "sum") {
        return std::accumulate(values.begin(), values.end(), 0.0);
    } else if (aggregation == "avg") {
        return calculate_average(values);
    } else if (aggregation == "min") {
        return *std::min_element(values.begin(), values.end());
    } else if (aggregation == "max") {
        return *std::max_element(values.begin(), values.end());
    } else if (aggregation == "count") {
        return static_cast<int64_t>(data_points.size());
    } else if (aggregation == "p95") {
        return calculate_percentile(values, 95.0);
    } else if (aggregation == "p99") {
        return calculate_percentile(values, 99.0);
    }

    return int64_t(0);
}

std::vector<MetricDataPoint> EnterpriseMonitorImpl::filter_data_points(
    const std::vector<MetricDataPoint>& data_points,
    const MetricTags& tags) const {

    if (tags.empty()) {
        return data_points;
    }

    std::vector<MetricDataPoint> filtered;
    for (const auto& data_point : data_points) {
        bool matches = true;
        for (const auto& [key, value] : tags) {
            auto it = data_point.tags.find(key);
            if (it == data_point.tags.end() || it->second != value) {
                matches = false;
                break;
            }
        }
        if (matches) {
            filtered.push_back(data_point);
        }
    }

    return filtered;
}

void EnterpriseMonitorImpl::cleanup_expired_data() {
    auto now = std::chrono::system_clock::now();

    // Clean up alert suppressions
    std::erase_if(alert_suppressions_, [now](const auto& pair) {
        return pair.second < now;
    });

    // Clean up resolved alerts older than 24 hours
    auto cutoff = now - std::chrono::hours(24);
    std::erase_if(active_alerts_, [cutoff](const auto& pair) {
        return pair.second.state == AlertState::RESOLVED && pair.second.last_updated < cutoff;
    });
}

void EnterpriseMonitorImpl::log_performance_metrics() {
    auto now = std::chrono::system_clock::now();
    auto uptime = now - startup_time_;

    record_gauge("monitoring.uptime_seconds",
                static_cast<double>(std::chrono::duration_cast<std::chrono::seconds>(uptime).count()));

    record_gauge("monitoring.defined_metrics_count", static_cast<double>(metric_definitions_.size()));
    record_gauge("monitoring.active_alerts_count", static_cast<double>(active_alerts_.size()));
    record_gauge("monitoring.notification_channels_count", static_cast<double>(notification_channels_.size()));
    record_gauge("monitoring.health_checks_count", static_cast<double>(health_checks_.size()));
}

// Helper functions
std::string EnterpriseMonitorImpl::generate_id(const std::string& prefix) {
    static std::atomic<uint64_t> counter{0};
    uint64_t count = counter++;
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    ss << prefix << "-" << timestamp << "-" << std::hex << count;
    return ss.str();
}

double EnterpriseMonitorImpl::calculate_percentage(double value, double total) {
    if (total == 0.0) return 0.0;
    return (value / total) * 100.0;
}

double EnterpriseMonitorImpl::calculate_average(const std::vector<double>& values) {
    if (values.empty()) return 0.0;
    return std::accumulate(values.begin(), values.end(), 0.0) / values.size();
}

double EnterpriseMonitorImpl::calculate_percentile(const std::vector<double>& values, double percentile) {
    if (values.empty()) return 0.0;

    std::vector<double> sorted_values = values;
    std::sort(sorted_values.begin(), sorted_values.end());

    size_t index = static_cast<size_t>((percentile / 100.0) * (sorted_values.size() - 1));
    return sorted_values[std::min(index, sorted_values.size() - 1)];
}

std::string EnterpriseMonitorImpl::format_duration(std::chrono::milliseconds duration) {
    auto ms = duration.count();
    if (ms < 1000) {
        return std::to_string(ms) + "ms";
    } else if (ms < 60000) {
        return std::to_string(ms / 1000) + "s";
    } else {
        auto minutes = ms / 60000;
        auto seconds = (ms % 60000) / 1000;
        return std::to_string(minutes) + "m " + std::to_string(seconds) + "s";
    }
}

std::string EnterpriseMonitorImpl::format_timestamp(std::chrono::system_clock::time_point timestamp) {
    auto time_t = std::chrono::system_clock::to_time_t(timestamp);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

// Factory function implementation
std::unique_ptr<EnterpriseMonitor> create_enterprise_monitor() {
    return std::make_unique<EnterpriseMonitorImpl>();
}

// Convenience functions
void monitor_performance_operation(const std::string& operation_name,
                                   std::function<void()> operation,
                                   const std::shared_ptr<EnterpriseMonitor>& monitor) {
    auto start_time = std::chrono::steady_clock::now();

    try {
        operation();
        auto end_time = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        monitor->record_timer("operation." + operation_name, duration);
        monitor->increment_counter("operation." + operation_name + ".success");
    } catch (const std::exception& e) {
        auto end_time = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        monitor->record_timer("operation." + operation_name, duration);
        monitor->increment_counter("operation." + operation_name + ".failure");
        monitor->record_gauge("operation." + operation_name + ".errors", 1.0);
        throw;
    }
}

void monitor_system_resources(std::shared_ptr<EnterpriseMonitor> monitor,
                            std::chrono::seconds interval) {
    std::thread([monitor, interval]() {
        while (true) {
            try {
                // This would be implemented with actual system monitoring
                // For now, we'll simulate it
                SystemResourceMetrics metrics;
                metrics.timestamp = std::chrono::system_clock::now();
                metrics.cpu_usage_percent = 25.0 + (rand() % 20);
                metrics.memory_usage_percent = 45.0 + (rand() % 15);
                metrics.disk_usage_percent = 60.0 + (rand() % 10);

                monitor->record_system_metrics(metrics);
            } catch (const std::exception& e) {
                // Log error but continue
            }

            std::this_thread::sleep_for(interval);
        }
    }).detach();
}

void monitor_application_health(std::shared_ptr<EnterpriseMonitor> monitor,
                               std::chrono::seconds interval) {
    std::thread([monitor, interval]() {
        while (true) {
            try {
                // This would check various application health indicators
                // For now, we'll simulate it
                monitor->record_gauge("application.health", 1.0);
            } catch (const std::exception& e) {
                monitor->record_gauge("application.health", 0.0);
            }

            std::this_thread::sleep_for(interval);
        }
    }).detach();
}

void track_user_session(const std::string& user_id, const std::string& session_id,
                       const std::shared_ptr<EnterpriseMonitor>& monitor) {
    UserBehaviorAnalytics analytics;
    analytics.user_id = user_id;
    analytics.session_id = session_id;
    analytics.session_start = std::chrono::system_clock::now();
    analytics.last_activity = analytics.session_start;

    monitor->record_user_behavior(analytics);
}

} // namespace monitoring
} // namespace enterprise
} // namespace turbo_snail