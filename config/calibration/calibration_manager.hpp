#pragma once

#include "calibration_types.hpp"
#include "calibration_framework.hpp"
#include "calibration_wizard.hpp"
#include "../../printer/communication/printer_interface.hpp"

namespace turbo_snail {
namespace config {
namespace calibration {

/**
 * @brief Central calibration management system
 *
 * This class provides the main interface for managing all calibration workflows,
 * including scheduling, execution, and result management.
 */
class CalibrationManager {
public:
    CalibrationManager();
    ~CalibrationManager() = default;

    // Singleton access
    static CalibrationManager& instance();

    // Manager initialization
    bool initialize();
    bool shutdown();

    // Calibration workflow management
    bool start_calibration_workflow(const std::string& calibration_type, const CalibrationConfig& config);
    bool pause_calibration_workflow(const std::string& workflow_id);
    bool resume_calibration_workflow(const std::string& workflow_id);
    bool cancel_calibration_workflow(const std::string& workflow_id);

    // Wizard management
    std::unique_ptr<CalibrationWizard> create_calibration_wizard(const std::string& calibration_type);
    bool save_wizard_state(const std::string& wizard_id, const std::map<std::string, std::variant<double, std::string, bool>>& state);
    bool load_wizard_state(const std::string& wizard_id, std::map<std::string, std::variant<double, std::string, bool>>& state);

    // Workflow state queries
    bool is_workflow_active(const std::string& workflow_id) const;
    CalibrationProgress get_workflow_progress(const std::string& workflow_id) const;
    std::vector<std::string> get_active_workflows() const;

    // Printer and material configuration
    void set_active_printer(const PrinterProfile& printer);
    void set_active_material(const MaterialProfile& material);
    void set_printer_interface(std::shared_ptr<printer::communication::PrinterInterface> printer_interface);

    PrinterProfile get_active_printer() const;
    MaterialProfile get_active_material() const;

    // Calibration scheduling
    bool schedule_calibration(const std::string& calibration_type, std::chrono::system_clock::time_point scheduled_time);
    bool update_calibration_schedule(const std::string& calibration_type, std::chrono::system_clock::time_point new_time);
    bool cancel_scheduled_calibration(const std::string& calibration_type);
    std::map<std::string, std::chrono::system_clock::time_point> get_scheduled_calibrations() const;

    // Result management
    bool save_calibration_result(const CalibrationResult& result);
    bool load_calibration_results(const std::string& calibration_type, std::vector<CalibrationResult>& results) const;
    std::vector<CalibrationResult> get_all_calibration_results() const;
    CalibrationStatistics get_calibration_statistics() const;

    // Calibration templates
    bool save_calibration_template(const std::string& template_name, const CalibrationConfig& config);
    bool load_calibration_template(const std::string& template_name, CalibrationConfig& config) const;
    std::vector<std::string> get_available_templates() const;
    bool delete_calibration_template(const std::string& template_name);

    // Configuration management
    bool save_manager_configuration(const std::string& filepath) const;
    bool load_manager_configuration(const std::string& filepath);
    bool export_calibration_data(const std::string& filepath) const;
    bool import_calibration_data(const std::string& filepath);

    // Event callbacks
    void set_workflow_progress_callback(std::function<void(const std::string&, const CalibrationProgress&)> callback);
    void set_workflow_completion_callback(std::function<void(const std::string&, const CalibrationResult&)> callback);
    void set_workflow_error_callback(std::function<void(const std::string&, const std::string&)> callback);

    // Diagnostics
    std::string get_diagnostics_report() const;
    bool run_system_check() const;
    std::vector<std::string> get_system_warnings() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration scheduler for automated calibration routines
 */
class CalibrationScheduler {
public:
    CalibrationScheduler();
    ~CalibrationScheduler() = default;

    // Scheduling operations
    bool schedule_periodic_calibration(const std::string& calibration_type, const std::chrono::hours& interval);
    bool schedule_condition_based_calibration(const std::string& calibration_type, const std::function<bool()>& condition);
    bool schedule_usage_based_calibration(const std::string& calibration_type, int print_hours_threshold);
    bool cancel_scheduled_calibration(const std::string& calibration_id);

    // Schedule management
    std::vector<std::string> get_scheduled_calibrations() const;
    std::chrono::system_clock::time_point get_next_scheduled_time(const std::string& calibration_id) const;
    bool update_scheduled_calibration(const std::string& calibration_id, const std::chrono::system_clock::time_point new_time);

    // Schedule execution
    bool execute_due_calibrations();
    std::vector<std::string> get_overdue_calibrations() const;
    std::vector<std::string> get_upcoming_calibrations(int hours_ahead = 24) const;

    // Schedule optimization
    bool optimize_calibration_schedule();
    bool consolidate_similar_calibrations();
    bool prioritize_critical_calibrations();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration result storage and analysis system
 */
class CalibrationStorage {
public:
    CalibrationStorage();
    ~CalibrationStorage() = default;

    // Storage operations
    bool store_calibration_result(const CalibrationResult& result);
    bool retrieve_calibration_results(const std::string& calibration_type, std::vector<CalibrationResult>& results) const;
    bool delete_calibration_result(const std::string& result_id);
    bool delete_old_results(int days_to_keep = 30);

    // Data analysis
    std::map<std::string, double> calculate_calibration_trends(const std::string& calibration_type) const;
    std::vector<CalibrationResult> get_best_results(const std::string& calibration_type, int count = 5) const;
    std::vector<CalibrationResult> get_recent_results(const std::string& calibration_type, int count = 10) const;

    // Data export
    bool export_results_to_csv(const std::string& filepath) const;
    bool export_results_to_json(const std::string& filepath) const;
    bool generate_calibration_report(const std::string& filepath, const std::string& calibration_type) const;

    // Data integrity
    bool verify_data_integrity() const;
    bool repair_corrupted_data();
    std::vector<std::string> get_data_warnings() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration optimization system for print parameter adjustment
 */
class CalibrationOptimization {
public:
    CalibrationOptimization();
    ~CalibrationOptimization() = default;

    // Optimization operations
    bool apply_calibration_results_to_print_config(const CalibrationResult& result, CalibrationConfig& print_config);
    std::map<std::string, double> calculate_optimized_parameters(const std::vector<CalibrationResult>& results) const;
    bool validate_optimization(const std::map<std::string, double>& optimized_params, const CalibrationConfig& base_config) const;

    // Multi-calibration optimization
    std::map<std::string, double> optimize_multi_calibration_parameters(const std::map<std::string, CalibrationResult>& results) const;
    bool detect_parameter_conflicts(const std::map<std::string, CalibrationResult>& results) const;
    std::vector<std::string> generate_optimization_recommendations(const std::map<std::string, CalibrationResult>& results) const;

    // Predictive optimization
    std::map<std::string, double> predict_optimal_parameters(const std::vector<CalibrationResult>& history, const std::string& calibration_type) const;
    std::chrono::system_clock::time_point predict_next_calibration_need(const std::string& calibration_type) const;

    // Performance analysis
    double calculate_optimization_effectiveness(const std::map<std::string, double>& before_params, const std::map<std::string, double>& after_params) const;
    std::string generate_optimization_report(const std::map<std::string, CalibrationResult>& results) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration validation and quality assurance system
 */
class CalibrationValidation {
public:
    CalibrationValidation();
    ~CalibrationValidation() = default;

    // Validation operations
    bool validate_calibration_result(const CalibrationResult& result) const;
    bool validate_calibration_workflow(const std::vector<CalibrationStep>& workflow) const;
    bool validate_calibration_config(const CalibrationConfig& config) const;

    // Quality assessment
    double calculate_calibration_quality_score(const CalibrationResult& result) const;
    std::vector<std::string> identify_quality_issues(const CalibrationResult& result) const;
    bool meets_quality_threshold(const CalibrationResult& result, double threshold = 0.8) const;

    // Consistency checking
    bool check_result_consistency(const std::vector<CalibrationResult>& results) const;
    bool detect_calibration_drift(const std::vector<CalibrationResult>& historical_results) const;
    std::vector<std::string> generate_consistency_warnings(const std::vector<CalibrationResult>& results) const;

    // Cross-validation
    bool cross_validate_with_reference(const CalibrationResult& result, const CalibrationResult& reference) const;
    bool validate_with_printer_capabilities(const CalibrationResult& result, const PrinterProfile& printer) const;
    bool validate_with_material_properties(const CalibrationResult& result, const MaterialProfile& material) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace calibration
} // namespace config
} // namespace turbo_snail