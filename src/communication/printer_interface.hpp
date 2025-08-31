#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../core/config/print_config.hpp"
#include "../ai/learning/reinforcement_optimizer.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <thread>
#include <atomic>
#include <chrono>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>

namespace mako {
namespace communication {

// Real-time sensor data from printer
struct PrinterSensorData {
    std::string printer_id;
    std::chrono::system_clock::time_point timestamp;
    
    // Temperature sensors
    double hotend_temperature = 0.0;           // °C
    double bed_temperature = 0.0;              // °C
    double chamber_temperature = 0.0;          // °C (if available)
    double ambient_temperature = 22.0;         // °C
    
    // Position sensors
    geometry::Point3D current_position = {0.0, 0.0, 0.0}; // mm
    geometry::Point3D target_position = {0.0, 0.0, 0.0};  // mm
    double position_accuracy = 0.01;           // mm deviation from target
    
    // Motion sensors
    double current_speed = 0.0;                // mm/s
    double target_speed = 0.0;                 // mm/s
    double acceleration = 0.0;                 // mm/s²
    double jerk = 0.0;                        // mm/s³
    
    // Extrusion sensors
    double extruder_position = 0.0;            // mm filament fed
    double flow_rate = 0.0;                    // mm³/s actual extrusion
    double filament_diameter = 1.75;           // mm measured
    double extrusion_pressure = 0.0;           // bar (if available)
    
    // Print quality sensors (advanced printers)
    double layer_adhesion_strength = 0.0;      // 0-1 normalized
    double surface_roughness = 0.0;            // μm Ra value
    double dimensional_accuracy = 0.0;         // mm deviation from model
    bool layer_shift_detected = false;
    bool warping_detected = false;
    bool stringing_detected = false;
    
    // Environmental sensors
    double humidity = 45.0;                    // % relative humidity
    double air_flow = 0.0;                     // m/s air circulation
    double vibration_level = 0.0;              // 0-10 scale
    
    // Power and performance
    double power_consumption = 0.0;            // Watts
    double cpu_usage = 0.0;                    // % printer controller usage
    double memory_usage = 0.0;                 // % printer memory usage
    
    // Print progress
    double completion_percentage = 0.0;        // 0-100%
    int current_layer = 0;
    int total_layers = 0;
    std::chrono::seconds estimated_time_remaining{0};
    
    // Error flags
    std::vector<std::string> active_warnings;
    std::vector<std::string> active_errors;
    bool emergency_stop_triggered = false;
    
    // Custom sensor data (printer-specific)
    std::unordered_map<std::string, double> custom_sensors;
};

// Command to send to printer
struct PrinterCommand {
    std::string command_id;
    std::string printer_id;
    std::chrono::system_clock::time_point timestamp;
    
    enum class CommandType {
        GCODE_COMMAND,          // Raw G-code
        TEMPERATURE_ADJUST,     // Change temperature settings
        SPEED_ADJUST,           // Change printing speed
        PAUSE_PRINT,           // Pause current print
        RESUME_PRINT,          // Resume paused print
        CANCEL_PRINT,          // Cancel current print
        EMERGENCY_STOP,        // Emergency stop all motion
        HOME_AXES,             // Home specified axes
        LEVEL_BED,             // Start bed leveling
        LOAD_FILAMENT,         // Load filament sequence
        UNLOAD_FILAMENT,       // Unload filament sequence
        CALIBRATION_START,     // Start calibration routine
        PARAMETER_UPDATE,      // Update printer parameters
        FIRMWARE_UPDATE,       // Update printer firmware
        DIAGNOSTIC_START       // Start diagnostic routine
    };
    
    CommandType type;
    std::string command_data;                  // Command-specific data
    std::unordered_map<std::string, double> parameters;
    
    // Priority and timing
    int priority = 1;                          // 1-10, higher = more urgent
    bool requires_confirmation = false;
    std::chrono::seconds timeout{30};          // Command timeout
    
    // Response handling
    std::function<void(const std::string&)> success_callback;
    std::function<void(const std::string&)> error_callback;
    
    // Command state
    enum class Status {
        PENDING,
        SENT,
        ACKNOWLEDGED,
        EXECUTING,
        COMPLETED,
        FAILED,
        TIMEOUT
    } status = Status::PENDING;
    
    std::string response_data;
    std::chrono::system_clock::time_point sent_at;
    std::chrono::system_clock::time_point completed_at;
};

// Printer configuration and capabilities
struct PrinterProfile {
    std::string printer_id;
    std::string make_model;                    // "Prusa MK3S+", "Bambu X1C", etc.
    std::string firmware_version;
    
    // Build volume
    geometry::Point3D build_volume_min = {0.0, 0.0, 0.0};
    geometry::Point3D build_volume_max = {200.0, 200.0, 200.0};
    
    // Motion capabilities
    double max_travel_speed = 200.0;           // mm/s
    double max_print_speed = 100.0;            // mm/s
    double max_acceleration = 3000.0;          // mm/s²
    double max_jerk = 10.0;                   // mm/s³
    
    // Temperature capabilities
    double max_hotend_temp = 300.0;            // °C
    double max_bed_temp = 100.0;               // °C
    double max_chamber_temp = 60.0;            // °C
    
    // Extruder capabilities
    int num_extruders = 1;
    std::vector<double> nozzle_diameters = {0.4}; // mm
    double max_flow_rate = 15.0;               // mm³/s
    bool has_linear_advance = false;
    bool has_pressure_advance = false;
    
    // Sensor capabilities
    bool has_bed_leveling = false;
    bool has_filament_sensor = false;
    bool has_power_recovery = false;
    bool has_enclosure = false;
    bool has_camera = false;
    bool has_vibration_damping = false;
    std::vector<std::string> available_sensors;
    
    // Communication settings
    std::string connection_type;               // "usb", "wifi", "ethernet"
    std::string communication_protocol;       // "marlin", "klipper", "bambu", "prusa"
    int baud_rate = 115200;                   // For serial connections
    std::string ip_address;                   // For network connections
    int port = 80;                            // Network port
    
    // Advanced features
    bool supports_input_shaping = false;
    bool supports_pressure_advance = false;
    bool supports_resonance_compensation = false;
    bool supports_adaptive_layer_height = false;
    bool supports_multi_material = false;
    
    // Printer-specific G-code flavors and commands
    std::vector<std::string> supported_gcode_commands;
    std::unordered_map<std::string, std::string> custom_commands; // feature -> gcode
    
    // Calibration data
    geometry::Point2D nozzle_offset = {0.0, 0.0}; // mm from reference
    double z_offset = 0.0;                     // mm bed level offset
    std::vector<std::vector<double>> bed_mesh; // Bed leveling mesh data
    double extrusion_multiplier = 1.0;        // Flow rate correction
    double linear_advance_factor = 0.0;       // K factor
    
    // Performance characteristics
    double typical_print_quality = 0.8;       // 0-1 baseline quality
    double reliability_score = 0.9;           // 0-1 reliability rating
    std::chrono::seconds typical_warmup_time{300}; // Time to reach print temp
    
    // Maintenance tracking
    int total_print_hours = 0;
    std::string last_maintenance_date;
    std::vector<std::string> maintenance_alerts;
};

// Real-time print monitoring and control
class RealTimePrinterInterface {
public:
    struct InterfaceConfig {
        // Connection settings
        int max_concurrent_connections = 10;
        std::chrono::seconds connection_timeout{30};
        std::chrono::seconds command_timeout{60};
        int max_retry_attempts = 3;
        
        // Data collection
        std::chrono::milliseconds sensor_polling_interval{1000}; // 1 second
        std::chrono::milliseconds critical_sensor_interval{100}; // 100ms for temp
        bool enable_continuous_monitoring = true;
        int data_buffer_size = 1000;           // Keep last N sensor readings
        
        // Real-time adaptation
        bool enable_adaptive_control = true;
        bool enable_emergency_intervention = true;
        double quality_threshold = 0.7;       // Intervene if quality drops below
        double temperature_tolerance = 5.0;   // °C tolerance before intervention
        
        // AI integration
        bool enable_ml_predictions = true;
        bool enable_rl_adaptation = true;
        double adaptation_aggressiveness = 0.5; // 0-1, how quickly to adapt
        
        // Logging and analysis
        bool enable_detailed_logging = true;
        std::string log_directory = "./printer_logs/";
        bool compress_historical_data = true;
        int log_retention_days = 30;
    };
    
    explicit RealTimePrinterInterface(const InterfaceConfig& config = InterfaceConfig{});
    ~RealTimePrinterInterface();
    
    // Printer management
    std::string connect_printer(const PrinterProfile& profile);
    void disconnect_printer(const std::string& printer_id);
    bool is_printer_connected(const std::string& printer_id) const;
    std::vector<std::string> get_connected_printers() const;
    
    PrinterProfile get_printer_profile(const std::string& printer_id) const;
    void update_printer_profile(const std::string& printer_id, const PrinterProfile& profile);
    
    // Auto-discovery
    std::vector<PrinterProfile> discover_network_printers();
    std::vector<PrinterProfile> discover_usb_printers();
    
    // Command interface
    std::string send_command(const std::string& printer_id, const PrinterCommand& command);
    PrinterCommand::Status get_command_status(const std::string& command_id) const;
    void cancel_command(const std::string& command_id);
    
    // Convenience command methods
    void emergency_stop(const std::string& printer_id);
    void pause_print(const std::string& printer_id);
    void resume_print(const std::string& printer_id);
    void cancel_print(const std::string& printer_id);
    
    void set_hotend_temperature(const std::string& printer_id, double temperature);
    void set_bed_temperature(const std::string& printer_id, double temperature);
    void adjust_print_speed(const std::string& printer_id, double speed_multiplier);
    void adjust_flow_rate(const std::string& printer_id, double flow_multiplier);
    
    // Real-time monitoring
    void start_monitoring(const std::string& printer_id);
    void stop_monitoring(const std::string& printer_id);
    
    PrinterSensorData get_current_sensor_data(const std::string& printer_id) const;
    std::vector<PrinterSensorData> get_sensor_history(
        const std::string& printer_id,
        std::chrono::system_clock::time_point start_time,
        std::chrono::system_clock::time_point end_time) const;
    
    // Live print analysis
    struct PrintAnalysis {
        double current_quality_score = 0.0;    // 0-1 real-time quality
        double adhesion_quality = 0.0;         // Bed adhesion assessment
        double dimensional_accuracy = 0.0;     // Current layer accuracy
        double surface_finish_quality = 0.0;   // Surface quality score
        
        // Issue detection
        bool warping_risk = false;
        bool stringing_risk = false;
        bool layer_adhesion_risk = false;
        bool temperature_stability_risk = false;
        
        // Predictions
        double estimated_final_quality = 0.0;
        std::chrono::seconds revised_time_estimate{0};
        double failure_probability = 0.0;      // 0-1 probability of print failure
        
        // Recommendations
        std::vector<std::string> immediate_actions;
        std::vector<std::string> parameter_adjustments;
        bool recommend_intervention = false;
        std::string intervention_reason;
    };
    
    PrintAnalysis analyze_current_print(const std::string& printer_id) const;
    
    // AI-powered adaptive control
    void enable_adaptive_control(const std::string& printer_id, bool enabled);
    bool is_adaptive_control_enabled(const std::string& printer_id) const;
    
    struct AdaptationResult {
        bool parameters_adjusted = false;
        std::unordered_map<std::string, double> original_parameters;
        std::unordered_map<std::string, double> adjusted_parameters;
        std::string adaptation_reason;
        double expected_quality_improvement = 0.0;
        std::chrono::system_clock::time_point adaptation_time;
    };
    
    std::vector<AdaptationResult> get_adaptation_history(const std::string& printer_id) const;
    
    // Event handling
    enum class PrinterEvent {
        CONNECTION_ESTABLISHED,
        CONNECTION_LOST,
        PRINT_STARTED,
        PRINT_COMPLETED,
        PRINT_PAUSED,
        PRINT_CANCELLED,
        PRINT_FAILED,
        TEMPERATURE_REACHED,
        FILAMENT_RUNOUT,
        BED_LEVELING_COMPLETE,
        EMERGENCY_STOP,
        QUALITY_DEGRADATION,
        MAINTENANCE_REQUIRED,
        ERROR_DETECTED,
        WARNING_TRIGGERED
    };
    
    using EventCallback = std::function<void(const std::string&, PrinterEvent, const std::string&)>;
    void register_event_callback(PrinterEvent event, EventCallback callback);
    void unregister_event_callback(PrinterEvent event);
    
    // Batch operations
    void send_batch_commands(const std::vector<PrinterCommand>& commands);
    void monitor_multiple_printers(const std::vector<std::string>& printer_ids);
    
    // Print job management
    struct PrintJob {
        std::string job_id;
        std::string printer_id;
        std::string file_name;
        std::string material_type;
        
        std::chrono::system_clock::time_point started_at;
        std::chrono::system_clock::time_point estimated_completion;
        double completion_percentage = 0.0;
        
        PrintJob::Status {
            QUEUED,
            PRINTING,
            PAUSED,
            COMPLETED,
            CANCELLED,
            FAILED
        } status = QUEUED;
        
        std::vector<AdaptationResult> adaptations;
        std::vector<PrintAnalysis> quality_history;
        
        // Final results
        double actual_print_time_hours = 0.0;
        double final_quality_score = 0.0;
        double material_usage_g = 0.0;
        std::string failure_reason; // If failed
    };
    
    std::string start_print_job(const std::string& printer_id, const std::string& gcode_file);
    PrintJob get_print_job_status(const std::string& job_id) const;
    std::vector<PrintJob> get_active_print_jobs() const;
    std::vector<PrintJob> get_print_history(const std::string& printer_id) const;
    
    // Calibration and maintenance
    void start_bed_leveling(const std::string& printer_id);
    void start_nozzle_calibration(const std::string& printer_id);
    void start_flow_calibration(const std::string& printer_id);
    void start_temperature_calibration(const std::string& printer_id);
    
    struct CalibrationResult {
        std::string calibration_type;
        bool success = false;
        std::unordered_map<std::string, double> measured_values;
        std::unordered_map<std::string, double> recommended_adjustments;
        std::string calibration_report;
        std::chrono::system_clock::time_point completed_at;
    };
    
    std::vector<CalibrationResult> get_calibration_history(const std::string& printer_id) const;
    
    // Statistics and reporting
    struct PrinterStatistics {
        std::string printer_id;
        
        // Usage statistics
        double total_print_time_hours = 0.0;
        int total_prints = 0;
        int successful_prints = 0;
        int failed_prints = 0;
        double success_rate = 0.0;
        
        // Performance statistics
        double average_print_quality = 0.0;
        double average_print_speed = 0.0;
        double average_material_usage_per_hour = 0.0;
        double average_power_consumption = 0.0;
        
        // Reliability statistics
        int emergency_stops = 0;
        int communication_errors = 0;
        int temperature_excursions = 0;
        int layer_shifts = 0;
        
        // Maintenance statistics
        std::chrono::system_clock::time_point last_maintenance;
        int hours_since_maintenance = 0;
        std::vector<std::string> pending_maintenance_items;
        
        // Recent performance trend
        std::vector<double> recent_quality_scores; // Last 10 prints
        std::vector<double> recent_completion_times;
        double quality_trend = 0.0;          // Positive = improving
        double efficiency_trend = 0.0;       // Positive = faster
    };
    
    PrinterStatistics get_printer_statistics(const std::string& printer_id) const;
    
    // Data export and integration
    void export_sensor_data(
        const std::string& printer_id,
        const std::string& output_file,
        const std::string& format = "csv") const; // "csv", "json", "binary"
    
    void import_printer_profiles(const std::string& config_file);
    void export_printer_profiles(const std::string& config_file) const;
    
    // Advanced features
    void integrate_rl_optimizer(std::shared_ptr<ai::learning::ReinforcementOptimizer> optimizer);
    void enable_predictive_maintenance(const std::string& printer_id, bool enabled);
    void configure_quality_gates(const std::string& printer_id, 
                                const std::unordered_map<std::string, double>& thresholds);
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    InterfaceConfig config_;
    std::unordered_map<std::string, PrinterProfile> printer_profiles_;
    std::unordered_map<std::string, std::vector<PrinterSensorData>> sensor_data_buffers_;
    std::unordered_map<std::string, PrinterCommand> pending_commands_;
    std::unordered_map<std::string, PrintJob> active_jobs_;
    std::unordered_map<PrinterEvent, EventCallback> event_callbacks_;
    
    // Threading
    std::vector<std::thread> monitor_threads_;
    std::atomic<bool> shutdown_requested_{false};
    mutable std::mutex data_mutex_;
    
    // AI integration
    std::shared_ptr<ai::learning::ReinforcementOptimizer> rl_optimizer_;
    
    // Internal methods
    void monitor_printer_thread(const std::string& printer_id);
    void process_command_queue();
    void handle_sensor_data(const std::string& printer_id, const PrinterSensorData& data);
    void detect_print_issues(const std::string& printer_id, const PrinterSensorData& data);
    
    bool send_raw_command(const std::string& printer_id, const std::string& command);
    std::string receive_response(const std::string& printer_id, int timeout_ms = 5000);
    
    void trigger_event(const std::string& printer_id, PrinterEvent event, const std::string& data);
    AdaptationResult apply_rl_adaptation(const std::string& printer_id, const PrintAnalysis& analysis);
    
    // Protocol-specific implementations
    bool connect_marlin_printer(const PrinterProfile& profile);
    bool connect_klipper_printer(const PrinterProfile& profile);
    bool connect_bambu_printer(const PrinterProfile& profile);
    bool connect_prusa_printer(const PrinterProfile& profile);
    
    PrinterSensorData parse_marlin_status(const std::string& response);
    PrinterSensorData parse_klipper_status(const std::string& response);
    PrinterSensorData parse_bambu_status(const std::string& response);
    PrinterSensorData parse_prusa_status(const std::string& response);
};

// Utility functions for printer communication
namespace printer_utils {
    // G-code generation utilities
    std::string generate_temperature_command(double hotend_temp, double bed_temp = -1);
    std::string generate_move_command(const geometry::Point3D& position, double speed = 0);
    std::string generate_extrude_command(double amount, double speed = 0);
    std::string generate_home_command(const std::string& axes = "XYZ");
    
    // Status parsing utilities
    double extract_temperature_from_response(const std::string& response, const std::string& sensor);
    geometry::Point3D extract_position_from_response(const std::string& response);
    double extract_progress_from_response(const std::string& response);
    
    // Network discovery utilities
    std::vector<std::string> scan_network_for_printers(const std::string& ip_range = "192.168.1.0/24");
    bool test_printer_connection(const std::string& ip_address, int port);
    
    // Data validation and filtering
    bool validate_sensor_data(const PrinterSensorData& data);
    PrinterSensorData smooth_sensor_data(const std::vector<PrinterSensorData>& history, int window_size = 5);
    
    // Quality assessment utilities
    double calculate_layer_quality(const PrinterSensorData& data);
    double predict_final_quality(const std::vector<PrinterSensorData>& history);
    bool detect_print_anomaly(const std::vector<PrinterSensorData>& recent_data);
    
    // Calibration utilities
    std::vector<geometry::Point3D> generate_bed_probe_points(const geometry::Point3D& bed_size, int density = 5);
    std::unordered_map<std::string, double> calculate_pid_parameters(
        const std::vector<std::pair<double, double>>& temp_time_data); // time, temperature
    
    // Communication protocol utilities
    std::string escape_gcode_string(const std::string& input);
    std::string calculate_checksum(const std::string& command);
    bool verify_response_checksum(const std::string& response);
}

} // namespace communication
} // namespace mako