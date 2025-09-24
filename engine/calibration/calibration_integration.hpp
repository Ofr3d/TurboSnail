/**
 * @file calibration_integration.hpp
 * @brief Calibration system integration layer for TurboSnail
 *
 * This module integrates the enhanced calibration system with the main application,
 * providing seamless calibration workflows and automation.
 */

#pragma once

#include "enhanced_calibration_system.hpp"
#include "../config/print_config.hpp"
#include "../config/materials/material_profile.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../output/gcode_generator.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <string>

namespace turbo_snail {
namespace calibration {

/**
 * @brief Calibration workflow types
 */
enum class CalibrationWorkflow {
    FULL_CALIBRATION,       // Complete calibration of all parameters
    QUICK_CALIBRATION,      // Quick essential calibration
    MATERIAL_CALIBRATION,   // Material-specific calibration
    PRINTER_CALIBRATION,    // Printer-specific calibration
    MAINTENANCE_CALIBRATION, // Maintenance/re-calibration
    CUSTOM                 // Custom calibration workflow
};

/**
 * @brief Automation levels for calibration
 */
enum class AutomationLevel {
    MANUAL,                 // Manual calibration with guidance
    SEMI_AUTOMATIC,         // Semi-automatic with user input
    FULL_AUTOMATIC,         // Fully automatic calibration
    PREDICTIVE             // Predictive calibration based on usage
};

/**
 * @brief Calibration integration configuration
 */
struct CalibrationIntegrationConfig {
    // System settings
    CalibrationWorkflow workflow = CalibrationWorkflow::QUICK_CALIBRATION;
    AutomationLevel automation_level = AutomationLevel::SEMI_AUTOMATIC;
    bool enable_real_time_calibration = false;
    bool enable_predictive_calibration = true;

    // Calibration types to perform
    bool enable_flow_calibration = true;
    bool enable_pressure_advance_calibration = true;
    bool enable_temperature_calibration = true;
    bool enable_bed_leveling_calibration = true;
    bool enable_vibration_calibration = false;
    bool enable_retraction_calibration = true;
    bool enable_tool_change_calibration = false;

    // Quality and precision settings
    CalibrationPrecision precision = CalibrationPrecision::STANDARD;
    double quality_threshold = 0.85;          // Minimum quality threshold
    int maximum_iterations = 5;                // Maximum calibration iterations
    double convergence_threshold = 0.01;       // Convergence threshold

    // Automation settings
    bool enable_auto_optimization = true;      // Enable automatic optimization
    bool enable_adaptive_testing = true;        // Adaptive test refinement
    bool enable_ml_prediction = false;          // Machine learning predictions
    bool enable_background_calibration = false; // Background calibration

    // User interface settings
    bool enable_progress_display = true;       // Show calibration progress
    bool enable_real_time_feedback = true;     // Real-time feedback during calibration
    bool enable_detailed_reporting = true;      // Detailed calibration reports
    bool enable_visualization = true;           // Calibration visualization

    // Performance settings
    bool use_gpu_acceleration = false;         // GPU acceleration for calculations
    bool use_parallel_processing = true;       // Multi-threaded calibration
    int max_calibration_threads = 2;           // Maximum calibration threads
    bool enable_caching = true;                // Cache calibration results

    // Integration settings
    bool integrate_with_printing = true;       // Integrate with printing system
    bool auto_apply_results = true;             // Auto-apply calibration results
    bool create_backup_before_calibration = true; // Backup before calibration
    bool enable_rollback = true;               // Enable rollback of calibration

    CalibrationIntegrationConfig() = default;
};

/**
 * @brief Calibration session information
 */
struct CalibrationSession {
    std::string session_id;                    // Unique session identifier
    CalibrationWorkflow workflow;                // Calibration workflow
    std::chrono::system_clock::time_point start_time; // Session start time
    std::chrono::system_clock::time_point end_time;   // Session end time

    // Session status
    bool is_active;                             // Is session currently active
    bool is_completed;                          // Is session completed
    bool was_successful;                        // Was calibration successful
    double progress_percentage;                 // Progress percentage (0.0-1.0)

    // Calibration results
    std::map<EnhancedCalibrationType, CalibrationOptimizationResult> calibration_results;
    MultiMaterialCalibrationResult multi_material_results;

    // Session statistics
    double total_duration_minutes;             // Total duration in minutes
    int calibration_tests_performed;           // Number of tests performed
    int optimization_iterations;                // Number of optimization iterations
    double overall_quality_improvement;       // Overall quality improvement

    // User feedback and notes
    std::vector<std::string> user_feedback;    // User feedback during calibration
    std::vector<std::string> session_notes;    // Session notes
    std::string summary_report;                 // Session summary report

    CalibrationSession() : is_active(false), is_completed(false), was_successful(false),
                           progress_percentage(0.0), total_duration_minutes(0.0),
                           calibration_tests_performed(0), optimization_iterations(0),
                           overall_quality_improvement(0.0) {}
};

/**
 * @brief Calibration integration layer
 *
 * This class provides the interface between the calibration system and the main application,
 * handling workflow management, automation, and integration.
 */
class CalibrationIntegration {
public:
    explicit CalibrationIntegration(const CalibrationIntegrationConfig& config = CalibrationIntegrationConfig());
    ~CalibrationIntegration();

    // System initialization and management
    bool initialize();
    bool shutdown();
    bool is_initialized() const;
    bool is_ready() const;

    // Workflow management
    CalibrationSession start_calibration_workflow(
        CalibrationWorkflow workflow,
        const config::printers::PrinterProfile& printer,
        const std::vector<config::MaterialProfile>& materials
    );

    bool cancel_calibration_session(const std::string& session_id);
    bool pause_calibration_session(const std::string& session_id);
    bool resume_calibration_session(const std::string& session_id);

    // Quick calibration methods
    CalibrationSession run_quick_calibration(
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material
    );

    CalibrationSession run_material_calibration(
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material
    );

    CalibrationSession run_printer_calibration(
        const config::printers::PrinterProfile& printer
    );

    // Advanced calibration methods
    CalibrationSession run_comprehensive_calibration(
        const config::printers::PrinterProfile& printer,
        const std::vector<config::MaterialProfile>& materials
    );

    CalibrationSession run_multi_material_calibration(
        const config::printers::PrinterProfile& printer,
        const std::vector<config::MaterialProfile>& materials
    );

    // Real-time calibration
    void enable_real_time_calibration();
    void disable_real_time_calibration();
    bool is_real_time_calibration_enabled() const;
    CalibrationSession calibrate_during_print(
        const std::string& job_id,
        const config::printers::PrinterProfile& printer
    );

    // Predictive calibration
    void enable_predictive_calibration();
    void disable_predictive_calibration();
    bool is_predictive_calibration_enabled() const;
    std::vector<std::string> get_recommended_calibrations() const;
    double predict_calibration_due_time() const;

    // Session management
    std::vector<CalibrationSession> get_active_sessions() const;
    CalibrationSession get_session_details(const std::string& session_id) const;
    std::vector<CalibrationSession> get_calibration_history() const;
    bool delete_session_history(const std::string& session_id);

    // Results and reporting
    MultiMaterialCalibrationResult get_latest_calibration_results() const;
    std::string generate_calibration_report(const CalibrationSession& session) const;
    std::map<std::string, double> get_calibration_statistics() const;
    std::vector<std::string> get_improvement_recommendations() const;

    // Automation and scheduling
    bool schedule_calibration(
        const std::chrono::system_clock::time_point& scheduled_time,
        CalibrationWorkflow workflow
    );

    bool enable_auto_calibration(bool enable);
    bool is_auto_calibration_enabled() const;
    std::vector<std::chrono::system_clock::time_point> get_scheduled_calibrations() const;

    // Configuration management
    void set_config(const CalibrationIntegrationConfig& config);
    const CalibrationIntegrationConfig& get_config() const;
    bool save_config(const std::string& filepath) const;
    bool load_config(const std::string& filepath);

    // Integration with printing system
    bool apply_calibration_to_printer(
        const MultiMaterialCalibrationResult& results,
        config::printers::PrinterProfile& printer
    );

    bool generate_calibration_gcode(
        const MultiMaterialCalibrationResult& results,
        const std::string& output_filepath
    );

    // Validation and testing
    bool validate_calibration_results(const MultiMaterialCalibrationResult& results) const;
    std::vector<std::string> get_validation_warnings(const CalibrationSession& session) const;
    bool run_calibration_verification_test(
        const config::printers::PrinterProfile& printer,
        const MultiMaterialCalibrationResult& results
    );

    // Progress and callbacks
    void set_progress_callback(std::function<void(const std::string&, double)> callback);
    void set_status_callback(std::function<void(const std::string&)> callback);
    void set_result_callback(std::function<void(const MultiMaterialCalibrationResult&)> callback);

    // Diagnostics and maintenance
    bool run_system_diagnostics();
    std::vector<std::string> get_diagnostics_report() const;
    double get_system_health_score() const;
    bool requires_maintenance() const;

    // Export and import
    bool export_calibration_profile(
        const std::string& filepath,
        const MultiMaterialCalibrationResult& results
    ) const;

    bool import_calibration_profile(
        const std::string& filepath,
        MultiMaterialCalibrationResult& results
    ) const;

    bool export_session_data(
        const std::string& filepath,
        const CalibrationSession& session
    ) const;

private:
    // Workflow execution
    CalibrationSession execute_workflow(
        CalibrationWorkflow workflow,
        const config::printers::PrinterProfile& printer,
        const std::vector<config::MaterialProfile>& materials
    );

    CalibrationSession execute_full_calibration(
        const config::printers::PrinterProfile& printer,
        const std::vector<config::MaterialProfile>& materials
    );

    CalibrationSession execute_quick_calibration(
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material
    );

    // Automation logic
    CalibrationSession run_automated_calibration(
        CalibrationWorkflow workflow,
        const config::printers::PrinterProfile& printer,
        const std::vector<config::MaterialProfile>& materials
    );

    std::vector<EnhancedCalibrationType> determine_required_calibrations(
        CalibrationWorkflow workflow,
        const config::printers::PrinterProfile& printer,
        const std::vector<config::MaterialProfile>& materials
    ) const;

    // Background processing
    void start_background_tasks();
    void stop_background_tasks();
    void predictive_calibration_worker();
    void scheduled_calibration_worker();

    // Session management
    std::string create_session_id();
    void add_session(const CalibrationSession& session);
    void update_session(const std::string& session_id, const CalibrationSession& updated_session);
    void complete_session(const std::string& session_id, bool successful);

    // Progress tracking
    void update_session_progress(const std::string& session_id, double progress);
    void notify_progress(const std::string& session_id, double progress);
    void notify_status(const std::string& status);
    void notify_results(const MultiMaterialCalibrationResult& results);

    // Validation and quality control
    bool validate_session_prerequisites(
        const config::printers::PrinterProfile& printer,
        const std::vector<config::MaterialProfile>& materials
    ) const;

    double calculate_session_quality_score(const CalibrationSession& session) const;
    std::vector<std::string> generate_session_recommendations(const CalibrationSession& session) const;

    // Predictive algorithms
    double predict_calibration_need_score() const;
    std::vector<std::string> predict_required_calibrations() const;
    std::chrono::system_clock::time_point estimate_next_calibration_time() const;

    // Member variables
    CalibrationIntegrationConfig config_;
    std::unique_ptr<EnhancedCalibrationEngine> calibration_engine_;
    std::unique_ptr<CalibrationPatternGenerator> pattern_generator_;
    std::unique_ptr<CalibrationResultAnalyzer> result_analyzer_;

    // Session management
    std::map<std::string, CalibrationSession> active_sessions_;
    std::vector<CalibrationSession> session_history_;
    std::string current_session_id_;

    // System state
    bool initialized_;
    bool ready_;
    bool real_time_calibration_enabled_;
    bool predictive_calibration_enabled_;
    bool auto_calibration_enabled_;
    std::atomic<bool> shutdown_requested_;

    // Background threads
    std::thread predictive_thread_;
    std::thread scheduled_thread_;

    // Scheduled calibrations
    std::vector<std::pair<std::chrono::system_clock::time_point, CalibrationWorkflow>> scheduled_calibrations_;

    // Callbacks
    std::function<void(const std::string&, double)> progress_callback_;
    std::function<void(const std::string&)> status_callback_;
    std::function<void(const MultiMaterialCalibrationResult&)> result_callback_;

    // Statistics and analytics
    mutable struct {
        size_t total_sessions = 0;
        size_t successful_sessions = 0;
        size_t failed_sessions = 0;
        double total_calibration_time = 0.0;
        double average_quality_improvement = 0.0;
        std::map<CalibrationWorkflow, size_t> workflow_stats;
        std::map<EnhancedCalibrationType, size_t> calibration_type_stats;
    } stats_;

    // Thread safety
    mutable std::mutex state_mutex_;
    mutable std::mutex session_mutex_;
    mutable std::mutex stats_mutex_;
};

// Factory functions for common configurations
CalibrationIntegrationConfig create_basic_config();
CalibrationIntegrationConfig create_advanced_config();
CalibrationIntegrationConfig create_automated_config();
CalibrationIntegrationConfig create_production_config();
CalibrationIntegrationConfig create_maintenance_config();

// Utility functions
bool validate_calibration_config(const CalibrationIntegrationConfig& config);
std::vector<EnhancedCalibrationType> get_required_calibrations_for_workflow(
    CalibrationWorkflow workflow
);
double estimate_calibration_duration(
    CalibrationWorkflow workflow,
    CalibrationPrecision precision
);
std::string generate_session_summary(const CalibrationSession& session);

} // namespace calibration
} // namespace turbo_snail