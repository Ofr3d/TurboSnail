#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>

#include <boost/asio.hpp>
#include <nlohmann/json.hpp>
#include "../communication/printer_interface.hpp"

namespace turbo_snail::printer::monitoring {

// Monitoring data structures
struct TemperatureData {
    double nozzle_temp = 0.0;
    double nozzle_target = 0.0;
    double bed_temp = 0.0;
    double bed_target = 0.0;
    double chamber_temp = 0.0;
    std::chrono::system_clock::time_point timestamp;
};

struct PrintProgress {
    double completion_percent = 0.0;
    int current_layer = 0;
    int total_layers = 0;
    double time_elapsed_seconds = 0.0;
    double time_remaining_seconds = 0.0;
    double filament_used_mm = 0.0;
    double filament_used_grams = 0.0;
    double print_speed_mm_per_s = 0.0;
    double flow_rate_percent = 0.0;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point estimated_completion;
};

struct PrinterMetrics {
    // Performance metrics
    double cpu_usage_percent = 0.0;
    double memory_usage_percent = 0.0;
    double network_latency_ms = 0.0;
    double command_success_rate = 100.0;

    // Print quality metrics
    double layer_variance_mm = 0.0;
    double temperature_stability_c = 0.0;
    double vibration_level = 0.0;
    double noise_level_db = 0.0;

    // System health
    int connection_quality = 100; // 0-100 scale
    int filament_sensor_status = 1; // 0=error, 1=ok, 2=warning
    int power_consumption_watts = 0;
    double mainboard_temp_c = 0.0;

    std::chrono::system_clock::time_point timestamp;
};

struct Alert {
    enum class Severity {
        INFO,
        WARNING,
        ERROR,
        CRITICAL
    };

    Severity severity;
    std::string message;
    std::string category;
    std::chrono::system_clock::time_point timestamp;
    bool acknowledged = false;
    std::string suggestion;
};

struct WebcamFrame {
    std::vector<uint8_t> image_data;
    int width = 0;
    int height = 0;
    std::string format; // "jpg", "png", "bmp"
    std::chrono::system_clock::time_point timestamp;
};

// Monitoring configuration
struct MonitoringConfig {
    // Update intervals
    std::chrono::milliseconds status_update_interval{1000};    // 1 second
    std::chrono::milliseconds temperature_update_interval{500}; // 0.5 seconds
    std::chrono::milliseconds metrics_update_interval{5000};   // 5 seconds
    std::chrono::milliseconds webcam_update_interval{1000};    // 1 second

    // Data retention
    std::chrono::hours temperature_history{24};     // Keep 24 hours of temp data
    std::chrono::hours metrics_history{168};        // Keep 1 week of metrics
    int max_alerts_count = 1000;                   // Keep last 1000 alerts

    // Alert thresholds
    double max_temperature_c = 300.0;
    double min_temperature_c = -10.0;
    double max_cpu_usage_percent = 90.0;
    double max_memory_usage_percent = 90.0;
    double max_network_latency_ms = 1000.0;
    double min_command_success_rate = 95.0;

    // Webcam settings
    bool enable_webcam = true;
    std::string webcam_url;
    std::string webcam_auth_token;
    int webcam_quality = 80; // JPEG quality 1-100

    // Recording settings
    bool enable_timelapse = false;
    std::chrono::seconds timelapse_interval{30};
    std::string timelapse_output_dir;

    // Alert settings
    bool enable_alerts = true;
    bool enable_sound_notifications = true;
    bool enable_email_notifications = false;
    bool enable_push_notifications = true;
    std::string email_address;
    std::string push_notification_token;
};

// Main live monitoring system
class LiveMonitoringSystem {
public:
    static LiveMonitoringSystem& instance();

    // Initialization
    void initialize(const MonitoringConfig& config = MonitoringConfig{});
    void shutdown();

    // Start/stop monitoring
    bool start_monitoring(const std::string& printer_id);
    void stop_monitoring(const std::string& printer_id);
    bool is_monitoring(const std::string& printer_id) const;

    // Real-time data access
    TemperatureData get_current_temperature(const std::string& printer_id) const;
    PrintProgress get_print_progress(const std::string& printer_id) const;
    PrinterMetrics get_current_metrics(const std::string& printer_id) const;
    std::vector<TemperatureData> get_temperature_history(const std::string& printer_id,
                                                         std::chrono::system_clock::time_point start,
                                                         std::chrono::system_clock::time_point end) const;

    // Webcam functions
    bool enable_webcam(const std::string& printer_id, bool enable);
    WebcamFrame get_latest_webcam_frame(const std::string& printer_id) const;
    bool capture_snapshot(const std::string& printer_id, const std::string& output_path);

    // Timelapse functions
    bool start_timelapse(const std::string& printer_id);
    void stop_timelapse(const std::string& printer_id);
    bool is_timelapse_recording(const std::string& printer_id) const;

    // Alert management
    std::vector<Alert> get_active_alerts(const std::string& printer_id) const;
    std::vector<Alert> get_alert_history(const std::string& printer_id,
                                        std::chrono::system_clock::time_point start,
                                        std::chrono::system_clock::time_point end) const;
    void acknowledge_alert(const std::string& printer_id, size_t alert_index);
    void dismiss_alert(const std::string& printer_id, size_t alert_index);

    // Configuration
    const MonitoringConfig& get_config() const;
    void set_config(const MonitoringConfig& config);

    // Event callbacks
    using TemperatureUpdateCallback = std::function<void(const std::string&, const TemperatureData&)>;
    using ProgressUpdateCallback = std::function<void(const std::string&, const PrintProgress&)>;
    using MetricsUpdateCallback = std::function<void(const std::string&, const PrinterMetrics&)>;
    using AlertCallback = std::function<void(const std::string&, const Alert&)>;
    using WebcamFrameCallback = std::function<void(const std::string&, const WebcamFrame&)>;
    using StatusCallback = std::function<void(const std::string&, const std::string&)>;

    void set_temperature_update_callback(TemperatureUpdateCallback callback);
    void set_progress_update_callback(ProgressUpdateCallback callback);
    void set_metrics_update_callback(MetricsUpdateCallback callback);
    void set_alert_callback(AlertCallback callback);
    void set_webcam_frame_callback(WebcamFrameCallback callback);
    void set_status_callback(StatusCallback callback);

    // Statistics and reporting
    struct MonitoringStats {
        size_t total_updates_received = 0;
        size_t alerts_generated = 0;
        size_t webcam_frames_processed = 0;
        double average_update_latency_ms = 0.0;
        std::chrono::system_clock::time_point monitoring_start_time;
        std::chrono::system_clock::time_point last_update_time;
    };

    MonitoringStats get_statistics(const std::string& printer_id) const;
    void reset_statistics(const std::string& printer_id);

    // Export functionality
    bool export_temperature_data(const std::string& printer_id, const std::string& filename,
                               const std::string& format = "csv") const;
    bool export_metrics_data(const std::string& printer_id, const std::string& filename,
                             const std::string& format = "csv") const;
    bool export_alert_history(const std::string& printer_id, const std::string& filename,
                              const std::string& format = "csv") const;

    // Health monitoring
    bool run_health_check(const std::string& printer_id);
    std::vector<std::string> get_health_issues(const std::string& printer_id) const;
    double get_health_score(const std::string& printer_id) const; // 0.0-100.0

private:
    LiveMonitoringSystem() = default;
    ~LiveMonitoringSystem();

    // Configuration
    MonitoringConfig config_;
    mutable std::mutex config_mutex_;

    // Monitoring state
    struct PrinterMonitoringState {
        bool active = false;
        std::string printer_id;
        std::shared_ptr<communication::PrinterInterface> printer_interface;

        // Real-time data
        TemperatureData current_temperature;
        PrintProgress current_progress;
        PrinterMetrics current_metrics;

        // Historical data
        std::vector<TemperatureData> temperature_history;
        std::vector<PrinterMetrics> metrics_history;
        std::vector<Alert> alerts;

        // Monitoring threads
        std::thread status_thread;
        std::thread temperature_thread;
        std::thread metrics_thread;
        std::thread webcam_thread;

        // Statistics
        MonitoringStats stats;

        // Thread control
        std::atomic<bool> running{false};
        mutable std::mutex state_mutex;
    };

    std::map<std::string, std::unique_ptr<PrinterMonitoringState>> monitoring_states_;
    mutable std::mutex states_mutex_;

    // Event callbacks
    TemperatureUpdateCallback temperature_callback_;
    ProgressUpdateCallback progress_callback_;
    MetricsUpdateCallback metrics_callback_;
    AlertCallback alert_callback_;
    WebcamFrameCallback webcam_callback_;
    StatusCallback status_callback_;

    // Private methods
    void start_monitoring_threads(const std::string& printer_id);
    void stop_monitoring_threads(const std::string& printer_id);

    // Monitoring thread functions
    void status_monitoring_thread(const std::string& printer_id);
    void temperature_monitoring_thread(const std::string& printer_id);
    void metrics_monitoring_thread(const std::string& printer_id);
    void webcam_monitoring_thread(const std::string& printer_id);

    // Data processing
    void update_temperature_data(const std::string& printer_id, const TemperatureData& data);
    void update_progress_data(const std::string& printer_id, const PrintProgress& progress);
    void update_metrics_data(const std::string& printer_id, const PrinterMetrics& metrics);

    // Alert processing
    void process_alerts(const std::string& printer_id);
    void check_temperature_alerts(const std::string& printer_id, const TemperatureData& temp);
    void check_metrics_alerts(const std::string& printer_id, const PrinterMetrics& metrics);
    void generate_alert(const std::string& printer_id, Alert::Severity severity,
                       const std::string& category, const std::string& message,
                       const std::string& suggestion = "");

    // Data cleanup
    void cleanup_old_data(const std::string& printer_id);
    void perform_data_maintenance();

    // Utility methods
    std::string format_duration(std::chrono::seconds seconds) const;
    double calculate_health_score(const PrinterMonitoringState& state) const;
    bool is_webcam_url_valid(const std::string& url) const;

    // Export helpers
    bool export_to_csv(const std::vector<TemperatureData>& data, const std::string& filename) const;
    bool export_to_json(const std::vector<TemperatureData>& data, const std::string& filename) const;
};

// Real-time visualization data provider
class VisualizationDataProvider {
public:
    static VisualizationDataProvider& instance();

    // Data formatting for graphs
    struct GraphData {
        std::vector<double> x_values;   // Time values
        std::vector<double> y_values;   // Data values
        std::string label;
        std::string color;
        std::string units;
    };

    // Temperature graph data
    GraphData get_temperature_graph_data(const std::string& printer_id,
                                        std::chrono::minutes duration = std::chrono::minutes{60}) const;

    // Progress graph data
    GraphData get_progress_graph_data(const std::string& printer_id) const;

    // Metrics graph data
    std::map<std::string, GraphData> get_metrics_graph_data(const std::string& printer_id,
                                                           std::chrono::minutes duration = std::chrono::minutes{60}) const;

    // Real-time status
    std::map<std::string, std::string> get_status_display_data(const std::string& printer_id) const;

private:
    VisualizationDataProvider() = default;
};

} // namespace turbo_snail::printer::monitoring