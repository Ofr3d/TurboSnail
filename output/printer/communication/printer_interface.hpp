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

namespace turbo_snail {
namespace printer {
namespace communication {

// Printer communication structures
struct PrinterCapabilities {
    bool supports_multi_material;
    bool supports_real_time_monitoring;
    bool supports_remote_control;
    bool supports_firmware_updates;
    bool supports_temperature_control;
    bool supports_bed_leveling;
    bool supports_flow_calibration;
    bool supports_pressure_advance;
    bool supports_linear_advance;
    bool supports_input_shaping;
    bool supports_enclosure_control;
    bool supports_led_control;
    bool supports_camera_monitoring;
    bool supports_timelapse;
    bool supports_power_management;
    bool supports_filament_sensors;
    bool supports_runout_detection;
    std::vector<std::string> supported_commands;
    std::vector<std::string> supported_protocols;
    int max_extruders;
    int max_temperature;
    double max_print_speed;
    std::string firmware_version;
    std::string hardware_version;
    std::string serial_number;
};

struct PrinterStatus {
    bool is_connected;
    bool is_printing;
    bool is_paused;
    bool is_error;
    std::string error_message;
    std::string current_file;
    double print_progress_percent;
    double print_time_elapsed_seconds;
    double print_time_remaining_seconds;
    std::chrono::system_clock::time_point print_start_time;
    std::chrono::system_clock::time_point last_update;
    std::map<int, double> extruder_temperatures;
    std::map<int, double> extruder_target_temperatures;
    double bed_temperature;
    double bed_target_temperature;
    double chamber_temperature;
    std::map<int, bool> extruder_ready;
    std::map<int, double> filament_remaining;
    std::map<int, std::string> filament_types;
    double current_speed_mm_per_s;
    double current_flow_percent;
    double current_fan_speed_percent;
    double layer_height_mm;
    int current_layer;
    int total_layers;
    double z_position_mm;
    std::string printer_state;
    std::vector<std::string> active_features;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
};

struct PrinterNetworkInfo {
    std::string ip_address;
    std::string mac_address;
    int port;
    std::string protocol;
    bool is_discoverable;
    std::string hostname;
    std::string manufacturer;
    std::string model;
    std::string firmware_version;
    std::chrono::system_clock::time_point last_seen;
    double signal_strength_db;
    int connection_quality;
};

struct PrintJob {
    std::string job_id;
    std::string filename;
    std::string file_path;
    double estimated_print_time_seconds;
    double estimated_filament_usage_mm;
    double estimated_material_cost_usd;
    std::string material_type;
    double layer_height_mm;
    double nozzle_diameter_mm;
    std::string quality_profile;
    std::chrono::system_clock::time_point created_time;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point completion_time;
    PrintJobStatus status;
    double progress_percent;
    std::string user_id;
    std::string printer_id;
    std::map<std::string, std::string> metadata;
    std::vector<std::string> tags;
};

enum class PrintJobStatus {
    QUEUED,
    PREPARING,
    PRINTING,
    PAUSED,
    COMPLETED,
    FAILED,
    CANCELLED,
    RETRYING
};

struct CommunicationMetrics {
    double average_response_time_ms;
    double last_response_time_ms;
    int total_requests;
    int successful_requests;
    int failed_requests;
    double success_rate_percent;
    std::chrono::system_clock::time_point last_successful_request;
    std::chrono::system_clock::time_point last_failed_request;
    std::string last_error;
    std::map<std::string, int> command_counts;
    std::map<std::string, double> command_response_times;
    double bandwidth_usage_mbps;
    int connection_drops;
    int reconnection_attempts;
};

struct RealTimeMetrics {
    std::chrono::system_clock::time_point timestamp;
    double cpu_usage_percent;
    double memory_usage_percent;
    double disk_usage_percent;
    double network_bandwidth_mbps;
    double temperature_mainboard_c;
    double temperature_motors_c;
    double power_consumption_watts;
    double voltage_v;
    double current_a;
    int fan_speed_rpm;
    double motor_vibration;
    double noise_level_db;
    std::map<std::string, double> custom_metrics;
};

// Communication protocols
enum class CommunicationProtocol {
    SERIAL,
    USB,
    NETWORK_TCP,
    NETWORK_UDP,
    WEBSOCKET,
    HTTP,
    MQTT,
    BLUETOOTH,
    CUSTOM
};

// Connection configuration
struct ConnectionConfig {
    CommunicationProtocol protocol;
    std::string address;
    int port;
    std::string api_key;
    std::string username;
    std::string password;
    int timeout_ms;
    int retry_count;
    int retry_delay_ms;
    bool enable_keepalive;
    int keepalive_interval_ms;
    bool enable_compression;
    bool enable_encryption;
    std::string ssl_cert_path;
    std::string ssl_key_path;
    std::map<std::string, std::string> custom_headers;
    std::map<std::string, std::string> query_parameters;
};

class PrinterInterface {
public:
    virtual ~PrinterInterface() = default;

    // Connection management
    virtual bool connect(const ConnectionConfig& config) = 0;
    virtual bool disconnect() = 0;
    virtual bool is_connected() const = 0;
    virtual bool reconnect() = 0;

    // Printer information
    virtual PrinterCapabilities get_capabilities() const = 0;
    virtual std::string get_printer_info() const = 0;
    virtual std::string get_firmware_version() const = 0;
    virtual std::string get_serial_number() const = 0;

    // Status monitoring
    virtual PrinterStatus get_status() const = 0;
    virtual bool update_status() = 0;
    virtual std::vector<std::string> get_errors() const = 0;
    virtual std::vector<std::string> get_warnings() const = 0;

    // Real-time monitoring
    virtual bool enable_real_time_monitoring(bool enable) = 0;
    virtual RealTimeMetrics get_real_time_metrics() const = 0;
    virtual bool start_data_streaming() = 0;
    virtual bool stop_data_streaming() = 0;

    // Print control
    virtual bool start_print(const std::string& filename) = 0;
    virtual bool pause_print() = 0;
    virtual bool resume_print() = 0;
    virtual bool stop_print() = 0;
    virtual bool emergency_stop() = 0;

    // File management
    virtual std::vector<std::string> list_files() const = 0;
    virtual bool upload_file(const std::string& local_path, const std::string& remote_path) = 0;
    virtual bool download_file(const std::string& remote_path, const std::string& local_path) = 0;
    virtual bool delete_file(const std::string& filename) = 0;

    // Temperature control
    virtual bool set_extruder_temperature(int extruder_id, double temperature) = 0;
    virtual bool set_bed_temperature(double temperature) = 0;
    virtual bool set_chamber_temperature(double temperature) = 0;
    virtual bool wait_for_temperature(int extruder_id, double temperature, int timeout_ms = 30000) = 0;

    // Movement control
    virtual bool move_axis(const std::string& axis, double position, double speed_mm_per_min) = 0;
    virtual bool home_axis(const std::string& axis) = 0;
    virtual bool home_all_axes() = 0;
    virtual bool extrude(double length_mm, double speed_mm_per_min) = 0;
    virtual bool retract(double length_mm, double speed_mm_per_min) = 0;

    // Multi-material control
    virtual bool change_tool(int tool_id) = 0;
    virtual bool load_filament(int tool_id) = 0;
    virtual bool unload_filament(int tool_id) = 0;
    virtual bool purge_tool(int tool_id, double volume_mm3) = 0;

    // Configuration
    virtual bool set_speed_factor(double percentage) = 0;
    virtual bool set_flow_factor(double percentage) = 0;
    virtual bool set_fan_speed(double percentage) = 0;
    virtual bool set_led_color(const std::string& color) = 0;
    virtual bool set_power_state(bool on) = 0;

    // Calibration and maintenance
    virtual bool run_bed_leveling() = 0;
    virtual bool run_flow_calibration() = 0;
    virtual bool run_pressure_advance_calibration() = 0;
    virtual bool run_auto_bed_leveling() = 0;
    virtual bool save_configuration() = 0;

    // Diagnostics
    virtual bool run_diagnostics() = 0;
    virtual std::string get_diagnostic_report() const = 0;
    virtual bool reset_to_factory() = 0;
    virtual bool restart_system() = 0;

    // Firmware updates
    virtual bool check_firmware_update() = 0;
    virtual bool install_firmware_update(const std::string& firmware_path) = 0;
    virtual std::string get_firmware_info() const = 0;

    // Event callbacks
    virtual void set_status_callback(std::function<void(const PrinterStatus&)> callback) = 0;
    virtual void set_error_callback(std::function<void(const std::string&)> callback) = 0;
    virtual void set_progress_callback(std::function<void(double)> callback) = 0;
    virtual void set_real_time_callback(std::function<void(const RealTimeMetrics&)> callback) = 0;

    // Communication metrics
    virtual CommunicationMetrics get_communication_metrics() const = 0;
    virtual void reset_metrics() = 0;

    // Raw commands
    virtual std::string send_command(const std::string& command, int timeout_ms = 5000) = 0;
    virtual std::vector<std::string> send_command_sequence(const std::vector<std::string>& commands) = 0;

protected:
    std::function<void(const PrinterStatus&)> status_callback_;
    std::function<void(const std::string&)> error_callback_;
    std::function<void(double)> progress_callback_;
    std::function<void(const RealTimeMetrics&)> real_time_callback_;
};

// Factory for creating printer interfaces
class PrinterInterfaceFactory {
public:
    static std::unique_ptr<PrinterInterface> create_bambu_interface();
    static std::unique_ptr<PrinterInterface> create_prusa_interface();
    static std::unique_ptr<PrinterInterface> create_klipper_interface();
    static std::unique_ptr<PrinterInterface> create_marlin_interface();
    static std::unique_ptr<PrinterInterface> create_custom_interface(const std::string& config);

    static std::vector<std::string> get_supported_printers();
    static bool is_printer_supported(const std::string& printer_type);
    static ConnectionConfig get_default_config(const std::string& printer_type);
};

// Printer discovery and management
class PrinterDiscovery {
public:
    static std::vector<PrinterNetworkInfo> discover_printers(const std::string& network_range = "192.168.1.0/24");
    static std::vector<PrinterNetworkInfo> discover_bambu_printers();
    static std::vector<PrinterNetworkInfo> discover_prusa_printers();
    static std::vector<PrinterNetworkInfo> discover_klipper_printers();
    static std::vector<PrinterNetworkInfo> discover_marlin_printers();
    static bool ping_printer(const std::string& ip_address, int port = 80);
    static PrinterNetworkInfo get_printer_info(const std::string& ip_address, int port = 80);
};

// Communication manager for handling multiple printers
class PrinterCommunicationManager {
public:
    PrinterCommunicationManager();
    ~PrinterCommunicationManager();

    bool add_printer(const std::string& printer_id, const ConnectionConfig& config);
    bool remove_printer(const std::string& printer_id);
    bool connect_to_printer(const std::string& printer_id);
    bool disconnect_from_printer(const std::string& printer_id);
    bool is_printer_connected(const std::string& printer_id) const;

    std::vector<std::string> get_connected_printers() const;
    std::vector<std::string> get_all_printers() const;
    std::map<std::string, PrinterStatus> get_all_printer_status() const;

    bool broadcast_command(const std::string& command);
    bool send_command_to_printer(const std::string& printer_id, const std::string& command);
    std::map<std::string, std::string> send_command_to_all_printers(const std::string& command);

    // Real-time monitoring for multiple printers
    bool enable_global_monitoring(bool enable);
    std::map<std::string, RealTimeMetrics> get_all_real_time_metrics() const;

    // Event callbacks
    void set_global_status_callback(std::function<void(const std::string&, const PrinterStatus&)> callback);
    void set_global_error_callback(std::function<void(const std::string&, const std::string&)> callback);
    void set_global_progress_callback(std::function<void(const std::string&, double)> callback);

    // Configuration management
    bool save_configuration(const std::string& filepath) const;
    bool load_configuration(const std::string& filepath);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace communication
} // namespace printer
} // namespace turbo_snail