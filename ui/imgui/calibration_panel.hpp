#pragma once

#include "../../config/calibration/calibration_framework.hpp"
#include "../../config/calibration/calibration_wizard.hpp"
#include "../../config/calibration/calibration_manager.hpp"
#include "../../config/printers/printer_profile.hpp"
#include "../../config/materials/material_profile.hpp"
#include "../../printer/communication/printer_interface.hpp"

#include <memory>
#include <functional>

namespace turbo_snail {
namespace ui {
namespace imgui {

/**
 * @brief ImGui calibration panel for TurboSnail
 *
 * This panel provides a professional calibration interface with wizard-style workflows,
 * real-time monitoring, and comprehensive result visualization.
 */
class CalibrationPanel {
public:
    CalibrationPanel();
    ~CalibrationPanel() = default;

    // Panel lifecycle
    void initialize();
    void shutdown();
    void render();

    // Panel management
    void set_visible(bool visible);
    bool is_visible() const;
    void set_panel_size(float width, float height);
    void set_panel_position(float x, float y);

    // Configuration
    void set_calibration_manager(std::shared_ptr<config::calibration::CalibrationManager> manager);
    void set_printer_interface(std::shared_ptr<printer::communication::PrinterInterface> printer_interface);
    void set_active_printer(const config::printers::PrinterProfile& printer);
    void set_active_material(const config::materials::MaterialProfile& material);

    // Event callbacks
    void set_calibration_started_callback(std::function<void(const std::string&)> callback);
    void set_calibration_progress_callback(std::function<void(const std::string&, double)> callback);
    void set_calibration_completed_callback(std::function<void(const std::string&, const config::calibration::CalibrationResult&)> callback);
    void set_calibration_error_callback(std::function<void(const std::string&, const std::string&)> callback);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration wizard UI component
 */
class CalibrationWizardUI {
public:
    CalibrationWizardUI();
    ~CalibrationWizardUI() = default;

    // Wizard management
    void start_wizard(const std::string& calibration_type);
    void cancel_wizard();
    void next_step();
    void previous_step();
    void skip_step();

    // Rendering
    void render_wizard();
    void render_progress();
    void render_current_step();
    void render_step_navigation();
    void render_step_preview();
    void render_help_panel();

    // State
    bool is_wizard_active() const;
    bool is_wizard_completed() const;
    std::string get_current_calibration_type() const;
    int get_current_step_index() const;
    int get_total_steps() const;

    // Configuration
    void set_wizard(std::unique_ptr<config::calibration::CalibrationWizard> wizard);
    void set_ui_theme(const std::string& theme);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration selection and configuration UI
 */
class CalibrationSelectionUI {
public:
    CalibrationSelectionUI();
    ~CalibrationSelectionUI() = default;

    // Rendering
    void render_calibration_grid();
    void render_calibration_details();
    void render_printer_compatibility();
    void render_material_compatibility();
    void render_configuration_panel();

    // Selection
    void select_calibration(const std::string& calibration_type);
    void configure_calibration(const config::calibration::CalibrationConfig& config);
    std::string get_selected_calibration() const;
    config::calibration::CalibrationConfig get_current_configuration() const;

    // Filtering
    void set_printer_filter(const config::printers::PrinterProfile& printer);
    void set_material_filter(const config::materials::MaterialProfile& material);
    void set_search_filter(const std::string& search_term);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Real-time calibration monitoring UI
 */
class CalibrationMonitoringUI {
public:
    CalibrationMonitoringUI();
    ~CalibrationMonitoringUI() = default;

    // Rendering
    void render_active_workflows();
    void render_workflow_progress();
    void render_real_time_data();
    void render_sensor_readings();
    void render_quality_metrics();

    // Data updates
    void update_workflow_progress(const std::string& workflow_id, const config::calibration::CalibrationProgress& progress);
    void update_sensor_data(const std::map<std::string, double>& sensor_readings);
    void update_quality_metrics(const std::map<std::string, double>& quality_metrics);

    // Visualization
    void render_progress_charts();
    void render_quality_indicators();
    void render_alert_system();

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration results and history UI
 */
class CalibrationResultsUI {
public:
    CalibrationResultsUI();
    ~CalibrationResultsUI() = default;

    // Rendering
    void render_results_history();
    void render_result_details();
    void render_result_comparison();
    void render_performance_charts();
    void render_trend_analysis();

    // Data management
    void add_result(const config::calibration::CalibrationResult& result);
    void clear_history();
    void export_results(const std::string& format);
    void import_results(const std::string& filepath);

    // Filtering and sorting
    void set_filter(const std::string& calibration_type);
    void set_time_range(const std::chrono::system_clock::time_point& start, const std::chrono::system_clock::time_point& end);
    void set_sort_criteria(const std::string& criteria);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration configuration templates UI
 */
class CalibrationTemplatesUI {
public:
    CalibrationTemplatesUI();
    ~CalibrationTemplatesUI() = default;

    // Rendering
    void render_template_library();
    void render_template_editor();
    void render_template_preview();
    void render_template_management();

    // Template management
    bool save_template(const std::string& name, const config::calibration::CalibrationConfig& config);
    bool load_template(const std::string& name, config::calibration::CalibrationConfig& config);
    bool delete_template(const std::string& name);
    std::vector<std::string> get_available_templates() const;

    // Template editing
    void edit_template(const std::string& name);
    void validate_template(const config::calibration::CalibrationConfig& config);
    void apply_template_to_wizard(const std::string& name);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration scheduling UI
 */
class CalibrationSchedulingUI {
public:
    CalibrationSchedulingUI();
    ~CalibrationSchedulingUI() = default;

    // Rendering
    void render_schedule_calendar();
    void render_scheduled_calibrations();
    void render_schedule_configuration();
    void render_recurring_patterns();

    // Scheduling operations
    bool schedule_calibration(const std::string& calibration_type, const std::chrono::system_clock::time_point& time);
    bool schedule_recurring_calibration(const std::string& calibration_type, const std::chrono::hours& interval);
    bool cancel_scheduled_calibration(const std::string& schedule_id);
    bool reschedule_calibration(const std::string& schedule_id, const std::chrono::system_clock::time_point& new_time);

    // Schedule management
    std::vector<std::string> get_scheduled_calibrations() const;
    std::chrono::system_clock::time_point get_next_scheduled_time() const;
    std::vector<std::string> get_overdue_calibrations() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration diagnostics and troubleshooting UI
 */
class CalibrationDiagnosticsUI {
public:
    CalibrationDiagnosticsUI();
    ~CalibrationDiagnosticsUI() = default;

    // Rendering
    void render_system_diagnostics();
    void render_printer_diagnostics();
    void render_error_log();
    void render_troubleshooting_guide();
    void render_performance_metrics();

    // Diagnostics
    bool run_system_diagnostics();
    bool run_printer_diagnostics();
    std::vector<std::string> get_diagnostic_results() const;
    std::vector<std::string> get_system_warnings() const;

    // Troubleshooting
    std::vector<std::string> get_troubleshooting_suggestions() const;
    std::string generate_diagnostic_report() const;
    bool export_diagnostic_data(const std::string& filepath) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Advanced calibration visualization components
 */
class CalibrationVisualization {
public:
    CalibrationVisualization();
    ~CalibrationVisualization() = default;

    // 3D visualization
    void render_3d_calibration_pattern(const config::calibration::CalibrationPattern& pattern);
    void render_3d_bed_leveling_map(const std::vector<std::vector<double>>& height_map);
    void render_3d_vibration_analysis(const std::vector<double>& frequency_spectrum);
    void render_3d_temperature_distribution(const std::vector<double>& temperature_data);

    // Charts and graphs
    void render_calibration_curve(const std::vector<double>& x_data, const std::vector<double>& y_data, const std::string& title);
    void render_comparison_chart(const std::vector<std::vector<double>>& datasets, const std::vector<std::string>& labels);
    void render_heatmap(const std::vector<std::vector<double>>& data, const std::string& title);
    void render_scatter_plot(const std::vector<double>& x_data, const std::vector<double>& y_data, const std::string& title);

    // Real-time data
    void render_real_time_plot(const std::vector<double>& time_data, const std::vector<double>& value_data, const std::string& title);
    void render_gauge(const double value, const double min, const double max, const std::string& label);
    void render_indicator_lights(const std::vector<std::pair<std::string, bool>>& indicators);

    // Interactive elements
    void render_parameter_slider(double& value, double min, double max, const std::string& label);
    void render_parameter_input(double& value, const std::string& label, const std::string& unit);
    void render_selection_dropdown(std::string& selected_value, const std::vector<std::string>& options, const std::string& label);

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

/**
 * @brief Calibration notification and alert system
 */
class CalibrationNotifications {
public:
    CalibrationNotifications();
    ~CalibrationNotifications() = default;

    // Notification management
    void add_notification(const std::string& type, const std::string& title, const std::string& message);
    void add_error_notification(const std::string& title, const std::string& message);
    void add_warning_notification(const std::string& title, const std::string& message);
    void add_success_notification(const std::string& title, const std::string& message);

    // Rendering
    void render_notification_panel();
    void render_notification_toast(const std::string& notification_id);
    void render_alert_banner();

    // Notification handling
    void dismiss_notification(const std::string& notification_id);
    void clear_all_notifications();
    void mark_notification_as_read(const std::string& notification_id);

    // Settings
    void enable_sound_notifications(bool enable);
    void enable_desktop_notifications(bool enable);
    void set_notification_level(const std::string& level); // "all", "warnings", "errors", "none"

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;
};

} // namespace imgui
} // namespace ui
} // namespace turbo_snail