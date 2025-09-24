#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>

#include "../communication/printer_interface.hpp"
#include "../communication/printer_status.hpp"

namespace turbo_snail::printer::protocols {

// Bambu Lab specific enums
enum class BambuPrintStatus {
    IDLE = "IDLE",
    RUNNING = "RUNNING",
    PAUSE = "PAUSE",
    FINISH = "FINISH",
    FAILED = "FAILED",
    PREPARE = "PREPARE",
    SLICING = "SLICING",
    SLICED = "SLICED"
};

enum class BambuGCodeState {
    NORMAL = "NORMAL",
    RUNNING = "RUNNING",
    PAUSE = "PAUSE",
    FINISH = "FINISH"
};

// Bambu Lab printer information
struct BambuPrinterInfo {
    std::string dev_id;
    std::string name;
    std::string product_name; // P1S, P1P, A1, X1C, etc.
    std::string sn; // Serial number
    std::string ip;
    bool online = false;
    std::string duty; // Duty status
    std::string version; // Firmware version
    std::string module; // Module version
    std::string nozzles; // Nozzle type(s)
    std::string nozzles_type; // Nozzle type details
    std::string connect_mode; // Connection mode
    std::string command_mode; // Command mode
    std::string wifi_signal; // WiFi signal strength
    std::string ssid; // WiFi SSID
};

// Bambu Lab print job information
struct BambuPrintJob {
    std::string job_id;
    std::string name;
    std::string status;
    int subtask_id = 0;
    int subtask_num = 0;
    int layer_num = 0;
    int current_layer = 0;
    double total_layer_num = 0.0;
    double gcode_file_size = 0.0;
    double gcode_file_done = 0.0;
    double print_time_left = 0.0;
    int print_gcode_start = 0;
    int print_gcode_end = 0;
    int print_gcode_cur = 0;
    std::string print_percentage;
    std::string gcode_state;
    std::string gcode_file_prepare_percent;
    std::string profile_id;
    std::string project_id;
    std::string timelapse;
    std::string bed_type;
    std::string bed_temp;
    std::string nozzle_temp;
    int nozzle_diameter = 0;
    std::string ams;
    std::string vt_tray;
    std::string sdcard;
    std::string mc_print_error_code;
    std::string mc_print_stage;
    std::string mc_print_sub_stage;
    std::string mc_print_error;
};

// Bambu Lab AMS (Automatic Material System) information
struct BambuAMSInfo {
    std::string ams_id;
    std::string ams_status;
    std::vector<std::map<std::string, std::string>> trays;
    std::string humidity_index;
    std::string temperature;
    std::string ams_exist;
};

// Bambu Lab camera information
struct BambuCameraInfo {
    std::string camera_id;
    std::string camera_type;
    std::string camera_resolution;
    std::string camera_fps;
    std::string camera_url;
    bool is_recording = false;
    bool is_streaming = false;
    std::string recording_url;
    std::string streaming_url;
};

// Bambu Lab protocol implementation
class BambuProtocol : public IPrinter {
public:
    BambuProtocol(const PrinterInfo& printer_info);
    ~BambuProtocol();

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

    // Bambu Lab specific methods
    bool get_bambu_printer_info(BambuPrinterInfo& info);
    bool get_bambu_print_job(BambuPrintJob& job);
    bool get_ams_info(BambuAMSInfo& ams_info);
    bool get_camera_info(BambuCameraInfo& camera_info);

    // Advanced Bambu Lab features
    bool start_timelapse(bool enable);
    bool stop_timelapse();
    bool take_snapshot();
    bool get_camera_frame(std::vector<uint8_t>& frame_data);

    bool send_ams_command(const std::string& command, const std::map<std::string, std::string>& params = {});
    bool set_ams_mapping(const std::map<int, int>& tray_mapping);
    bool run_ams_calibration();

    bool set_led_brightness(int brightness);
    bool set_fan_speed(int speed);
    bool set_print_speed(double speed_factor);

    // Bambu Lab specific status queries
    std::string get_firmware_version();
    std::string get_device_id();
    std::string get_serial_number();
    bool is_ams_attached();
    std::vector<std::string> get_ams_status();
    double get_bed_temperature();
    double get_nozzle_temperature();
    double get_chamber_temperature();

    // Error handling specific to Bambu Lab
    std::vector<std::string> get_error_codes();
    std::string get_error_description(const std::string& error_code);
    bool clear_error(const std::string& error_code);

    // Configuration
    void set_access_code(const std::string& access_code);
    void set_timeout(int timeout_seconds);
    void enable_verbose_logging(bool enable);

private:
    // Connection state
    PrinterInfo printer_info_;
    PrinterConnectionStatus connection_status_ = PrinterConnectionStatus::DISCONNECTED;
    std::string access_code_;
    int timeout_ = 30;
    bool verbose_logging_ = false;

    // Bambu Lab specific data
    BambuPrinterInfo bambu_info_;
    BambuPrintJob current_job_;
    BambuAMSInfo ams_info_;
    BambuCameraInfo camera_info_;

    // Monitoring state
    bool monitoring_ = false;
    std::thread monitoring_thread_;
    std::atomic<bool> running_{false};

    // HTTP client state
    std::string base_url_;
    std::map<std::string, std::string> headers_;

    // WebSocket client for real-time updates
    std::unique_ptr<void> websocket_client_; // void* to avoid WebSocket dependency

    // Event callbacks
    StatusCallback status_callback_;
    PrintStatusCallback print_status_callback_;

    // Authentication
    bool authenticate();
    std::string generate_auth_token();
    bool refresh_auth_token();

    // HTTP operations
    std::string send_http_request(const std::string& endpoint,
                                 const std::string& method = "GET",
                                 const std::string& body = "",
                                 const std::map<std::string, std::string>& extra_headers = {});

    // WebSocket operations
    bool connect_websocket();
    void disconnect_websocket();
    bool send_websocket_message(const std::string& message);
    void websocket_message_handler(const std::string& message);

    // Status monitoring
    void monitoring_worker();
    void update_printer_status();
    void parse_status_update(const nlohmann::json& status);
    void emit_status_event(PrinterConnectionStatus status, const std::string& message);
    void emit_print_status_event(PrintJobStatus status, const std::string& details);

    // API endpoints
    std::string get_api_endpoint(const std::string& path) const;
    std::string get_websocket_url() const;

    // Request builders
    std::string build_print_request(const PrintJob& job) const;
    std::string build_control_request(const std::string& command, const std::map<std::string, std::string>& params = {}) const;
    std::string build_ams_request(const std::string& command, const std::map<std::string, std::string>& params = {}) const;

    // Response parsers
    bool parse_printer_info(const nlohmann::json& response);
    bool parse_print_job(const nlohmann::json& response);
    bool parse_ams_info(const nlohmann::json& response);
    bool parse_camera_info(const nlohmann::json& response);

    // Error handling
    void handle_http_error(int status_code, const std::string& response);
    void handle_websocket_error(const std::string& error);
    bool is_error_response(const nlohmann::json& response);
    std::string get_error_message(const nlohmann::json& response);

    // Utility methods
    std::string url_encode(const std::string& str) const;
    std::string generate_request_id() const;
    std::chrono::system_clock::time_point get_current_time() const;
    void log_debug(const std::string& message) const;
    void log_error(const std::string& message) const;
};

// Bambu Lab discovery helper
class BambuDiscoveryHelper {
public:
    static std::vector<PrinterInfo> discover_bambu_printers(const std::string& network_range = "192.168.1.0/24");
    static PrinterInfo discover_bambu_by_ip(const std::string& ip_address, int port = 80);
    static bool is_bambu_printer(const std::string& ip_address, int port = 80);
    static std::string get_bambu_model(const std::string& ip_address, int port = 80);
    static std::vector<int> find_bambu_ports(const std::string& ip_address);

private:
    static bool probe_bambu_endpoint(const std::string& url);
    static nlohmann::json get_bambu_device_info(const std::string& base_url);
    static std::vector<std::string> generate_ip_range(const std::string& network_range);
};

// Bambu Lab cloud service integration
class BambuCloudService {
public:
    struct CloudPrinter {
        std::string device_id;
        std::string name;
        std::string product_name;
        std::string dev_id;
        std::string ip;
        bool online = false;
        std::string duty;
        std::string version;
        std::string connect_mode;
    };

    static bool authenticate(const std::string& username, const std::string& password, const std::string& region = "US");
    static std::vector<CloudPrinter> get_cloud_printers();
    static bool get_printer_access_token(const std::string& device_id);
    static bool print_from_cloud(const std::string& device_id, const std::string& file_id);
    static std::vector<std::string> get_cloud_files(const std::string& device_id);
    static bool upload_to_cloud(const std::string& device_id, const std::string& local_file);

private:
    static std::string access_token_;
    static std::string refresh_token_;
    static std::string cloud_region_;
    static std::chrono::system_clock::time_point token_expiry_;

    static bool refresh_access_token();
    static std::string get_cloud_api_url(const std::string& endpoint);
    static std::string send_cloud_request(const std::string& endpoint,
                                         const std::string& method = "GET",
                                         const std::string& body = "");
};

} // namespace turbo_snail::printer::protocols