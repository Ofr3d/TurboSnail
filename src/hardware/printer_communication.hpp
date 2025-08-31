#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../ai/neural/path_predictor.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <unordered_map>

namespace mako {
namespace hardware {

// Printer connection types
enum class ConnectionType {
    USB_SERIAL,      // Direct USB connection
    NETWORK_TCP,     // TCP/IP network connection
    WIFI_HTTP,       // WiFi HTTP API (OctoPrint, Klipper, etc.)
    BLUETOOTH,       // Bluetooth connection
    CLOUD_API,       // Cloud-based printer service
    WEBSOCKET        // WebSocket real-time connection
};

// Printer firmware types
enum class FirmwareType {
    MARLIN,          // Marlin firmware
    KLIPPER,         // Klipper firmware
    REPETIER,        // Repetier firmware
    SMOOTHIEWARE,    // Smoothieware firmware
    DUET,            // Duet/RepRapFirmware
    PRUSA,           // PrusaSlicer-specific
    OCTOPRINT,       // OctoPrint integration
    CUSTOM           // Custom firmware implementation
};

// Real-time printer status
struct PrinterStatus {
    // Connection status
    bool is_connected = false;
    bool is_printing = false;
    bool is_paused = false;
    bool is_ready = false;
    
    // Print progress
    double progress_percentage = 0.0;
    std::chrono::seconds estimated_time_remaining{0};
    std::chrono::seconds elapsed_time{0};
    int current_layer = 0;
    int total_layers = 0;
    
    // Temperature status
    double nozzle_temperature = 0.0;
    double nozzle_target_temperature = 0.0;
    double bed_temperature = 0.0;
    double bed_target_temperature = 0.0;
    double chamber_temperature = 0.0;
    
    // Position status
    geometry::Point3D current_position;
    geometry::Point3D target_position;
    bool is_homed = false;
    
    // System status
    std::vector<std::string> active_alerts;
    std::vector<std::string> error_messages;
    double power_usage_watts = 0.0;
    int fan_speed_percentage = 0;
    
    // File system status
    std::string current_file;
    size_t sd_card_free_space_mb = 0;
    size_t sd_card_total_space_mb = 0;
    
    // Advanced status (AI-enhanced)
    double print_quality_score = 0.0;      // AI-predicted quality
    double failure_risk_percentage = 0.0;   // AI failure prediction
    std::vector<std::string> ai_recommendations;
};

// Real-time sensor data
struct SensorData {
    // Temperature sensors
    std::vector<double> nozzle_temperatures;
    std::vector<double> bed_temperatures;
    double chamber_temperature = 0.0;
    double ambient_temperature = 0.0;
    
    // Motion sensors
    geometry::Vector3D acceleration;
    geometry::Vector3D vibration_levels;
    double print_head_speed = 0.0;
    
    // Environmental sensors
    double humidity_percentage = 0.0;
    double air_quality_index = 0.0;
    double noise_level_db = 0.0;
    
    // Power and electrical
    double input_voltage = 0.0;
    double power_consumption = 0.0;
    std::vector<double> stepper_motor_currents;
    
    // Filament sensors
    bool filament_present = true;
    double filament_diameter = 1.75;
    double filament_remaining_meters = 0.0;
    
    // Camera and vision data
    std::vector<uint8_t> layer_image_data;
    bool object_detection_available = false;
    std::vector<std::string> detected_defects;
    
    std::chrono::system_clock::time_point timestamp;
};

// Print job information
struct PrintJob {
    std::string job_id;
    std::string filename;
    std::string gcode_content;
    
    // Job metadata
    size_t file_size_bytes = 0;
    std::chrono::seconds estimated_print_time{0};
    double estimated_filament_usage_meters = 0.0;
    double estimated_material_cost = 0.0;
    
    // Print parameters
    double layer_height = 0.2;
    double nozzle_diameter = 0.4;
    std::string material_type = "PLA";
    int nozzle_temperature = 210;
    int bed_temperature = 60;
    
    // AI optimization parameters
    bool use_ai_optimization = true;
    double ai_speed_multiplier = 1.0;
    double ai_quality_target = 0.8;
    
    // Job status
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point started_at;
    std::chrono::system_clock::time_point completed_at;
    
    enum class Status {
        QUEUED,
        PREPARING,
        PRINTING,
        PAUSED,
        COMPLETED,
        FAILED,
        CANCELLED
    } status = Status::QUEUED;
};

// Advanced printer communication system with AI integration
class PrinterCommunicator {
public:
    // Connection configuration
    struct ConnectionConfig {
        ConnectionType connection_type = ConnectionType::USB_SERIAL;
        FirmwareType firmware_type = FirmwareType::MARLIN;
        
        // Connection parameters
        std::string device_path = "/dev/ttyUSB0";  // For USB serial
        std::string ip_address = "192.168.1.100"; // For network
        int port = 80;
        std::string api_key;
        
        // Communication settings
        int baud_rate = 115200;
        double timeout_seconds = 30.0;
        int max_retries = 3;
        double retry_delay_seconds = 1.0;
        
        // Advanced features
        bool enable_real_time_monitoring = true;
        bool enable_ai_quality_monitoring = true;
        bool enable_predictive_maintenance = true;
        bool enable_auto_recovery = true;
        
        // Security
        bool use_ssl = false;
        std::string ssl_cert_path;
        bool verify_ssl_certificates = true;
    };
    
    // Event callbacks for real-time updates
    using StatusUpdateCallback = std::function<void(const PrinterStatus&)>;
    using SensorDataCallback = std::function<void(const SensorData&)>;
    using ErrorCallback = std::function<void(const std::string&)>;
    using PrintCompletedCallback = std::function<void(const PrintJob&)>;
    using AIRecommendationCallback = std::function<void(const std::vector<std::string>&)>;
    
    // Constructor and connection management
    PrinterCommunicator(const ConnectionConfig& config = ConnectionConfig{});
    ~PrinterCommunicator();
    
    // Connection management
    bool connect();
    void disconnect();
    bool is_connected() const;
    bool test_connection();
    
    // Printer discovery and identification
    static std::vector<std::string> discover_printers();
    std::string get_printer_info();
    std::string get_firmware_version();
    std::unordered_map<std::string, std::string> get_printer_capabilities();
    
    // Print job management
    bool start_print_job(const PrintJob& job);
    bool pause_print();
    bool resume_print();
    bool cancel_print();
    bool stop_print();
    
    PrintJob get_current_job() const;
    std::vector<PrintJob> get_print_history() const;
    
    // Real-time monitoring
    PrinterStatus get_current_status();
    SensorData get_current_sensor_data();
    void enable_real_time_updates(bool enable);
    
    // Temperature control
    bool set_nozzle_temperature(int temperature);
    bool set_bed_temperature(int temperature);
    bool set_chamber_temperature(int temperature);
    bool wait_for_temperature(int target_temp, double timeout_seconds = 300.0);
    
    // Motion control
    bool home_axes(bool x = true, bool y = true, bool z = true);
    bool move_to_position(const geometry::Point3D& position, double speed = 3000.0);
    bool set_fan_speed(int percentage);
    bool enable_motors(bool enable);
    
    // G-code execution
    bool send_gcode_command(const std::string& command);
    std::vector<std::string> send_gcode_commands(const std::vector<std::string>& commands);
    bool upload_gcode_file(const std::string& filename, const std::string& gcode_content);
    
    // Advanced features with AI integration
    bool enable_ai_quality_monitoring();
    bool enable_predictive_failure_detection();
    void set_ai_optimization_parameters(double quality_target, double speed_preference);
    
    // Real-time AI-powered adjustments
    bool apply_ai_parameter_adjustment(const ai::neural::PredictionResult& prediction);
    void enable_adaptive_layer_height(bool enable);
    void enable_adaptive_speed_control(bool enable);
    void enable_adaptive_temperature_control(bool enable);
    
    // Camera and vision integration
    bool enable_layer_monitoring();
    std::vector<uint8_t> capture_layer_image();
    std::vector<std::string> analyze_print_quality();
    bool detect_print_defects();
    
    // File management
    std::vector<std::string> list_files();
    bool delete_file(const std::string& filename);
    size_t get_free_space();
    
    // Maintenance and diagnostics
    std::vector<std::string> run_diagnostic_tests();
    std::string get_diagnostic_report();
    bool perform_bed_leveling();
    bool calibrate_extruder();
    
    // Event handling
    void set_status_update_callback(StatusUpdateCallback callback);
    void set_sensor_data_callback(SensorDataCallback callback);
    void set_error_callback(ErrorCallback callback);
    void set_print_completed_callback(PrintCompletedCallback callback);
    void set_ai_recommendation_callback(AIRecommendationCallback callback);
    
    // Emergency controls
    bool emergency_stop();
    bool reset_printer();
    bool recover_from_error();
    
private:
    class Impl; // PIMPL for complex communication implementation
    std::unique_ptr<Impl> pimpl_;
    
    ConnectionConfig config_;
    PrinterStatus current_status_;
    SensorData current_sensor_data_;
    PrintJob current_job_;
    
    // Callback storage
    StatusUpdateCallback status_callback_;
    SensorDataCallback sensor_callback_;
    ErrorCallback error_callback_;
    PrintCompletedCallback completion_callback_;
    AIRecommendationCallback ai_callback_;
    
    // Internal communication helpers
    bool send_raw_command(const std::string& command);
    std::string receive_response(double timeout_seconds = 10.0);
    void process_status_updates();
    void monitor_sensor_data();
    
    // AI integration helpers
    void analyze_print_quality_in_real_time();
    void predict_potential_failures();
    void generate_optimization_recommendations();
};

// Multi-printer management for print farms
class PrintFarmManager {
public:
    struct FarmConfig {
        int max_concurrent_prints = 10;
        bool enable_load_balancing = true;
        bool enable_automatic_queue_management = true;
        bool enable_centralized_monitoring = true;
        
        // Queue management
        double priority_weight_speed = 0.3;
        double priority_weight_quality = 0.4;
        double priority_weight_cost = 0.3;
        
        // Failure handling
        bool enable_automatic_failover = true;
        int max_retry_attempts = 2;
        double retry_delay_minutes = 10.0;
    };
    
    PrintFarmManager(const FarmConfig& config = FarmConfig{});
    
    // Printer fleet management
    void add_printer(const std::string& printer_id, 
                    std::shared_ptr<PrinterCommunicator> communicator);
    void remove_printer(const std::string& printer_id);
    std::vector<std::string> get_available_printers() const;
    
    // Job queue management
    std::string queue_print_job(const PrintJob& job);
    bool cancel_queued_job(const std::string& job_id);
    void set_job_priority(const std::string& job_id, int priority);
    std::vector<PrintJob> get_print_queue() const;
    
    // Load balancing and optimization
    std::string select_optimal_printer(const PrintJob& job);
    void distribute_print_jobs();
    void balance_printer_workload();
    
    // Fleet monitoring
    std::vector<PrinterStatus> get_all_printer_statuses() const;
    std::unordered_map<std::string, double> get_printer_utilization() const;
    double get_overall_farm_efficiency() const;
    
    // Maintenance scheduling
    void schedule_maintenance(const std::string& printer_id, 
                            std::chrono::system_clock::time_point scheduled_time);
    std::vector<std::string> get_printers_needing_maintenance() const;
    
private:
    FarmConfig config_;
    std::unordered_map<std::string, std::shared_ptr<PrinterCommunicator>> printers_;
    std::vector<PrintJob> print_queue_;
    
    void optimize_job_allocation();
    void handle_printer_failure(const std::string& printer_id);
};

// Cloud printer integration
namespace cloud {
    
    class CloudPrinterService {
    public:
        struct CloudConfig {
            std::string cloud_endpoint = "https://api.makoslicer.com";
            std::string api_key;
            std::string user_id;
            bool enable_remote_monitoring = true;
            bool enable_remote_control = false; // Security consideration
        };
        
        CloudPrinterService(const CloudConfig& config);
        
        // Remote monitoring
        void sync_printer_status(const PrinterStatus& status);
        void upload_print_history(const std::vector<PrintJob>& history);
        std::vector<std::string> get_remote_recommendations();
        
        // Cloud-based AI services
        ai::neural::PredictionResult get_cloud_quality_prediction(
            const std::vector<ai::neural::PathFeature>& features);
        std::vector<std::string> get_cloud_optimization_suggestions(
            const PrintJob& job);
        
        // Remote diagnostics
        void upload_diagnostic_data(const std::string& diagnostic_info);
        std::string get_remote_troubleshooting_guide(const std::string& error_code);
        
    private:
        CloudConfig config_;
        std::string make_api_request(const std::string& endpoint, 
                                   const std::string& data = "");
    };
}

// IoT sensor integration
namespace sensors {
    
    class IoTSensorManager {
    public:
        enum class SensorType {
            TEMPERATURE,
            HUMIDITY,
            VIBRATION,
            AIR_QUALITY,
            POWER_CONSUMPTION,
            FILAMENT_DETECTION,
            CAMERA,
            MICROPHONE
        };
        
        void register_sensor(SensorType type, const std::string& sensor_id);
        SensorData collect_all_sensor_data();
        void enable_predictive_maintenance();
        
        std::vector<std::string> detect_anomalies();
        void generate_maintenance_alerts();
        
    private:
        std::unordered_map<SensorType, std::vector<std::string>> registered_sensors_;
    };
}

} // namespace hardware
} // namespace mako