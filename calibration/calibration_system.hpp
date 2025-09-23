#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>
#include <chrono>
#include <atomic>
#include <mutex>

#include "../config/printers/printer_profile.hpp"
#include "../output/printer_connectivity.hpp"

namespace turbo_snail::calibration {

// Calibration status types
enum class CalibrationStatus {
    NOT_STARTED,
    PREPARING,
    RUNNING,
    PAUSED,
    COMPLETED,
    FAILED,
    CANCELLED,
    VALIDATING
};

// Calibration result quality assessment
enum class CalibrationQuality {
    EXCELLENT,    // Within 0.1% tolerance
    GOOD,         // Within 1% tolerance
    ACCEPTABLE,   // Within 5% tolerance
    POOR,         // Within 10% tolerance
    FAILED        // Beyond 10% tolerance
};

// Calibration type classification
enum class CalibrationType {
    BED_LEVELING,         // Manual, auto, assisted bed leveling
    EXTRUDER,            // E-steps, filament diameter, flow rate
    TEMPERATURE,         // PID tuning, material temperatures
    LINEAR_ADVANCE,      // Pressure advance calibration
    VIBRATION,           // Resonance and vibration calibration
    GEOMETRY,            // Dimensional accuracy calibration
    MULTI_MATERIAL,      // AMS/MMU calibration
    MOTION_SYSTEM,       // Acceleration, jerk, speed calibration
    NOZZLE_OFFSET,       // Multi-nozzle offset calibration
    COMPLETE_SYSTEM      // Full system calibration
};

// Base calibration parameters
struct CalibrationParameters {
    CalibrationType type;
    std::string name;
    std::string description;
    std::string printer_id;
    std::string material_type;
    std::string nozzle_diameter;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;

    // Safety limits
    struct SafetyLimits {
        double max_temperature = 300.0;     // °C
        double max_movement_speed = 200.0;   // mm/s
        double max_acceleration = 5000.0;    // mm/s²
        double max_print_area_x = 250.0;     // mm
        double max_print_area_y = 250.0;     // mm
        double max_print_area_z = 300.0;     // mm
        bool require_bed_protection = true;
        bool require_fan_cooling = false;
    } safety_limits;

    // User preferences
    struct UserPreferences {
        bool auto_validate = true;
        bool save_results = true;
        bool enable_ml_optimization = false;
        int confidence_threshold = 80;       // 0-100%
        std::string optimization_strategy = "balanced"; // conservative/balanced/aggressive
    } user_preferences;
};

// Calibration results with validation
struct CalibrationResult {
    std::string calibration_id;
    CalibrationType type;
    CalibrationStatus status;
    CalibrationQuality quality;

    // Results data
    std::map<std::string, double> measurements;
    std::map<std::string, double> corrections;
    std::map<std::string, std::string> settings;

    // Quality metrics
    struct QualityMetrics {
        double accuracy_score = 0.0;         // 0-100%
        double precision_score = 0.0;        // 0-100%
        double consistency_score = 0.0;      // 0-100%
        std::vector<double> sample_values;
        double mean_value = 0.0;
        double standard_deviation = 0.0;
        double variance = 0.0;
    } quality_metrics;

    // Validation data
    struct Validation {
        bool is_valid = false;
        std::string validation_method;
        double confidence_score = 0.0;       // 0-100%
        std::vector<std::string> validation_steps;
        std::map<std::string, bool> validation_results;
        std::string error_message;
    } validation;

    // Machine learning insights
    struct MLInsights {
        bool ml_optimized = false;
        std::string optimization_model;
        double expected_improvement = 0.0;   // percentage
        std::vector<std::string> recommendations;
        std::map<std::string, double> confidence_intervals;
    } ml_insights;

    // Metadata
    std::string printer_model;
    std::string firmware_version;
    std::string material_used;
    double nozzle_diameter = 0.4;
    std::chrono::system_clock::time_point completion_time;
    double duration_seconds = 0.0;
    std::string operator_name;
    std::string notes;

    // File paths for generated files
    std::string generated_gcode_path;
    std::string result_data_path;
    std::string validation_report_path;
};

// Progress and status callbacks
using CalibrationProgressCallback = std::function<void(int progress_percent, const std::string& step_description)>;
using CalibrationStatusCallback = std::function<void(CalibrationStatus status, const std::string& message)>;
using CalibrationResultCallback = std::function<void(const CalibrationResult& result)>;
using CalibrationErrorCallback = std::function<void(const std::string& error_code, const std::string& error_message)>;

// Base calibration interface
class ICalibrationModule {
public:
    virtual ~ICalibrationModule() = default;

    // Module information
    virtual CalibrationType get_type() const = 0;
    virtual std::string get_name() const = 0;
    virtual std::string get_description() const = 0;
    virtual std::vector<std::string> get_required_capabilities() const = 0;

    // Validation
    virtual bool can_calibrate(const printer::PrinterCapabilities& capabilities) const = 0;
    virtual bool validate_parameters(const CalibrationParameters& params) const = 0;
    virtual std::vector<std::string> get_prerequisites() const = 0;

    // Execution
    virtual bool start_calibration(const CalibrationParameters& params,
                                  CalibrationProgressCallback progress = nullptr,
                                  CalibrationStatusCallback status = nullptr,
                                  CalibrationResultCallback result = nullptr,
                                  CalibrationErrorCallback error = nullptr) = 0;

    virtual bool pause_calibration() = 0;
    virtual bool resume_calibration() = 0;
    virtual bool cancel_calibration() = 0;

    // Status
    virtual CalibrationStatus get_status() const = 0;
    virtual int get_progress() const = 0;
    virtual std::string get_current_step() const = 0;

    // Results
    virtual CalibrationResult get_result() const = 0;
    virtual std::vector<CalibrationResult> get_historical_results() const = 0;

    // Configuration
    virtual std::map<std::string, std::string> get_default_settings() const = 0;
    virtual bool apply_settings(const std::map<std::string, std::string>& settings) = 0;

    // Generated G-code
    virtual std::string generate_calibration_gcode(const CalibrationParameters& params) const = 0;
    virtual bool validate_generated_gcode(const std::string& gcode) const = 0;
};

// Calibration wizard interface
class ICalibrationWizard {
public:
    virtual ~ICalibrationWizard() = default;

    // Wizard information
    virtual CalibrationType get_calibration_type() const = 0;
    virtual std::string get_wizard_name() const = 0;
    virtual int get_step_count() const = 0;

    // Wizard flow
    virtual bool start_wizard() = 0;
    virtual bool next_step() = 0;
    virtual bool previous_step() = 0;
    virtual bool skip_step() = 0;

    // Step information
    virtual int get_current_step() const = 0;
    virtual std::string get_step_title() const = 0;
    virtual std::string get_step_description() const = 0;
    virtual std::string get_step_instructions() const = 0;
    virtual std::vector<std::string> get_step_warnings() const = 0;

    // User input
    virtual bool set_user_input(const std::string& parameter, const std::string& value) = 0;
    virtual std::string get_user_input(const std::string& parameter) const = 0;
    virtual std::map<std::string, std::string> get_all_user_input() const = 0;

    // Validation
    virtual bool validate_current_step() const = 0;
    virtual std::vector<std::string> get_validation_errors() const = 0;

    // Completion
    virtual bool is_complete() const = 0;
    virtual CalibrationParameters get_final_parameters() const = 0;
};

// Calibration data storage
class ICalibrationStorage {
public:
    virtual ~ICalibrationStorage() = default;

    // Result storage
    virtual bool save_result(const CalibrationResult& result) = 0;
    virtual bool load_result(const std::string& calibration_id, CalibrationResult& result) const = 0;
    virtual bool delete_result(const std::string& calibration_id) = 0;

    // Query operations
    virtual std::vector<CalibrationResult> get_results_by_type(CalibrationType type) const = 0;
    virtual std::vector<CalibrationResult> get_results_by_printer(const std::string& printer_id) const = 0;
    virtual std::vector<CalibrationResult> get_recent_results(int count = 10) const = 0;
    virtual std::vector<CalibrationResult> get_results_by_quality(CalibrationQuality min_quality) const = 0;

    // Statistics
    virtual int get_total_calibration_count() const = 0;
    virtual std::map<CalibrationType, int> get_calibration_type_distribution() const = 0;
    virtual double get_average_quality_score() const = 0;
    virtual std::map<std::string, double> get_printer_performance_metrics() const = 0;

    // Import/Export
    virtual bool export_results(const std::string& filepath, const std::vector<std::string>& calibration_ids) const = 0;
    virtual bool import_results(const std::string& filepath) = 0;
    virtual bool export_summary_report(const std::string& filepath) const = 0;
};

// Machine learning optimization interface
class ICalibrationOptimizer {
public:
    virtual ~ICalibrationOptimizer() = default;

    // Optimization
    virtual CalibrationParameters optimize_parameters(const CalibrationParameters& original_params,
                                                      const std::vector<CalibrationResult>& historical_data) = 0;
    virtual std::vector<std::string> get_recommendations(const CalibrationResult& result) = 0;
    virtual double predict_success_probability(const CalibrationParameters& params) const = 0;

    // Model training
    virtual bool train_model(const std::vector<CalibrationResult>& training_data) = 0;
    virtual bool save_model(const std::string& filepath) const = 0;
    virtual bool load_model(const std::string& filepath) = 0;

    // Model information
    virtual std::string get_model_version() const = 0;
    virtual int get_training_sample_count() const = 0;
    virtual double get_model_accuracy() const = 0;
};

// Main calibration manager
class CalibrationManager {
public:
    static CalibrationManager& instance();

    // Module management
    bool register_module(std::unique_ptr<ICalibrationModule> module);
    bool unregister_module(CalibrationType type);
    std::vector<CalibrationType> get_available_modules() const;
    std::shared_ptr<ICalibrationModule> get_module(CalibrationType type) const;

    // Calibration execution
    std::string start_calibration(const CalibrationParameters& params,
                                 CalibrationProgressCallback progress = nullptr,
                                 CalibrationStatusCallback status = nullptr,
                                 CalibrationResultCallback result = nullptr,
                                 CalibrationErrorCallback error = nullptr);

    bool pause_calibration(const std::string& calibration_id);
    bool resume_calibration(const std::string& calibration_id);
    bool cancel_calibration(const std::string& calibration_id);

    // Status monitoring
    CalibrationStatus get_calibration_status(const std::string& calibration_id) const;
    int get_calibration_progress(const std::string& calibration_id) const;
    std::string get_calibration_current_step(const std::string& calibration_id) const;

    // Results
    CalibrationResult get_calibration_result(const std::string& calibration_id) const;
    std::vector<std::string> get_active_calibrations() const;

    // Wizard management
    bool register_wizard(std::unique_ptr<ICalibrationWizard> wizard);
    std::shared_ptr<ICalibrationWizard> get_wizard(CalibrationType type) const;
    std::vector<CalibrationType> get_available_wizards() const;

    // Storage integration
    void set_storage(std::unique_ptr<ICalibrationStorage> storage);
    std::vector<CalibrationResult> get_historical_results(CalibrationType type = CalibrationType::COMPLETE_SYSTEM) const;

    // ML optimization
    void set_optimizer(std::unique_ptr<ICalibrationOptimizer> optimizer);
    CalibrationParameters get_optimized_parameters(const CalibrationParameters& params);

    // Printer integration
    bool connect_to_printer(const std::string& printer_id);
    void disconnect_from_printer(const std::string& printer_id);
    printer::PrinterInfo get_connected_printer_info() const;

    // Templates and presets
    std::map<std::string, CalibrationParameters> get_calibration_templates() const;
    bool save_calibration_template(const std::string& name, const CalibrationParameters& params);
    bool load_calibration_template(const std::string& name, CalibrationParameters& params) const;

    // System health
    bool validate_printer_compatibility(const std::string& printer_id, CalibrationType type) const;
    std::vector<std::string> get_system_requirements(CalibrationType type) const;

private:
    CalibrationManager() = default;

    // Module registry
    std::map<CalibrationType, std::shared_ptr<ICalibrationModule>> modules_;
    std::mutex modules_mutex_;

    // Wizard registry
    std::map<CalibrationType, std::shared_ptr<ICalibrationWizard>> wizards_;
    std::mutex wizards_mutex_;

    // Active calibrations
    struct ActiveCalibration {
        std::string id;
        CalibrationType type;
        std::shared_ptr<ICalibrationModule> module;
        CalibrationStatus status;
        int progress;
        std::chrono::system_clock::time_point start_time;
    };
    std::map<std::string, ActiveCalibration> active_calibrations_;
    std::mutex active_calibrations_mutex_;

    // Storage and optimization
    std::unique_ptr<ICalibrationStorage> storage_;
    std::unique_ptr<ICalibrationOptimizer> optimizer_;

    // Printer connection
    std::string connected_printer_id_;
    printer::PrinterInfo connected_printer_info_;
    std::mutex printer_mutex_;

    // Helper methods
    std::string generate_calibration_id();
    std::map<CalibrationType, std::string> get_default_module_settings() const;
    bool validate_calibration_prerequisites(const CalibrationParameters& params) const;
};

// Factory methods
std::unique_ptr<ICalibrationModule> create_calibration_module(CalibrationType type);
std::unique_ptr<ICalibrationWizard> create_calibration_wizard(CalibrationType type);
std::unique_ptr<ICalibrationStorage> create_calibration_storage();
std::unique_ptr<ICalibrationOptimizer> create_calibration_optimizer();

// Utility functions
std::string calibration_type_to_string(CalibrationType type);
CalibrationType string_to_calibration_type(const std::string& str);
std::string calibration_status_to_string(CalibrationStatus status);
CalibrationStatus string_to_calibration_status(const std::string& str);
std::string calibration_quality_to_string(CalibrationQuality quality);
CalibrationQuality string_to_calibration_quality(const std::string& str);

// Validation helpers
bool validate_temperature_range(double temperature, double min_temp, double max_temp);
bool validate_movement_parameters(double speed, double acceleration, const printer::PrinterCapabilities& caps);
bool validate_safety_limits(const CalibrationParameters::SafetyLimits& limits, const printer::PrinterCapabilities& caps);

} // namespace turbo_snail::calibration