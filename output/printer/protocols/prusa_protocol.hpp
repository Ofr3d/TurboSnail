#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>

#include "../communication/printer_interface.hpp"
#include "../communication/printer_status.hpp"

namespace turbo_snail::printer::protocols {

// Prusa Link specific enums
enum class PrusaPrinterState {
    IDLE = "IDLE",
    PRINTING = "PRINTING",
    PAUSED = "PAUSED",
    FINISHED = "FINISHED",
    STOPPED = "STOPPED",
    ERROR = "ERROR",
    ATTENTION = "ATTENTION",
    READY = "READY"
};

enum class PrusaJobState {
    INACTIVE = "INACTIVE",
    PRINTING = "PRINTING",
    PAUSED = "PAUSED",
    FINISHED = "FINISHED",
    FAILED = "FAILED",
    ABORTED = "ABORTED"
};

// Prusa printer information
struct PrusaPrinterInfo {
    std::string name;
    std::string type; // MK4, MK3S+, MINI, etc.
    std::string firmware;
    std::string sn; // Serial number
    std::string api_key;
    std::string hostname;
    std::string port;
    std::string version; // API version
    std::string capabilities;
    bool camera = false;
    bool octoprint = false;
    std::string printer_type; // Detailed type information
};

// Prusa job information
struct PrusaJob {
    std::string id;
    std::string state;
    std::string file_name;
    std::string file_path;
    double progress = 0.0;
    double time_printing = 0.0;
    double time_remaining = 0.0;
    std::chrono::system_clock::time_point time_estimated_end;
    int current_layer = 0;
    int total_layers = 0;
    double filament_used = 0.0;
    double filament_total = 0.0;
    std::string temp_bed;
    std::string temp_nozzle;
    std::string target_bed;
    std::string target_nozzle;
    std::string speed = "100%";
    std::string flow = "100%";
    bool has_heatbed = true;
    bool has_hotend = true;
};

// Prusa telemetry data
struct PrusaTelemetry {
    double temp_bed = 0.0;
    double temp_nozzle = 0.0;
    double target_bed = 0.0;
    double target_nozzle = 0.0;
    double fan_speed = 0.0;
    double flow_factor = 100.0;
    double speed_factor = 100.0;
    double z_height = 0.0;
    std::string file_pos;
    std::string print_dur;
    std::string time_estimated;
    std::string time_remaining;
    int progress = 0;
    int current_layer = 0;
    int total_layers = 0;
};

// Prusa Link protocol implementation
class PrusaProtocol : public IPrinter {
public:
    PrusaProtocol(const PrinterInfo& printer_info);
    ~PrusaProtocol();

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

    // Prusa specific methods
    bool get_prusa_printer_info(PrusaPrinterInfo& info);
    bool get_prusa_job(PrusaJob& job);
    bool get_telemetry(PrusaTelemetry& telemetry);
    bool get_system_info(std::map<std::string, std::string>& system_info);

    // Prusa Link specific features
    bool set_temperature(const std::string& component, double temperature);
    bool set_fan_speed(int speed);
    bool set_feed_rate(double rate);
    bool set_flow_rate(double rate);
    bool set_z_offset(double offset);

    bool emergency_stop();
    bool reboot_system();
    bool restart_firmware();

    // File management
    bool create_folder(const std::string& path);
    bool delete_folder(const std::string& path);
    bool rename_file(const std::string& old_path, const std::string& new_path);
    bool get_file_info(const std::string& path, std::map<std::string, std::string>& info);

    // Advanced features
    bool start_gcode_preview(const std::string& gcode_file);
    bool get_gcode_analysis(const std::string& gcode_file, std::map<std::string, std::string>& analysis);
    bool get_thumbnail(const std::string& gcode_file, std::vector<uint8_t>& thumbnail_data);

    // Multi-material support
    bool get_tool_info(int tool, std::map<std::string, std::string>& info);
    bool set_tool_temperature(int tool, double temperature);
    bool select_tool(int tool);
    bool get_mm_status(std::map<std::string, std::string>& status);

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
    int port_ = 80;
    bool use_ssl_ = false;
    int timeout_ = 30;

    // Prusa specific data
    PrusaPrinterInfo prusa_info_;
    PrusaJob current_job_;
    PrusaTelemetry telemetry_;

    // Monitoring state
    bool monitoring_ = false;
    std::thread monitoring_thread_;
    std::atomic<bool> running_{false};

    // HTTP client state
    std::string base_url_;
    std::map<std::string, std::string> headers_;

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

    // File upload with progress
    bool upload_file_with_progress(const std::string& local_path, const std::string& remote_name,
                                 ProgressCallback progress_callback = nullptr);

    // Status monitoring
    void monitoring_worker();
    void update_printer_status();
    void parse_telemetry_data(const nlohmann::json& telemetry);
    void emit_status_event(PrinterConnectionStatus status, const std::string& message);
    void emit_print_status_event(PrintJobStatus status, const std::string& details);

    // API endpoints
    std::string get_api_endpoint(const std::string& path) const;

    // Request builders
    std::string build_print_request(const PrintJob& job) const;
    std::string build_control_request(const std::string& command, const std::map<std::string, std::string>& params = {}) const;
    std::string build_temperature_request(const std::string& component, double temperature) const;

    // Response parsers
    bool parse_printer_info(const nlohmann::json& response);
    bool parse_job_info(const nlohmann::json& response);
    bool parse_telemetry_info(const nlohmann::json& response);
    bool parse_system_info(const nlohmann::json& response);

    // Error handling
    void handle_http_error(int status_code, const std::string& response);
    bool is_error_response(const nlohmann::json& response);
    std::string get_error_message(const nlohmann::json& response);

    // Utility methods
    std::string url_encode(const std::string& str) const;
    void log_debug(const std::string& message) const;
    void log_error(const std::string& message) const;

    // Prusa specific helpers
    PrusaPrinterState map_to_prusa_state(const std::string& state) const;
    PrusaJobState map_to_prusa_job_state(const std::string& state) const;
    PrintJobStatus map_to_print_job_status(PrusaJobState state) const;
};

// Prusa Connect integration
class PrusaConnectService {
public:
    struct ConnectPrinter {
        std::string fingerprint;
        std::string name;
        std::string type;
        std::string firmware;
        bool online = false;
        std::string network_hostname;
        std::string network_ip;
        std::string last_seen;
        std::string token;
    };

    static bool authenticate(const std::string& token);
    static std::vector<ConnectPrinter> get_connect_printers();
    static bool send_gcode_to_connect(const std::string& fingerprint, const std::string& gcode_file);
    static std::vector<std::string> get_connect_files(const std::string& fingerprint);
    static bool start_print_on_connect(const std::string& fingerprint, const std::string& file_id);

private:
    static std::string connect_token_;
    static std::string get_connect_api_url(const std::string& endpoint);
    static std::string send_connect_request(const std::string& endpoint,
                                           const std::string& method = "GET",
                                           const std::string& body = "");
};

// Prusa discovery helper
class PrusaDiscoveryHelper {
public:
    static std::vector<PrinterInfo> discover_prusa_printers(const std::string& network_range = "192.168.1.0/24");
    static PrinterInfo discover_prusa_by_ip(const std::string& ip_address, int port = 80);
    static bool is_prusa_printer(const std::string& ip_address, int port = 80);
    static std::string get_prusa_model(const std::string& ip_address, int port = 80);
    static bool validate_prusa_link(const std::string& ip_address, int port, const std::string& api_key);

private:
    static bool probe_prusa_endpoint(const std::string& url);
    static nlohmann::json get_prusa_device_info(const std::string& base_url);
    static std::vector<std::string> generate_ip_range(const std::string& network_range);
};

} // namespace turbo_snail::printer::protocols