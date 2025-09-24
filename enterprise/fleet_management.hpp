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

namespace turbo_snail {
namespace enterprise {

/**
 * Enterprise Fleet Management System
 * Manages multiple 3D printers across an organization with centralized control
 */
class FleetManagementSystem {
public:
    struct PrinterStatus {
        enum class State {
            IDLE,
            PRINTING,
            PAUSED,
            ERROR,
            MAINTENANCE,
            OFFLINE,
            UPDATING,
            CALIBRATING
        };

        std::string printer_id;
        std::string printer_name;
        std::string printer_model;
        std::string firmware_version;
        std::string location;
        std::string tenant_id;

        State current_state = State::IDLE;
        std::chrono::system_clock::time_point last_seen;
        std::chrono::system_clock::time_point last_heartbeat;

        // Current job info
        std::string current_job_id;
        std::string current_file;
        double job_progress = 0.0;
        std::chrono::system_clock::time_point job_started_at;
        std::chrono::system_clock::time_point estimated_completion;

        // Printer metrics
        double temperature_hotend = 0.0;
        double temperature_bed = 0.0;
        double temperature_chamber = 0.0;
        int progress_percentage = 0;
        double print_speed_multiplier = 1.0;

        // Material info
        std::string current_filament_type;
        double filament_remaining_mm = 0.0;
        double filament_used_mm = 0.0;

        // Error information
        std::string last_error;
        std::chrono::system_clock::time_point error_time;
        int error_code = 0;

        // Maintenance info
        std::chrono::system_clock::time_point last_maintenance;
        std::chrono::system_clock::time_point next_maintenance;
        double total_print_hours = 0.0;
        int total_prints_completed = 0;

        // Network info
        std::string ip_address;
        int port = 0;
        std::string connection_type;

        // Capabilities
        bool supports_multi_material = false;
        bool supports_enclosure = false;
        bool supports_camera = false;
        bool supports_remote_control = true;
        int max_extruders = 1;

        // Status flags
        bool is_online = false;
        bool is_busy = false;
        bool requires_attention = false;
        bool is_calibrated = true;
    };

    struct PrintJob {
        enum class Priority {
            LOW,
            NORMAL,
            HIGH,
            URGENT,
            CRITICAL
        };

        enum class Status {
            QUEUED,
            PRINTING,
            PAUSED,
            COMPLETED,
            FAILED,
            CANCELLED,
            HOLD
        };

        std::string job_id;
        std::string tenant_id;
        std::string user_id;
        std::string file_path;
        std::string file_name;

        Status status = Status::QUEUED;
        Priority priority = Priority::NORMAL;

        // Job configuration
        std::string printer_id; // Empty means unassigned
        std::string material_profile;
        std::string quality_preset;
        int copies = 1;

        // Timing
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point started_at;
        std::chrono::system_clock::time_point completed_at;
        std::chrono::system_clock::time_point estimated_duration;
        std::chrono::system_clock::time_point actual_duration;

        // Progress tracking
        double progress = 0.0;
        double estimated_time_remaining = 0.0;
        int layer_current = 0;
        int layer_total = 0;

        // Resource usage
        double estimated_filament_usage_mm = 0.0;
        double actual_filament_usage_mm = 0.0;
        double estimated_print_time_hours = 0.0;

        // Error handling
        std::string error_message;
        int error_code = 0;
        int retry_count = 0;
        int max_retries = 3;

        // Notifications
        std::vector<std::string> notification_emails;
        bool email_on_start = false;
        bool email_on_complete = false;
        bool email_on_error = true;

        // Cost tracking
        double estimated_cost = 0.0;
        double actual_cost = 0.0;
        std::string cost_center;
        std::string project_code;
    };

    struct FleetMetrics {
        size_t total_printers = 0;
        size_t online_printers = 0;
        size_t busy_printers = 0;
        size_t error_printers = 0;
        size_t maintenance_printers = 0;

        size_t total_jobs = 0;
        size_t queued_jobs = 0;
        size_t active_jobs = 0;
        size_t completed_jobs = 0;
        size_t failed_jobs = 0;

        double average_utilization = 0.0;
        double total_filament_used_mm = 0.0;
        double total_print_hours = 0.0;

        std::chrono::system_clock::time_point last_updated;
        std::map<std::string, double> printer_utilization;
        std::map<std::string, size_t> job_counts_by_priority;
    };

    struct FleetConfig {
        // Job scheduling
        bool enable_auto_scheduling = true;
        int max_concurrent_jobs_per_printer = 1;
        int max_queue_length_per_printer = 10;
        std::chrono::minutes job_timeout = std::chrono::minutes(30);

        // Load balancing
        bool enable_load_balancing = true;
        std::string load_balancing_strategy = "round_robin"; // round_robin, least_busy, fastest_first
        double printer_weight_factor = 1.0;

        // Maintenance
        bool enable_predictive_maintenance = true;
        std::chrono::hours maintenance_interval = std::chrono::hours(100);
        double max_print_hours_before_maintenance = 500.0;

        // Monitoring
        std::chrono::seconds heartbeat_interval = std::chrono::seconds(30);
        std::chrono::seconds printer_timeout = std::chrono::seconds(60);
        bool enable_health_monitoring = true;

        // Notifications
        bool enable_email_notifications = true;
        bool enable_push_notifications = true;
        bool enable_sms_notifications = false;

        // Security
        bool require_authentication = true;
        bool enable_printer_isolation = true;
        std::vector<std::string> allowed_ip_ranges;

        // Performance
        int max_concurrent_connections = 100;
        size_t max_log_entries_per_printer = 1000;
        bool enable_performance_optimization = true;
    };

    struct MaintenanceAlert {
        enum class Severity {
            INFO,
            WARNING,
            CRITICAL,
            EMERGENCY
        };

        std::string alert_id;
        std::string printer_id;
        Severity severity;
        std::string message;
        std::string recommended_action;
        std::chrono::system_clock::time_point created_at;
        std::chrono::system_clock::time_point deadline;
        bool is_acknowledged = false;
        bool is_resolved = false;
        std::string acknowledged_by;
        std::chrono::system_clock::time_point acknowledged_at;
    };

    FleetManagementSystem(const FleetConfig& config = FleetConfig());
    ~FleetManagementSystem();

    // System initialization
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // Printer management
    std::string register_printer(const PrinterStatus& printer_info);
    bool update_printer(const std::string& printer_id, const PrinterStatus& updates);
    bool unregister_printer(const std::string& printer_id);
    PrinterStatus get_printer_status(const std::string& printer_id) const;
    std::vector<PrinterStatus> get_all_printers() const;
    std::vector<PrinterStatus> get_printers_by_tenant(const std::string& tenant_id) const;
    std::vector<PrinterStatus> get_printers_by_state(PrinterStatus::State state) const;
    std::vector<PrinterStatus> get_available_printers() const;

    // Printer health monitoring
    bool update_printer_heartbeat(const std::string& printer_id);
    bool update_printer_metrics(const std::string& printer_id, const PrinterStatus& metrics);
    std::vector<std::string> get_offline_printers() const;
    std::vector<std::string> get_error_printers() const;
    bool is_printer_healthy(const std::string& printer_id) const;

    // Job management
    std::string submit_job(const PrintJob& job);
    bool cancel_job(const std::string& job_id);
    bool pause_job(const std::string& job_id);
    bool resume_job(const std::string& job_id);
    bool prioritize_job(const std::string& job_id, PrintJob::Priority priority);
    PrintJob get_job_status(const std::string& job_id) const;
    std::vector<PrintJob> get_jobs_by_tenant(const std::string& tenant_id) const;
    std::vector<PrintJob> get_jobs_by_printer(const std::string& printer_id) const;
    std::vector<PrintJob> get_jobs_by_status(PrintJob::Status status) const;
    std::vector<PrintJob> get_job_queue() const;

    // Job scheduling
    bool assign_job_to_printer(const std::string& job_id, const std::string& printer_id);
    bool reassign_job(const std::string& job_id, const std::string& new_printer_id);
    std::string find_best_printer_for_job(const PrintJob& job) const;
    bool start_job_on_printer(const std::string& job_id);
    void process_job_queue();

    // Fleet metrics and monitoring
    FleetMetrics get_fleet_metrics() const;
    std::map<std::string, double> get_printer_utilization() const;
    std::map<std::string, double> get_queue_efficiency() const;
    std::vector<std::string> get_underutilized_printers() const;
    std::vector<std::string> get_overloaded_printers() const;

    // Load balancing
    void balance_load();
    bool redistribute_jobs();
    std::string select_printer_for_load_balancing() const;
    double calculate_printer_load(const std::string& printer_id) const;

    // Maintenance management
    std::vector<MaintenanceAlert> get_maintenance_alerts() const;
    std::vector<MaintenanceAlert> get_critical_maintenance_alerts() const;
    bool create_maintenance_alert(const MaintenanceAlert& alert);
    bool acknowledge_maintenance_alert(const std::string& alert_id, const std::string& user_id);
    bool resolve_maintenance_alert(const std::string& alert_id);
    void check_maintenance_requirements();
    void schedule_maintenance(const std::string& printer_id, std::chrono::system_clock::time_point when);

    // Predictive maintenance
    bool analyze_printer_health(const std::string& printer_id);
    double predict_failure_probability(const std::string& printer_id) const;
    std::chrono::system_clock::time_point predict_next_maintenance(const std::string& printer_id) const;

    // Resource management
    bool check_resource_availability(const PrintJob& job) const;
    std::map<std::string, size_t> get_resource_usage() const;
    bool allocate_resources(const std::string& job_id);
    bool release_resources(const std::string& job_id);

    // Configuration management
    void update_config(const FleetConfig& config);
    FleetConfig get_config() const;
    bool save_config(const std::string& filepath) const;
    bool load_config(const std::string& filepath);

    // Event handling and callbacks
    void set_printer_status_callback(std::function<void(const PrinterStatus&)> callback);
    void set_job_status_callback(std::function<void(const PrintJob&)> callback);
    void set_alert_callback(std::function<void(const MaintenanceAlert&)> callback);
    void set_error_callback(std::function<void(const std::string&, const std::string&)> callback);

    // Reporting and analytics
    std::map<std::string, double> generate_efficiency_report() const;
    std::map<std::string, double> generate_cost_analysis() const;
    std::map<std::string, size_t> generate_throughput_report() const;
    bool export_fleet_data(const std::string& filepath, const std::string& format = "json");

    // Fleet operations
    bool emergency_stop_all();
    bool pause_all_operations();
    bool resume_all_operations();
    bool restart_printer(const std::string& printer_id);
    bool update_firmware(const std::string& printer_id, const std::string& firmware_url);

    // Tenant isolation
    bool validate_tenant_access(const std::string& tenant_id, const std::string& printer_id) const;
    bool validate_tenant_access(const std::string& tenant_id, const std::string& job_id) const;
    std::vector<std::string> get_tenant_printers(const std::string& tenant_id) const;

    // Performance optimization
    void optimize_fleet_performance();
    void cleanup_old_jobs();
    void cleanup_old_logs();
    void compress_historical_data();

private:
    // Implementation details
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Configuration
    FleetConfig config_;
    bool initialized_ = false;

    // Data storage
    std::map<std::string, PrinterStatus> printers_;
    std::map<std::string, PrintJob> jobs_;
    std::map<std::string, MaintenanceAlert> maintenance_alerts_;
    std::map<std::string, std::vector<std::string>> printer_queues_;

    // Threading
    std::atomic<bool> should_stop_;
    std::thread scheduler_thread_;
    std::thread monitor_thread_;
    std::thread maintenance_thread_;

    // Synchronization
    mutable std::mutex printers_mutex_;
    mutable std::mutex jobs_mutex_;
    mutable std::mutex alerts_mutex_;
    mutable std::mutex queues_mutex_;
    std::condition_variable queue_cv_;

    // Callbacks
    std::function<void(const PrinterStatus&)> printer_status_callback_;
    std::function<void(const PrintJob&)> job_status_callback_;
    std::function<void(const MaintenanceAlert&)> alert_callback_;
    std::function<void(const std::string&, const std::string&)> error_callback_;

    // Internal helper functions
    void scheduler_thread_func();
    void monitor_thread_func();
    void maintenance_thread_func();
    void process_scheduled_jobs();
    void monitor_printer_health();
    void check_maintenance_alerts();

    // Job scheduling helpers
    bool can_assign_job(const PrintJob& job, const PrinterStatus& printer) const;
    double calculate_job_priority_score(const PrintJob& job) const;
    double calculate_printer_suitability(const PrintJob& job, const PrinterStatus& printer) const;
    std::vector<PrintJob> get_pending_jobs() const;

    // Health monitoring helpers
    bool is_printer_responsive(const std::string& printer_id) const;
    void log_printer_error(const std::string& printer_id, const std::string& error);
    void create_health_alert(const std::string& printer_id, const std::string& message);

    // Load balancing helpers
    std::vector<std::string> get_candidate_printers(const PrintJob& job) const;
    std::string select_by_round_robin(const std::vector<std::string>& candidates) const;
    std::string select_by_least_busy(const std::vector<std::string>& candidates) const;
    std::string select_by_fastest_first(const std::vector<std::string>& candidates) const;

    // Maintenance helpers
    void check_print_hours_maintenance();
    void check_error_threshold_maintenance();
    void check_performance_degradation();
    void schedule_predictive_maintenance();

    // Resource management helpers
    bool check_filament_availability(const PrintJob& job) const;
    bool check_printer_capability(const PrintJob& job, const PrinterStatus& printer) const;
    bool check_time_constraints(const PrintJob& job) const;

    // Validation helpers
    bool validate_printer_info(const PrinterStatus& printer) const;
    bool validate_job_info(const PrintJob& job) const;
    bool validate_maintenance_alert(const MaintenanceAlert& alert) const;

    // Utility functions
    std::string generate_job_id() const;
    std::string generate_alert_id() const;
    std::chrono::system_clock::time_point calculate_job_duration(const PrintJob& job) const;
    double calculate_filament_usage(const PrintJob& job) const;
};

// Helper functions
std::string state_to_string(FleetManagementSystem::PrinterStatus::State state);
FleetManagementSystem::PrinterStatus::State string_to_state(const std::string& str);
std::string priority_to_string(FleetManagementSystem::PrintJob::Priority priority);
FleetManagementSystem::PrintJob::Priority string_to_priority(const std::string& str);
std::string status_to_string(FleetManagementSystem::PrintJob::Status status);
FleetManagementSystem::PrintJob::Status string_to_status(const std::string& str);
std::string severity_to_string(FleetManagementSystem::MaintenanceAlert::Severity severity);
FleetManagementSystem::MaintenanceAlert::Severity string_to_severity(const std::string& str);

} // namespace enterprise
} // namespace turbo_snail