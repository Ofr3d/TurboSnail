#pragma once

#include <string>
#include <functional>
#include <memory>
#include <vector>
#include <map>
#include <future>
#include <mutex>
#include <atomic>

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <nlohmann/json.hpp>

namespace turbo_snail::printer {

// Common printer connection status
enum class PrinterConnectionStatus {
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    AUTHENTICATING,
    AUTHENTICATED,
    ERROR_CONNECTION,
    ERROR_AUTHENTICATION,
    ERROR_NETWORK,
    ERROR_TIMEOUT
};

// Common print job status
enum class PrintJobStatus {
    IDLE,
    PREPARING,
    PRINTING,
    PAUSED,
    COMPLETED,
    FAILED,
    CANCELLED,
    UNKNOWN
};

// Common printer information
struct PrinterInfo {
    std::string id;                   // Unique printer identifier
    std::string name;                 // User-defined printer name
    std::string model;                // Printer model (P1S, P1P, A1, X1C, Ender3, etc.)
    std::string manufacturer;         // Bambu Lab, Prusa, Creality, etc.
    std::string ip_address;           // Network IP address
    std::string serial_port;          // Serial port for USB connection
    int port = 80;                    // Network port
    std::string firmware_version;     // Current firmware version
    std::string connection_type;      // "http", "mqtt", "serial"
    std::string access_code;          // Access code/password
    bool developer_mode = false;       // Developer mode enabled
    bool supports_wifi = false;       // WiFi capability
    bool supports_ethernet = false;   // Ethernet capability
    bool supports_usb = false;        // USB capability
};

// Print job information
struct PrintJob {
    std::string id;                   // Unique job identifier
    std::string name;                 // Job name
    std::string gcode_file_path;      // Local path to G-code file
    std::string filament_type;        // PLA, ABS, PETG, etc.
    std::string bed_type;             // Textured, smooth, etc.
    float nozzle_temp = 220.0f;       // Nozzle temperature
    float bed_temp = 60.0f;           // Bed temperature
    int layer_count = 0;              // Total layers
    float estimated_time = 0.0f;      // Estimated print time (hours)
    float filament_used = 0.0f;       // Filament usage (grams)
    float progress = 0.0f;            // Current progress (0.0-1.0)
    PrintJobStatus status = PrintJobStatus::IDLE;
    std::string status_message;       // Status details
};

// Printer capabilities
struct PrinterCapabilities {
    bool supports_temperature_control = false;
    bool supports_bed_leveling = false;
    bool supports_flow_calibration = false;
    bool supports_vibration_calibration = false;
    bool supports_filament_sensing = false;
    bool supports_camera = false;
    bool supports_timelapse = false;
    int max_nozzle_temp = 250;
    int max_bed_temp = 100;
    std::vector<std::string> supported_filaments;
    int max_build_volume_x = 220;
    int max_build_volume_y = 220;
    int max_build_volume_z = 250;
};

// Callback types
using ProgressCallback = std::function<void(float progress, const std::string& status)>;
using StatusCallback = std::function<void(PrinterConnectionStatus status, const std::string& message)>;
using PrintStatusCallback = std::function<void(PrintJobStatus status, const std::string& details)>;
using DiscoveryCallback = std::function<void(const std::vector<PrinterInfo>& printers)>;

// Base printer interface
class IPrinter {
public:
    virtual ~IPrinter() = default;

    // Connection management
    virtual bool connect() = 0;
    virtual void disconnect() = 0;
    virtual bool is_connected() const = 0;
    virtual PrinterConnectionStatus get_connection_status() const = 0;

    // Printer information
    virtual bool get_printer_info(PrinterInfo& info) = 0;
    virtual bool get_capabilities(PrinterCapabilities& caps) = 0;
    virtual bool get_current_status(std::map<std::string, std::string>& status) = 0;

    // Print operations
    virtual bool send_print_job(const PrintJob& job, ProgressCallback progress = nullptr) = 0;
    virtual bool start_print() = 0;
    virtual bool pause_print() = 0;
    virtual bool resume_print() = 0;
    virtual bool cancel_print() = 0;

    // File operations
    virtual bool upload_gcode_file(const std::string& local_path, const std::string& remote_name, ProgressCallback progress = nullptr) = 0;
    virtual bool delete_remote_file(const std::string& remote_name) = 0;
    virtual std::vector<std::string> list_remote_files() = 0;

    // Control operations
    virtual bool home_printer() = 0;
    virtual bool heat_bed(float temperature) = 0;
    virtual bool heat_nozzle(float temperature) = 0;
    virtual bool load_filament() = 0;
    virtual bool unload_filament() = 0;

    // Calibration
    virtual bool start_bed_leveling() = 0;
    virtual bool start_vibration_calibration() = 0;
    virtual bool start_flow_calibration() = 0;

    // Callbacks
    virtual void set_status_callback(StatusCallback callback) = 0;
    virtual void set_print_status_callback(PrintStatusCallback callback) = 0;

    // Error handling
    virtual bool auto_reconnect_enabled() const = 0;
    virtual void enable_auto_reconnect(bool enable) = 0;
    virtual void attempt_reconnection() = 0;

    // Real-time monitoring
    virtual bool start_monitoring() = 0;
    virtual void stop_monitoring() = 0;
    virtual bool is_monitoring() const = 0;
};

// Printer factory
class PrinterFactory {
public:
    static std::unique_ptr<IPrinter> create_printer(const PrinterInfo& info);
    static std::vector<std::string> get_supported_manufacturers();
    static std::vector<std::string> get_supported_models(const std::string& manufacturer);
};

// Printer discovery service
class PrinterDiscovery {
public:
    static PrinterDiscovery& instance();

    // Network discovery
    void start_network_discovery(const std::string& network_range = "192.168.1.0/24");
    void stop_network_discovery();
    bool is_discovering() const;

    // Serial port discovery
    void start_serial_discovery();
    void stop_serial_discovery();

    // Discovery results
    std::vector<PrinterInfo> get_discovered_printers();
    void set_discovery_callback(DiscoveryCallback callback);

    // Manual discovery
    std::vector<PrinterInfo> discover_bambu_printers();
    std::vector<PrinterInfo> discover_prusa_printers();
    std::vector<PrinterInfo> discover_creality_printers();
    std::vector<PrinterInfo> discover_generic_printers();

private:
    PrinterDiscovery() = default;
    std::vector<PrinterInfo> discovered_printers_;
    DiscoveryCallback discovery_callback_;
    std::atomic<bool> discovering_network_{false};
    std::atomic<bool> discovering_serial_{false};
    std::mutex discovery_mutex_;

    void network_discovery_thread(const std::string& network_range);
    void serial_discovery_thread();
    bool ping_printer(const std::string& ip_address);
    bool check_printer_port(const std::string& ip_address, int port);
};

// Printer connection manager
class PrinterConnectionManager {
public:
    static PrinterConnectionManager& instance();

    // Printer management
    bool add_printer(const PrinterInfo& info);
    bool remove_printer(const std::string& printer_id);
    std::vector<PrinterInfo> get_saved_printers();
    std::unique_ptr<IPrinter> get_printer(const std::string& printer_id);

    // Connection management
    bool connect_to_printer(const std::string& printer_id);
    void disconnect_from_printer(const std::string& printer_id);
    bool is_printer_connected(const std::string& printer_id);

    // Configuration persistence
    bool save_printer_config(const PrinterInfo& info);
    bool load_printer_config(const std::string& printer_id, PrinterInfo& info);

    // Auto-reconnect
    void enable_auto_reconnect(bool enable);
    bool is_auto_reconnect_enabled() const;

private:
    PrinterConnectionManager() = default;
    std::map<std::string, PrinterInfo> saved_printers_;
    std::map<std::string, std::unique_ptr<IPrinter>> active_printers_;
    std::mutex printers_mutex_;
    bool auto_reconnect_enabled_ = false;

    std::string get_config_file_path();
    void auto_reconnect_thread();
};

// Print job manager
class PrintJobManager {
public:
    static PrintJobManager& instance();

    // Job management
    std::string create_print_job(const PrintJob& job);
    bool update_print_job(const std::string& job_id, const PrintJob& job);
    bool delete_print_job(const std::string& job_id);
    PrintJob get_print_job(const std::string& job_id);
    std::vector<PrintJob> get_all_print_jobs();

    // Job execution
    bool execute_print_job(const std::string& job_id, const std::string& printer_id);
    bool pause_print_job(const std::string& job_id);
    bool resume_print_job(const std::string& job_id);
    bool cancel_print_job(const std::string& job_id);

    // Job monitoring
    void start_job_monitoring(const std::string& job_id);
    void stop_job_monitoring(const std::string& job_id);
    bool is_job_monitoring(const std::string& job_id);

    // Callbacks
    void set_job_progress_callback(const std::string& job_id, ProgressCallback callback);
    void set_job_status_callback(const std::string& job_id, PrintStatusCallback callback);

private:
    PrintJobManager() = default;
    std::map<std::string, PrintJob> print_jobs_;
    std::map<std::string, ProgressCallback> progress_callbacks_;
    std::map<std::string, PrintStatusCallback> status_callbacks_;
    std::mutex jobs_mutex_;

    std::string generate_job_id();
    void job_monitoring_thread(const std::string& job_id);
};

} // namespace turbo_snail::printer