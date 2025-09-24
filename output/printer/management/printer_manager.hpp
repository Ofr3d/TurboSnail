#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <set>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>
#include <functional>

#include <boost/asio.hpp>
#include <nlohmann/json.hpp>

#include "../discovery/printer_discovery_manager.hpp"
#include "../communication/printer_interface.hpp"
#include "../communication/printer_status.hpp"
#include "../../config/printers/printer_profile.hpp"

namespace turbo_snail::printer::management {

// Printer health status
enum class PrinterHealth {
    EXCELLENT,
    GOOD,
    FAIR,
    POOR,
    CRITICAL,
    UNKNOWN
};

// Printer maintenance status
struct MaintenanceStatus {
    bool bed_leveling_needed = false;
    bool nozzle_cleaning_needed = false;
    bool filament_sensor_check = false;
    bool belt_tension_check = false;
    bool firmware_update_available = false;
    bool calibration_needed = false;
    std::chrono::system_clock::time_point last_maintenance;
    int hours_since_maintenance = 0;
};

// Printer performance metrics
struct PerformanceMetrics {
    double average_print_time = 0.0;
    double success_rate = 0.0;
    int total_prints = 0;
    int failed_prints = 0;
    double filament_efficiency = 0.0;
    double temperature_stability = 0.0;
    std::chrono::system_clock::time_point last_print;
    std::chrono::hours uptime{0};
};

// Printer usage statistics
struct UsageStatistics {
    int total_print_jobs = 0;
    double total_filament_used = 0.0; // grams
    double total_print_time = 0.0; // hours
    std::map<std::string, int> material_usage; // material -> grams
    std::map<std::string, int> print_history; // date -> successful_prints
    std::chrono::system_clock::time_point first_use;
    std::chrono::system_clock::time_point last_use;
};

// Managed printer information
struct ManagedPrinter {
    std::string id;
    std::string name;
    std::string manufacturer;
    std::string model;
    std::string firmware_version;

    // Connection details
    std::string ip_address;
    int port = 80;
    std::string serial_port;
    std::string connection_type;

    // Status
    PrinterHealth health = PrinterHealth::UNKNOWN;
    bool is_online = false;
    bool is_printing = false;
    bool is_available = true;
    std::chrono::system_clock::time_point last_seen;
    std::chrono::system_clock::time_point last_health_check;

    // Maintenance and performance
    MaintenanceStatus maintenance;
    PerformanceMetrics performance;
    UsageStatistics usage;

    // Configuration
    std::string profile_name;
    std::map<std::string, std::string> settings;
    std::vector<std::string> capabilities;

    // Location and grouping
    std::string location;
    std::string group;
    std::map<std::string, std::string> tags;

    // Convert to/from basic printer info
    PrinterInfo to_printer_info() const;
    static ManagedPrinter from_printer_info(const PrinterInfo& info);
};

// Printer alert levels
enum class AlertLevel {
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

// Printer alert
struct PrinterAlert {
    std::string id;
    std::string printer_id;
    AlertLevel level = AlertLevel::INFO;
    std::string title;
    std::string message;
    std::string category;
    std::chrono::system_clock::time_point timestamp;
    bool is_resolved = false;
    std::string resolution_notes;

    // Action items
    std::vector<std::string> recommended_actions;
    bool requires_attention = false;
};

// Print job queue item
struct QueueItem {
    std::string id;
    std::string printer_id;
    std::string name;
    std::string gcode_file_path;
    std::string filament_type;
    std::chrono::system_clock::time_point queued_at;
    std::chrono::system_clock::time_point estimated_start;
    std::chrono::seconds estimated_duration{0};

    // Priority and scheduling
    int priority = 0;
    bool is_scheduled = false;
    std::string depends_on_job_id;

    // Status
    bool is_processing = false;
    bool is_completed = false;
    bool is_failed = false;
    std::string error_message;

    // Print settings
    std::map<std::string, std::string> print_settings;
};

// Main printer management system
class PrinterManager {
public:
    static PrinterManager& instance();

    // Initialization
    void initialize();
    void shutdown();

    // Printer management
    bool add_printer(const ManagedPrinter& printer);
    bool remove_printer(const std::string& printer_id);
    bool update_printer(const std::string& printer_id, const ManagedPrinter& updates);
    ManagedPrinter get_printer(const std::string& printer_id) const;
    std::vector<ManagedPrinter> get_all_printers() const;
    std::vector<ManagedPrinter> get_printers_by_group(const std::string& group) const;
    std::vector<ManagedPrinter> get_available_printers() const;

    // Printer status monitoring
    bool start_monitoring(const std::string& printer_id);
    bool stop_monitoring(const std::string& printer_id);
    bool is_monitoring(const std::string& printer_id) const;
    PrinterHealth get_printer_health(const std::string& printer_id) const;
    MaintenanceStatus get_maintenance_status(const std::string& printer_id) const;
    PerformanceMetrics get_performance_metrics(const std::string& printer_id) const;

    // Printer control
    bool connect_to_printer(const std::string& printer_id);
    bool disconnect_from_printer(const std::string& printer_id);
    bool is_printer_connected(const std::string& printer_id) const;
    bool send_command(const std::string& printer_id, const std::string& command);
    bool execute_gcode(const std::string& printer_id, const std::string& gcode);

    // Print job management
    std::string enqueue_print_job(const QueueItem& job);
    bool dequeue_print_job(const std::string& job_id);
    QueueItem get_queue_item(const std::string& job_id) const;
    std::vector<QueueItem> get_print_queue(const std::string& printer_id = "") const;
    bool prioritize_job(const std::string& job_id, int priority);
    bool schedule_job(const std::string& job_id, const std::chrono::system_clock::time_point& start_time);

    // Alert management
    std::vector<PrinterAlert> get_alerts(const std::string& printer_id = "") const;
    bool create_alert(const PrinterAlert& alert);
    bool resolve_alert(const std::string& alert_id, const std::string& resolution_notes);
    bool dismiss_alert(const std::string& alert_id);
    std::vector<PrinterAlert> get_unresolved_alerts() const;

    // Maintenance and health
    bool run_maintenance_check(const std::string& printer_id);
    bool schedule_maintenance(const std::string& printer_id, const std::chrono::system_clock::time_point& time);
    bool update_maintenance_status(const std::string& printer_id, const MaintenanceStatus& status);
    std::vector<std::string> get_maintenance_recommendations(const std::string& printer_id) const;

    // Printer grouping and organization
    bool create_group(const std::string& group_name, const std::vector<std::string>& printer_ids);
    bool add_to_group(const std::string& printer_id, const std::string& group_name);
    bool remove_from_group(const std::string& printer_id, const std::string& group_name);
    std::vector<std::string> get_groups() const;
    std::vector<ManagedPrinter> get_group_printers(const std::string& group_name) const;

    // Configuration management
    bool sync_printer_config(const std::string& printer_id);
    bool update_printer_settings(const std::string& printer_id, const std::map<std::string, std::string>& settings);
    std::map<std::string, std::string> get_printer_settings(const std::string& printer_id) const;
    bool export_printer_config(const std::string& printer_id, const std::string& file_path) const;
    bool import_printer_config(const std::string& printer_id, const std::string& file_path);

    // Event callbacks
    using PrinterStatusCallback = std::function<void(const std::string&, PrinterHealth)>;
    using AlertCallback = std::function<void(const PrinterAlert&)>;
    using PrintJobCallback = std::function<void(const QueueItem&)>;
    using MaintenanceCallback = std::function<void(const std::string&, const MaintenanceStatus&)>;

    void set_printer_status_callback(PrinterStatusCallback callback);
    void set_alert_callback(AlertCallback callback);
    void set_print_job_callback(PrintJobCallback callback);
    void set_maintenance_callback(MaintenanceCallback callback);

    // Analytics and reporting
    std::map<std::string, PerformanceMetrics> get_performance_report() const;
    std::map<std::string, UsageStatistics> get_usage_report() const;
    std::vector<std::string> get_system_recommendations() const;
    bool generate_report(const std::string& file_path) const;

    // Configuration
    void set_monitoring_interval(const std::chrono::seconds& interval);
    void set_health_check_interval(const std::chrono::seconds& interval);
    void enable_auto_maintenance(bool enable);
    void enable_alert_notifications(bool enable);

private:
    PrinterManager() = default;
    ~PrinterManager();

    // Printer storage
    std::map<std::string, ManagedPrinter> printers_;
    mutable std::mutex printers_mutex_;

    // Monitoring state
    std::map<std::string, std::unique_ptr<IPrinter>> active_connections_;
    std::set<std::string> monitored_printers_;
    std::atomic<bool> monitoring_active_{false};

    // Print queue
    std::map<std::string, QueueItem> print_queue_;
    mutable std::mutex queue_mutex_;

    // Alerts
    std::vector<PrinterAlert> alerts_;
    mutable std::mutex alerts_mutex_;

    // Groups
    std::map<std::string, std::vector<std::string>> groups_;
    mutable std::mutex groups_mutex_;

    // Configuration
    std::chrono::seconds monitoring_interval_{30};
    std::chrono::seconds health_check_interval_{300}; // 5 minutes
    bool auto_maintenance_enabled_{false};
    bool alert_notifications_enabled_{true};

    // Background threads
    std::thread monitoring_thread_;
    std::thread health_check_thread_;
    std::thread queue_processor_thread_;
    std::atomic<bool> running_{false};

    // Event callbacks
    PrinterStatusCallback printer_status_callback_;
    AlertCallback alert_callback_;
    PrintJobCallback print_job_callback_;
    MaintenanceCallback maintenance_callback_;

    // Private methods
    void monitoring_worker();
    void health_check_worker();
    void queue_processor_worker();

    // Health assessment
    PrinterHealth assess_printer_health(const ManagedPrinter& printer) const;
    MaintenanceStatus check_maintenance_needs(const ManagedPrinter& printer) const;
    PerformanceMetrics calculate_performance_metrics(const ManagedPrinter& printer) const;

    // Alert management
    void check_for_alerts(const std::string& printer_id, const ManagedPrinter& printer);
    void create_auto_alert(const std::string& printer_id, AlertLevel level,
                          const std::string& title, const std::string& message);

    // Print queue processing
    void process_print_queue();
    bool start_print_job(const QueueItem& job);
    void update_job_status(const std::string& job_id, bool completed, const std::string& error = "");

    // Persistence
    void load_configuration();
    void save_configuration();
    void load_print_queue();
    void save_print_queue();

    // Utility methods
    std::string generate_printer_id() const;
    std::string generate_alert_id() const;
    std::string generate_job_id() const;
    bool validate_printer(const ManagedPrinter& printer) const;
    void emit_status_event(const std::string& printer_id, PrinterHealth health);
    void emit_alert_event(const PrinterAlert& alert);
    void emit_job_event(const QueueItem& job);
    void emit_maintenance_event(const std::string& printer_id, const MaintenanceStatus& status);
};

// Printer scheduler for advanced job management
class PrinterScheduler {
public:
    struct ScheduleRule {
        std::string name;
        std::string printer_id;
        std::string group_id;
        std::vector<int> days_of_week; // 0-6 (Sunday-Saturday)
        std::chrono::hours start_time;
        std::chrono::hours end_time;
        int max_concurrent_jobs = 1;
        std::vector<std::string> allowed_materials;
        bool enabled = true;
    };

    static PrinterScheduler& instance();

    // Scheduling rules
    bool add_schedule_rule(const ScheduleRule& rule);
    bool remove_schedule_rule(const std::string& rule_name);
    std::vector<ScheduleRule> get_schedule_rules() const;
    bool enable_schedule_rule(const std::string& rule_name, bool enable);

    // Job scheduling
    bool schedule_print_job(const std::string& job_id, const std::chrono::system_clock::time_point& time);
    bool schedule_print_job_with_rule(const std::string& job_id, const std::string& rule_name);
    std::chrono::system_clock::time_point get_next_available_slot(const std::string& printer_id) const;

    // Schedule optimization
    void optimize_schedule();
    std::map<std::string, std::chrono::system_clock::time_point> get_optimal_schedule(
        const std::vector<std::string>& job_ids) const;

    // Schedule management
    void start_scheduler();
    void stop_scheduler();
    bool is_scheduler_running() const;

private:
    PrinterScheduler() = default;

    // Schedule rules
    std::map<std::string, ScheduleRule> schedule_rules_;
    mutable std::mutex rules_mutex_;

    // Scheduled jobs
    std::map<std::string, std::chrono::system_clock::time_point> scheduled_jobs_;
    mutable std::mutex jobs_mutex_;

    // Scheduler thread
    std::thread scheduler_thread_;
    std::atomic<bool> running_{false};

    // Private methods
    void scheduler_worker();
    bool is_scheduled_now(const ScheduleRule& rule) const;
    std::vector<std::string> find_available_printers(const ScheduleRule& rule) const;
};

} // namespace turbo_snail::printer::management