/**
 * @file production_monitoring_system.hpp
 * @brief Production-grade monitoring and alerting system for TurboSnail deployment
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <unordered_map>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <functional>
#include <variant>
#include <queue>
#include <fstream>
#include <filesystem>

#include "../../engine/monitoring/real_time_monitor.hpp"
#include "../../enterprise/monitoring/enterprise_monitor.hpp"
#include "../../output/monitoring/health_monitoring.hpp"
#include "../deployment/production_deployment_manager.hpp"

namespace turbo_snail {
namespace deployment {
namespace monitoring {

/**
 * @brief Production environment types
 */
enum class ProductionEnvironment {
    DEVELOPMENT,
    STAGING,
    PRODUCTION,
    DISASTER_RECOVERY
};

/**
 * @brief Monitoring severity levels
 */
enum class MonitoringSeverity {
    LOW,
    MEDIUM,
    HIGH,
    CRITICAL,
    EMERGENCY
};

/**
 * @brief Alert types for production monitoring
 */
enum class ProductionAlertType {
    SYSTEM_HEALTH,
    PERFORMANCE_DEGRADATION,
    SECURITY_INCIDENT,
    DEPLOYMENT_FAILURE,
    AVAILABILITY_ISSUE,
    RESOURCE_EXHAUSTION,
    DATA_INTEGRITY,
    BACKUP_FAILURE,
    NETWORK_CONNECTIVITY,
    EXTERNAL_SERVICE
};

/**
 * @brief Production monitoring configuration
 */
struct ProductionMonitoringConfig {
    // Environment settings
    ProductionEnvironment environment = ProductionEnvironment::PRODUCTION;
    std::string environment_name = "production";
    std::string deployment_id;

    // Monitoring intervals
    std::chrono::seconds health_check_interval{30};
    std::chrono::seconds metrics_collection_interval{10};
    std::chrono::seconds alert_check_interval{15};
    std::chrono::seconds report_generation_interval{300}; // 5 minutes

    // Alert thresholds
    double cpu_threshold_percent{80.0};
    double memory_threshold_percent{85.0};
    double disk_threshold_percent{90.0};
    double response_time_threshold_ms{5000.0};
    double error_rate_threshold_percent{1.0};
    double availability_threshold_percent{99.9};

    // Notification settings
    bool enable_email_notifications{true};
    bool enable_slack_notifications{true};
    bool enable_pagerduty_notifications{true};
    bool enable_webhook_notifications{false};

    std::vector<std::string> admin_emails;
    std::string slack_webhook_url;
    std::string pagerduty_service_key;
    std::string webhook_url;

    // Data retention
    std::chrono::hours metrics_retention{168}; // 7 days
    std::chrono::days alert_retention{30};
    std::chrono::days report_retention{90};

    // Storage settings
    std::string metrics_storage_path = "./data/monitoring/metrics";
    std::string alerts_storage_path = "./data/monitoring/alerts";
    std::string reports_storage_path = "./data/monitoring/reports";

    // Integration settings
    bool enable_external_integrations{true};
    std::string prometheus_endpoint;
    std::string grafana_dashboard_url;
    std::string datadog_api_key;
    std::string new_relic_api_key;
};

/**
 * @brief Production alert notification
 */
struct ProductionAlert {
    std::string alert_id;
    std::string deployment_id;
    ProductionAlertType alert_type;
    MonitoringSeverity severity;
    std::string title;
    std::string description;
    std::string component;
    std::map<std::string, std::string> context;
    std::chrono::system_clock::time_point timestamp;
    std::chrono::system_clock::time_point first_detected;
    int occurrence_count{1};
    bool acknowledged{false};
    bool resolved{false};
    std::string acknowledged_by;
    std::string resolved_by;
    std::string resolution_notes;

    // Auto-resolution settings
    bool auto_resolvable{false};
    std::function<bool()> auto_resolve_function;
    std::chrono::system_clock::time_point auto_resolve_deadline;

    // Escalation settings
    int escalation_level{0};
    std::chrono::minutes escalation_delay{30};
    std::vector<std::string> escalation_chain;
};

/**
 * @brief Production health metrics
 */
struct ProductionHealthMetrics {
    // System metrics
    double cpu_usage_percent{0.0};
    double memory_usage_percent{0.0};
    double disk_usage_percent{0.0};
    double network_io_mbps{0.0};
    double disk_io_mbps{0.0};

    // Application metrics
    double active_users{0.0};
    double requests_per_second{0.0};
    double average_response_time_ms{0.0};
    double error_rate_percent{0.0};
    double uptime_percent{100.0};

    // Business metrics
    double successful_deploys{0.0};
    double failed_deploys{0.0};
    double avg_deploy_time_minutes{0.0};
    double active_sessions{0.0};

    // Quality metrics
    double mean_time_to_recovery_minutes{0.0};
    double error_budget_remaining_percent{100.0};
    double satisfaction_score{100.0};

    std::chrono::system_clock::time_point timestamp;

    ProductionHealthMetrics() = default;
};

/**
 * @brief Production deployment status
 */
struct ProductionDeploymentStatus {
    std::string deployment_id;
    std::string version;
    ProductionEnvironment environment;
    std::string status; // "deploying", "deployed", "failed", "rollback", "maintenance"
    std::chrono::system_clock::time_point deployment_time;
    std::chrono::system_clock::time_point last_health_check;
    ProductionHealthMetrics current_metrics;
    std::vector<ProductionAlert> active_alerts;
    bool is_healthy{true};
    double health_score{100.0};
    std::string last_error_message;

    ProductionDeploymentStatus() : environment(ProductionEnvironment::PRODUCTION),
                                  status("deployed"),
                                  deployment_time(std::chrono::system_clock::now()),
                                  last_health_check(std::chrono::system_clock::now()) {}
};

/**
 * @brief Production monitoring report
 */
struct ProductionMonitoringReport {
    std::string report_id;
    std::string deployment_id;
    std::chrono::system_clock::time_point report_period_start;
    std::chrono::system_clock::time_point report_period_end;
    ProductionHealthMetrics metrics_summary;
    std::vector<ProductionAlert> alerts_summary;
    std::map<std::string, double> performance_metrics;
    std::map<std::string, std::string> recommendations;
    double overall_health_score{100.0};
    std::string executive_summary;
    std::map<std::string, std::string> technical_details;

    ProductionMonitoringReport() {
        auto now = std::chrono::system_clock::now();
        report_period_end = now;
        report_period_start = now - std::chrono::hours(24);
    }
};

/**
 * @brief Production monitoring and alerting system
 *
 * This class provides comprehensive monitoring and alerting for production deployments,
 * including health checks, performance monitoring, alert management, and reporting.
 */
class ProductionMonitoringSystem {
public:
    ProductionMonitoringSystem(const ProductionMonitoringConfig& config = ProductionMonitoringConfig());
    ~ProductionMonitoringSystem();

    // System initialization
    bool initialize();
    bool shutdown();
    bool is_initialized() const;

    // Deployment monitoring
    bool monitor_deployment(const std::string& deployment_id, ProductionEnvironment environment);
    bool stop_monitoring_deployment(const std::string& deployment_id);
    ProductionDeploymentStatus get_deployment_status(const std::string& deployment_id) const;
    std::vector<std::string> get_monitored_deployments() const;

    // Health monitoring
    void record_health_metrics(const std::string& deployment_id, const ProductionHealthMetrics& metrics);
    ProductionHealthMetrics get_current_metrics(const std::string& deployment_id) const;
    bool perform_health_check(const std::string& deployment_id);
    std::map<std::string, bool> perform_all_health_checks();

    // Alert management
    std::string create_alert(const std::string& deployment_id,
                           ProductionAlertType alert_type,
                           MonitoringSeverity severity,
                           const std::string& title,
                           const std::string& description,
                           const std::map<std::string, std::string>& context = {});

    bool acknowledge_alert(const std::string& alert_id, const std::string& acknowledged_by);
    bool resolve_alert(const std::string& alert_id, const std::string& resolved_by, const std::string& notes);
    bool escalate_alert(const std::string& alert_id);

    std::vector<ProductionAlert> get_alerts(const std::string& deployment_id = "") const;
    std::vector<ProductionAlert> get_alerts_by_type(ProductionAlertType alert_type) const;
    std::vector<ProductionAlert> get_alerts_by_severity(MonitoringSeverity severity) const;

    // Reporting and analytics
    ProductionMonitoringReport generate_daily_report(const std::string& deployment_id = "");
    ProductionMonitoringReport generate_weekly_report(const std::string& deployment_id = "");
    ProductionMonitoringReport generate_custom_report(const std::string& deployment_id,
                                                   const std::chrono::system_clock::time_point& start_time,
                                                   const std::chrono::system_clock::time_point& end_time);

    std::vector<std::string> get_recommendations(const std::string& deployment_id) const;
    std::map<std::string, double> calculate_sla_compliance(const std::string& deployment_id) const;

    // Configuration management
    void update_configuration(const ProductionMonitoringConfig& config);
    ProductionMonitoringConfig get_configuration() const;

    // Callbacks and notifications
    void set_alert_callback(std::function<void(const ProductionAlert&)> callback);
    void set_health_callback(std::function<void(const ProductionDeploymentStatus&)> callback);
    void set_report_callback(std::function<void(const ProductionMonitoringReport&)> callback);

    // Integration with external systems
    bool integrate_with_prometheus(const std::string& endpoint_url);
    bool integrate_with_grafana(const std::string& dashboard_url);
    bool integrate_with_datadog(const std::string& api_key);
    bool integrate_with_new_relic(const std::string& api_key);

    // Data export and import
    bool export_metrics(const std::string& deployment_id, const std::string& output_path, const std::string& format = "json");
    bool import_metrics(const std::string& deployment_id, const std::string& input_path, const std::string& format = "json");
    bool export_alerts(const std::string& output_path, const std::string& format = "json");
    bool import_alerts(const std::string& input_path, const std::string& format = "json");

    // Maintenance and cleanup
    bool cleanup_old_data();
    bool compact_metrics_storage();
    bool reset_alert_statistics();

    // Dashboard and visualization
    std::string generate_dashboard_html(const std::string& deployment_id = "") const;
    std::map<std::string, std::vector<double>> get_metrics_history(const std::string& deployment_id,
                                                                 const std::string& metric_name,
                                                                 const std::chrono::system_clock::time_point& start_time,
                                                                 const std::chrono::system_clock::time_point& end_time) const;

private:
    ProductionMonitoringConfig config_;
    mutable std::mutex config_mutex_;
    mutable std::mutex deployments_mutex_;
    mutable std::mutex alerts_mutex_;
    mutable std::mutex metrics_mutex_;

    std::atomic<bool> initialized_{false};
    std::atomic<bool> running_{false};

    // Deployment tracking
    std::unordered_map<std::string, ProductionDeploymentStatus> deployments_;

    // Alert management
    std::unordered_map<std::string, ProductionAlert> alerts_;
    std::vector<ProductionAlert> alert_history_;
    std::atomic<size_t> alert_counter_{0};

    // Metrics storage
    std::unordered_map<std::string, std::vector<ProductionHealthMetrics>> metrics_history_;

    // Background threads
    std::thread health_check_thread_;
    std::thread alert_processing_thread_;
    std::thread report_generation_thread_;
    std::thread cleanup_thread_;

    // Callbacks
    std::function<void(const ProductionAlert&)> alert_callback_;
    std::function<void(const ProductionDeploymentStatus&)> health_callback_;
    std::function<void(const ProductionMonitoringReport&)> report_callback_;

    // Worker methods
    void health_check_worker();
    void alert_processing_worker();
    void report_generation_worker();
    void cleanup_worker();

    // Alert processing
    void process_alerts();
    void check_thresholds(const std::string& deployment_id, const ProductionHealthMetrics& metrics);
    void auto_resolve_alerts();
    void escalate_alerts();

    // Health assessment
    bool assess_deployment_health(const std::string& deployment_id);
    double calculate_health_score(const ProductionHealthMetrics& metrics) const;
    std::vector<std::string> generate_health_recommendations(const ProductionDeploymentStatus& status) const;

    // Notification methods
    void send_email_notification(const ProductionAlert& alert);
    void send_slack_notification(const ProductionAlert& alert);
    void send_pagerduty_notification(const ProductionAlert& alert);
    void send_webhook_notification(const ProductionAlert& alert);

    // External integrations
    void push_to_prometheus(const std::string& deployment_id, const ProductionHealthMetrics& metrics);
    void update_grafana_dashboard(const std::string& deployment_id);
    void send_to_datadog(const std::string& deployment_id, const ProductionHealthMetrics& metrics);
    void send_to_new_relic(const std::string& deployment_id, const ProductionHealthMetrics& metrics);

    // Data management
    void save_metrics_to_disk(const std::string& deployment_id);
    void load_metrics_from_disk(const std::string& deployment_id);
    void save_alerts_to_disk();
    void load_alerts_from_disk();

    // Utility methods
    std::string generate_alert_id() const;
    std::string generate_report_id() const;
    std::string severity_to_string(MonitoringSeverity severity) const;
    std::string alert_type_to_string(ProductionAlertType type) const;
    std::string environment_to_string(ProductionEnvironment env) const;

    MonitoringSeverity calculate_alert_severity(ProductionAlertType type, double metric_value, double threshold) const;
    bool should_suppress_alert(const ProductionAlert& alert) const;
    std::chrono::system_clock::time_point calculate_next_escalation_time(const ProductionAlert& alert) const;

    // Filesystem operations
    bool ensure_directories_exist();
    std::filesystem::path get_deployment_metrics_path(const std::string& deployment_id) const;
    std::filesystem::path get_deployment_reports_path(const std::string& deployment_id) const;

    // Validation
    bool validate_metrics(const ProductionHealthMetrics& metrics) const;
    bool validate_config(const ProductionMonitoringConfig& config) const;
};

// Factory function
std::unique_ptr<ProductionMonitoringSystem> create_production_monitoring_system(
    const ProductionMonitoringConfig& config = ProductionMonitoringConfig());

// Convenience functions for common monitoring scenarios
void monitor_production_deployment(const std::string& deployment_id,
                                  std::shared_ptr<ProductionMonitoringSystem> monitor);

void alert_on_performance_degradation(const std::string& deployment_id,
                                     double response_time_ms,
                                     std::shared_ptr<ProductionMonitoringSystem> monitor);

void alert_on_high_error_rate(const std::string& deployment_id,
                             double error_rate_percent,
                             std::shared_ptr<ProductionMonitoringSystem> monitor);

void track_deployment_health(const std::string& deployment_id,
                            const ProductionHealthMetrics& metrics,
                            std::shared_ptr<ProductionMonitoringSystem> monitor);

// Monitoring macros for production code
#define TURBOSNAIL_PRODUCTION_MONITOR_HEALTH(monitor, deployment_id, metrics) \
    track_deployment_health(deployment_id, metrics, monitor)

#define TURBOSNAIL_PRODUCTION_ALERT(monitor, deployment_id, type, severity, title, desc) \
    monitor->create_alert(deployment_id, type, severity, title, desc)

#define TURBOSNAIL_PRODUCTION_METRIC(monitor, deployment_id, name, value) \
    { \
        ProductionHealthMetrics metrics; \
        metrics.name = value; \
        metrics.timestamp = std::chrono::system_clock::now(); \
        monitor->record_health_metrics(deployment_id, metrics); \
    }

} // namespace monitoring
} // namespace deployment
} // namespace turbo_snail