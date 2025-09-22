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

// Administration modules
enum class AdminModule {
    USER_MANAGEMENT,
    SECURITY_MANAGEMENT,
    COMPLIANCE_MANAGEMENT,
    INTEGRATION_MANAGEMENT,
    ANALYTICS_MANAGEMENT,
    SYSTEM_MONITORING,
    LICENSE_MANAGEMENT,
    BACKUP_MANAGEMENT,
    AUDIT_MANAGEMENT,
    NOTIFICATION_MANAGEMENT,
    WORKFLOW_MANAGEMENT,
    DOCUMENT_MANAGEMENT,
    TRAINING_MANAGEMENT,
    INCIDENT_MANAGEMENT,
    CHANGE_MANAGEMENT,
    KNOWLEDGE_MANAGEMENT,
    PERFORMANCE_MANAGEMENT,
    RESOURCE_MANAGEMENT,
    CONFIGURATION_MANAGEMENT
};

// System health status
enum class SystemHealth {
    HEALTHY,
    WARNING,
    CRITICAL,
    UNKNOWN,
    MAINTENANCE,
    OFFLINE
};

// License types
enum class LicenseType {
    TRIAL,
    DEVELOPMENT,
    PRODUCTION,
    ENTERPRISE,
    CLOUD,
    ON_PREMISE,
    SUBSCRIPTION,
    PERPETUAL,
    CUSTOM
};

// Backup types
enum class BackupType {
    FULL,
    INCREMENTAL,
    DIFFERENTIAL,
    TRANSACTION_LOG,
    CONFIGURATION_ONLY,
    USER_DATA_ONLY,
    SYSTEM_ONLY,
    CUSTOM
};

// Notification channels
enum class NotificationChannel {
    EMAIL,
    SMS,
    SLACK,
    TEAMS,
    WEBHOOK,
    PUSH_NOTIFICATION,
    IN_APP,
    PAGER_DUTY,
    CUSTOM
};

// System metrics
struct SystemMetrics {
    double cpu_usage_percent;
    double memory_usage_percent;
    double disk_usage_percent;
    int active_users;
    int active_sessions;
    double network_throughput_mbps;
    int database_connections;
    double api_response_time_ms;
    double error_rate_percent;
    std::chrono::system_clock::time_point timestamp;
};

// License information
struct LicenseInfo {
    std::string license_id;
    LicenseType type;
    std::string licensee;
    std::chrono::system_clock::time_point issued_date;
    std::chrono::system_clock::time_point expiry_date;
    int max_users;
    int current_users;
    std::vector<std::string> enabled_modules;
    std::map<std::string, std::string> restrictions;
    bool is_active = true;
    std::string license_key;
};

// Backup configuration
struct BackupConfig {
    std::string backup_id;
    BackupType type;
    std::string source_path;
    std::string destination_path;
    std::chrono::seconds frequency;
    std::chrono::seconds retention_period;
    bool is_enabled = true;
    std::string compression_algorithm;
    std::string encryption_key_id;
    std::vector<std::string> exclude_patterns;
    std::vector<std::string> include_patterns;
    std::chrono::system_clock::time_point last_run;
    std::chrono::system_clock::time_point next_run;
    bool is_running = false;
};

// System notification
struct SystemNotification {
    std::string notification_id;
    std::string title;
    std::string message;
    NotificationChannel channel;
    std::vector<std::string> recipients;
    std::chrono::system_clock::time_point sent_at;
    std::string status;
    std::map<std::string, std::string> metadata;
    bool is_read = false;
    std::string priority;
};

// System alert
struct SystemAlert {
    std::string alert_id;
    std::string title;
    std::string description;
    std::string severity;
    std::string source_system;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point acknowledged_at;
    std::string acknowledged_by;
    std::string resolution_notes;
    bool is_resolved = false;
    std::map<std::string, std::string> details;
};

// Administration task
struct AdminTask {
    std::string task_id;
    std::string title;
    std::string description;
    AdminModule module;
    std::string assigned_to;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point due_date;
    std::chrono::system_clock::time_point completed_at;
    std::string status;
    int priority;
    std::map<std::string, std::string> parameters;
    std::vector<std::string> dependencies;
    std::string result;
};

// System configuration
struct SystemConfig {
    std::string config_id;
    std::string name;
    std::string value;
    std::string data_type;
    std::string description;
    bool is_sensitive = false;
    std::string category;
    std::string modified_by;
    std::chrono::system_clock::time_point modified_at;
    std::vector<std::string> dependent_configs;
};

// Central administration interface
class CentralAdminManager {
public:
    virtual ~CentralAdminManager() = default;

    // Initialization
    virtual bool initialize(const EnterpriseConfig& config) = 0;
    virtual void shutdown() = 0;

    // System monitoring
    virtual SystemHealth get_system_health() const = 0;
    virtual SystemMetrics get_system_metrics() const = 0;
    virtual std::map<std::string, SystemHealth> get_component_health() const = 0;
    virtual bool perform_health_check() = 0;
    virtual std::vector<SystemAlert> get_active_alerts() const = 0;

    // License management
    virtual bool install_license(const LicenseInfo& license) = 0;
    virtual bool update_license(const std::string& license_id, const LicenseInfo& license) = 0;
    virtual std::optional<LicenseInfo> get_license_info() const = 0;
    virtual bool validate_license() = 0;
    virtual std::vector<std::string> get_license_violations() const = 0;

    // Backup management
    virtual std::string create_backup_config(const BackupConfig& config) = 0;
    virtual bool update_backup_config(const std::string& backup_id, const BackupConfig& config) = 0;
    virtual bool delete_backup_config(const std::string& backup_id) = 0;
    virtual bool execute_backup(const std::string& backup_id) = 0;
    virtual bool restore_backup(const std::string& backup_path) = 0;
    virtual std::vector<BackupConfig> get_backup_configs() const = 0;
    virtual std::vector<std::string> get_available_backups() const = 0;

    // Task management
    virtual std::string create_admin_task(const AdminTask& task) = 0;
    virtual bool update_admin_task(const std::string& task_id, const AdminTask& task) = 0;
    virtual bool delete_admin_task(const std::string& task_id) = 0;
    virtual std::vector<AdminTask> get_pending_tasks() const = 0;
    virtual std::vector<AdminTask> get_tasks_by_assignee(const std::string& user_id) const = 0;
    virtual bool execute_admin_task(const std::string& task_id) = 0;

    // Configuration management
    virtual bool update_system_config(const std::string& config_id, const std::string& value) = 0;
    virtual std::optional<std::string> get_system_config(const std::string& config_id) const = 0;
    virtual std::vector<SystemConfig> get_system_configs() const = 0;
    virtual bool reset_system_config(const std::string& config_id) = 0;
    virtual bool export_system_config(const std::string& output_path) const = 0;
    virtual bool import_system_config(const std::string& config_path) = 0;

    // User session management
    virtual std::vector<std::map<std::string, std::string>> get_active_user_sessions() const = 0;
    virtual bool terminate_user_session(const std::string& session_id) = 0;
    virtual bool terminate_all_user_sessions(const std::string& user_id) = 0;
    virtual bool force_user_logout(const std::string& user_id) = 0;

    // System maintenance
    virtual bool schedule_maintenance(const std::chrono::system_clock::time_point& start_time,
                                    const std::chrono::seconds& duration,
                                    const std::string& description) = 0;
    virtual bool cancel_maintenance(const std::string& maintenance_id) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_scheduled_maintenance() const = 0;
    virtual bool put_system_in_maintenance_mode() = 0;
    virtual bool take_system_out_of_maintenance_mode() = 0;

    // Performance management
    virtual bool optimize_system_performance() = 0;
    virtual std::map<std::string, double> get_performance_benchmarks() const = 0;
    virtual bool generate_performance_report(const std::string& output_path) const = 0;
    virtual bool set_performance_thresholds(const std::map<std::string, double>& thresholds) = 0;

    // Resource management
    virtual std::map<std::string, double> get_resource_usage() const = 0;
    virtual bool allocate_resources(const std::map<std::string, double>& allocation) = 0;
    virtual bool deallocate_resources(const std::map<std::string, std::string>& resource_ids) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_resource_utilization_report() const = 0;

    // Security administration
    virtual bool reset_user_password(const std::string& user_id) = 0;
    virtual bool unlock_user_account(const std::string& user_id) = 0;
    virtual bool enable_two_factor_auth(const std::string& user_id) = 0;
    virtual bool disable_user_account(const std::string& user_id, const std::string& reason) = 0;
    virtual bool perform_security_audit() = 0;

    // Audit trail
    virtual std::vector<std::map<std::string, std::string>> get_admin_audit_trail(int limit = 100) const = 0;
    virtual bool log_admin_action(const std::string& action, const std::map<std::string, std::string>& details) = 0;
    virtual bool export_audit_trail(const std::string& output_path,
                                   const std::chrono::system_clock::time_point& start_date,
                                   const std::chrono::system_clock::time_point& end_date) const = 0;

    // Notification management
    virtual bool send_system_notification(const SystemNotification& notification) = 0;
    virtual bool configure_notification_channel(NotificationChannel channel,
                                             const std::map<std::string, std::string>& config) = 0;
    virtual std::vector<SystemNotification> get_system_notifications(const std::string& user_id) const = 0;

    // Service level agreements
    virtual bool define_sla(const std::string& sla_id, const std::map<std::string, std::string>& sla_terms) = 0;
    virtual bool monitor_sla_compliance() = 0;
    virtual std::vector<std::map<std::string, std::string>> get_sla_reports() const = 0;

    // Multi-site management
    virtual bool add_site(const std::map<std::string, std::string>& site_config) = 0;
    virtual bool update_site(const std::string& site_id, const std::map<std::string, std::string>& site_config) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_site_status() const = 0;
    virtual bool synchronize_site_data(const std::string& site_id) = 0;

    // System updates
    virtual bool check_for_updates() = 0;
    virtual bool install_update(const std::string& update_id) = 0;
    virtual bool rollback_update(const std::string& update_id) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_update_history() const = 0;

    // Disaster recovery
    virtual bool test_disaster_recovery_plan() = 0;
    virtual bool execute_disaster_recovery_plan(const std::string& plan_id) = 0;
    virtual bool create_disaster_recovery_plan(const std::map<std::string, std::string>& plan_config) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_disaster_recovery_status() const = 0;

    // Capacity planning
    virtual std::map<std::string, double> forecast_capacity_needs(int months_ahead) const = 0;
    virtual bool recommend_capacity_upgrades(std::map<std::string, std::string>& recommendations) = 0;
    virtual std::vector<std::map<std::string, double>> get_capacity_utilization_trends() const = 0;

    // Knowledge base
    virtual bool add_knowledge_article(const std::map<std::string, std::string>& article) = 0;
    virtual std::vector<std::map<std::string, std::string>> search_knowledge_base(const std::string& query) const = 0;
    virtual bool update_knowledge_article(const std::string& article_id, const std::map<std::string, std::string>& updates) = 0;

    // Support ticketing
    virtual std::string create_support_ticket(const std::map<std::string, std::string>& ticket_data) = 0;
    virtual bool update_support_ticket(const std::string& ticket_id, const std::map<std::string, std::string>& updates) = 0;
    virtual std::vector<std::map<std::string, std::string>> get_support_tickets(const std::string& status) const = 0;
    virtual bool escalate_support_ticket(const std::string& ticket_id) = 0;
};

// Central administration manager factory
std::unique_ptr<CentralAdminManager> create_central_admin_manager();

} // namespace enterprise
} // namespace turbo_snail