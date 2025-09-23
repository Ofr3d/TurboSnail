#pragma once

#include "enterprise_core.hpp"
#include "logging/enterprise_logger.hpp"
#include "monitoring/enterprise_monitor.hpp"
#include "admin/enterprise_dashboard.hpp"
#include "compliance/compliance_framework.hpp"
#include "security/security_manager.hpp"
#include "deployment/deployment_manager.hpp"
#include "user_management.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>
#include <json/json.h>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace turbo_snail {
namespace enterprise {

// Enterprise system status
enum class SystemStatus {
    HEALTHY,
    DEGRADED,
    UNHEALTHY,
    MAINTENANCE,
    INITIALIZING,
    SHUTTING_DOWN
};

// Feature flags
enum class FeatureFlag {
    ENTERPRISE_LOGGING,
    MONITORING_ANALYTICS,
    MANAGEMENT_DASHBOARD,
    SECURITY_COMPLIANCE,
    DEPLOYMENT_AUTOMATION,
    USER_MANAGEMENT,
    BUSINESS_INTELLIGENCE,
    DISASTER_RECOVERY,
    MULTI_CLOUD_SUPPORT,
    ADVANCED_ANALYTICS
};

// System health metrics
struct SystemHealthMetrics {
    double cpu_usage_percent;
    double memory_usage_percent;
    double disk_usage_percent;
    double network_throughput_mbps;
    int active_connections;
    int active_users;
    int total_requests;
    double error_rate_percent;
    double response_time_ms;
    int database_connections;
    int cache_hit_rate_percent;
    SystemStatus overall_status;
    std::chrono::system_clock::time_point last_updated;

    SystemHealthMetrics() : cpu_usage_percent(0.0), memory_usage_percent(0.0),
                           disk_usage_percent(0.0), network_throughput_mbps(0.0),
                           active_connections(0), active_users(0), total_requests(0),
                           error_rate_percent(0.0), response_time_ms(0.0),
                           database_connections(0), cache_hit_rate_percent(0.0),
                           overall_status(SystemStatus::HEALTHY) {}
};

// Business metrics
struct BusinessMetrics {
    int total_users;
    int active_users_today;
    int new_users_today;
    int sessions_today;
    double revenue_today;
    double revenue_this_month;
    int transactions_today;
    double average_transaction_value;
    int prints_completed_today;
    double material_used_kg_today;
    double system_uptime_percent;
    std::chrono::system_clock::time_point last_updated;

    BusinessMetrics() : total_users(0), active_users_today(0), new_users_today(0),
                       sessions_today(0), revenue_today(0.0), revenue_this_month(0.0),
                       transactions_today(0), average_transaction_value(0.0),
                       prints_completed_today(0), material_used_kg_today(0.0),
                       system_uptime_percent(100.0) {}
};

// System configuration
struct SystemConfiguration {
    std::string system_id;
    std::string system_name;
    std::string environment;
    std::string version;
    std::string build_number;
    std::string deployment_id;
    std::string data_center;
    std::string region;
    std::vector<std::string> enabled_features;
    std::map<std::string, std::string> settings;
    std::map<std::string, bool> feature_flags;
    std::chrono::system_clock::time_point configured_at;
    std::chrono::system_clock::time_point last_updated;

    SystemConfiguration() {
        configured_at = std::chrono::system_clock::now();
        last_updated = std::chrono::system_clock::now();
    }
};

// Alert notification
struct AlertNotification {
    std::string notification_id;
    std::string title;
    std::string message;
    monitoring::AlertSeverity severity;
    std::string source_system;
    std::vector<std::string> recipients;
    std::map<std::string, std::string> metadata;
    std::chrono::system_clock::time_point created_at;
    bool acknowledged;
    std::string acknowledged_by;
    std::chrono::system_clock::time_point acknowledged_at;

    AlertNotification() : severity(monitoring::AlertSeverity::INFO), acknowledged(false) {}
};

// Enterprise Manager - Central orchestration system
class EnterpriseManager {
public:
    virtual ~EnterpriseManager() = default;

    // System lifecycle
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;
    virtual bool is_initialized() const = 0;
    virtual void restart_system() = 0;

    // Health monitoring
    virtual SystemHealthMetrics get_system_health() const = 0;
    virtual SystemStatus get_system_status() const = 0;
    virtual void perform_health_check() = 0;
    virtual void register_health_callback(std::function<void(SystemHealthMetrics)> callback) = 0;

    // Business metrics
    virtual BusinessMetrics get_business_metrics() const = 0;
    virtual void record_business_event(const std::string& event_type, const Json::Value& event_data) = 0;
    virtual std::map<std::string, double> get_key_performance_indicators() const = 0;

    // Configuration management
    virtual void update_system_config(const SystemConfiguration& config) = 0;
    virtual SystemConfiguration get_system_config() const = 0;
    virtual void set_feature_flag(FeatureFlag flag, bool enabled) = 0;
    virtual bool is_feature_enabled(FeatureFlag flag) const = 0;
    virtual std::map<FeatureFlag, bool> get_all_feature_flags() const = 0;

    // Alert management
    virtual void send_alert(const AlertNotification& alert) = 0;
    virtual void acknowledge_alert(const std::string& notification_id, const std::string& acknowledged_by) = 0;
    virtual std::vector<AlertNotification> get_active_alerts() const = 0;
    virtual void set_alert_thresholds(const std::map<std::string, double>& thresholds) = 0;

    // System administration
    virtual void start_maintenance_mode(const std::string& reason) = 0;
    virtual void end_maintenance_mode() = 0;
    virtual void enable_maintenance_mode(bool enabled) = 0;
    virtual bool is_maintenance_mode() const = 0;

    // Data management
    virtual void create_data_backup(const std::string& backup_name) = 0;
    virtual void restore_data_backup(const std::string& backup_name) = 0;
    virtual std::vector<std::string> get_available_backups() const = 0;
    virtual void cleanup_old_backups(int retention_days) = 0;

    // Performance optimization
    virtual void optimize_system_performance() = 0;
    virtual void clear_system_cache() = 0;
    virtual void garbage_collect_resources() = 0;
    virtual std::map<std::string, std::string> get_performance_recommendations() const = 0;

    // Security and compliance
    virtual void perform_security_audit() = 0;
    virtual void run_compliance_check() = 0;
    virtual std::map<std::string, bool> get_security_status() const = 0;
    virtual std::map<std::string, bool> get_compliance_status() const = 0;

    // Integration with subsystems
    virtual std::shared_ptr<logging::EnterpriseLogger> get_logger() const = 0;
    virtual std::shared_ptr<monitoring::EnterpriseMonitor> get_monitor() const = 0;
    virtual std::shared_ptr<admin::EnterpriseDashboard> get_dashboard() const = 0;
    virtual std::shared_ptr<compliance::ComplianceFramework> get_compliance() const = 0;
    virtual std::shared_ptr<security::SecurityManager> get_security() const = 0;
    virtual std::shared_ptr<deployment::DeploymentManager> get_deployment() const = 0;
    virtual std::shared_ptr<UserManager> get_user_manager() const = 0;

    // System information
    virtual std::string get_system_info() const = 0;
    virtual std::string get_version_info() const = 0;
    virtual std::map<std::string, std::string> get_environment_info() const = 0;
    virtual Json::Value get_system_statistics() const = 0;

    // Diagnostics and troubleshooting
    virtual void run_diagnostics() = 0;
    virtual std::string generate_diagnostics_report(const std::string& format) = 0;
    virtual std::vector<std::string> get_system_warnings() const = 0;
    virtual std::vector<std::string> get_system_errors() const = 0;

    // System events and logging
    virtual void log_system_event(const std::string& event_type, const Json::Value& event_data) = 0;
    virtual std::vector<Json::Value> get_system_events(const std::chrono::system_clock::time_point& start_time,
                                                       const std::chrono::system_clock::time_point& end_time) const = 0;
    virtual void enable_event_logging(bool enabled) = 0;

    // Resource management
    virtual void monitor_resource_usage() = 0;
    virtual void set_resource_limits(const std::map<std::string, uint64_t>& limits) = 0;
    virtual std::map<std::string, uint64_t> get_resource_usage() const = 0;
    virtual void optimize_resource_usage() = 0;

    // Disaster recovery
    virtual void test_disaster_recovery() = 0;
    virtual void enable_failover(const std::string& failover_target) = 0;
    virtual void disable_failover() = 0;
    virtual bool is_failover_active() const = 0;

    // Multi-tenant support
    virtual void create_tenant(const std::string& tenant_id, const Json::Value& tenant_config) = 0;
    virtual void update_tenant(const std::string& tenant_id, const Json::Value& tenant_config) = 0;
    virtual void delete_tenant(const std::string& tenant_id) = 0;
    virtual std::vector<std::string> get_tenants() const = 0;

    // API and external integration
    virtual void register_webhook(const std::string& event_type, const std::string& webhook_url) = 0;
    virtual void unregister_webhook(const std::string& event_type) = 0;
    virtual void trigger_webhook(const std::string& event_type, const Json::Value& payload) = 0;
    virtual std::map<std::string, std::vector<std::string>> get_registered_webhooks() const = 0;

    // System scheduling and automation
    virtual void schedule_task(const std::string& task_name, const std::chrono::system_clock::time_point& schedule_time,
                             std::function<void()> task_func) = 0;
    virtual void cancel_scheduled_task(const std::string& task_name) = 0;
    virtual std::vector<std::string> get_scheduled_tasks() const = 0;
    virtual void enable_automation(const std::string& automation_name, const Json::Value& config) = 0;
    virtual void disable_automation(const std::string& automation_name) = 0;

    // System analytics and insights
    virtual Json::Value get_system_analytics(const std::chrono::system_clock::time_point& start_time,
                                           const std::chrono::system_clock::time_point& end_time) const = 0;
    virtual std::vector<std::string> get_system_insights() const = 0;
    virtual std::map<std::string, double> get_trends() const = 0;

    // Configuration export/import
    virtual void export_configuration(const std::string& format, const std::string& output_path) = 0;
    virtual void import_configuration(const std::string& format, const std::string& input_path) = 0;
    virtual void validate_configuration() = 0;

    // System notifications
    virtual void send_system_notification(const std::string& message, monitoring::AlertSeverity severity) = 0;
    virtual void subscribe_to_notifications(const std::string& subscriber_id,
                                         std::function<void(const AlertNotification&)> callback) = 0;
    virtual void unsubscribe_from_notifications(const std::string& subscriber_id) = 0;

    // Debugging and development
    virtual void enable_debug_mode(bool enabled) = 0;
    virtual bool is_debug_mode() const = 0;
    virtual void set_log_level(logging::LogLevel level) = 0;
    virtual logging::LogLevel get_log_level() const = 0;
};

// Factory function
std::unique_ptr<EnterpriseManager> create_enterprise_manager();

} // namespace enterprise
} // namespace turbo_snail