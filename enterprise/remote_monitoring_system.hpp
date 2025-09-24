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
#include <queue>
#include <future>
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

namespace turbo_snail {
namespace enterprise {

/**
 * Remote Monitoring System with Real-time Printer Status Tracking
 *
 * Provides comprehensive remote monitoring capabilities including:
 * - Real-time printer status tracking
 * - Print progress monitoring
 * - Quality assurance monitoring
 * - Predictive maintenance alerts
 * - WebSocket-based real-time updates
 * - Multi-tenant monitoring
 * - Advanced analytics and reporting
 */

struct PrinterTelemetry {
    std::string printer_id;
    std::string printer_name;
    std::string tenant_id;
    std::chrono::system_clock::time_point timestamp;

    // Status information
    enum class Status {
        OFFLINE,
        IDLE,
        PRINTING,
        PAUSED,
        ERROR,
        MAINTENANCE,
        UPDATING,
        CALIBRATING
    };
    Status current_status = Status::OFFLINE;

    // Current job information
    std::string current_job_id;
    std::string current_file;
    double job_progress = 0.0;
    std::chrono::system_clock::time_point job_started_at;
    std::chrono::system_clock::time_point estimated_completion;
    int current_layer = 0;
    int total_layers = 0;

    // Temperature data
    struct TemperatureData {
        double hotend_temp = 0.0;
        double hotend_target = 0.0;
        double bed_temp = 0.0;
        double bed_target = 0.0;
        double chamber_temp = 0.0;
        std::chrono::system_clock::time_point measured_at;
    };
    TemperatureData temperature_data;

    // Motion data
    struct MotionData {
        double print_speed = 0.0;
        double travel_speed = 0.0;
        double acceleration = 0.0;
        double jerk = 0.0;
        std::string coordinate_system;
    };
    MotionData motion_data;

    // Material data
    struct MaterialData {
        std::string filament_type;
        double filament_remaining_mm = 0.0;
        double filament_used_mm = 0.0;
        double filament_flow_rate = 100.0;
        std::chrono::system_clock::time_point filament_loaded_at;
    };
    MaterialData material_data;

    // Quality metrics
    struct QualityMetrics {
        double layer_variance = 0.0;
        double extrusion_variance = 0.0;
        double temperature_variance = 0.0;
        double vibration_level = 0.0;
        double quality_score = 100.0;
        std::vector<std::string> quality_issues;
    };
    QualityMetrics quality_metrics;

    // Network and performance
    struct NetworkData {
        std::string ip_address;
        int port = 0;
        double network_latency = 0.0;
        double packet_loss = 0.0;
        bool is_connected = false;
    };
    NetworkData network_data;

    // Maintenance data
    struct MaintenanceData {
        double total_print_hours = 0.0;
        int total_prints_completed = 0;
        std::chrono::system_clock::time_point last_maintenance;
        std::chrono::system_clock::time_point next_maintenance;
        std::vector<std::string> maintenance_alerts;
    };
    MaintenanceData maintenance_data;

    // Error information
    struct ErrorData {
        bool has_error = false;
        std::string error_message;
        int error_code = 0;
        std::chrono::system_clock::time_point error_occurred_at;
        int error_count = 0;
    };
    ErrorData error_data;
};

struct MonitoringAlert {
    enum class Severity {
        INFO,
        WARNING,
        CRITICAL,
        EMERGENCY
    };

    enum class Type {
        STATUS_CHANGE,
        TEMPERATURE_DEVIATION,
        MATERIAL_LOW,
        QUALITY_DEGRADATION,
        NETWORK_ISSUE,
        MAINTENANCE_REQUIRED,
        ERROR_OCCURRED,
        PERFORMANCE_DEGRADATION
    };

    std::string alert_id;
    std::string printer_id;
    std::string tenant_id;
    Severity severity;
    Type alert_type;
    std::string title;
    std::string message;
    std::string recommended_action;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point deadline;
    bool is_acknowledged = false;
    bool is_resolved = false;
    std::string acknowledged_by;
    std::chrono::system_clock::time_point acknowledged_at;
    std::map<std::string, std::string> metadata;
};

struct MonitoringConfig {
    // Real-time monitoring
    bool enable_real_time_monitoring = true;
    int monitoring_interval = 5; // seconds
    int telemetry_retention_hours = 168; // 7 days
    int max_telemetry_points = 10000;

    // Alert thresholds
    double temperature_threshold = 10.0; // degrees deviation
    double quality_threshold = 80.0; // quality score
    double network_latency_threshold = 1000.0; // milliseconds
    double packet_loss_threshold = 5.0; // percentage
    double material_low_threshold = 500.0; // mm remaining

    // Predictive maintenance
    bool enable_predictive_maintenance = true;
    double print_hours_threshold = 500.0;
    int error_count_threshold = 5;
    std::chrono::hours maintenance_prediction_window = std::chrono::hours(24);

    // WebSocket configuration
    int websocket_port = 9000;
    int max_websocket_connections = 1000;
    bool enable_websocket_compression = true;
    int websocket_timeout = 300; // seconds

    // Quality monitoring
    bool enable_quality_monitoring = true;
    int quality_check_interval = 30; // seconds
    std::vector<std::string> quality_metrics_enabled = {
        "layer_variance", "extrusion_variance", "temperature_variance", "vibration_level"
    };

    // Data storage
    bool enable_data_persistence = true;
    std::string database_connection_string;
    int data_retention_days = 30;

    // Multi-tenant configuration
    bool enable_tenant_isolation = true;
    int max_printers_per_tenant = 100;
    int max_alerts_per_tenant = 1000;

    // Security
    bool require_authentication = true;
    bool enable_encryption = true;
    std::vector<std::string> allowed_origins;
};

class RemoteMonitoringSystem {
public:
    using WebSocketServer = websocketpp::server<websocketpp::config::asio>;
    using WebSocketConnection = websocketpp::connection_hdl;
    using TelemetryCallback = std::function<void(const PrinterTelemetry&)>;
    using AlertCallback = std::function<void(const MonitoringAlert&)>;
    using ConnectionCallback = std::function<void(const std::string&, bool)>;

    RemoteMonitoringSystem(const MonitoringConfig& config = MonitoringConfig());
    ~RemoteMonitoringSystem();

    // System initialization
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // Printer registration and management
    bool register_printer(const std::string& printer_id, const std::string& printer_name, const std::string& tenant_id);
    bool unregister_printer(const std::string& printer_id);
    bool update_printer_status(const std::string& printer_id, const PrinterTelemetry& telemetry);
    PrinterTelemetry get_printer_telemetry(const std::string& printer_id) const;
    std::vector<PrinterTelemetry> get_all_printers_telemetry() const;
    std::vector<PrinterTelemetry> get_tenant_printers_telemetry(const std::string& tenant_id) const;
    std::vector<std::string> get_registered_printers() const;

    // Real-time monitoring
    bool start_monitoring(const std::string& printer_id);
    bool stop_monitoring(const std::string& printer_id);
    bool is_monitoring(const std::string& printer_id) const;
    std::vector<std::string> get_monitored_printers() const;

    // WebSocket management
    bool start_websocket_server();
    void stop_websocket_server();
    bool is_websocket_server_running() const;
    std::vector<std::string> get_connected_clients() const;
    bool broadcast_telemetry(const PrinterTelemetry& telemetry);
    bool send_telemetry_to_client(const std::string& client_id, const PrinterTelemetry& telemetry);

    // Alert management
    std::string create_alert(const MonitoringAlert& alert);
    bool acknowledge_alert(const std::string& alert_id, const std::string& user_id);
    bool resolve_alert(const std::string& alert_id);
    std::vector<MonitoringAlert> get_active_alerts() const;
    std::vector<MonitoringAlert> get_printer_alerts(const std::string& printer_id) const;
    std::vector<MonitoringAlert> get_tenant_alerts(const std::string& tenant_id) const;
    std::vector<MonitoringAlert> get_alerts_by_severity(MonitoringAlert::Severity severity) const;
    std::vector<MonitoringAlert> get_alerts_by_type(MonitoringAlert::Type type) const;

    // Quality monitoring
    bool start_quality_monitoring(const std::string& printer_id);
    bool stop_quality_monitoring(const std::string& printer_id);
    bool update_quality_metrics(const std::string& printer_id, const PrinterTelemetry::QualityMetrics& metrics);
    std::vector<std::string> get_quality_issues(const std::string& printer_id) const;
    double calculate_quality_score(const std::string& printer_id) const;

    // Predictive maintenance
    bool enable_predictive_maintenance(const std::string& printer_id);
    bool disable_predictive_maintenance(const std::string& printer_id);
    std::chrono::system_clock::time_point predict_next_maintenance(const std::string& printer_id) const;
    double predict_failure_probability(const std::string& printer_id) const;
    std::vector<std::string> get_maintenance_recommendations(const std::string& printer_id) const;

    // Data analytics and reporting
    std::map<std::string, double> generate_printer_analytics(const std::string& printer_id) const;
    std::map<std::string, double> generate_tenant_analytics(const std::string& tenant_id) const;
    std::map<std::string, std::vector<std::chrono::system_clock::time_point>> get_telemetry_history(
        const std::string& printer_id, const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) const;
    bool export_telemetry_data(const std::string& printer_id, const std::string& filepath, const std::string& format = "csv");

    // Configuration management
    void update_config(const MonitoringConfig& config);
    MonitoringConfig get_config() const;
    bool save_config(const std::string& filepath) const;
    bool load_config(const std::string& filepath);

    // Event handling and callbacks
    void set_telemetry_callback(TelemetryCallback callback);
    void set_alert_callback(AlertCallback callback);
    void set_connection_callback(ConnectionCallback callback);
    void set_error_callback(std::function<void(const std::string&, const std::string&)> callback);

    // Health monitoring
    bool check_system_health();
    std::map<std::string, bool> get_component_health_status() const;
    std::vector<std::string> get_active_system_alerts() const;
    bool perform_health_check();

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Configuration
    MonitoringConfig config_;
    bool initialized_ = false;

    // Data storage
    std::map<std::string, PrinterTelemetry> printers_telemetry_;
    std::map<std::string, std::vector<PrinterTelemetry>> telemetry_history_;
    std::map<std::string, MonitoringAlert> alerts_;
    std::set<std::string> monitored_printers_;
    std::set<std::string> quality_monitored_printers_;

    // WebSocket server
    std::unique_ptr<WebSocketServer> websocket_server_;
    std::thread websocket_thread_;
    std::map<WebSocketConnection, std::string> websocket_clients_;
    std::map<std::string, std::set<WebSocketConnection>> printer_subscribers_;

    // Threading
    std::atomic<bool> should_stop_;
    std::thread monitoring_thread_;
    std::thread alert_thread_;
    std::thread quality_thread_;
    std::thread maintenance_thread_;
    std::thread cleanup_thread_;

    // Synchronization
    mutable std::mutex telemetry_mutex_;
    mutable std::mutex alerts_mutex_;
    mutable std::mutex websocket_mutex_;
    mutable std::mutex clients_mutex_;
    std::condition_variable telemetry_cv_;

    // Callbacks
    TelemetryCallback telemetry_callback_;
    AlertCallback alert_callback_;
    ConnectionCallback connection_callback_;
    std::function<void(const std::string&, const std::string&)> error_callback_;

    // Internal helper functions
    void monitoring_thread_func();
    void alert_thread_func();
    void quality_thread_func();
    void maintenance_thread_func();
    void cleanup_thread_func();
    void websocket_thread_func();

    // WebSocket helpers
    void on_websocket_open(WebSocketConnection hdl);
    void on_websocket_close(WebSocketConnection hdl);
    void on_websocket_message(WebSocketConnection hdl, WebSocketServer::message_ptr msg);
    void handle_websocket_error(WebSocketConnection hdl);
    bool validate_websocket_origin(const std::string& origin);

    // Monitoring helpers
    void collect_telemetry_data();
    void analyze_telemetry_data(const std::string& printer_id);
    void check_quality_metrics(const std::string& printer_id);
    void predict_maintenance_needs(const std::string& printer_id);

    // Alert helpers
    void check_alert_conditions(const PrinterTelemetry& telemetry);
    bool create_alert_from_telemetry(const PrinterTelemetry& telemetry, MonitoringAlert::Type type,
                                     MonitoringAlert::Severity severity, const std::string& message);
    void process_alert_queue();
    void escalate_alert(const std::string& alert_id);

    // Quality monitoring helpers
    void perform_quality_checks(const std::string& printer_id);
    double calculate_quality_variance(const std::string& printer_id, const std::string& metric) const;
    std::vector<std::string> detect_quality_issues(const PrinterTelemetry::QualityMetrics& metrics);

    // Predictive maintenance helpers
    void analyze_printer_health(const std::string& printer_id);
    double calculate_failure_risk(const std::string& printer_id) const;
    std::vector<std::string> generate_maintenance_suggestions(const std::string& printer_id) const;

    // Data persistence helpers
    bool save_telemetry_to_database(const PrinterTelemetry& telemetry);
    bool load_telemetry_from_database(const std::string& printer_id, std::vector<PrinterTelemetry>& telemetry);
    bool cleanup_old_telemetry_data();
    bool compress_old_telemetry_data();

    // Security helpers
    bool authenticate_client(const std::string& token);
    bool validate_tenant_access(const std::string& tenant_id, const std::string& printer_id);
    bool authorize_client(const std::string& client_id, const std::string& printer_id);

    // Utility functions
    std::string generate_alert_id() const;
    std::string generate_client_id() const;
    std::string telemetry_to_json(const PrinterTelemetry& telemetry) const;
    PrinterTelemetry json_to_telemetry(const std::string& json) const;
    std::string alert_to_json(const MonitoringAlert& alert) const;
    MonitoringAlert json_to_alert(const std::string& json) const;
    std::chrono::system_clock::time_point get_current_time() const;
    bool is_threshold_exceeded(double value, double threshold, const std::string& comparison_type = "greater") const;
};

// Helper functions
std::string status_to_string(PrinterTelemetry::Status status);
PrinterTelemetry::Status string_to_status(const std::string& str);
std::string severity_to_string(MonitoringAlert::Severity severity);
MonitoringAlert::Severity string_to_severity(const std::string& str);
std::string alert_type_to_string(MonitoringAlert::Type type);
MonitoringAlert::Type string_to_alert_type(const std::string& str);
std::string format_timestamp(const std::chrono::system_clock::time_point& timestamp);
std::chrono::system_clock::time_point parse_timestamp(const std::string& timestamp_str);

} // namespace enterprise
} // namespace turbo_snail