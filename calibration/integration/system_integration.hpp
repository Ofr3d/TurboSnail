#pragma once

#include "../calibration_system.hpp"
#include "../modules/bed_leveling_calibration.hpp"
#include "../modules/extruder_calibration.hpp"
#include "../storage/calibration_storage.hpp"
#include "../optimization/ml_optimizer.hpp"
#include "../ui/calibration_gui.hpp"
#include "../../config/gcode/print_config.hpp"
#include "../../output/printer_connectivity.hpp"

#include <memory>
#include <vector>
#include <string>
#include <map>
#include <functional>

namespace turbo_snail::calibration::integration {

// Integration manager for connecting calibration system with TurboSnail
class CalibrationSystemIntegration {
public:
    CalibrationSystemIntegration();
    ~CalibrationSystemIntegration();

    // System initialization and shutdown
    bool initialize();
    bool shutdown();
    bool is_initialized() const;

    // Module registration
    bool register_all_calibration_modules();
    bool register_all_wizards();
    bool register_storage_system();
    bool register_optimization_system();
    bool register_gui_system();

    // Printer integration
    bool connect_to_printer(const std::string& printer_id);
    void disconnect_from_printer();
    bool is_printer_connected() const;
    printer::PrinterInfo get_connected_printer_info() const;

    // Configuration integration
    bool load_printer_profile(const config::PrinterProfile& profile);
    bool load_material_profile(const config::MaterialProfile& profile);
    bool sync_with_print_config(const config::PrintConfig& print_config);
    config::PrintConfig get_updated_print_config() const;

    // Calibration workflow management
    std::string start_calibration_workflow(CalibrationType type,
                                         const std::map<std::string, std::string>& parameters = {});
    bool pause_calibration_workflow(const std::string& workflow_id);
    bool resume_calibration_workflow(const std::string& workflow_id);
    bool cancel_calibration_workflow(const std::string& workflow_id);

    // Status monitoring
    CalibrationStatus get_workflow_status(const std::string& workflow_id) const;
    int get_workflow_progress(const std::string& workflow_id) const;
    std::string get_workflow_description(const std::string& workflow_id) const;

    // Result management
    CalibrationResult get_workflow_result(const std::string& workflow_id) const;
    std::vector<CalibrationResult> get_all_results() const;
    std::vector<CalibrationResult> get_results_by_type(CalibrationType type) const;
    bool apply_calibration_to_config(const CalibrationResult& result, config::PrintConfig& config);

    // GUI integration
    bool launch_gui(const std::string& gui_type = "imgui");
    bool show_gui();
    bool hide_gui();
    bool is_gui_visible() const;

    // Wizard management
    std::string start_calibration_wizard(CalibrationType type);
    bool navigate_wizard(const std::string& wizard_id, const std::string& action);
    bool set_wizard_parameter(const std::string& wizard_id, const std::string& parameter, const std::string& value);
    CalibrationParameters get_wizard_parameters(const std::string& wizard_id) const;

    // System diagnostics
    bool run_system_diagnostics();
    std::map<std::string, bool> get_system_health_status() const;
    std::vector<std::string> get_system_warnings() const;
    std::string generate_system_report() const;

    // Automation and scheduling
    bool schedule_calibration(CalibrationType type,
                           const std::chrono::system_clock::time_point& scheduled_time);
    bool enable_auto_calibration(bool enable);
    bool is_auto_calibration_enabled() const;
    std::vector<std::string> get_scheduled_calibrations() const;

    // Data export/import
    bool export_calibration_data(const std::string& filepath) const;
    bool import_calibration_data(const std::string& filepath);
    bool export_calibration_report(const std::string& filepath) const;

    // Settings management
    bool load_integration_settings(const std::string& settings_file);
    bool save_integration_settings(const std::string& settings_file) const;
    bool reset_integration_settings();

private:
    // Core components
    std::unique_ptr<CalibrationManager> calibration_manager_;
    std::unique_ptr<ICalibrationStorage> storage_system_;
    std::unique_ptr<ICalibrationOptimizer> optimizer_;
    std::unique_ptr<ui::ICalibrationGUI> gui_system_;

    // Integration state
    bool initialized_;
    std::string connected_printer_id_;
    config::PrinterProfile current_printer_profile_;
    config::MaterialProfile current_material_profile_;
    config::PrintConfig current_print_config_;

    // Workflow management
    struct WorkflowInstance {
        std::string id;
        CalibrationType type;
        CalibrationStatus status;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        CalibrationResult result;
        std::map<std::string, std::string> parameters;
    };

    std::map<std::string, WorkflowInstance> active_workflows_;
    std::map<std::string, WorkflowInstance> completed_workflows_;

    // Wizard management
    struct WizardInstance {
        std::string id;
        CalibrationType type;
        std::shared_ptr<ICalibrationWizard> wizard;
        std::chrono::system_clock::time_point start_time;
        bool is_active;
    };

    std::map<std::string, WizardInstance> active_wizards_;

    // Auto-calibration
    struct ScheduledCalibration {
        std::string id;
        CalibrationType type;
        std::chrono::system_clock::time_point scheduled_time;
        bool recurring;
        std::chrono::hours recurrence_interval;
        std::map<std::string, std::string> parameters;
    };

    std::vector<ScheduledCalibration> scheduled_calibrations_;
    bool auto_calibration_enabled_;
    std::unique_ptr<std::thread> auto_calibration_thread_;

    // Settings
    struct IntegrationSettings {
        std::string storage_directory = "calibration_data";
        std::string gui_type = "imgui";
        bool enable_ml_optimization = true;
        bool auto_save_results = true;
        bool enable_notifications = true;
        std::map<std::string, std::string> module_settings;
    } settings_;

    // Private methods
    bool initialize_core_systems();
    bool initialize_printer_connection();
    bool initialize_gui_system();
    bool initialize_storage_system();
    bool initialize_optimization_system();

    void workflow_monitoring_thread();
    void auto_calibration_thread_main();
    void notification_thread();

    // Callback handlers
    void handle_calibration_progress(int progress, const std::string& description);
    void handle_calibration_status(CalibrationStatus status, const std::string& message);
    void handle_calibration_result(const CalibrationResult& result);
    void handle_calibration_error(const std::string& error_code, const std::string& error_message);

    // Workflow management helpers
    std::string generate_workflow_id();
    void update_workflow_status(const std::string& workflow_id, CalibrationStatus status);
    void complete_workflow(const std::string& workflow_id, const CalibrationResult& result);
    void fail_workflow(const std::string& workflow_id, const std::string& error_message);

    // Configuration synchronization helpers
    bool sync_bed_leveling_settings(const CalibrationResult& result, config::PrintConfig& config);
    bool sync_extruder_settings(const CalibrationResult& result, config::PrintConfig& config);
    bool sync_temperature_settings(const CalibrationResult& result, config::PrintConfig& config);
    bool sync_motion_settings(const CalibrationResult& result, config::PrintConfig& config);

    // Validation and safety
    bool validate_printer_capabilities(CalibrationType type) const;
    bool validate_calibration_parameters(const CalibrationParameters& params) const;
    bool check_safety_constraints(const CalibrationParameters& params) const;

    // Notification system
    void send_notification(const std::string& title, const std::string& message, const std::string& type = "info");
    void show_desktop_notification(const std::string& title, const std::string& message);

    // Settings persistence
    bool load_settings_from_file(const std::string& filepath);
    bool save_settings_to_file(const std::string& filepath) const;

    // Diagnostic helpers
    bool check_printer_connectivity();
    bool check_storage_system();
    bool check_optimization_system();
    bool check_gui_system();
    bool check_module_integrity();

    // Utility methods
    std::string format_duration(const std::chrono::system_clock::duration& duration) const;
    std::map<std::string, std::string> get_system_info() const;
    void cleanup_old_workflows();
};

// Factory function for creating the integrated system
std::unique_ptr<CalibrationSystemIntegration> create_calibration_system_integration();

// High-level API for easy integration
namespace api {

// Simple calibration API
std::string quick_bed_leveling(const std::string& printer_id);
std::string quick_extruder_calibration(const std::string& printer_id);
std::string full_system_calibration(const std::string& printer_id);

// Configuration API
bool apply_calibration_settings(const std::string& calibration_id);
config::PrintConfig get_optimized_config(const config::PrintConfig& base_config);

// Status API
std::vector<std::string> get_active_calibrations();
bool is_calibration_running(const std::string& printer_id);
CalibrationResult get_latest_result(const std::string& printer_id, CalibrationType type);

// Management API
bool cancel_all_calibrations();
bool pause_all_calibrations();
std::string get_system_status();

} // namespace api

} // namespace turbo_snail::calibration::integration