#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <chrono>
#include <functional>
#include <variant>

namespace TurboSnail::Infrastructure {

/**
 * @enum MetricType
 * @brief Types of metrics to monitor
 */
enum class MetricType {
    COUNTER,
    GAUGE,
    HISTOGRAM,
    SUMMARY,
    CUSTOM
};

/**
 * @enum AlertSeverity
 * @brief Alert severity levels
 */
enum class AlertSeverity {
    INFO,
    WARNING,
    ERROR,
    CRITICAL,
    FATAL
};

/**
 * @enum HealthStatus
 * @brief System health status
 */
enum class HealthStatus {
    HEALTHY,
    DEGRADED,
    UNHEALTHY,
    UNKNOWN
};

/**
 * @struct Metric
 * @brief Monitoring metric definition
 */
struct Metric {
    std::string name;
    std::string description;
    MetricType type;
    double value;
    std::map<std::string, std::string> labels;
    std::chrono::system_clock::time_point timestamp;
    std::string unit;
};

/**
 * @struct AlertRule
 * @brief Alert rule configuration
 */
struct AlertRule {
    std::string name;
    std::string metric_name;
    std::string condition;  // e.g., "value > threshold"
    double threshold;
    AlertSeverity severity;
    int duration_seconds = 60;
    std::vector<std::string> notification_channels;
    std::string message_template;
    bool enabled = true;
    std::map<std::string, std::string> additional_conditions;
};

/**
 * @struct Dashboard
 * @brief Monitoring dashboard configuration
 */
struct Dashboard {
    std::string name;
    std::string description;
    std::vector<std::string> metric_names;
    std::string refresh_interval = "30s";
    std::vector<std::string> panels;
    std::map<std::string, std::string> layout;
    std::vector<std::string> tags;
};

/**
 * @struct LogEntry
 * @brief Structured log entry
 */
struct LogEntry {
    std::chrono::system_clock::time_point timestamp;
    std::string level;
    std::string message;
    std::string component;
    std::string function;
    int line = 0;
    std::map<std::string, std::variant<std::string, int, double>> fields;
    std::string trace_id;
    std::string span_id;
};

/**
 * @struct HealthCheck
 * @brief Health check configuration
 */
struct HealthCheck {
    std::string name;
    std::string endpoint;
    int timeout_seconds = 5;
    int interval_seconds = 60;
    std::map<std::string, std::string> headers;
    std::string expected_response;
    std::vector<int> expected_status_codes = {200};
    bool enabled = true;
};

/**
 * @struct MonitoringConfig
 * @brief Complete monitoring configuration
 */
struct MonitoringConfig {
    std::string system_name = "TurboSnail";
    std::string environment = "production";
    std::string version = "1.0.0";
    std::string data_retention_days = "90";
    std::vector<Metric> metrics;
    std::vector<AlertRule> alert_rules;
    std::vector<Dashboard> dashboards;
    std::vector<HealthCheck> health_checks;
    std::map<std::string, std::string> exporters;
    std::map<std::string, std::string> notification_channels;
    bool distributed_tracing = true;
    bool performance_profiling = true;
    bool error_tracking = true;
};

/**
 * @class MonitoringSystem
 * @brief Production monitoring and alerting system
 */
class MonitoringSystem {
public:
    /**
     * @brief Constructor for monitoring system
     * @param config Monitoring configuration
     */
    explicit MonitoringSystem(const MonitoringConfig& config = MonitoringConfig{});

    /**
     * @brief Destructor
     */
    virtual ~MonitoringSystem() = default;

    /**
     * @brief Start monitoring system
     * @return Start success status
     */
    virtual bool start();

    /**
     * @brief Stop monitoring system
     * @return Stop success status
     */
    virtual bool stop();

    /**
     * @brief Record metric value
     * @param metric Metric to record
     */
    virtual void recordMetric(const Metric& metric);

    /**
     * @brief Increment counter metric
     * @param name Metric name
     * @param value Increment value (default: 1)
     * @param labels Metric labels
     */
    virtual void incrementCounter(
        const std::string& name,
        double value = 1.0,
        const std::map<std::string, std::string>& labels = {}
    );

    /**
     * @brief Set gauge metric value
     * @param name Metric name
     * @param value Gauge value
     * @param labels Metric labels
     */
    virtual void setGauge(
        const std::string& name,
        double value,
        const std::map<std::string, std::string>& labels = {}
    );

    /**
     * @brief Record histogram observation
     * @param name Metric name
     * @param value Observation value
     * @param labels Metric labels
     */
    virtual void recordHistogram(
        const std::string& name,
        double value,
        const std::map<std::string, std::string>& labels = {}
    );

    /**
     * @brief Log structured entry
     * @param entry Log entry
     */
    virtual void log(const LogEntry& entry);

    /**
     * @brief Log message with level
     * @param level Log level
     * @param message Log message
     * @param component Component name
     * @param fields Additional fields
     */
    virtual void log(
        const std::string& level,
        const std::string& message,
        const std::string& component = "",
        const std::map<std::string, std::variant<std::string, int, double>>& fields = {}
    );

    /**
     * @brief Add alert rule
     * @param rule Alert rule configuration
     */
    virtual void addAlertRule(const AlertRule& rule);

    /**
     * @brief Remove alert rule
     * @param rule_name Alert rule name
     */
    virtual void removeAlertRule(const std::string& rule_name);

    /**
     * @brief Get active alerts
     * @return List of active alerts
     */
    virtual std::vector<std::map<std::string, std::variant<std::string, int, bool>>> getActiveAlerts();

    /**
     * @brief Get system health status
     * @return Health status of all components
     */
    virtual std::map<std::string, HealthStatus> getSystemHealth();

    /**
     * @brief Get metrics data
     * @param metric_name Metric name (empty for all)
     * @param start_time Start time
     * @param end_time End time
     * @return Metrics data
     */
    virtual std::vector<Metric> getMetrics(
        const std::string& metric_name = "",
        const std::chrono::system_clock::time_point& start_time = {},
        const std::chrono::system_clock::time_point& end_time = {}
    );

    /**
     * @brief Query logs
     * @param query Log query
     * @param start_time Start time
     * @param end_time End time
     * @param limit Result limit
     * @return Log entries
     */
    virtual std::vector<LogEntry> queryLogs(
        const std::string& query = "",
        const std::chrono::system_clock::time_point& start_time = {},
        const std::chrono::system_clock::time_point& end_time = {},
        int limit = 100
    );

    /**
     * @brief Export metrics to Prometheus format
     * @return Prometheus formatted metrics
     */
    virtual std::string exportPrometheusMetrics();

    /**
     * @brief Export metrics to JSON format
     * @return JSON formatted metrics
     */
    virtual std::string exportJsonMetrics();

    /**
     * @brief Generate monitoring dashboard
     * @param dashboard_config Dashboard configuration
     * @return Dashboard HTML/JSON
     */
    virtual std::string generateDashboard(const Dashboard& dashboard_config);

    /**
     * @brief Perform health check
     * @param health_check Health check configuration
     * @return Health check result
     */
    virtual std::map<std::string, std::variant<std::string, int, bool>> performHealthCheck(
        const HealthCheck& health_check
    );

    /**
     * @brief Get performance metrics
     * @return Performance metrics summary
     */
    virtual std::map<std::string, double> getPerformanceMetrics();

    /**
     * @brief Set alert callback
     * @param callback Alert notification function
     */
    void setAlertCallback(std::function<void(const std::string&, AlertSeverity)> callback);

    /**
     * @brief Set log callback
     * @param callback Log function
     */
    void setLogCallback(std::function<void(const LogEntry&)> callback);

protected:
    MonitoringConfig config_;
    std::function<void(const std::string&, AlertSeverity)> alert_callback_;
    std::function<void(const LogEntry&)> log_callback_;
    std::map<std::string, Metric> metrics_;
    std::vector<AlertRule> alert_rules_;
    std::vector<LogEntry> logs_;
    std::map<std::string, HealthStatus> health_status_;

    /**
     * @brief Initialize monitoring system
     */
    virtual void initialize();

    /**
     * @brief Setup metric exporters
     */
    virtual void setupExporters();

    /**
     * @brief Setup notification channels
     */
    virtual void setupNotificationChannels();

    /**
     * @brief Setup health checks
     */
    virtual void setupHealthChecks();

    /**
     * @brief Evaluate alert rules
     */
    virtual void evaluateAlertRules();

    /**
     * @brief Send alert notification
     * @param rule Alert rule
     * @param metric Triggering metric
     */
    virtual void sendAlert(const AlertRule& rule, const Metric& metric);

    /**
     * @brief Collect system metrics
     */
    virtual void collectSystemMetrics();

    /**
     * @brief Collect application metrics
     */
    virtual void collectApplicationMetrics();

    /**
     * @brief Cleanup old data
     */
    virtual void cleanupOldData();

    /**
     * @brief Store metric data
     * @param metric Metric to store
     */
    virtual void storeMetric(const Metric& metric);

    /**
     * @brief Store log data
     * @param entry Log entry to store
     */
    virtual void storeLog(const LogEntry& entry);

private:
    bool running_ = false;
    std::vector<std::string> active_alerts_;
    std::map<std::string, std::chrono::system_clock::time_point> last_evaluation_;

    /**
     * @brief Start background monitoring thread
     */
    void startMonitoringThread();

    /**
     * @brief Stop background monitoring thread
     */
    void stopMonitoringThread();

    /**
     * @brief Background monitoring loop
     */
    void monitoringLoop();

    /**
     * @brief Evaluate single alert rule
     * @param rule Alert rule to evaluate
     * @return Alert should fire
     */
    bool evaluateAlertRule(const AlertRule& rule);

    /**
     * @brief Get metric value
     * @param name Metric name
     * @param labels Metric labels
     * @return Metric value
     */
    double getMetricValue(
        const std::string& name,
        const std::map<std::string, std::string>& labels = {}
    );

    /**
     * @brief Filter logs by query
     * @param logs List of logs
     * @param query Query string
     * @return Filtered logs
     */
    std::vector<LogEntry> filterLogs(
        const std::vector<LogEntry>& logs,
        const std::string& query
    );

    /**
     * @brief Generate Prometheus metric line
     * @param metric Metric to format
     * @return Prometheus formatted line
     */
    std::string formatPrometheusMetric(const Metric& metric);

    /**
     * @brief Send notification to channel
     * @param channel Channel identifier
     * @param message Notification message
     * @param severity Alert severity
     */
    void sendNotification(
        const std::string& channel,
        const std::string& message,
        AlertSeverity severity
    );
};

} // namespace TurboSnail::Infrastructure