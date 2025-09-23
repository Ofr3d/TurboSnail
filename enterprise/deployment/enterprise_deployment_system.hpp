#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <chrono>
#include <filesystem>
#include <functional>
#include <atomic>

namespace turbo_snail {
namespace enterprise {
namespace deployment {

/**
 * @brief Enterprise deployment configuration
 */
struct EnterpriseDeploymentConfig {
    std::string organization_name;
    std::string organization_id;
    std::vector<std::string> target_departments;
    std::vector<std::string> deployment_regions;
    std::string deployment_strategy;
    std::string license_type;
    std::string support_level;
    std::unordered_map<std::string, std::string> custom_settings;

    EnterpriseDeploymentConfig() :
        deployment_strategy("phased"),
        license_type("volume"),
        support_level("standard") {}
};

/**
 * @brief Enterprise deployment target
 */
struct EnterpriseDeploymentTarget {
    std::string target_id;
    std::string target_name;
    std::string target_type; // "department", "region", "site"
    std::string address;
    int port;
    std::string authentication_method;
    std::vector<std::string> deployment_packages;
    std::chrono::system_clock::time_point deployment_schedule;
    std::string deployment_status;

    EnterpriseDeploymentTarget() : port(443), deployment_status("pending") {}
};

/**
 * @brief Enterprise deployment metrics
 */
struct EnterpriseDeploymentMetrics {
    int total_deployments;
    int successful_deployments;
    int failed_deployments;
    int active_users;
    double deployment_success_rate;
    std::chrono::milliseconds average_deployment_time;
    std::unordered_map<std::string, int> department_metrics;
    std::unordered_map<std::string, int> regional_metrics;

    EnterpriseDeploymentMetrics() :
        total_deployments(0), successful_deployments(0), failed_deployments(0),
        active_users(0), deployment_success_rate(0.0),
        average_deployment_time(0) {}
};

/**
 * @brief Enterprise deployment system
 *
 * This class manages enterprise-specific deployment features including
 * centralized deployment, license management, and enterprise support.
 */
class EnterpriseDeploymentSystem {
public:
    EnterpriseDeploymentSystem();
    ~EnterpriseDeploymentSystem();

    // System initialization
    bool initialize(const EnterpriseDeploymentConfig& config);
    bool shutdown();
    bool is_initialized() const;

    // Enterprise deployment management
    bool register_enterprise_client(const std::string& client_id, const EnterpriseDeploymentConfig& config);
    bool update_enterprise_config(const std::string& client_id, const EnterpriseDeploymentConfig& config);
    bool remove_enterprise_client(const std::string& client_id);

    // Target management
    bool add_deployment_target(const std::string& client_id, const EnterpriseDeploymentTarget& target);
    bool update_deployment_target(const std::string& client_id, const std::string& target_id, const EnterpriseDeploymentTarget& target);
    bool remove_deployment_target(const std::string& client_id, const std::string& target_id);
    std::vector<EnterpriseDeploymentTarget> get_deployment_targets(const std::string& client_id) const;

    // Deployment execution
    std::string execute_enterprise_deployment(const std::string& client_id, const std::vector<std::string>& target_ids);
    bool cancel_enterprise_deployment(const std::string& deployment_id);
    bool pause_enterprise_deployment(const std::string& deployment_id);
    bool resume_enterprise_deployment(const std::string& deployment_id);

    // Deployment status tracking
    std::string get_deployment_status(const std::string& deployment_id) const;
    EnterpriseDeploymentMetrics get_deployment_metrics(const std::string& client_id) const;
    std::vector<std::string> get_deployment_history(const std::string& client_id) const;

    // License management
    bool validate_enterprise_license(const std::string& client_id, const std::string& license_key);
    bool assign_enterprise_licenses(const std::string& client_id, int license_count);
    bool revoke_enterprise_licenses(const std::string& client_id, int license_count);
    int get_available_licenses(const std::string& client_id) const;

    // Package management
    bool create_enterprise_packages(const std::string& client_id, const std::vector<std::string>& features);
    bool customize_deployment_packages(const std::string& client_id, const std::unordered_map<std::string, std::string>& customizations);
    bool distribute_enterprise_packages(const std::string& client_id, const std::vector<std::string>& target_ids);

    // Security and compliance
    bool perform_security_audit(const std::string& client_id);
    bool generate_compliance_report(const std::string& client_id);
    bool enforce_deployment_policies(const std::string& client_id);
    bool setup_enterprise_monitoring(const std::string& client_id);

    // Support and maintenance
    bool setup_enterprise_support(const std::string& client_id);
    bool create_support_ticket(const std::string& client_id, const std::string& issue_description);
    bool escalate_support_issue(const std::string& ticket_id);
    bool schedule_maintenance_window(const std::string& client_id, const std::chrono::system_clock::time_point& start_time, const std::chrono::system_clock::time_point& end_time);

    // Configuration management
    void load_enterprise_config(const std::string& config_path);
    void save_enterprise_config(const std::string& config_path) const;
    void export_deployment_report(const std::string& client_id, const std::string& report_path) const;

    // Accessors
    std::vector<std::string> get_registered_clients() const;
    EnterpriseDeploymentConfig get_client_config(const std::string& client_id) const;
    bool is_client_active(const std::string& client_id) const;

private:
    // Core infrastructure
    std::atomic<bool> initialized_;
    std::unordered_map<std::string, EnterpriseDeploymentConfig> client_configs_;
    std::unordered_map<std::string, std::vector<EnterpriseDeploymentTarget>> client_targets_;
    std::unordered_map<std::string, std::string> deployment_statuses_;
    std::unordered_map<std::string, EnterpriseDeploymentMetrics> client_metrics_;
    std::unordered_map<std::string, int> license_counts_;

    // Deployment tracking
    std::unordered_map<std::string, std::chrono::system_clock::time_point> deployment_start_times_;
    std::unordered_map<std::string, std::chrono::system_clock::time_point> deployment_end_times_;
    std::unordered_map<std::string, std::vector<std::string>> deployment_histories_;

    // Filesystem paths
    std::filesystem::path config_directory_;
    std::filesystem::path deployment_directory_;
    std::filesystem::path log_directory_;
    std::filesystem::path package_directory_;

    // Configuration
    EnterpriseDeploymentConfig default_config_;
    std::string system_id_;

    // Helper methods
    bool validate_client_id(const std::string& client_id) const;
    bool validate_target_id(const std::string& target_id) const;
    bool validate_deployment_config(const EnterpriseDeploymentConfig& config) const;

    // Deployment execution helpers
    bool execute_deployment_on_target(const std::string& client_id, const EnterpriseDeploymentTarget& target);
    bool verify_deployment_success(const std::string& client_id, const std::string& target_id);
    bool rollback_deployment(const std::string& client_id, const std::string& target_id);

    // Package management helpers
    bool create_custom_installer(const std::string& client_id, const std::unordered_map<std::string, std::string>& customizations);
    bool create_portable_enterprise_package(const std::string& client_id, const std::vector<std::string>& features);
    bool generate_enterprise_checksums(const std::string& client_id);

    // License management helpers
    bool verify_license_format(const std::string& license_key) const;
    bool validate_license_expiry(const std::string& license_key) const;
    bool update_license_count(const std::string& client_id, int delta);

    // Security and compliance helpers
    bool perform_vulnerability_scan(const std::string& client_id);
    bool generate_security_report(const std::string& client_id);
    bool setup_compliance_monitoring(const std::string& client_id);

    // Support management helpers
    bool assign_support_engineer(const std::string& ticket_id, const std::string& engineer_id);
    bool update_ticket_status(const std::string& ticket_id, const std::string& status);
    bool notify_stakeholders(const std::string& client_id, const std::string& message);

    // Utility methods
    std::string generate_deployment_id(const std::string& client_id) const;
    std::string generate_ticket_id() const;
    std::string get_timestamp() const;
    void log_enterprise_event(const std::string& client_id, const std::string& event) const;
    bool create_client_directories(const std::string& client_id);

    // Configuration management helpers
    void create_default_config();
    void validate_system_requirements() const;
    void initialize_monitoring_system();
    void cleanup_old_deployments();
};

/**
 * @brief Enterprise support system
 */
class EnterpriseSupportSystem {
public:
    struct SupportTicket {
        std::string ticket_id;
        std::string client_id;
        std::string title;
        std::string description;
        std::string priority; // "low", "medium", "high", "critical"
        std::string status; // "open", "in_progress", "resolved", "closed"
        std::string assigned_engineer;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point updated_at;
        std::vector<std::string> comments;
        std::unordered_map<std::string, std::string> metadata;
    };

    EnterpriseSupportSystem();
    ~EnterpriseSupportSystem();

    // Ticket management
    std::string create_ticket(const std::string& client_id, const std::string& title, const std::string& description, const std::string& priority = "medium");
    bool update_ticket(const std::string& ticket_id, const std::string& status, const std::string& comment = "");
    bool assign_ticket(const std::string& ticket_id, const std::string& engineer_id);
    bool escalate_ticket(const std::string& ticket_id);
    bool close_ticket(const std::string& ticket_id, const std::string& resolution_summary);

    // Ticket queries
    SupportTicket get_ticket(const std::string& ticket_id) const;
    std::vector<SupportTicket> get_client_tickets(const std::string& client_id) const;
    std::vector<SupportTicket> get_engineer_tickets(const std::string& engineer_id) const;
    std::vector<SupportTicket> get_tickets_by_priority(const std::string& priority) const;

    // SLA management
    bool set_sla_level(const std::string& client_id, const std::string& sla_level);
    std::chrono::system_clock::time_point get_sla_deadline(const std::string& ticket_id) const;
    bool check_sla_compliance(const std::string& ticket_id) const;

    // Reporting
    std::string generate_support_report(const std::string& client_id) const;
    std::unordered_map<std::string, int> get_support_metrics() const;
    std::vector<std::string> get_active_tickets() const;

private:
    std::unordered_map<std::string, SupportTicket> tickets_;
    std::unordered_map<std::string, std::string> client_sla_levels_;
    std::unordered_map<std::string, std::chrono::system_clock::time_point> sla_deadlines_;

    std::string generate_ticket_id() const;
    void update_ticket_timestamp(const std::string& ticket_id);
    void notify_ticket_assignment(const std::string& ticket_id, const std::string& engineer_id);
};

/**
 * @brief Enterprise monitoring system
 */
class EnterpriseMonitoringSystem {
public:
    struct SystemMetrics {
        double cpu_usage_percent;
        double memory_usage_percent;
        double disk_usage_percent;
        int active_connections;
        int error_count;
        std::chrono::system_clock::time_point timestamp;
    };

    EnterpriseMonitoringSystem();
    ~EnterpriseMonitoringSystem();

    // Metrics collection
    bool collect_system_metrics(const std::string& client_id);
    bool collect_application_metrics(const std::string& client_id);
    bool collect_user_metrics(const std::string& client_id);

    // Alerting
    bool setup_alert_rules(const std::string& client_id, const std::unordered_map<std::string, double>& thresholds);
    bool check_alert_conditions(const std::string& client_id);
    bool send_alert_notification(const std::string& client_id, const std::string& alert_message);

    // Reporting
    SystemMetrics get_current_metrics(const std::string& client_id) const;
    std::vector<SystemMetrics> get_metrics_history(const std::string& client_id, const std::chrono::system_clock::time_point& start_time) const;
    std::string generate_health_report(const std::string& client_id) const;

private:
    std::unordered_map<std::string, std::vector<SystemMetrics>> metrics_history_;
    std::unordered_map<std::string, std::unordered_map<std::string, double>> alert_thresholds_;
    std::unordered_map<std::string, SystemMetrics> current_metrics_;

    std::thread monitoring_thread_;
    std::atomic<bool> monitoring_active_;

    void monitoring_worker();
    SystemMetrics collect_system_metrics_internal() const;
    bool is_alert_triggered(const SystemMetrics& metrics, const std::unordered_map<std::string, double>& thresholds) const;
};

// Factory functions
std::unique_ptr<EnterpriseDeploymentSystem> create_enterprise_deployment_system();
std::unique_ptr<EnterpriseSupportSystem> create_enterprise_support_system();
std::unique_ptr<EnterpriseMonitoringSystem> create_enterprise_monitoring_system();

} // namespace deployment
} // namespace enterprise
} // namespace turbo_snail