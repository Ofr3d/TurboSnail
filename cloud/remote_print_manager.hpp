/**
 * @file remote_print_manager.hpp
 * @brief Remote Print Management System with Real-time Monitoring
 *
 * Provides comprehensive remote print management capabilities including:
 * - Real-time print monitoring and control
 * - Multi-printer management
 * - Print farm coordination
 * - Queue management and scheduling
 * - Remote diagnostics and troubleshooting
 * - Mobile app integration
 * - Print quality monitoring
 *
 * @author TurboSnail Cloud Integration Team
 */

#pragma once

#include "cloud_integration_framework.hpp"
#include <unordered_map>
#include <queue>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <websocketpp/client.hpp>
#include <websocketpp/config/asio_client.hpp>

namespace TurboSnail {
namespace Cloud {

// Forward declarations
class PrintQueueManager;
class PrinterMonitor;
class PrintQualityAnalyzer;
class RemoteDiagnosticsManager;

/**
 * @brief Remote print states
 */
enum class RemotePrintState {
    QUEUED,         // Print is in queue
    PREPARING,      // Preparing to print
    PRINTING,       // Currently printing
    PAUSED,         // Print is paused
    RESUMING,       // Resuming from pause
    COMPLETED,      // Print completed successfully
    FAILED,         // Print failed
    CANCELLED,      // Print was cancelled
    WAITING_USER,   // Waiting for user intervention
    MAINTENANCE,    // Printer in maintenance mode
    UPDATING,       // Printer firmware updating
    OFFLINE         // Printer is offline
};

/**
 * @brief Print priority levels
 */
enum class PrintPriority {
    LOW,            // Low priority, can be delayed
    NORMAL,         // Normal priority
    HIGH,           // High priority, should print soon
    URGENT,         // Urgent priority, print ASAP
    CRITICAL        // Critical priority, interrupt current print
};

/**
 * @brief Remote print job with comprehensive metadata
 */
struct RemotePrintJob {
    std::string job_id;
    std::string user_id;
    std::string project_id;
    std::string model_file_id;
    std::string gcode_file_id;

    // Print configuration
    PrintConfig print_config;
    std::string printer_profile;
    std::string material_profile;

    // Print parameters
    PrintPriority priority = PrintPriority::NORMAL;
    int copies = 1;
    std::chrono::system_clock::time_point scheduled_time;
    std::chrono::system_clock::time_point deadline;

    // Status tracking
    RemotePrintState state = RemotePrintState::QUEUED;
    double progress = 0.0;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point estimated_completion;
    std::chrono::system_clock::time_point actual_completion;

    // Print results
    bool completed_successfully = false;
    double filament_used_mm = 0.0;
    double print_time_hours = 0.0;
    std::string failure_reason;

    // Quality metrics
    struct QualityMetrics {
        double layer_adhesion_score = 0.0;
        double dimensional_accuracy = 0.0;
        double surface_quality_score = 0.0;
        std::vector<std::string> quality_issues;
        int user_rating = 0;
        std::string ai_quality_assessment;
    } quality_metrics;

    // Resource tracking
    double estimated_filament_usage = 0.0;
    double estimated_print_time = 0.0;
    double cost_estimate = 0.0;

    // User interactions
    bool user_notified = false;
    std::vector<std::string> user_actions;
    std::string user_notes;

    // Cloud metadata
    std::string printer_id;
    std::string location;
    bool is_public = false;
    std::vector<std::string> tags;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
};

/**
 * @brief Remote printer information and status
 */
struct RemotePrinter {
    std::string printer_id;
    std::string printer_name;
    std::string printer_model;
    std::string firmware_version;
    std::string location;

    // Connection status
    bool is_online = false;
    std::chrono::system_clock::time_point last_seen;
    std::string connection_type; // "local", "remote", "cloud"

    // Current status
    RemotePrintState current_state = RemotePrintState::OFFLINE;
    std::string current_job_id;
    double current_progress = 0.0;
    double current_temperature_bed = 0.0;
    double current_temperature_nozzle = 0.0;

    // Capabilities
    std::vector<std::string> supported_materials;
    double build_volume_x = 0.0;
    double build_volume_y = 0.0;
    double build_volume_z = 0.0;
    bool has_camera = false;
    bool has_filament_sensor = true;
    bool has_auto_bed_leveling = false;

    // Maintenance status
    struct MaintenanceInfo {
        double total_print_hours = 0.0;
        std::chrono::system_clock::time_point last_maintenance;
        std::string maintenance_due_status; // "good", "warning", "overdue"
        std::vector<std::string> maintenance_tasks;
    } maintenance;

    // Network information
    std::string ip_address;
    int websocket_port = 0;
    std::string api_version;

    // User and access
    std::string owner_id;
    std::vector<std::string> authorized_users;
    bool is_shared = false;

    // Health monitoring
    struct HealthStatus {
        bool is_healthy = true;
        std::vector<std::string> health_issues;
        double health_score = 100.0;
        std::chrono::system_clock::time_point last_health_check;
    } health;
};

/**
 * @brief Print queue with advanced scheduling
 */
struct PrintQueue {
    std::string queue_id;
    std::string name;
    std::string description;

    // Queue configuration
    bool is_active = true;
    int max_concurrent_jobs = 1;
    PrintPriority min_priority = PrintPriority::NORMAL;
    std::vector<std::string> authorized_printers;
    std::vector<std::string> authorized_users;

    // Scheduling rules
    std::chrono::system_clock::time_point operating_hours_start;
    std::chrono::system_clock::time_point operating_hours_end;
    bool allow_weekend_printing = true;
    bool allow_night_printing = true;

    // Queue status
    std::queue<std::string> pending_jobs;
    std::vector<std::string> active_jobs;
    std::vector<std::string> completed_jobs;
    std::vector<std::string> failed_jobs;

    // Statistics
    size_t total_jobs_processed = 0;
    double average_wait_time = 0.0;
    double average_print_time = 0.0;
    double success_rate = 0.0;

    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
};

/**
 * @brief Remote Print Manager
 *
 * Manages remote printing operations with real-time monitoring and control.
 */
class RemotePrintManager {
public:
    struct RemotePrintConfig {
        // API endpoints
        std::string print_api_endpoint;
        std::string monitoring_endpoint;
        std::string websocket_endpoint;

        // Connection settings
        std::chrono::seconds connection_timeout{30};
        std::chrono::seconds heartbeat_interval{30};
        int max_reconnection_attempts = 5;

        // Queue settings
        size_t max_queue_size = 100;
        std::chrono::seconds job_timeout{3600}; // 1 hour
        bool enable_auto_retry = true;
        int max_retry_attempts = 3;

        // Monitoring settings
        std::chrono::seconds monitoring_interval{5}; // 5 seconds
        bool enable_video_monitoring = true;
        bool enable_quality_analysis = true;

        // Notification settings
        bool enable_notifications = true;
        std::vector<std::string> notification_channels; // "email", "push", "sms"

        // Advanced features
        bool enable_predictive_maintenance = true;
        bool enable_ai_optimization = true;
        bool enable_cloud_rendering = false;
    };

    explicit RemotePrintManager(const RemotePrintConfig& config);
    ~RemotePrintManager();

    bool initialize();
    bool shutdown();
    bool is_initialized() const { return initialized_; }

    // Print job management
    std::string submit_print_job(const RemotePrintJob& job);
    bool cancel_print_job(const std::string& job_id);
    bool pause_print_job(const std::string& job_id);
    bool resume_print_job(const std::string& job_id);

    // Print job querying
    std::optional<RemotePrintJob> get_print_job(const std::string& job_id);
    std::vector<RemotePrintJob> get_user_print_jobs(const std::string& user_id, int limit = 50);
    std::vector<RemotePrintJob> get_active_jobs(const std::string& printer_id = "");

    // Printer management
    bool register_printer(const RemotePrinter& printer);
    bool unregister_printer(const std::string& printer_id);
    bool update_printer_status(const std::string& printer_id, const RemotePrinter& status);

    std::optional<RemotePrinter> get_printer(const std::string& printer_id);
    std::vector<RemotePrinter> get_available_printers(const std::string& user_id = "");
    std::vector<RemotePrinter> get_online_printers();

    // Queue management
    std::string create_print_queue(const PrintQueue& queue);
    bool delete_print_queue(const std::string& queue_id);
    bool update_print_queue(const std::string& queue_id, const PrintQueue& queue);

    std::optional<PrintQueue> get_print_queue(const std::string& queue_id);
    std::vector<PrintQueue> get_user_print_queues(const std::string& user_id);

    // Real-time monitoring
    struct PrintMonitoringData {
        std::string job_id;
        std::string printer_id;
        RemotePrintState current_state;
        double progress;
        double current_temperature_bed;
        double current_temperature_nozzle;
        double filament_remaining_mm;
        std::chrono::system_clock::time_point timestamp;
        std::map<std::string, double> sensor_data;
        std::string current_layer_info;
        std::string estimated_time_remaining;
    };

    bool start_real_time_monitoring(const std::string& job_id);
    bool stop_real_time_monitoring(const std::string& job_id);
    std::vector<PrintMonitoringData> get_monitoring_history(const std::string& job_id);

    // Print control
    bool send_gcode_command(const std::string& printer_id, const std::string& command);
    bool adjust_print_speed(const std::string& job_id, double speed_factor);
    bool adjust_temperature(const std::string& printer_id, double bed_temp, double nozzle_temp);
    bool emergency_stop(const std::string& printer_id);

    // Quality monitoring
    struct QualityAlert {
        std::string alert_id;
        std::string job_id;
        std::string alert_type; // "layer_shift", "spaghetti", "under_extrusion", etc.
        std::string description;
        double severity_score;
        std::chrono::system_clock::time_point detected_at;
        std::string recommended_action;
        bool was_resolved = false;
    };

    std::vector<QualityAlert> get_quality_alerts(const std::string& job_id);
    bool acknowledge_quality_alert(const std::string& alert_id);
    bool enable_quality_monitoring(const std::string& job_id, bool enable);

    // Video monitoring
    struct VideoStream {
        std::string stream_id;
        std::string job_id;
        std::string stream_url;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        bool is_live = false;
        std::string recording_url;
    };

    std::string start_video_stream(const std::string& job_id);
    bool stop_video_stream(const std::string& stream_id);
    std::vector<VideoStream> get_video_streams(const std::string& job_id);

    // Notifications and alerts
    bool send_notification(const std::string& user_id, const std::string& message, const std::string& type);
    bool set_notification_preferences(const std::string& user_id, const std::map<std::string, bool>& preferences);

    // Analytics and reporting
    struct PrintAnalytics {
        size_t total_jobs = 0;
        size_t successful_jobs = 0;
        size_t failed_jobs = 0;
        double average_print_time = 0.0;
        double total_filament_used = 0.0;
        double average_quality_score = 0.0;
        std::map<std::string, size_t> failure_reasons;
        std::chrono::system_clock::time_point period_start;
        std::chrono::system_clock::time_point period_end;
    };

    PrintAnalytics get_print_analytics(const std::string& user_id,
                                    const std::chrono::system_clock::time_point& start_time,
                                    const std::chrono::system_clock::time_point& end_time);

    // Predictive maintenance
    struct MaintenanceAlert {
        std::string alert_id;
        std::string printer_id;
        std::string component; // "nozzle", "bed", "belts", etc.
        std::string alert_type; // "replacement_due", "calibration_needed", "cleaning_required"
        std::string description;
        double urgency_score;
        std::chrono::system_clock::time_point predicted_failure;
        std::string recommended_action;
    };

    std::vector<MaintenanceAlert> get_maintenance_alerts(const std::string& printer_id);
    bool schedule_maintenance(const std::string& printer_id, const std::string& maintenance_type);

    // Cloud rendering
    struct RenderJob {
        std::string render_id;
        std::string model_file_id;
        std::string render_quality; // "low", "medium", "high", "ultra"
        std::string render_format; // "png", "mp4", "gif"
        std::chrono::system_clock::time_point submitted_at;
        std::chrono::system_clock::time_point completed_at;
        std::string render_url;
        bool is_completed = false;
    };

    std::string submit_render_job(const std::string& model_file_id, const std::string& quality, const std::string& format);
    std::optional<RenderJob> get_render_job(const std::string& render_id);

    // Mobile app integration
    bool enable_mobile_access(const std::string& user_id, bool enable);
    std::string generate_mobile_auth_token(const std::string& user_id);
    bool validate_mobile_token(const std::string& token);

    // Callback system
    using PrintJobCallback = std::function<void(const RemotePrintJob&)>;
    using PrinterStatusCallback = std::function<void(const RemotePrinter&)>;
    using QualityAlertCallback = std::function<void(const QualityAlert&)>;

    void set_print_job_callback(const PrintJobCallback& callback);
    void set_printer_status_callback(const PrinterStatusCallback& callback);
    void set_quality_alert_callback(const QualityAlertCallback& callback);

private:
    RemotePrintConfig config_;
    std::atomic<bool> initialized_{false};

    // Core components
    std::unique_ptr<PrintQueueManager> queue_manager_;
    std::unique_ptr<PrinterMonitor> printer_monitor_;
    std::unique_ptr<PrintQualityAnalyzer> quality_analyzer_;
    std::unique_ptr<RemoteDiagnosticsManager> diagnostics_manager_;

    // Data storage
    std::unordered_map<std::string, RemotePrintJob> active_jobs_;
    std::unordered_map<std::string, RemotePrinter> registered_printers_;
    std::unordered_map<std::string, PrintQueue> print_queues_;

    // Real-time monitoring
    std::unordered_map<std::string, std::thread> monitoring_threads_;
    std::unordered_map<std::string, std::unique_ptr<websocketpp::client<websocketpp::config::asio_tls_client>>> websocket_clients_;

    // Callbacks
    PrintJobCallback print_job_callback_;
    PrinterStatusCallback printer_status_callback_;
    QualityAlertCallback quality_alert_callback_;

    // Thread management
    std::thread heartbeat_thread_;
    std::thread queue_processor_thread_;
    std::thread maintenance_monitor_thread_;
    std::atomic<bool> running_{false};

    // Synchronization
    mutable std::mutex jobs_mutex_;
    mutable std::mutex printers_mutex_;
    mutable std::mutex queues_mutex_;
    mutable std::mutex monitoring_mutex_;

    // Private methods
    void start_background_threads();
    void stop_background_threads();
    void heartbeat_worker();
    void queue_processor_worker();
    void maintenance_monitor_worker();

    // Real-time monitoring
    void start_job_monitoring(const std::string& job_id);
    void stop_job_monitoring(const std::string& job_id);
    void monitoring_worker(const std::string& job_id);

    // WebSocket communication
    bool connect_to_printer_websocket(const std::string& printer_id);
    void handle_websocket_message(const std::string& printer_id, const std::string& message);
    void send_websocket_command(const std::string& printer_id, const std::string& command);

    // Queue processing
    void process_queues();
    bool assign_job_to_printer(const std::string& job_id, const std::string& printer_id);
    void update_job_status(const std::string& job_id, RemotePrintState new_state);

    // Quality analysis
    void analyze_print_quality(const std::string& job_id);
    bool detect_quality_issues(const PrintMonitoringData& data);
    QualityAlert generate_quality_alert(const std::string& job_id, const std::string& alert_type);

    // Maintenance prediction
    void predict_maintenance_needs();
    MaintenanceAlert generate_maintenance_alert(const std::string& printer_id, const std::string& component);

    // Notification handling
    void send_job_notification(const RemotePrintJob& job, const std::string& event_type);
    void send_quality_notification(const QualityAlert& alert);
    void send_maintenance_notification(const MaintenanceAlert& alert);

    // Validation
    bool validate_print_job(const RemotePrintJob& job);
    bool validate_printer_access(const std::string& printer_id, const std::string& user_id);
    bool validate_queue_access(const std::string& queue_id, const std::string& user_id);
};

/**
 * @brief Print Queue Manager
 *
 * Manages print queues with advanced scheduling and priority management.
 */
class PrintQueueManager {
public:
    explicit PrintQueueManager(const RemotePrintConfig& config);
    ~PrintQueueManager();

    bool add_job_to_queue(const std::string& queue_id, const std::string& job_id, PrintPriority priority);
    bool remove_job_from_queue(const std::string& queue_id, const std::string& job_id);
    std::string get_next_job(const std::string& queue_id);

    bool prioritize_job(const std::string& queue_id, const std::string& job_id, PrintPriority new_priority);
    std::vector<std::string> get_queue_jobs(const std::string& queue_id);

    // Queue scheduling
    std::string find_best_queue_for_job(const RemotePrintJob& job);
    bool is_queue_available(const std::string& queue_id);
    std::chrono::system_clock::time_point estimate_job_start_time(const std::string& job_id);

private:
    RemotePrintConfig config_;
    std::unordered_map<std::string, std::queue<std::string>> queue_jobs_;
    std::unordered_map<std::string, std::map<PrintPriority, std::vector<std::string>>> priority_queues_;
    mutable std::mutex queue_mutex_;
};

/**
 * @brief Printer Monitor
 *
 * Monitors printer status and health in real-time.
 */
class PrinterMonitor {
public:
    explicit PrinterMonitor(const RemotePrintConfig& config);
    ~PrinterMonitor();

    bool start_monitoring(const std::string& printer_id);
    bool stop_monitoring(const std::string& printer_id);

    RemotePrinter get_printer_status(const std::string& printer_id);
    std::vector<std::string> get_online_printers();

    bool update_printer_health(const std::string& printer_id, const RemotePrinter::HealthStatus& health);

private:
    RemotePrintConfig config_;
    std::unordered_map<std::string, std::thread> monitoring_threads_;
    std::unordered_map<std::string, RemotePrinter> printer_statuses_;
    mutable std::mutex monitor_mutex_;

    void monitor_worker(const std::string& printer_id);
    bool check_printer_connectivity(const std::string& printer_id);
    void analyze_printer_health(const std::string& printer_id);
};

} // namespace Cloud
} // namespace TurboSnail