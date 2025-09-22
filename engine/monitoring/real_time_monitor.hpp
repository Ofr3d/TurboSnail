/**
 * @file real_time_monitor.hpp
 * @brief Industrial-grade real-time monitoring system with live progress tracking and performance metrics
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <map>
#include <unordered_map>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <chrono>
#include <functional>
#include <variant>

#include "core/geometry/geometry_types.hpp"
#include "engine/config/print_config.hpp"
#include "engine/production/time_estimator.hpp"
#include "engine/production/material_calculator.hpp"

namespace turbo_snail {
namespace monitoring {

/**
 * @brief Real-time printer status
 */
enum class PrinterStatus {
    IDLE,
    PRINTING,
    PAUSED,
    ERROR,
    MAINTENANCE,
    CALIBRATING,
    HEATING,
    COOLING,
    HOMING,
    EMERGENCY_STOP
};

/**
 * @brief Layer progress information
 */
struct LayerProgress {
    size_t current_layer = 0;
    size_t total_layers = 0;
    double layer_progress_percent = 0.0;  // 0-100 within current layer
    double overall_progress_percent = 0.0;  // 0-100 overall
    double current_layer_time = 0.0;
    double estimated_layer_time = 0.0;
    double layer_filament_used_mm = 0.0;
    std::string layer_status;  // "printing", "retracting", "traveling", etc.
    std::chrono::system_clock::time_point layer_start_time;
};

/**
 * @brief Real-time performance metrics
 */
struct PerformanceMetrics {
    // Timing metrics
    double print_time_elapsed_hours = 0.0;
    double print_time_remaining_hours = 0.0;
    double print_time_total_hours = 0.0;
    double time_accuracy_percent = 100.0;

    // Speed metrics
    double current_speed_mm_s = 0.0;
    double avg_speed_mm_s = 0.0;
    double max_speed_mm_s = 0.0;
    double speed_efficiency_percent = 100.0;

    // Material metrics
    double filament_used_mm = 0.0;
    double filament_used_g = 0.0;
    double filament_used_cm3 = 0.0;
    double filament_remaining_mm = 0.0;
    double material_efficiency_percent = 100.0;

    // Temperature metrics
    double nozzle_temp_current = 0.0;
    double nozzle_temp_target = 0.0;
    double bed_temp_current = 0.0;
    double bed_temp_target = 0.0;
    double chamber_temp_current = 0.0;

    // Quality metrics
    double layer_quality_score = 100.0;  // 0-100
    double surface_quality_score = 100.0;
    double dimensional_accuracy_percent = 100.0;

    // System metrics
    double cpu_usage_percent = 0.0;
    double memory_usage_mb = 0.0;
    double disk_usage_percent = 0.0;
    double network_usage_mbps = 0.0;

    // Printer-specific metrics
    double stepper_x_position = 0.0;
    double stepper_y_position = 0.0;
    double stepper_z_position = 0.0;
    double extruder_position = 0.0;
    double fan_speed_percent = 0.0;
};

/**
 * @brief Alert levels and types
 */
enum class AlertLevel {
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

enum class AlertType {
    TEMPERATURE,
    MATERIAL,
    MECHANICAL,
    ELECTRICAL,
    SOFTWARE,
    QUALITY,
    PERFORMANCE,
    SAFETY
};

/**
 * @brief Alert notification
 */
struct Alert {
    std::string alert_id;
    AlertLevel level = AlertLevel::INFO;
    AlertType type = AlertType::INFO;
    std::string title;
    std::string message;
    std::string details;
    std::chrono::system_clock::time_point timestamp;
    bool acknowledged = false;
    bool resolved = false;
    std::string resolution_notes;
    std::map<std::string, std::string> metadata;

    // Auto-resolution
    bool auto_resolvable = false;
    std::function<bool()> auto_resolve_function;
    std::chrono::system_clock::time_point auto_resolve_deadline;
};

/**
 * @brief Monitoring configuration
 */
struct MonitoringConfig {
    // Update intervals
    double progress_update_interval_seconds = 1.0;
    double metrics_update_interval_seconds = 5.0;
    double alert_check_interval_seconds = 10.0;

    // Alert thresholds
    double temp_deviation_threshold = 10.0;  // °C
    double speed_deviation_threshold = 20.0;  // %
    double material_deviation_threshold = 15.0;  // %
    double time_deviation_threshold = 30.0;  // %

    // Quality thresholds
    double min_layer_quality_score = 70.0;
    double min_surface_quality_score = 80.0;
    double max_dimensional_deviation = 0.1;  // mm

    // System thresholds
    double max_cpu_usage_percent = 90.0;
    double max_memory_usage_mb = 8192;  // 8GB
    double max_disk_usage_percent = 90.0;

    // Data retention
    int history_retention_hours = 24;
    int alert_retention_days = 30;

    // Notification settings
    bool enable_email_notifications = false;
    bool enable_push_notifications = false;
    bool enable_sound_alerts = true;
    std::vector<std::string> notification_emails;

    // Logging
    bool enable_detailed_logging = true;
    bool enable_performance_logging = true;
    std::string log_directory = "./logs";
};

/**
 * @brief Historical data point
 */
struct HistoryDataPoint {
    std::chrono::system_clock::time_point timestamp;
    std::map<std::string, double> metrics;
    std::map<std::string, std::string> events;
};

/**
 * @brief Industrial-grade real-time monitoring system
 *
 * Features:
 * - Live progress tracking with layer-by-layer analysis
 * - Real-time performance metrics and quality assessment
 * - Intelligent alert system with auto-resolution
 * - Historical data analysis and trend detection
 * - Remote monitoring and notification capabilities
 * - Predictive failure detection and maintenance scheduling
 * - Integration with external monitoring systems
 */
class RealTimeMonitor {
public:
    RealTimeMonitor(const MonitoringConfig& config = MonitoringConfig());
    ~RealTimeMonitor();

    /**
     * @brief Start monitoring a print job
     * @param job_id Unique job identifier
     * @param estimated_time Estimated print time in hours
     * @param estimated_material Estimated material usage in mm
     * @return True if monitoring started successfully
     */
    bool start_monitoring(const std::string& job_id,
                         double estimated_time_hours,
                         double estimated_material_mm);

    /**
     * @brief Update progress during printing
     * @param current_layer Current layer number
     * @param total_layers Total number of layers
     * @param layer_progress Progress within current layer (0-100)
     * @param current_position Current printer position
     * @param is_extruding Whether currently extruding
     */
    void update_progress(size_t current_layer,
                        size_t total_layers,
                        double layer_progress,
                        const geometry::Point3D& current_position,
                        bool is_extruding);

    /**
     * @brief Update performance metrics
     * @param metrics Current performance data
     */
    void update_metrics(const PerformanceMetrics& metrics);

    /**
     * @brief Update printer status
     * @param status Current printer status
     * @param status_message Optional status description
     */
    void update_status(PrinterStatus status, const std::string& status_message = "");

    /**
     * @brief Add custom alert
     * @param alert Alert to add
     * @return Alert ID for tracking
     */
    std::string add_alert(const Alert& alert);

    /**
     * @brief Get current monitoring state
     */
    struct MonitoringState {
        std::string job_id;
        PrinterStatus printer_status = PrinterStatus::IDLE;
        LayerProgress layer_progress;
        PerformanceMetrics metrics;
        std::vector<Alert> active_alerts;
        std::chrono::system_clock::time_point monitoring_start_time;
        bool is_monitoring = false;
    };

    MonitoringState get_current_state() const;

    /**
     * @brief Get historical data
     * @param start_time Start of time range
     * @param end_time End of time range
     * @param metrics_to_include Specific metrics to retrieve
     * @return Historical data points
     */
    std::vector<HistoryDataPoint> get_historical_data(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time,
        const std::vector<std::string>& metrics_to_include = {}) const;

    /**
     * @brief Get alerts
     * @param level_filter Optional alert level filter
     * @param type_filter Optional alert type filter
     * @return Matching alerts
     */
    std::vector<Alert> get_alerts(AlertLevel level_filter = AlertLevel::INFO,
                                 AlertType type_filter = AlertType::INFO) const;

    /**
     * @brief Acknowledge alert
     * @param alert_id Alert to acknowledge
     * @param notes Optional acknowledgment notes
     */
    void acknowledge_alert(const std::string& alert_id, const std::string& notes = "");

    /**
     * @brief Resolve alert
     * @param alert_id Alert to resolve
     * @param resolution_notes Resolution details
     */
    void resolve_alert(const std::string& alert_id, const std::string& resolution_notes = "");

    /**
     * @brief Predict print completion time
     * @return Predicted completion time
     */
    std::chrono::system_clock::time_point predict_completion_time() const;

    /**
     * @brief Estimate print quality in real-time
     * @return Quality assessment (0-100)
     */
    double estimate_print_quality() const;

    /**
     * @brief Detect anomalies and potential issues
     * @return List of detected anomalies
     */
    std::vector<std::string> detect_anomalies() const;

    /**
     * @brief Generate monitoring report
     * @return Formatted monitoring report
     */
    std::string generate_monitoring_report() const;

    /**
     * @brief Set alert callback for real-time notifications
     */
    void set_alert_callback(std::function<void(const Alert&)> callback);

    /**
     * @brief Set progress callback for real-time updates
     */
    void set_progress_callback(std::function<void(const LayerProgress&)> callback);

    /**
     * @brief Export monitoring data for external analysis
     * @param format Export format ("json", "csv", "xml")
     * @return Exported data string
     */
    std::string export_monitoring_data(const std::string& format = "json") const;

    /**
     * @brief Stop monitoring
     */
    void stop_monitoring();

private:
    MonitoringConfig config_;
    mutable std::mutex state_mutex_;
    mutable std::mutex alerts_mutex_;
    mutable std::mutex history_mutex_;

    // Current state
    MonitoringState current_state_;
    std::string current_job_id_;
    std::chrono::system_clock::time_point monitoring_start_time_;

    // Alerts
    std::unordered_map<std::string, Alert> alerts_;
    std::vector<Alert> alert_history_;
    std::atomic<size_t> alert_counter_{0};

    // Historical data
    std::vector<HistoryDataPoint> history_data_;
    std::thread history_cleanup_thread_;
    std::atomic<bool> running_{false};

    // Callbacks
    std::function<void(const Alert&)> alert_callback_;
    std::function<void(const LayerProgress&)> progress_callback_;

    // Background threads
    std::thread metrics_thread_;
    std::thread alert_thread_;
    std::thread prediction_thread_;

    // Core monitoring methods
    void metrics_update_loop();
    void alert_check_loop();
    void prediction_update_loop();
    void history_cleanup_loop();

    // Alert generation
    void check_temperature_alerts(const PerformanceMetrics& metrics);
    void check_speed_alerts(const PerformanceMetrics& metrics);
    void check_material_alerts(const PerformanceMetrics& metrics);
    void check_quality_alerts(const PerformanceMetrics& metrics);
    void check_system_alerts(const PerformanceMetrics& metrics);

    // Anomaly detection
    std::vector<std::string> detect_temperature_anomalies() const;
    std::vector<std::string> detect_speed_anomalies() const;
    std::vector<std::string> detect_material_anomalies() const;

    // Predictive analysis
    void update_predictions();
    double predict_time_remaining() const;
    double predict_material_remaining() const;

    // Quality assessment
    void assess_print_quality();
    double calculate_layer_quality_score() const;
    double calculate_surface_quality_score() const;

    // Data management
    void add_history_point(const PerformanceMetrics& metrics);
    void cleanup_old_history();
    std::string generate_alert_id() const;

    // Utility methods
    void notify_alert(const Alert& alert);
    void notify_progress(const LayerProgress& progress);
    bool is_alert_critical(const Alert& alert) const;
    std::string status_to_string(PrinterStatus status) const;
    std::string alert_level_to_string(AlertLevel level) const;
    std::string alert_type_to_string(AlertType type) const;

    // Validation
    bool validate_metrics(const PerformanceMetrics& metrics) const;
    bool validate_progress(const LayerProgress& progress) const;
};

/**
 * @brief Remote monitoring interface
 */
class RemoteMonitoring {
public:
    static std::string generate_web_interface(const RealTimeMonitor& monitor);
    static bool send_alert_email(const Alert& alert, const std::string& email_address);
    static bool send_push_notification(const Alert& alert, const std::string& device_token);
    static bool integrate_with_external_system(const std::string& system_url,
                                               const std::string& api_key,
                                               const RealTimeMonitor::MonitoringState& state);
};

} // namespace monitoring
} // namespace turbo_snail