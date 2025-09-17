#pragma once

#include <string>
#include <functional>
#include <memory>
#include <vector>
#include <map>

namespace turbo_snail::printer {

// Bambu printer connection status
enum class BambuConnectionStatus {
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    AUTHENTICATING,
    AUTHENTICATED,
    ERROR_CONNECTION,
    ERROR_AUTHENTICATION,
    ERROR_NETWORK
};

// Print job status from Bambu printer
enum class BambuPrintStatus {
    IDLE,
    PREPARING,
    PRINTING,
    PAUSED,
    COMPLETED,
    FAILED,
    CANCELLED,
    UNKNOWN
};

// Bambu printer information
struct BambuPrinterInfo {
    std::string device_id;          // Serial number
    std::string model;              // P1S, P1P, A1, X1C, etc.
    std::string name;               // User-defined printer name
    std::string ip_address;         // LAN IP address
    std::string firmware_version;   // Current firmware version
    std::string access_code;        // LAN access code from printer
    bool developer_mode = false;    // Is developer mode enabled
};

// Print job information for Bambu printer
struct BambuPrintJob {
    std::string project_name;       // Name for the print job
    std::string gcode_file_path;    // Local path to G-code file
    int print_sequence = 0;         // Print sequence number
    std::string filament_type = "PLA"; // Filament type (PLA, ABS, etc.)
    std::string bed_type = "textured"; // Bed type (smooth, textured, etc.)
    float nozzle_temp = 220.0f;     // Nozzle temperature
    float bed_temp = 60.0f;         // Bed temperature
    int layer_count = 0;            // Total layers in print
    float estimated_time = 0.0f;    // Estimated print time (hours)
    float filament_used = 0.0f;     // Estimated filament usage (grams)
};

// Progress callback for print operations
using ProgressCallback = std::function<void(float progress, const std::string& status)>;
using StatusCallback = std::function<void(BambuConnectionStatus status, const std::string& message)>;
using PrintStatusCallback = std::function<void(BambuPrintStatus status, const std::string& details)>;

// Bambu Lab printer connection and communication class
class BambuPrinter {
public:
    BambuPrinter();
    ~BambuPrinter();

    // Connection management
    bool connect(const std::string& ip_address, const std::string& device_id, const std::string& access_code);
    void disconnect();
    bool is_connected() const { return status_ == BambuConnectionStatus::CONNECTED || status_ == BambuConnectionStatus::AUTHENTICATED; }
    BambuConnectionStatus get_status() const { return status_; }

    // Printer discovery
    static std::vector<BambuPrinterInfo> discover_printers();
    static bool ping_printer(const std::string& ip_address);
    static bool is_bambu_printer_at_ip(const std::string& ip_address);

    // Printer information
    bool get_printer_info(BambuPrinterInfo& info);
    bool get_current_status(std::map<std::string, std::string>& status);

    // Print operations
    bool send_print_job(const BambuPrintJob& job, ProgressCallback progress = nullptr);
    bool start_print();
    bool pause_print();
    bool resume_print();
    bool cancel_print();

    // File operations
    bool upload_gcode_file(const std::string& local_path, const std::string& remote_name, ProgressCallback progress = nullptr);
    bool delete_remote_file(const std::string& remote_name);
    std::vector<std::string> list_remote_files();

    // Real-time monitoring
    void set_status_callback(StatusCallback callback) { status_callback_ = callback; }
    void set_print_status_callback(PrintStatusCallback callback) { print_status_callback_ = callback; }
    
    // Error recovery and reconnection
    bool auto_reconnect_enabled() const { return auto_reconnect_; }
    void enable_auto_reconnect(bool enable = true) { auto_reconnect_ = enable; }
    void attempt_reconnection();

    // Control operations
    bool home_printer();
    bool heat_bed(float temperature);
    bool heat_nozzle(float temperature);
    bool load_filament();
    bool unload_filament();

    // Settings and calibration
    bool start_bed_leveling();
    bool start_vibration_calibration();
    bool start_flow_calibration();

private:
    // Internal connection state
    BambuConnectionStatus status_;
    BambuPrinterInfo printer_info_;
    
    // Callbacks
    StatusCallback status_callback_;
    PrintStatusCallback print_status_callback_;
    
    // Reconnection settings
    bool auto_reconnect_ = false;
    std::string last_ip_;
    std::string last_device_id_;
    std::string last_access_code_;

    // MQTT client implementation (will be added when library is available)
    struct Impl;
    std::unique_ptr<Impl> impl_;

    // Internal methods
    void set_status(BambuConnectionStatus status, const std::string& message = "");
    bool send_mqtt_command(const std::string& topic, const std::string& payload);
    void handle_mqtt_message(const std::string& topic, const std::string& payload);
    std::string create_print_command_json(const BambuPrintJob& job);
    void parse_printer_status(const std::string& json_response);
};

// Bambu Lab printer discovery and management
class BambuPrinterManager {
public:
    static BambuPrinterManager& instance();

    // Printer management
    void add_printer(const BambuPrinterInfo& info);
    void remove_printer(const std::string& device_id);
    std::vector<BambuPrinterInfo> get_saved_printers();
    bool save_printer_config(const BambuPrinterInfo& info);
    bool load_printer_config(const std::string& device_id, BambuPrinterInfo& info);

    // Auto-discovery
    void start_discovery();
    void stop_discovery();
    bool is_discovering() const { return discovering_; }

    // Network utilities
    static std::vector<std::string> get_local_network_ips();
    static bool is_bambu_printer(const std::string& ip_address);

private:
    BambuPrinterManager() = default;
    std::vector<BambuPrinterInfo> saved_printers_;
    bool discovering_ = false;
    
    void discovery_thread();
    std::string get_config_file_path();
};

} // namespace turbo_snail::printer