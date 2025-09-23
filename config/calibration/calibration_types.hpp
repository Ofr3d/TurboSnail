#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>
#include <chrono>
#include <variant>

#include "../printers/printer_profile.hpp"
#include "../materials/material_profile.hpp"

namespace turbo_snail {
namespace config {
namespace calibration {

// Calibration result structure
struct CalibrationResult {
    bool success = false;
    std::string error_message;
    double confidence_score = 0.0;  // 0.0 to 1.0
    std::chrono::system_clock::time_point timestamp;

    // Calibration-specific data
    std::map<std::string, double> parameters;
    std::map<std::string, std::string> metadata;

    // Quality metrics
    double accuracy_score = 0.0;
    double repeatability_score = 0.0;
    double stability_score = 0.0;

    // Test results
    std::vector<std::map<std::string, double>> test_measurements;
    std::vector<std::string> recommendations;

    // Optimization suggestions
    std::map<std::string, double> optimized_values;
    std::vector<std::string> optimization_notes;

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

// Calibration step information
struct CalibrationStep {
    std::string id;
    std::string name;
    std::string description;
    std::string instructions;

    // Step parameters
    std::map<std::string, double> parameters;
    std::map<std::string, std::string> options;

    // Step state
    bool is_completed = false;
    bool is_required = true;
    double estimated_duration_minutes = 0.0;

    // Dependencies
    std::vector<std::string> prerequisites;
    std::vector<std::string> next_steps;

    // UI information
    std::string help_text;
    std::string warning_text;
    std::vector<std::string> tips;
};

// Calibration workflow configuration
struct CalibrationConfig {
    std::string calibration_type;
    std::string printer_type;
    std::string material_type;

    // Calibration parameters
    std::map<std::string, double> initial_parameters;
    std::map<std::string, double> parameter_ranges;
    std::map<std::string, double> parameter_steps;

    // Test configuration
    int test_iterations = 3;
    double tolerance_percent = 5.0;
    bool auto_optimize = true;

    // Printer integration
    bool requires_printer_connection = true;
    std::vector<std::string> required_printer_capabilities;

    // UI configuration
    bool show_real_time_feedback = true;
    bool enable_step_skip = false;
    bool require_validation = true;

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

// Calibration test pattern structure
struct CalibrationPattern {
    std::string pattern_type;
    std::string name;
    std::string description;

    // Pattern geometry
    std::vector<std::vector<double>> vertices;
    std::vector<std::vector<int>> faces;

    // Pattern parameters
    std::map<std::string, double> parameters;
    double scale_factor = 1.0;

    // G-code generation
    std::string generate_gcode(const CalibrationConfig& config) const;

    // Validation
    bool validate() const;
};

// Progress tracking
struct CalibrationProgress {
    double overall_progress = 0.0;  // 0.0 to 1.0
    double current_step_progress = 0.0;
    int current_step_index = 0;
    int total_steps = 0;

    std::string current_step_name;
    std::string current_step_status;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point estimated_completion_time;

    // Statistics
    double elapsed_time_minutes = 0.0;
    double estimated_remaining_time_minutes = 0.0;

    // Step details
    std::vector<CalibrationStep> completed_steps;
    std::vector<CalibrationStep> remaining_steps;
};

// Calibration statistics
struct CalibrationStatistics {
    int total_calibrations = 0;
    int successful_calibrations = 0;
    double average_calibration_time_minutes = 0.0;
    double average_accuracy_score = 0.0;

    // By calibration type
    std::map<std::string, int> calibrations_by_type;
    std::map<std::string, double> success_rate_by_type;

    // By printer type
    std::map<std::string, int> calibrations_by_printer;
    std::map<std::string, double> avg_accuracy_by_printer;

    // By material type
    std::map<std::string, int> calibrations_by_material;
    std::map<std::string, double> avg_accuracy_by_material;

    // Recent activity
    std::vector<CalibrationResult> recent_results;
    std::chrono::system_clock::time_point last_calibration_time;

    // Export
    std::string to_json() const;
    bool from_json(const std::string& json_str);
};

// Calibration event types
enum class CalibrationEventType {
    STARTED,
    STEP_STARTED,
    STEP_COMPLETED,
    PROGRESS_UPDATE,
    MEASUREMENT_TAKEN,
    WARNING_ISSUED,
    ERROR_OCCURRED,
    COMPLETED,
    CANCELLED
};

// Calibration event structure
struct CalibrationEvent {
    CalibrationEventType type;
    std::chrono::system_clock::time_point timestamp;
    std::string message;

    // Event-specific data
    std::map<std::string, std::variant<double, std::string, bool>> data;

    // Source information
    std::string calibration_type;
    std::string step_id;
    std::string printer_id;
};

// Callback types
using CalibrationProgressCallback = std::function<void(const CalibrationProgress&)>;
using CalibrationEventCallback = std::function<void(const CalibrationEvent&)>;
using CalibrationResultCallback = std::function<void(const CalibrationResult&)>;

// Forward declarations
class CalibrationStep;
class CalibrationWorkflow;

// Base calibration interface
class ICalibration {
public:
    virtual ~ICalibration() = default;

    // Calibration identification
    virtual std::string get_calibration_type() const = 0;
    virtual std::string get_name() const = 0;
    virtual std::string get_description() const = 0;

    // Capabilities
    virtual std::vector<std::string> get_required_capabilities() const = 0;
    virtual std::vector<std::string> get_compatible_printers() const = 0;
    virtual std::vector<std::string> get_compatible_materials() const = 0;

    // Configuration
    virtual CalibrationConfig get_default_config() const = 0;
    virtual bool validate_config(const CalibrationConfig& config) const = 0;

    // Workflow
    virtual std::vector<CalibrationStep> create_workflow(const CalibrationConfig& config) const = 0;

    // Test patterns
    virtual std::vector<CalibrationPattern> get_test_patterns() const = 0;

    // Execution
    virtual bool can_execute(const PrinterProfile& printer, const MaterialProfile& material) const = 0;
    virtual CalibrationResult execute(const CalibrationConfig& config, const PrinterProfile& printer) = 0;

    // Optimization
    virtual CalibrationResult optimize_parameters(const CalibrationResult& result, const PrinterProfile& printer) = 0;

    // Event callbacks
    virtual void set_progress_callback(CalibrationProgressCallback callback) = 0;
    virtual void set_event_callback(CalibrationEventCallback callback) = 0;
    virtual void set_result_callback(CalibrationResultCallback callback) = 0;
};

// Calibration workflow executor
class CalibrationWorkflowExecutor {
public:
    CalibrationWorkflowExecutor();
    ~CalibrationWorkflowExecutor() = default;

    // Workflow management
    bool start_workflow(const std::string& calibration_type, const CalibrationConfig& config);
    bool pause_workflow();
    bool resume_workflow();
    bool cancel_workflow();

    // State
    bool is_running() const;
    bool is_paused() const;
    CalibrationProgress get_progress() const;

    // Configuration
    void set_printer_profile(const PrinterProfile& profile);
    void set_material_profile(const MaterialProfile& profile);

    // Event callbacks
    void set_progress_callback(CalibrationProgressCallback callback);
    void set_event_callback(CalibrationEventCallback callback);
    void set_result_callback(CalibrationResultCallback callback);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

// Calibration factory
class CalibrationFactory {
public:
    static CalibrationFactory& instance();

    // Calibration registration
    bool register_calibration(const std::string& type, std::unique_ptr<ICalibration> calibration);
    bool unregister_calibration(const std::string& type);

    // Calibration access
    std::vector<std::string> get_available_calibrations() const;
    std::unique_ptr<ICalibration> create_calibration(const std::string& type) const;
    ICalibration* get_calibration(const std::string& type) const;

    // Calibration information
    std::string get_calibration_name(const std::string& type) const;
    std::string get_calibration_description(const std::string& type) const;
    std::vector<std::string> get_compatible_printers(const std::string& type) const;
    std::vector<std::string> get_compatible_materials(const std::string& type) const;

    // Validation
    bool is_calibration_supported(const std::string& type, const PrinterProfile& printer, const MaterialProfile& material) const;
    std::vector<std::string> get_compatible_calibrations(const PrinterProfile& printer, const MaterialProfile& material) const;

private:
    CalibrationFactory() = default;
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace calibration
} // namespace config
} // namespace turbo_snail