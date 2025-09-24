/**
 * @file printer_communication.hpp
 * @brief Printer Communication Framework for TurboSnail
 *
 * Complete printer communication system supporting USB/Serial, WiFi/Ethernet,
 * and real-time print monitoring with error handling and recovery.
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <queue>
#include <unordered_map>

namespace turbo_snail {
namespace output {

/**
 * @brief Connection types for printer communication
 */
enum class ConnectionType {
    USB_SERIAL,      // USB/Serial connection
    ETHERNET,        // Ethernet/WiFi connection
    BLUETOOTH,       // Bluetooth connection
    USB_VIRTUAL,      // Virtual USB device
    NETWORK_SOCKET,  // Network socket connection
    CUSTOM           // Custom connection type
};

/**
 * @brief Communication protocols
 */
enum class Protocol {
    MARLIN,          // Marlin protocol
    REPETIER,        // Repetier protocol
    KISS,            // Klipper protocol
    SMOOTHIE,        // Smoothie protocol
    GRBL,            // GRBL protocol
    CUSTOM           // Custom protocol
};

/**
 * @brief Printer status information
 */
struct PrinterStatus {
    bool is_connected = false;
    bool is_printing = false;
    bool is_paused = false;
    bool has_error = false;

    // Temperature information
    double nozzle_temp = 0.0;
    double nozzle_target_temp = 0.0;
    double bed_temp = 0.0;
    double bed_target_temp = 0.0;

    // Position information
    double x_position = 0.0;
    double y_position = 0.0;
    double z_position = 0.0;
    double e_position = 0.0;

    // Print progress
    double print_progress = 0.0;    // 0.0 to 1.0
    int current_layer = 0;
    int total_layers = 0;
    double print_time_elapsed = 0.0;
    double print_time_remaining = 0.0;

    // Buffer status
    int buffer_usage = 0;            // Percentage
    int buffer_capacity = 0;

    // Error information
    std::string error_message;
    std::string last_response;

    // Connection info
    std::string connection_info;
    ConnectionType connection_type = ConnectionType::USB_SERIAL;

    PrinterStatus() = default;
};

/**
 * @brief Connection parameters
 */
struct ConnectionParams {
    ConnectionType type = ConnectionType::USB_SERIAL;
    Protocol protocol = Protocol::MARLIN;

    // USB/Serial parameters
    std::string port_name;           // COM port or device path
    int baud_rate = 115200;          // Serial baud rate
    int data_bits = 8;                // Data bits
    int stop_bits = 1;                // Stop bits
    char parity = 'N';                // Parity (N/E/O)

    // Network parameters
    std::string host_address;        // IP address or hostname
    int port = 23;                   // Network port
    std::string api_key;             // API key for authentication

    // Timeout settings
    int connection_timeout_ms = 5000;   // Connection timeout
    int read_timeout_ms = 1000;         // Read timeout
    int write_timeout_ms = 1000;        // Write timeout
    int keep_alive_interval_ms = 30000;  // Keep-alive interval

    // Retry settings
    int max_retry_attempts = 3;
    int retry_delay_ms = 1000;

    // Buffer settings
    int command_buffer_size = 1024;
    int response_buffer_size = 4096;

    ConnectionParams() = default;
};

/**
 * @brief Command result
 */
struct CommandResult {
    bool success = false;
    std::string response;
    std::string error_message;
    std::chrono::steady_clock::time_point timestamp;
    double execution_time_ms = 0.0;

    CommandResult() : timestamp(std::chrono::steady_clock::now()) {}
};

/**
 * @brief Print job information
 */
struct PrintJob {
    std::string job_id;
    std::string filename;
    std::string gcode_data;

    // Job settings
    double total_estimated_time = 0.0;
    double total_filament_used = 0.0;
    int total_layers = 0;

    // Progress tracking
    std::chrono::steady_clock::time_point start_time;
    double progress = 0.0;
    int current_layer = 0;
    bool is_paused = false;
    bool is_cancelled = false;

    // Quality metrics
    int errors_encountered = 0;
    int retries_performed = 0;

    PrintJob() : start_time(std::chrono::steady_clock::now()) {}
};

/**
 * @brief Communication event types
 */
enum class EventType {
    CONNECTED,
    DISCONNECTED,
    PRINT_STARTED,
    PRINT_PAUSED,
    PRINT_RESUMED,
    PRINT_COMPLETED,
    PRINT_FAILED,
    ERROR_OCCURRED,
    WARNING_OCCURRED,
    STATUS_UPDATE,
    TEMPERATURE_UPDATE,
    POSITION_UPDATE,
    PROGRESS_UPDATE
};

/**
 * @brief Event data structure
 */
struct EventData {
    EventType type;
    std::string message;
    PrinterStatus status;
    std::chrono::steady_clock::time_point timestamp;

    // Additional data based on event type
    std::unordered_map<std::string, std::string> additional_data;

    EventData(EventType t, const std::string& msg = "")
        : type(t), message(msg), timestamp(std::chrono::steady_clock::now()) {}
};

/**
 * @brief Event callback function type
 */
using EventCallback = std::function<void(const EventData&)>;

/**
 * @brief Progress callback function type
 */
using ProgressCallback = std::function<void(double progress, const std::string& status)>;

/**
 * @brief Printer Communication Framework
 *
 * Complete communication system for connecting to and controlling 3D printers
 * via USB/Serial, WiFi/Ethernet, and other protocols.
 */
class PrinterCommunication {
public:
    /**
     * @brief Constructor
     */
    PrinterCommunication();

    /**
     * @brief Destructor
     */
    ~PrinterCommunication();

    // Connection management
    bool connect(const ConnectionParams& params);
    bool disconnect();
    bool is_connected() const;
    bool reconnect();

    // Command execution
    CommandResult send_command(const std::string& command, bool wait_for_response = true);
    CommandResult send_gcode(const std::string& gcode, bool wait_for_response = true);
    std::vector<CommandResult> send_commands(const std::vector<std::string>& commands);

    // File transfer and printing
    bool start_print(const std::string& gcode_data, const std::string& job_id = "");
    bool start_print_from_file(const std::string& filename, const std::string& job_id = "");
    bool pause_print();
    bool resume_print();
    bool cancel_print();
    bool abort_print();

    // Status monitoring
    PrinterStatus get_status() const;
    bool update_status();
    void start_status_monitoring(int interval_ms = 1000);
    void stop_status_monitoring();

    // Temperature control
    bool set_nozzle_temperature(double temperature, bool wait = false);
    bool set_bed_temperature(double temperature, bool wait = false);
    bool wait_for_temperature(double nozzle_temp, double bed_temp, int timeout_ms = 300000);

    // Movement control
    bool home_axes(const std::string& axes = "XYZ");
    bool move_to(const std::string& position, double feed_rate = 0.0);
    bool extrude(double amount, double feed_rate = 0.0);
    bool retract(double amount = 1.0, double feed_rate = 25.0);

    // File operations
    std::vector<std::string> list_files() const;
    bool delete_file(const std::string& filename);
    bool upload_file(const std::string& local_path, const std::string& remote_path);
    bool download_file(const std::string& remote_path, const std::string& local_path);

    // Printer information
    std::string get_printer_info() const;
    std::string get_firmware_version() const;
    std::vector<std::string> get_capabilities() const;

    // Configuration
    void set_connection_params(const ConnectionParams& params);
    ConnectionParams get_connection_params() const;

    // Event handling
    void register_event_callback(EventType type, EventCallback callback);
    void unregister_event_callback(EventType type);
    void register_progress_callback(ProgressCallback callback);

    // Error handling and recovery
    bool has_error() const;
    std::string get_last_error() const;
    void clear_error();
    bool perform_error_recovery();

    // Configuration management
    bool save_config(const std::string& filename) const;
    bool load_config(const std::string& filename);

    // Print queue management
    std::vector<PrintJob> get_print_queue() const;
    bool add_to_queue(const PrintJob& job);
    bool remove_from_queue(const std::string& job_id);
    bool clear_queue();

private:
    // Connection implementation
    bool connect_usb_serial(const ConnectionParams& params);
    bool connect_network(const ConnectionParams& params);
    bool connect_bluetooth(const ConnectionParams& params);

    // Protocol handlers
    bool handle_marlin_protocol(const std::string& command, std::string& response);
    bool handle_klipper_protocol(const std::string& command, std::string& response);
    bool handle_smoothie_protocol(const std::string& command, std::string& response);

    // Communication threads
    void communication_thread();
    void status_monitor_thread();
    void print_job_thread();

    // Data processing
    std::string process_response(const std::string& raw_response);
    PrinterStatus parse_status_response(const std::string& response);
    void update_temperatures(const std::string& response);
    void update_position(const std::string& response);

    // Error handling
    void handle_communication_error(const std::string& error);
    void handle_protocol_error(const std::string& error);
    void handle_timeout_error(const std::string& command);

    // Event system
    void emit_event(EventType type, const std::string& message = "");
    void emit_progress(double progress, const std::string& status);

    // Utility functions
    std::string format_gcode_command(const std::string& command) const;
    bool validate_gcode(const std::string& gcode) const;
    std::string escape_string(const std::string& input) const;

    // Buffer management
    bool send_buffered_data();
    void clear_buffers();
    bool buffer_command(const std::string& command);

    // Thread synchronization
    std::mutex connection_mutex_;
    std::mutex status_mutex_;
    std::mutex command_mutex_;
    std::mutex event_mutex_;
    std::condition_variable command_cv_;
    std::condition_variable status_cv_;

    // Connection state
    ConnectionParams connection_params_;
    bool is_connected_ = false;
    bool should_disconnect_ = false;
    std::atomic<bool> is_running_{false};

    // Communication state
    std::string last_error_;
    PrinterStatus current_status_;

    // Command processing
    std::queue<std::string> command_queue_;
    std::queue<std::string> response_queue_;

    // Print job management
    std::queue<PrintJob> print_queue_;
    PrintJob* current_job_ = nullptr;

    // Threading
    std::thread communication_thread_;
    std::thread status_thread_;
    std::thread print_thread_;

    // Event callbacks
    std::unordered_map<EventType, std::vector<EventCallback>> event_callbacks_;
    ProgressCallback progress_callback_;

    // Platform-specific implementation
    class Impl;
    std::unique_ptr<Impl> pimpl_;

    // Performance monitoring
    struct PerformanceMetrics {
        size_t commands_sent = 0;
        size_t commands_failed = 0;
        double average_response_time = 0.0;
        size_t bytes_sent = 0;
        size_t bytes_received = 0;
        std::chrono::steady_clock::time_point last_activity;
    };

    PerformanceMetrics metrics_;

    // Configuration validation
    bool validate_connection_params(const ConnectionParams& params) const;
    bool validate_protocol_settings(const ConnectionParams& params) const;

    // Recovery mechanisms
    bool attempt_connection_recovery();
    bool attempt_command_retry(const std::string& command, int retry_count);
    void perform_connection_health_check();
};

/**
 * @brief Printer discovery system
 */
class PrinterDiscovery {
public:
    /**
     * @brief Discover available printers
     * @param connection_types Types of connections to search for
     * @return List of discovered printers
     */
    static std::vector<ConnectionParams> discover_printers(
        const std::vector<ConnectionType>& connection_types = {
            ConnectionType::USB_SERIAL,
            ConnectionType::NETWORK_SOCKET
        });

    /**
     * @brief Test connection to a specific printer
     * @param params Connection parameters
     * @return True if connection is successful
     */
    static bool test_connection(const ConnectionParams& params);

    /**
     * @brief Get printer capabilities
     * @param params Connection parameters
     * @return List of supported capabilities
     */
    static std::vector<std::string> get_printer_capabilities(const ConnectionParams& params);

private:
    static std::vector<ConnectionParams> discover_usb_printers();
    static std::vector<ConnectionParams> discover_network_printers();
    static std::vector<ConnectionParams> discover_bluetooth_printers();
};

/**
 * @brief Factory functions for common printer configurations
 */
ConnectionParams create_marlin_usb_params(const std::string& port = "auto");
ConnectionParams create_klipper_network_params(const std::string& host = "192.168.1.100");
ConnectionParams create_octoprint_params(const std::string& host = "192.168.1.100",
                                       const std::string& api_key = "");
ConnectionParams create_bambu_params(const std::string& host = "192.168.1.100");

/**
 * @brief Utility functions
 */
std::string protocol_to_string(Protocol protocol);
Protocol string_to_protocol(const std::string& protocol_str);
std::string connection_type_to_string(ConnectionType type);
ConnectionType string_to_connection_type(const std::string& type_str);

/**
 * @brief Validation functions
 */
bool validate_gcode_syntax(const std::string& gcode);
bool validate_connection_string(const std::string& connection_string);
bool is_safe_command(const std::string& command);

} // namespace output
} // namespace turbo_snail