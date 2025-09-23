#pragma once

#include "../config/calibration/calibration_types.hpp"
#include "../printer/communication/printer_interface.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Printer communication integration for calibration workflows
 *
 * This class provides the interface between calibration workflows and printer communication systems,
 * enabling real-time calibration execution and monitoring.
 */
class PrinterCommunicationIntegration {
public:
    PrinterCommunicationIntegration();
    ~PrinterCommunicationIntegration() = default;

    // Integration initialization
    bool initialize(std::shared_ptr<printer::communication::PrinterInterface> printer_interface);
    bool shutdown();

    // Printer connection management
    bool connect_to_printer(const printer::communication::ConnectionConfig& config);
    bool disconnect_from_printer();
    bool is_printer_connected() const;
    printer::communication::PrinterStatus get_printer_status() const;

    // Calibration-specific printer commands
    bool send_calibration_gcode(const std::string& gcode);
    bool execute_calibration_command(const std::string& command, const std::map<std::string, std::string>& parameters);
    bool start_calibration_pattern(const std::string& pattern_type, const std::map<std::string, double>& parameters);

    // Real-time monitoring
    bool enable_calibration_monitoring();
    bool disable_calibration_monitoring();
    bool is_monitoring_active() const;
    std::map<std::string, double> get_sensor_readings() const;
    std::map<std::string, double> get_printer_metrics() const;

    // Temperature control for calibration
    bool set_nozzle_temperature(double temperature);
    bool set_bed_temperature(double temperature);
    bool set_chamber_temperature(double temperature);
    bool wait_for_temperature_stability(double tolerance = 1.0, int timeout_ms = 300000);

    // Movement control for calibration
    bool home_all_axes();
    bool move_to_position(double x, double y, double z, double speed_mm_per_min = 3000.0);
    bool extrude_calibration_amount(double length_mm, double speed_mm_per_min);
    bool retract_calibration_amount(double length_mm, double speed_mm_per_min);

    // Calibration-specific commands
    bool run_bed_leveling_sequence();
    bool run_flow_calibration_sequence();
    bool run_pressure_advance_sequence();
    bool run_vibration_test_sequence();
    bool run_temperature_test_sequence();

    // Data collection
    bool start_data_collection(const std::string& calibration_type);
    bool stop_data_collection();
    std::vector<std::map<std::string, double>> get_collected_data() const;
    std::map<std::string, std::vector<double>> get_time_series_data() const;

    // Safety and error handling
    bool emergency_stop();
    bool check_printer_safety() const;
    std::vector<std::string> get_safety_warnings() const;
    bool handle_printer_error(const std::string& error_message);

    // Event callbacks
    void set_data_callback(std::function<void(const std::map<std::string, double>&)> callback);
    void set_status_callback(std::function<void(const printer::communication::PrinterStatus&)> callback);
    void set_error_callback(std::function<void(const std::string&)> callback);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Real-time printer monitoring for calibration
 */
class RealTimePrinterMonitor {
public:
    RealTimePrinterMonitor();
    ~RealTimePrinterMonitor() = default;

    // Monitoring control
    bool start_monitoring(const std::string& calibration_type);
    bool stop_monitoring();
    bool is_monitoring_active() const;

    // Data streams
    struct DataStream {
        std::string stream_id;
        std::string data_type;
        std::vector<double> timestamps;
        std::vector<double> values;
        double sampling_rate;
        std::string unit;
        bool is_active;
    };

    bool register_data_stream(const std::string& stream_id, const std::string& data_type, double sampling_rate, const std::string& unit);
    bool unregister_data_stream(const std::string& stream_id);
    DataStream get_data_stream(const std::string& stream_id) const;
    std::vector<DataStream> get_all_data_streams() const;

    // Real-time analysis
    struct RealTimeMetrics {
        double current_value;
        double average_value;
        double min_value;
        double max_value;
        double standard_deviation;
        double trend_slope;
        std::chrono::system_clock::time_point last_update;
        std::string quality_status;
    };

    RealTimeMetrics calculate_real_time_metrics(const std::string& stream_id) const;
    std::map<std::string, RealTimeMetrics> get_all_metrics() const;

    // Anomaly detection
    struct AnomalyDetection {
        std::string anomaly_type;
        double severity;
        std::chrono::system_clock::time_point detection_time;
        std::map<std::string, double> characteristics;
        std::string recommended_action;
    };

    std::vector<AnomalyDetection> detect_anomalies(const std::string& stream_id) const;
    std::map<std::string, std::vector<AnomalyDetection>> detect_all_anomalies() const;

    // Event callbacks
    void set_data_update_callback(std::function<void(const std::string&, double)> callback);
    void set_anomaly_callback(std::function<void(const AnomalyDetection&)> callback);
    void set_metrics_callback(std::function<void(const std::map<std::string, RealTimeMetrics>&)> callback);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief G-code generator for calibration patterns
 */
class CalibrationGCodeGenerator {
public:
    CalibrationGCodeGenerator();
    ~CalibrationGCodeGenerator() = default;

    // Pattern-specific G-code generation
    std::string generate_flow_calibration_gcode(const CalibrationConfig& config);
    std::string generate_pressure_advance_calibration_gcode(const CalibrationConfig& config);
    std::string generate_vibration_calibration_gcode(const CalibrationConfig& config);
    std::string generate_temperature_calibration_gcode(const CalibrationConfig& config);
    std::string generate_bed_leveling_calibration_gcode(const CalibrationConfig& config);
    std::string generate_linear_advance_calibration_gcode(const CalibrationConfig& config);
    std::string generate_retraction_calibration_gcode(const CalibrationConfig& config);

    // Advanced pattern generation
    std::string generate_multi_material_calibration_gcode(const CalibrationConfig& config, int material_count);
    std::string generate_comprehensive_calibration_suite(const std::vector<std::string>& calibration_types);
    std::string generate_acceleration_test_gcode(const CalibrationConfig& config);
    std::string generate_resonance_test_gcode(const CalibrationConfig& config);

    // G-code optimization
    std::string optimize_calibration_gcode(const std::string& gcode, const PrinterProfile& printer);
    std::string add_calibration_comments(const std::string& gcode, const std::string& calibration_type);
    std::string add_progress_markers(const std::string& gcode, int total_steps);

    // Safety and validation
    bool validate_calibration_gcode(const std::string& gcode, const PrinterProfile& printer) const;
    std::vector<std::string> get_gcode_warnings(const std::string& gcode) const;
    bool add_safety_checks(std::string& gcode, const PrinterProfile& printer) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Printer capability assessment for calibration
 */
class PrinterCapabilityAssessment {
public:
    PrinterCapabilityAssessment();
    ~PrinterCapabilityAssessment() = default;

    // Capability checking
    bool supports_calibration(const std::string& calibration_type, const PrinterProfile& printer) const;
    std::vector<std::string> get_supported_calibrations(const PrinterProfile& printer) const;
    std::vector<std::string> get_missing_capabilities(const std::string& calibration_type, const PrinterProfile& printer) const;

    // Capability scoring
    struct CapabilityScore {
        std::string capability_name;
        double score; // 0.0 to 1.0
        std::string assessment;
        std::vector<std::string> limitations;
        std::vector<std::string> recommendations;
    };

    CapabilityScore score_capability(const std::string& capability, const PrinterProfile& printer) const;
    std::map<std::string, CapabilityScore> score_all_capabilities(const PrinterProfile& printer) const;
    double calculate_overall_calibration_readiness(const PrinterProfile& printer) const;

    // Printer optimization suggestions
    struct OptimizationSuggestion {
        std::string suggestion_type;
        std::string description;
        double impact_score; // 0.0 to 1.0
        std::string implementation_complexity; // "low", "medium", "high"
        std::vector<std::string> steps;
        double estimated_cost_usd;
    };

    std::vector<OptimizationSuggestion> generate_optimization_suggestions(const PrinterProfile& printer) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration safety manager
 */
class CalibrationSafetyManager {
public:
    CalibrationSafetyManager();
    ~CalibrationSafetyManager() = default;

    // Safety configuration
    void set_safety_limits(const std::map<std::string, std::pair<double, double>>& limits);
    void enable_safety_checks(bool enable);
    void set_emergency_stop_callback(std::function<void()> callback);

    // Pre-calibration safety checks
    bool run_pre_calibration_checks(const PrinterProfile& printer) const;
    std::vector<std::string> get_safety_warnings() const;
    bool is_calibration_safe(const std::string& calibration_type, const PrinterProfile& printer) const;

    // Real-time safety monitoring
    bool start_safety_monitoring();
    bool stop_safety_monitoring();
    bool is_safety_monitoring_active() const;

    // Safety event handling
    struct SafetyEvent {
        std::string event_type; // "temperature_limit", "position_limit", "collision_risk", "communication_error"
        double severity; // 0.0 to 1.0
        std::chrono::system_clock::time_point event_time;
        std::map<std::string, double> event_data;
        std::string recommended_action;
    };

    void handle_safety_event(const SafetyEvent& event);
    std::vector<SafetyEvent> get_recent_safety_events() const;

    // Emergency procedures
    void execute_emergency_stop();
    void execute_safe_shutdown();
    std::string generate_safety_report() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration data synchronization
 */
class CalibrationDataSynchronizer {
public:
    CalibrationDataSynchronizer();
    ~CalibrationDataSynchronizer() = default;

    // Synchronization control
    bool start_synchronization();
    bool stop_synchronization();
    bool is_synchronization_active() const;

    // Data synchronization
    bool synchronize_printer_settings(const CalibrationResult& result);
    bool synchronize_printer_configuration(const CalibrationConfig& config);
    bool download_printer_calibration_data();

    // Cloud synchronization (optional)
    bool enable_cloud_sync(const std::string& api_key);
    bool disable_cloud_sync();
    bool upload_calibration_results(const std::vector<CalibrationResult>& results);
    bool download_calibration_templates();

    // Conflict resolution
    struct SyncConflict {
        std::string conflict_type;
        std::string local_value;
        std::string remote_value;
        std::string recommended_resolution;
        std::chrono::system_clock::time_point conflict_time;
    };

    std::vector<SyncConflict> detect_sync_conflicts() const;
    bool resolve_sync_conflict(const std::string& conflict_id, const std::string& resolution);

    // Synchronization status
    struct SyncStatus {
        bool is_syncing;
        double sync_progress;
        std::string last_sync_time;
        int pending_uploads;
        int pending_downloads;
        std::vector<std::string> sync_errors;
    };

    SyncStatus get_synchronization_status() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace calibration
} // namespace turbo_snail