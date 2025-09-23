#pragma once

#include "calibration_types.hpp"
#include "calibration_framework.hpp"
#include "../../printer/communication/printer_interface.hpp"
#include "../printers/printer_profile.hpp"
#include "../materials/material_profile.hpp"

namespace turbo_snail {
namespace config {
namespace calibration {

/**
 * @brief Calibration wizard UI with step-by-step guidance
 *
 * This class provides a comprehensive wizard interface for guiding users
 * through calibration workflows with real-time feedback and professional results.
 */
class CalibrationWizard {
public:
    CalibrationWizard();
    ~CalibrationWizard() = default;

    // Wizard lifecycle
    bool initialize_wizard(const std::string& calibration_type);
    bool shutdown_wizard();

    // Navigation
    bool start_wizard();
    bool next_step();
    bool previous_step();
    bool skip_step();
    bool cancel_wizard();
    bool complete_wizard();

    // State queries
    bool is_wizard_active() const;
    bool is_wizard_completed() const;
    int get_current_step_index() const;
    int get_total_steps() const;
    std::string get_current_step_name() const;
    std::string get_current_step_description() const;

    // Progress tracking
    double get_overall_progress() const;
    double get_current_step_progress() const;
    std::chrono::system_clock::time_point get_estimated_completion_time() const;

    // Configuration
    void set_calibration_config(const CalibrationConfig& config);
    void set_printer_profile(const PrinterProfile& profile);
    void set_material_profile(const MaterialProfile& profile);
    void set_printer_interface(std::shared_ptr<printer::communication::PrinterInterface> printer_interface);

    // Results
    CalibrationResult get_calibration_result() const;
    std::vector<CalibrationResult> get_step_results() const;
    std::string get_wizard_summary() const;

    // UI interaction
    bool handle_user_input(const std::string& input_type, const std::map<std::string, std::variant<double, std::string, bool>>& input_data);
    std::map<std::string, std::variant<double, std::string, bool>> get_current_step_ui_data() const;

    // Event callbacks
    void set_progress_callback(std::function<void(double)> callback);
    void set_step_change_callback(std::function<void(int, int)> callback);
    void set_completion_callback(std::function<void(const CalibrationResult&)> callback);
    void set_error_callback(std::function<void(const std::string&)> callback);

    // Wizard customization
    void enable_expert_mode(bool enable);
    void enable_step_preview(bool enable);
    void enable_real_time_feedback(bool enable);
    void set_wizard_theme(const std::string& theme_name);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Wizard step with comprehensive UI and validation
 */
class WizardStep {
public:
    WizardStep(const std::string& step_id, const std::string& name, const std::string& description);
    ~WizardStep() = default;

    // Step information
    std::string get_id() const;
    std::string get_name() const;
    std::string get_description() const;
    std::string get_instructions() const;
    std::string get_help_text() const;
    std::vector<std::string> get_warnings() const;
    std::vector<std::string> get_tips() const;

    // Step configuration
    void set_parameters(const std::map<std::string, double>& parameters);
    std::map<std::string, double> get_parameters() const;
    void set_ui_configuration(const std::map<std::string, std::variant<double, std::string, bool>>& ui_config);
    std::map<std::string, std::variant<double, std::string, bool>> get_ui_configuration() const;

    // Step execution
    bool execute_step(const CalibrationConfig& config, const PrinterProfile& printer);
    bool validate_step() const;
    bool is_step_completed() const;
    bool can_skip_step() const;

    // UI data
    std::map<std::string, std::variant<double, std::string, bool>> get_ui_data() const;
    void set_ui_data(const std::map<std::string, std::variant<double, std::string, bool>>& data);

    // Dependencies
    void add_prerequisite(const std::string& step_id);
    void add_next_step(const std::string& step_id);
    std::vector<std::string> get_prerequisites() const;
    std::vector<std::string> get_next_steps() const;

    // Step results
    void set_step_result(const CalibrationResult& result);
    CalibrationResult get_step_result() const;

    // Preview functionality
    std::string generate_step_preview() const;
    std::vector<std::string> get_step_preparation_steps() const;

    // Event callbacks
    void set_progress_callback(std::function<void(double)> callback);
    void set_data_callback(std::function<void(const std::map<std::string, std::variant<double, std::string, bool>>&)> callback);
    void set_completion_callback(std::function<void(const CalibrationResult&)> callback);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Wizard UI components for different calibration types
 */
class WizardUIComponents {
public:
    WizardUIComponents();
    ~WizardUIComponents() = default;

    // Common UI components
    struct ProgressBar {
        double current_value;
        double min_value;
        double max_value;
        std::string label;
        std::string status_text;
        bool show_percentage;
        bool show_time_remaining;
    };

    struct ParameterInput {
        std::string parameter_name;
        std::string display_name;
        std::string unit;
        double current_value;
        double min_value;
        double max_value;
        double step_size;
        std::string input_type; // "slider", "spinner", "dropdown"
        std::vector<std::string> options;
        std::string help_text;
        bool is_required;
    };

    struct StatusDisplay {
        std::string status_text;
        std::string status_color; // "green", "yellow", "red", "blue"
        std::vector<std::string> messages;
        std::vector<std::string> warnings;
        std::vector<std::string> errors;
        double confidence_level;
    };

    struct ChartDisplay {
        std::string chart_type; // "line", "bar", "scatter", "surface"
        std::vector<double> x_data;
        std::vector<double> y_data;
        std::string x_label;
        std::string y_label;
        std::string title;
        bool show_grid;
        bool show_legend;
    };

    struct PreviewDisplay {
        std::string preview_type; // "3d_model", "gcode_preview", "image", "text"
        std::string preview_data;
        double zoom_level;
        std::vector<double> camera_position;
        std::vector<double> rotation;
    };

    // UI component generators
    ProgressBar create_progress_bar(double current, double total, const std::string& label);
    ParameterInput create_parameter_input(const std::string& name, const std::string& display_name, double value, double min, double max);
    StatusDisplay create_status_display(const std::string& status, const std::vector<std::string>& messages, const std::vector<std::string>& warnings);
    ChartDisplay create_chart_display(const std::string& type, const std::vector<double>& x_data, const std::vector<double>& y_data, const std::string& title);
    PreviewDisplay create_preview_display(const std::string& type, const std::string& data);

    // Calibration-specific UI components
    std::vector<ParameterInput> create_flow_calibration_inputs(const CalibrationConfig& config);
    std::vector<ParameterInput> create_pressure_advance_calibration_inputs(const CalibrationConfig& config);
    std::vector<ParameterInput> create_vibration_calibration_inputs(const CalibrationConfig& config);
    std::vector<ParameterInput> create_temperature_calibration_inputs(const CalibrationConfig& config);
    std::vector<ParameterInput> create_bed_leveling_calibration_inputs(const CalibrationConfig& config);
    std::vector<ParameterInput> create_linear_advance_calibration_inputs(const CalibrationConfig& config);
    std::vector<ParameterInput> create_retraction_calibration_inputs(const CalibrationConfig& config);

    // Result visualization components
    ChartDisplay create_flow_result_chart(const CalibrationResult& result);
    ChartDisplay create_pressure_advance_result_chart(const CalibrationResult& result);
    ChartDisplay create_vibration_result_chart(const CalibrationResult& result);
    ChartDisplay create_temperature_result_chart(const CalibrationResult& result);
    ChartDisplay create_bed_leveling_result_chart(const CalibrationResult& result);
    ChartDisplay create_linear_advance_result_chart(const CalibrationResult& result);
    ChartDisplay create_retraction_result_chart(const CalibrationResult& result);

    // Help and guidance components
    struct HelpPanel {
        std::string title;
        std::string content;
        std::vector<std::string> tips;
        std::vector<std::string> warnings;
        std::vector<std::string> common_issues;
        std::string troubleshooting_guide;
    };

    HelpPanel create_help_panel(const std::string& calibration_type, const std::string& step_id);
    std::string generate_step_instructions(const std::string& calibration_type, const std::string& step_id);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Wizard state management
 */
class WizardStateManager {
public:
    WizardStateManager();
    ~WizardStateManager() = default;

    // State management
    bool save_wizard_state(const std::string& state_id, const std::map<std::string, std::variant<double, std::string, bool>>& state);
    bool load_wizard_state(const std::string& state_id, std::map<std::string, std::variant<double, std::string, bool>>& state);
    bool delete_wizard_state(const std::string& state_id);
    std::vector<std::string> get_saved_states() const;

    // State templates
    bool save_state_template(const std::string& template_name, const std::map<std::string, std::variant<double, std::string, bool>>& template_data);
    bool load_state_template(const std::string& template_name, std::map<std::string, std::variant<double, std::string, bool>>& template_data);
    std::vector<std::string> get_available_templates() const;

    // State validation
    bool validate_wizard_state(const std::map<std::string, std::variant<double, std::string, bool>>& state, const std::string& calibration_type) const;
    std::vector<std::string> get_state_validation_errors(const std::map<std::string, std::variant<double, std::string, bool>>& state) const;

    // State migration
    bool migrate_wizard_state(const std::string& old_state_id, const std::string& new_state_id);
    bool backup_wizard_state(const std::string& state_id);
    bool restore_wizard_state(const std::string& backup_id);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Wizard analytics and reporting
 */
class WizardAnalytics {
public:
    WizardAnalytics();
    ~WizardAnalytics() = default;

    // Analytics tracking
    void track_wizard_start(const std::string& calibration_type);
    void track_step_start(const std::string& step_id);
    void track_step_completion(const std::string& step_id, const CalibrationResult& result);
    void track_wizard_completion(const std::string& calibration_type, const CalibrationResult& result);
    void track_wizard_cancellation(const std::string& calibration_type, const std::string& reason);

    // Performance metrics
    struct WizardPerformance {
        double total_time_minutes;
        double average_step_time_minutes;
        double success_rate;
        std::vector<double> step_completion_times;
        std::vector<std::string> failed_steps;
        std::vector<std::string> skipped_steps;
    };

    WizardPerformance calculate_wizard_performance(const std::string& calibration_type) const;

    // Usage statistics
    struct UsageStatistics {
        int total_wizards_started;
        int total_wizards_completed;
        std::map<std::string, int> calibration_type_usage;
        std::map<std::string, double> average_completion_times;
        std::map<std::string, double> success_rates;
    };

    UsageStatistics get_usage_statistics() const;

    // Reporting
    std::string generate_wizard_report(const std::string& calibration_type) const;
    std::string generate_performance_report() const;
    std::string generate_usage_report() const;

    // Export/Import
    bool export_analytics_data(const std::string& filepath) const;
    bool import_analytics_data(const std::string& filepath);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace calibration
} // namespace config
} // namespace turbo_snail