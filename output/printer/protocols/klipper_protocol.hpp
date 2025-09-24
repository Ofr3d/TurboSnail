#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>

#include "../communication/printer_interface.hpp"
#include "../communication/printer_status.hpp"

namespace turbo_snail::printer::protocols {

// Klipper specific enums
enum class KlipperPrinterState {
    READY = "ready",
    PRINTING = "printing",
    PAUSED = "paused",
    COMPLETE = "complete",
    ERROR = "error",
    CANCELLED = "cancelled",
    CLOSED = "closed",
    STARTUP = "startup"
};

enum class KlipperExtruderState {
    IDLE = "idle",
    ACTIVE = "active",
    STANDBY = "standby"
};

// Klipper printer information
struct KlipperPrinterInfo {
    std::string hostname;
    std::string version; // Klipper version
    std::string moonraker_version;
    std::string hostname;
    std::string Klipper_version;
    std::string cpu;
    std::string system_memory;
    std::string sdcard_available;
    std::string sdcard_path;
    std::string available_services;
    std::string network;
    std::string python_version;
    std::string operating_system;
};

// Klipper object information
struct KlipperObjectInfo {
    std::string name;
    std::string type;
    std::map<std::string, std::string> config;
    std::map<std::string, double> parameters;
    std::string status;
};

// Klipper print status
struct KlipperPrintStatus {
    std::string filename;
    std::string state;
    double progress = 0.0;
    int current_layer = 0;
    int total_layers = 0;
    double print_duration = 0.0;
    double print_duration_total = 0.0;
    double filament_used = 0.0;
    double time_estimated = 0.0;
    double time_remaining = 0.0;
    std::string filename;
    std::string file_position;
    int file_size = 0;
    std::chrono::system_clock::time_point estimated_completion;
};

// Klipper toolhead information
struct KlipperToolheadInfo {
    std::string homed_axes; // "xyz", "xy", etc.
    double position_x = 0.0;
    double position_y = 0.0;
    double position_z = 0.0;
    double position_e = 0.0;
    double max_velocity = 0.0;
    double max_accel = 0.0;
    double max_accel_to_decel = 0.0;
    double square_corner_velocity = 0.0;
    std::string status;
};

// Klipper extruder information
struct KlipperExtruderInfo {
    std::string name;
    double temperature = 0.0;
    double target = 0.0;
    double power = 0.0;
    KlipperExtruderState state = KlipperExtruderState::IDLE;
    double pressure_advance = 0.0;
    double smooth_time = 0.0;
};

// Klipper heater information
struct KlipperHeaterInfo {
    std::string name;
    double temperature = 0.0;
    double target = 0.0;
    double power = 0.0;
    std::string status;
};

// Klipper fan information
struct KlipperFanInfo {
    std::string name;
    double speed = 0.0;
    double rpm = 0.0;
    std::string status;
};

// Klipper protocol implementation
class KlipperProtocol : public IPrinter {
public:
    KlipperProtocol(const PrinterInfo& printer_info);
    ~KlipperProtocol();

    // Connection management (IPrinter interface)
    bool connect() override;
    void disconnect() override;
    bool is_connected() const override;
    PrinterConnectionStatus get_connection_status() const override;

    // Printer information (IPrinter interface)
    bool get_printer_info(PrinterInfo& info) override;
    bool get_capabilities(PrinterCapabilities& caps) override;
    bool get_current_status(std::map<std::string, std::string>& status) override;

    // Print operations (IPrinter interface)
    bool send_print_job(const PrintJob& job, ProgressCallback progress = nullptr) override;
    bool start_print() override;
    bool pause_print() override;
    bool resume_print() override;
    bool cancel_print() override;

    // File operations (IPrinter interface)
    bool upload_gcode_file(const std::string& local_path, const std::string& remote_name, ProgressCallback progress = nullptr) override;
    bool delete_remote_file(const std::string& remote_name) override;
    std::vector<std::string> list_remote_files() override;

    // Control operations (IPrinter interface)
    bool home_printer() override;
    bool heat_bed(float temperature) override;
    bool heat_nozzle(float temperature) override;
    bool load_filament() override;
    bool unload_filament() override;

    // Calibration (IPrinter interface)
    bool start_bed_leveling() override;
    bool start_vibration_calibration() override;
    bool start_flow_calibration() override;

    // Callbacks (IPrinter interface)
    void set_status_callback(StatusCallback callback) override;
    void set_print_status_callback(PrintStatusCallback callback) override;

    // Error handling (IPrinter interface)
    bool auto_reconnect_enabled() const override;
    void enable_auto_reconnect(bool enable) override;
    void attempt_reconnection() override;

    // Real-time monitoring (IPrinter interface)
    bool start_monitoring() override;
    void stop_monitoring() override;
    bool is_monitoring() const override;

    // Klipper specific methods
    bool get_klipper_info(KlipperPrinterInfo& info);
    bool get_print_status(KlipperPrintStatus& status);
    bool get_toolhead_info(KlipperToolheadInfo& info);
    bool get_extruder_info(int extruder_id, KlipperExtruderInfo& info);
    bool get_heater_info(const std::string& heater_name, KlipperHeaterInfo& info);
    bool get_fan_info(const std::string& fan_name, KlipperFanInfo& info);

    // Object management
    std::vector<std::string> get_object_list();
    bool get_object_info(const std::string& object_name, KlipperObjectInfo& info);
    bool set_object_config(const std::string& object_name, const std::map<std::string, std::string>& config);

    // Advanced Klipper features
    bool send_gcode_command(const std::string& command);
    bool run_macro(const std::string& macro_name, const std::map<std::string, std::string>& params = {});
    bool set_variable(const std::string& name, double value);
    double get_variable(const std::string& name);

    // Temperature control
    bool set_heater_temperature(const std::string& heater_name, double temperature);
    bool set_fan_speed(const std::string& fan_name, double speed);
    bool set_pwm_output(const std::string& pin_name, double value);

    // Movement control
    bool move_to_position(double x, double y, double z, double speed = 0.0);
    bool extrude(double amount, double speed = 0.0);
    bool set_position(double x, double y, double z, double e = 0.0);

    // Bed leveling
    bool bed_mesh_calibrate();
    bool bed_mesh_load(const std::string& profile_name);
    bool bed_mesh_save(const std::string& profile_name);
    bool bed_mesh_clear();
    bool get_bed_mesh_data(std::map<std::string, double>& mesh_data);

    // Z homing and calibration
    bool z_tilt_adjust();
    bool z_endstop_calibrate();
    bool probe_calibrate();
    bool delta_calibrate();

    // Input shaper
    bool input_shaper_calibrate();
    bool set_input_shaper(const std::string& shaper_type, double frequency, double damping_ratio);
    bool get_input_shaper_config(std::map<std::string, std::string>& config);

    // Pressure advance
    bool pressure_advance_calibrate();
    bool set_pressure_advance(double pressure_advance, double smooth_time);
    bool get_pressure_advance_config(double& pressure_advance, double& smooth_time);

    // System commands
    bool restart_firmware();
    bool restart_host_system();
    bool emergency_stop();
    bool get_system_stats(std::map<std::string, std::string>& stats);

    // Moonraker specific features
    bool get_machine_info(std::map<std::string, std::string>& info);
    bool get_system_info(std::map<std::string, std::string>& info);
    bool get_network_info(std::map<std::string, std::string>& info);
    bool get_process_list(std::vector<std::map<std::string, std::string>>& processes);

    // Configuration
    void set_api_key(const std::string& api_key);
    void set_hostname(const std::string& hostname);
    void set_port(int port);
    void enable_ssl(bool enable);

private:
    // Connection state
    PrinterInfo printer_info_;
    PrinterConnectionStatus connection_status_ = PrinterConnectionStatus::DISCONNECTED;
    std::string api_key_;
    std::string hostname_;
    int port_ = 7125; // Default Moonraker port
    bool use_ssl_ = false;
    int timeout_ = 30;

    // Klipper specific data
    KlipperPrinterInfo klipper_info_;
    KlipperPrintStatus print_status_;
    KlipperToolheadInfo toolhead_info_;
    std::map<int, KlipperExtruderInfo> extruders_;
    std::map<std::string, KlipperHeaterInfo> heaters_;
    std::map<std::string, KlipperFanInfo> fans_;

    // Monitoring state
    bool monitoring_ = false;
    std::thread monitoring_thread_;
    std::atomic<bool> running_{false};

    // HTTP client state
    std::string base_url_;
    std::map<std::string, std::string> headers_;

    // WebSocket client for real-time updates
    std::unique_ptr<void> websocket_client_;

    // Event callbacks
    StatusCallback status_callback_;
    PrintStatusCallback print_status_callback_;

    // Authentication
    bool authenticate();
    bool validate_api_key();

    // HTTP operations
    std::string send_http_request(const std::string& endpoint,
                                 const std::string& method = "GET",
                                 const std::string& body = "",
                                 const std::map<std::string, std::string>& extra_headers = {});

    // WebSocket operations
    bool connect_websocket();
    void disconnect_websocket();
    bool send_websocket_json(const nlohmann::json& message);
    void websocket_message_handler(const nlohmann::json& message);

    // Status monitoring
    void monitoring_worker();
    void update_printer_status();
    void parse_websocket_update(const nlohmann::json& update);
    void emit_status_event(PrinterConnectionStatus status, const std::string& message);
    void emit_print_status_event(PrintJobStatus status, const std::string& details);

    // API endpoints
    std::string get_api_endpoint(const std::string& path) const;
    std::string get_websocket_url() const;

    // Request builders
    nlohmann::json build_gcode_request(const std::string& command) const;
    nlohmann::json build_object_request(const std::string& object, const std::map<std::string, std::string>& params) const;
    nlohmann::json build_print_request(const PrintJob& job) const;

    // Response parsers
    bool parse_klipper_info(const nlohmann::json& response);
    bool parse_print_status(const nlohmann::json& response);
    bool parse_object_info(const nlohmann::json& response, KlipperObjectInfo& info);
    bool parse_system_stats(const nlohmann::json& response);

    // Error handling
    void handle_http_error(int status_code, const std::string& response);
    void handle_websocket_error(const std::string& error);
    bool is_error_response(const nlohmann::json& response);
    std::string get_error_message(const nlohmann::json& response);

    // Utility methods
    std::string url_encode(const std::string& str) const;
    void log_debug(const std::string& message) const;
    void log_error(const std::string& message) const;

    // Klipper specific helpers
    KlipperPrinterState map_to_klipper_state(const std::string& state) const;
    PrintJobStatus map_to_print_job_status(KlipperPrinterState state) const;
    KlipperExtruderState map_to_extruder_state(const std::string& state) const;
};

// Klipper discovery helper
class KlipperDiscoveryHelper {
public:
    static std::vector<PrinterInfo> discover_klipper_printers(const std::string& network_range = "192.168.1.0/24");
    static PrinterInfo discover_klipper_by_ip(const std::string& ip_address, int port = 7125);
    static bool is_klipper_printer(const std::string& ip_address, int port = 7125);
    static std::string get_klipper_version(const std::string& ip_address, int port = 7125);
    static bool validate_moonraker(const std::string& ip_address, int port, const std::string& api_key);

private:
    static bool probe_moonraker_endpoint(const std::string& url);
    static nlohmann::json get_moonraker_info(const std::string& base_url);
    static std::vector<std::string> generate_ip_range(const std::string& network_range);
};

// Moonraker API helper
class MoonrakerAPI {
public:
    struct APIResult {
        bool success = false;
        nlohmann::json data;
        std::string error_message;
        int status_code = 0;
    };

    static APIResult get_printer_info(const std::string& hostname, int port, const std::string& api_key = "");
    static APIResult get_printer_objects(const std::string& hostname, int port, const std::string& api_key = "");
    static APIResult send_gcode(const std::string& hostname, int port, const std::string& gcode, const std::string& api_key = "");
    static APIResult upload_file(const std::string& hostname, int port, const std::string& local_path, const std::string& remote_path, const std::string& api_key = "");
    static APIResult get_file_list(const std::string& hostname, int port, const std::string& path, const std::string& api_key = "");

private:
    static std::string build_request_headers(const std::string& api_key);
    static std::string build_url(const std::string& hostname, int port, const std::string& endpoint);
};

} // namespace turbo_snail::printer::protocols