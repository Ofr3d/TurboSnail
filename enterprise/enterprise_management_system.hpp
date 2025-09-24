#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <map>
#include <set>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <fstream>
#include <sstream>

namespace turbo_snail {
namespace enterprise {

/**
 * Enterprise Management System with Centralized Fleet Management Dashboard
 *
 * This system provides comprehensive enterprise-level management capabilities including:
 * - Centralized fleet management dashboard
 * - Real-time printer monitoring and control
 * - Multi-tenant architecture support
 * - Advanced analytics and reporting
 * - Resource optimization and load balancing
 * - Security and compliance management
 */

struct EnterpriseMetrics {
    // System metrics
    size_t total_printers = 0;
    size_t online_printers = 0;
    size_t active_jobs = 0;
    size_t queued_jobs = 0;
    size_t completed_jobs = 0;
    size_t failed_jobs = 0;

    // Performance metrics
    double average_response_time = 0.0;
    double system_uptime = 0.0;
    double cpu_utilization = 0.0;
    double memory_utilization = 0.0;
    double disk_utilization = 0.0;

    // Business metrics
    double total_filament_used = 0.0;
    double total_print_time = 0.0;
    double average_job_duration = 0.0;
    double system_efficiency = 0.0;
    double cost_savings = 0.0;

    // Tenant metrics
    std::map<std::string, size_t> tenant_printer_counts;
    std::map<std::string, size_t> tenant_job_counts;
    std::map<std::string, double> tenant_utilization;

    std::chrono::system_clock::time_point last_updated;
};

struct DashboardWidget {
    enum class Type {
        SYSTEM_HEALTH,
        PRINTER_STATUS,
        JOB_QUEUE,
        UTILIZATION_CHART,
        PERFORMANCE_METRICS,
        ALERT_PANEL,
        RESOURCE_USAGE,
        COST_ANALYSIS
    };

    std::string widget_id;
    Type widget_type;
    std::string title;
    std::string description;
    int x_position = 0;
    int y_position = 0;
    int width = 300;
    int height = 200;
    bool is_visible = true;
    bool is_enabled = true;
    std::string configuration; // JSON configuration
    std::vector<std::string> required_permissions;
    std::chrono::system_clock::time_point last_updated;
};

struct DashboardLayout {
    std::string layout_id;
    std::string name;
    std::string description;
    std::vector<DashboardWidget> widgets;
    std::string tenant_id;
    std::string user_id;
    bool is_default = false;
    bool is_locked = false;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
};

struct ResourceAllocation {
    std::string allocation_id;
    std::string resource_type; // printer, material, time, storage
    std::string resource_id;
    std::string tenant_id;
    std::string job_id;
    double allocated_amount = 0.0;
    double used_amount = 0.0;
    std::chrono::system_clock::time_point allocated_at;
    std::chrono::system_clock::time_point expires_at;
    bool is_active = true;
    std::map<std::string, std::string> metadata;
};

class EnterpriseManagementSystem {
public:
    struct Config {
        // Dashboard configuration
        int dashboard_refresh_interval = 5; // seconds
        int max_concurrent_dashboards = 100;
        bool enable_real_time_updates = true;

        // Resource management
        bool enable_resource_allocation = true;
        bool enable_load_balancing = true;
        bool enable_auto_scaling = false;
        int max_resources_per_tenant = 50;

        // Security
        bool require_authentication = true;
        bool enable_tenant_isolation = true;
        bool enable_audit_logging = true;
        int session_timeout = 3600; // seconds

        // Performance
        int max_concurrent_operations = 100;
        int cache_size = 10000;
        bool enable_caching = true;
        int worker_threads = 4;

        // Monitoring
        bool enable_health_monitoring = true;
        int health_check_interval = 30; // seconds
        bool enable_performance_monitoring = true;
        bool enable_alerting = true;

        // Integration
        bool enable_webhooks = true;
        bool enable_api_access = true;
        bool enable_external_integrations = true;
    };

    EnterpriseManagementSystem(const Config& config = Config());
    ~EnterpriseManagementSystem();

    // System initialization
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // Dashboard management
    std::string create_dashboard(const DashboardLayout& layout);
    bool update_dashboard(const std::string& dashboard_id, const DashboardLayout& updates);
    bool delete_dashboard(const std::string& dashboard_id);
    DashboardLayout get_dashboard(const std::string& dashboard_id) const;
    std::vector<DashboardLayout> get_dashboards(const std::string& tenant_id = "") const;
    bool set_default_dashboard(const std::string& dashboard_id, const std::string& tenant_id);

    // Widget management
    std::string add_widget(const std::string& dashboard_id, const DashboardWidget& widget);
    bool update_widget(const std::string& widget_id, const DashboardWidget& updates);
    bool remove_widget(const std::string& widget_id);
    DashboardWidget get_widget(const std::string& widget_id) const;
    std::vector<DashboardWidget> get_dashboard_widgets(const std::string& dashboard_id) const;

    // Real-time data updates
    bool subscribe_to_updates(const std::string& dashboard_id, std::function<void(const EnterpriseMetrics&)> callback);
    bool unsubscribe_from_updates(const std::string& dashboard_id);
    void broadcast_metrics_update(const EnterpriseMetrics& metrics);

    // Enterprise metrics and analytics
    EnterpriseMetrics get_enterprise_metrics() const;
    std::map<std::string, double> get_system_performance_metrics() const;
    std::map<std::string, size_t> get_usage_statistics() const;
    std::map<std::string, std::vector<std::chrono::system_clock::time_point>> get_activity_timeline() const;
    bool generate_enterprise_report(const std::string& report_type, const std::string& output_path);

    // Resource management
    std::string allocate_resource(const ResourceAllocation& allocation);
    bool deallocate_resource(const std::string& allocation_id);
    ResourceAllocation get_resource_allocation(const std::string& allocation_id) const;
    std::vector<ResourceAllocation> get_tenant_resources(const std::string& tenant_id) const;
    bool check_resource_availability(const std::string& resource_type, double amount) const;
    bool optimize_resource_allocation();

    // Load balancing and scaling
    bool balance_load_across_printers();
    bool scale_resources(const std::string& resource_type, int target_count);
    std::map<std::string, double> get_load_distribution() const;
    std::vector<std::string> get_overloaded_resources() const;
    std::vector<std::string> get_underutilized_resources() const;

    // Tenant management
    bool create_tenant(const std::string& tenant_id, const std::string& tenant_name, const std::string& admin_user);
    bool update_tenant(const std::string& tenant_id, const std::map<std::string, std::string>& updates);
    bool delete_tenant(const std::string& tenant_id);
    std::map<std::string, std::string> get_tenant_info(const std::string& tenant_id) const;
    std::vector<std::string> get_all_tenants() const;
    bool validate_tenant_access(const std::string& tenant_id, const std::string& user_id) const;

    // User management integration
    bool assign_user_to_tenant(const std::string& user_id, const std::string& tenant_id);
    bool remove_user_from_tenant(const std::string& user_id, const std::string& tenant_id);
    std::vector<std::string> get_tenant_users(const std::string& tenant_id) const;
    bool set_tenant_admin(const std::string& tenant_id, const std::string& user_id);

    // Security and compliance
    bool enforce_tenant_isolation(const std::string& tenant_id);
    bool validate_user_permissions(const std::string& user_id, const std::vector<std::string>& required_permissions);
    bool log_security_event(const std::string& event_type, const std::string& user_id, const std::map<std::string, std::string>& details);
    std::vector<std::map<std::string, std::string>> get_security_logs(const std::string& tenant_id = "") const;

    // Configuration management
    void update_config(const Config& config);
    Config get_config() const;
    bool save_config(const std::string& filepath) const;
    bool load_config(const std::string& filepath);
    bool export_dashboard_config(const std::string& dashboard_id, const std::string& filepath) const;
    bool import_dashboard_config(const std::string& filepath);

    // Health monitoring
    bool check_system_health();
    std::map<std::string, bool> get_component_health_status() const;
    std::vector<std::string> get_active_alerts() const;
    bool create_health_alert(const std::string& component, const std::string& message, int severity);
    bool acknowledge_alert(const std::string& alert_id, const std::string& user_id);

    // Performance optimization
    void optimize_system_performance();
    void cleanup_expired_resources();
    void compress_historical_data();
    std::map<std::string, double> get_performance_recommendations() const;

    // Event handling and callbacks
    void set_metrics_callback(std::function<void(const EnterpriseMetrics&)> callback);
    void set_alert_callback(std::function<void(const std::string&, int)> callback);
    void set_resource_callback(std::function<void(const ResourceAllocation&)> callback);
    void set_error_callback(std::function<void(const std::string&, const std::string&)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Configuration
    Config config_;
    bool initialized_ = false;

    // Data storage
    std::map<std::string, DashboardLayout> dashboards_;
    std::map<std::string, DashboardWidget> widgets_;
    std::map<std::string, ResourceAllocation> resource_allocations_;
    std::map<std::string, std::map<std::string, std::string>> tenants_;
    EnterpriseMetrics current_metrics_;

    // Threading
    std::atomic<bool> should_stop_;
    std::thread metrics_thread_;
    std::thread health_check_thread_;
    std::thread cleanup_thread_;

    // Synchronization
    mutable std::mutex dashboards_mutex_;
    mutable std::mutex widgets_mutex_;
    mutable std::mutex resources_mutex_;
    mutable std::mutex tenants_mutex_;
    mutable std::mutex metrics_mutex_;

    // Callbacks
    std::function<void(const EnterpriseMetrics&)> metrics_callback_;
    std::function<void(const std::string&, int)> alert_callback_;
    std::function<void(const ResourceAllocation&)> resource_callback_;
    std::function<void(const std::string&, const std::string&)> error_callback_;

    // Internal helper functions
    void metrics_thread_func();
    void health_check_thread_func();
    void cleanup_thread_func();
    void collect_system_metrics();
    void monitor_component_health();
    void perform_system_cleanup();

    // Dashboard helpers
    bool validate_dashboard_layout(const DashboardLayout& layout) const;
    bool validate_widget_config(const DashboardWidget& widget) const;
    void update_dashboard_widgets(const std::string& dashboard_id);
    std::string generate_dashboard_data(const std::string& dashboard_id) const;

    // Resource management helpers
    bool allocate_printer_resource(const ResourceAllocation& allocation);
    bool allocate_material_resource(const ResourceAllocation& allocation);
    bool allocate_time_resource(const ResourceAllocation& allocation);
    bool deallocate_resources_for_job(const std::string& job_id);

    // Load balancing helpers
    std::vector<std::string> get_available_printers() const;
    std::string select_optimal_printer(const std::map<std::string, double>& printer_loads);
    double calculate_printer_load(const std::string& printer_id) const;
    bool redistribute_jobs();

    // Tenant management helpers
    bool create_tenant_resources(const std::string& tenant_id);
    bool cleanup_tenant_resources(const std::string& tenant_id);
    bool validate_tenant_resource_limits(const std::string& tenant_id) const;

    // Security helpers
    bool check_tenant_permission(const std::string& tenant_id, const std::string& permission) const;
    bool is_user_authorized_for_tenant(const std::string& user_id, const std::string& tenant_id) const;
    void log_audit_event(const std::string& event_type, const std::string& user_id, const std::map<std::string, std::string>& details);

    // Performance helpers
    void update_performance_metrics();
    std::map<std::string, double> analyze_system_performance() const;
    std::vector<std::string> generate_performance_recommendations() const;

    // Utility functions
    std::string generate_uuid() const;
    std::string generate_dashboard_id() const;
    std::string generate_widget_id() const;
    std::string generate_allocation_id() const;
    std::chrono::system_clock::time_point get_current_time() const;
    bool is_expired(const std::chrono::system_clock::time_point& expiry_time) const;
};

// Helper functions
std::string widget_type_to_string(DashboardWidget::Type type);
DashboardWidget::Type string_to_widget_type(const std::string& str);
std::string resource_type_to_string(const std::string& type);
std::string format_duration(const std::chrono::system_clock::time_point& start, const std::chrono::system_clock::time_point& end);
std::string format_bytes(size_t bytes);

} // namespace enterprise
} // namespace turbo_snail