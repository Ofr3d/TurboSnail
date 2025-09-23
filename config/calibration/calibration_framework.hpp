#pragma once

#include "calibration_types.hpp"
#include "../../printer/communication/printer_interface.hpp"

namespace turbo_snail {
namespace config {
namespace calibration {

/**
 * @brief Main calibration framework that orchestrates all calibration workflows
 */
class CalibrationFramework {
public:
    CalibrationFramework();
    ~CalibrationFramework() = default;

    // Singleton access
    static CalibrationFramework& instance();

    // Framework initialization
    bool initialize();
    bool shutdown();

    // Calibration management
    bool start_calibration(const std::string& calibration_type, const CalibrationConfig& config);
    bool pause_calibration();
    bool resume_calibration();
    bool cancel_calibration();

    // State queries
    bool is_calibrating() const;
    bool is_calibration_supported(const std::string& calibration_type) const;
    CalibrationProgress get_calibration_progress() const;

    // Configuration management
    void set_printer_profile(const PrinterProfile& profile);
    void set_material_profile(const MaterialProfile& profile);
    void set_printer_interface(std::shared_ptr<printer::communication::PrinterInterface> printer_interface);

    // Calibration results
    CalibrationResult get_last_calibration_result() const;
    std::vector<CalibrationResult> get_calibration_history() const;
    CalibrationStatistics get_calibration_statistics() const;

    // Test pattern generation
    std::vector<CalibrationPattern> get_calibration_patterns(const std::string& calibration_type) const;
    std::string generate_calibration_gcode(const std::string& calibration_type, const CalibrationConfig& config) const;

    // Optimization
    bool apply_calibration_results(const CalibrationResult& result);
    std::map<std::string, double> get_optimized_parameters() const;

    // Validation and compatibility
    bool validate_calibration_setup(const std::string& calibration_type) const;
    std::vector<std::string> get_compatible_calibrations() const;
    std::vector<std::string> get_calibration_warnings(const std::string& calibration_type) const;

    // Event callbacks
    void set_progress_callback(CalibrationProgressCallback callback);
    void set_event_callback(CalibrationEventCallback callback);
    void set_result_callback(CalibrationResultCallback callback);

    // Configuration persistence
    bool save_calibration_config(const std::string& filepath) const;
    bool load_calibration_config(const std::string& filepath);
    bool export_calibration_results(const std::string& filepath) const;

    // Debug and diagnostics
    void enable_debug_logging(bool enable);
    std::string get_diagnostic_report() const;
    bool run_self_test() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration workflow that manages multi-step calibration processes
 */
class CalibrationWorkflow {
public:
    CalibrationWorkflow(const std::string& calibration_type, const CalibrationConfig& config);
    ~CalibrationWorkflow() = default;

    // Workflow execution
    bool start();
    bool pause();
    bool resume();
    bool cancel();

    // State
    bool is_running() const;
    bool is_paused() const;
    bool is_completed() const;
    CalibrationProgress get_progress() const;

    // Configuration
    void set_printer_profile(const PrinterProfile& profile);
    void set_material_profile(const MaterialProfile& profile);
    void set_printer_interface(std::shared_ptr<printer::communication::PrinterInterface> printer_interface);

    // Results
    CalibrationResult get_result() const;
    std::vector<CalibrationResult> get_step_results() const;

    // Event callbacks
    void set_progress_callback(CalibrationProgressCallback callback);
    void set_event_callback(CalibrationEventCallback callback);
    void set_result_callback(CalibrationResultCallback callback);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Individual calibration step with validation and execution
 */
class CalibrationStep {
public:
    CalibrationStep(const std::string& step_id, const std::string& name, const std::string& description);
    ~CalibrationStep() = default;

    // Step execution
    bool execute(const CalibrationConfig& config, const PrinterProfile& printer);
    bool validate_preconditions() const;
    bool validate_results(const std::map<std::string, double>& measurements) const;

    // Step information
    std::string get_id() const;
    std::string get_name() const;
    std::string get_description() const;
    double get_estimated_duration() const;

    // Step state
    bool is_completed() const;
    bool is_required() const;
    bool can_skip() const;

    // Parameters and measurements
    void set_parameters(const std::map<std::string, double>& parameters);
    std::map<std::string, double> get_parameters() const;
    std::map<std::string, double> get_measurements() const;

    // Dependencies
    void add_prerequisite(const std::string& step_id);
    void add_next_step(const std::string& step_id);
    std::vector<std::string> get_prerequisites() const;
    std::vector<std::string> get_next_steps() const;

    // Test patterns
    void set_test_pattern(const CalibrationPattern& pattern);
    CalibrationPattern get_test_pattern() const;
    std::string generate_test_gcode() const;

    // Event callbacks
    void set_progress_callback(std::function<void(double)> callback);
    void set_event_callback(std::function<void(const CalibrationEvent&)> callback);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration pattern generator for test models
 */
class CalibrationPatternGenerator {
public:
    CalibrationPatternGenerator();
    ~CalibrationPatternGenerator() = default;

    // Pattern generation
    CalibrationPattern create_flow_calibration_pattern(double flow_rate_min, double flow_rate_max, int steps);
    CalibrationPattern create_pressure_advance_pattern(double pressure_min, double pressure_max, int steps);
    CalibrationPattern create_vibration_calibration_pattern(double frequency_min, double frequency_max, int steps);
    CalibrationPattern create_temperature_tower_pattern(double temp_min, double temp_max, int steps);
    CalibrationPattern create_bed_leveling_pattern(int grid_points_x, int grid_points_y);
    CalibrationPattern create_linear_advance_pattern(double advance_min, double advance_max, int steps);
    CalibrationPattern create_retraction_pattern(double retraction_min, double retraction_max, int steps);

    // Pattern optimization
    CalibrationPattern optimize_pattern(const CalibrationPattern& pattern, const PrinterProfile& printer);
    std::vector<CalibrationPattern> create_comprehensive_test_suite(const std::string& calibration_type);

    // G-code generation
    std::string generate_gcode(const CalibrationPattern& pattern, const CalibrationConfig& config) const;
    std::string generate_preview_gcode(const CalibrationPattern& pattern) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration result analyzer and optimizer
 */
class CalibrationAnalyzer {
public:
    CalibrationAnalyzer();
    ~CalibrationAnalyzer() = default;

    // Result analysis
    double calculate_accuracy_score(const CalibrationResult& result) const;
    double calculate_repeatability_score(const std::vector<CalibrationResult>& results) const;
    double calculate_stability_score(const std::vector<CalibrationResult>& results) const;

    // Quality assessment
    std::vector<std::string> generate_recommendations(const CalibrationResult& result) const;
    std::vector<std::string> identify_issues(const CalibrationResult& result) const;
    bool is_calibration_acceptable(const CalibrationResult& result, double threshold = 0.8) const;

    // Parameter optimization
    std::map<std::string, double> optimize_parameters(const CalibrationResult& result) const;
    std::map<std::string, double> calculate_parameter_uncertainty(const CalibrationResult& result) const;
    double calculate_confidence_interval(const std::vector<double>& measurements, double confidence_level = 0.95) const;

    // Statistical analysis
    std::map<std::string, double> calculate_statistics(const std::vector<double>& measurements) const;
    bool detect_outliers(const std::vector<double>& measurements, std::vector<size_t>& outlier_indices) const;
    double calculate_correlation(const std::vector<double>& x, const std::vector<double>& y) const;

    // Trend analysis
    std::vector<std::map<std::string, double>> analyze_calibration_trends(const std::vector<CalibrationResult>& history) const;
    std::map<std::string, double> predict_calibration_degradation(const std::vector<CalibrationResult>& history) const;
    std::chrono::system_clock::time_point predict_next_calibration(const std::vector<CalibrationResult>& history) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration persistence and management
 */
class CalibrationManager {
public:
    CalibrationManager();
    ~CalibrationManager() = default;

    // Result storage
    bool save_calibration_result(const CalibrationResult& result);
    bool load_calibration_results(const std::string& calibration_type, std::vector<CalibrationResult>& results) const;
    std::vector<CalibrationResult> get_all_calibration_results() const;

    // Configuration management
    bool save_calibration_config(const std::string& calibration_type, const CalibrationConfig& config);
    bool load_calibration_config(const std::string& calibration_type, CalibrationConfig& config) const;
    std::map<std::string, CalibrationConfig> get_all_calibration_configs() const;

    // Calibration schedules
    bool create_calibration_schedule(const std::string& printer_id, const std::map<std::string, std::chrono::system_clock::time_point>& schedule);
    bool update_calibration_schedule(const std::string& printer_id, const std::string& calibration_type, std::chrono::system_clock::time_point next_time);
    std::map<std::string, std::chrono::system_clock::time_point> get_calibration_schedule(const std::string& printer_id) const;

    // Export/Import
    bool export_calibration_data(const std::string& filepath) const;
    bool import_calibration_data(const std::string& filepath);
    bool export_calibration_report(const std::string& filepath, const std::string& calibration_type) const;

    // Cleanup
    bool cleanup_old_results(int days_to_keep = 30);
    bool delete_calibration_result(const std::string& result_id);
    bool reset_all_calibration_data();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace calibration
} // namespace config
} // namespace turbo_snail