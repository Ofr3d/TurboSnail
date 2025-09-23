#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <chrono>
#include <functional>

#include "../../printer/discovery/printer_discovery_manager.hpp"
#include "../../printer/management/printer_manager.hpp"
#include "../imgui/imgui.h"
#include "../imgui/imgui_stdlib.h"

namespace turbo_snail::ui {

// Discovery wizard steps
enum class DiscoveryWizardStep {
    WELCOME,
    DISCOVERY_METHOD,
    NETWORK_DISCOVERY,
    USB_DISCOVERY,
    CLOUD_DISCOVERY,
    PRINTER_SELECTION,
    PRINTER_CONFIGURATION,
    CONNECTION_TEST,
    PROFILE_MATCHING,
    CALIBRATION_SETUP,
    FINAL_CONFIRMATION,
    COMPLETED
};

// Wizard state
struct DiscoveryWizardState {
    DiscoveryWizardStep current_step = DiscoveryWizardStep::WELCOME;
    bool is_active = false;
    bool can_go_back = false;
    bool can_go_next = false;
    bool show_progress = false;
    float progress = 0.0f;
    std::string status_message;

    // Discovery results
    std::vector<turbo_snail::printer::discovery::DiscoveredPrinter> discovered_printers;
    turbo_snail::printer::discovery::DiscoveredPrinter selected_printer;

    // Configuration
    std::string printer_name;
    std::string printer_location;
    std::string printer_group;
    std::map<std::string, std::string> printer_settings;

    // Connection test results
    bool connection_test_passed = false;
    std::vector<std::string> connection_test_results;

    // Profile matching
    std::string matched_profile;
    double profile_confidence = 0.0;
    std::vector<std::string> profile_recommendations;

    // Calibration options
    bool run_bed_leveling = true;
    bool run_flow_calibration = false;
    bool run_pressure_advance = false;

    // Error tracking
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
};

// Main printer discovery wizard
class PrinterDiscoveryWizard {
public:
    PrinterDiscoveryWizard();
    ~PrinterDiscoveryWizard();

    // Wizard management
    void start_wizard();
    void stop_wizard();
    bool is_active() const;
    void render();

    // Event callbacks
    using WizardCompletedCallback = std::function<void(const turbo_snail::printer::discovery::DiscoveredPrinter&, const std::map<std::string, std::string>&)>;
    using WizardCancelledCallback = std::function<void()>;

    void set_wizard_completed_callback(WizardCompletedCallback callback);
    void set_wizard_cancelled_callback(WizardCancelledCallback callback);

    // Configuration
    void set_auto_advance(bool auto_advance);
    void set_skip_optional_steps(bool skip_optional);

private:
    // UI state
    DiscoveryWizardState state_;
    bool auto_advance_ = true;
    bool skip_optional_ = false;

    // Animation and timing
    double last_step_time_ = 0.0;
    double step_animation_duration_ = 0.3;
    bool step_transition_ = false;

    // Event callbacks
    WizardCompletedCallback completed_callback_;
    WizardCancelledCallback cancelled_callback_;

    // Discovery manager reference
    turbo_snail::printer::discovery::PrinterDiscoveryManager& discovery_manager_;

    // UI rendering methods
    void render_welcome_screen();
    void render_discovery_method_selection();
    void render_network_discovery();
    void render_usb_discovery();
    void render_cloud_discovery();
    void render_printer_selection();
    void render_printer_configuration();
    void render_connection_test();
    void render_profile_matching();
    void render_calibration_setup();
    void render_final_confirmation();
    void render_completion_screen();

    // Navigation
    void render_navigation_buttons();
    void go_to_next_step();
    void go_to_previous_step();
    void cancel_wizard();
    void complete_wizard();

    // Step processing
    void process_welcome_step();
    void process_discovery_method_step();
    void process_network_discovery_step();
    void process_usb_discovery_step();
    void process_cloud_discovery_step();
    void process_printer_selection_step();
    void process_printer_configuration_step();
    void process_connection_test_step();
    void process_profile_matching_step();
    void process_calibration_setup_step();
    void process_final_confirmation_step();

    // Discovery operations
    void start_network_discovery();
    void start_usb_discovery();
    void start_cloud_discovery();
    void refresh_discovery_results();

    // Connection testing
    void test_printer_connection();
    void validate_printer_capabilities();

    // Profile matching
    void find_best_profile_match();
    void create_custom_profile();

    // Setup completion
    void finalize_printer_setup();
    void add_printer_to_system();

    // UI helpers
    void render_step_header(const std::string& title, const std::string& description);
    void render_progress_bar(float progress, const std::string& label);
    void render_status_indicators();
    void render_error_list();
    void render_warning_list();

    void render_discovery_method_card(const std::string& method_name,
                                    const std::string& description,
                                    const std::string& icon,
                                    DiscoveryWizardStep target_step);

    void render_printer_card(const turbo_snail::printer::discovery::DiscoveredPrinter& printer);
    void render_connection_test_result(const std::string& test, bool passed, const std::string& details);
    void render_calibration_option(const std::string& name, const std::string& description, bool& enabled);

    // Animation and layout
    void update_step_transition();
    ImVec2 get_step_animation_offset();
    void render_step_background();

    // Input validation
    bool validate_current_step() const;
    std::string get_step_error_message() const;

    // Utility methods
    std::string get_step_title(DiscoveryWizardStep step) const;
    std::string get_step_description(DiscoveryWizardStep step) const;
    int get_step_number(DiscoveryWizardStep step) const;
    bool is_step_complete(DiscoveryWizardStep step) const;
    void add_warning(const std::string& warning);
    void add_error(const std::string& error);
    void clear_messages();
};

// Printer discovery panel (quick access)
class PrinterDiscoveryPanel {
public:
    PrinterDiscoveryPanel();
    ~PrinterDiscoveryPanel();

    void render();
    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

    // Event handlers
    void on_printer_discovered(const turbo_snail::printer::discovery::DiscoveredPrinter& printer);
    void on_wizard_completed(const turbo_snail::printer::discovery::DiscoveredPrinter& printer,
                             const std::map<std::string, std::string>& config);

private:
    // UI state
    bool visible_ = false;
    bool show_wizard_ = false;
    bool discovering_ = false;

    // Discovery state
    std::vector<turbo_snail::printer::discovery::DiscoveredPrinter> recent_discoveries_;
    turbo_snail::printer::discovery::DiscoveryProgress discovery_progress_;

    // Quick discovery settings
    bool scan_network_ = true;
    bool scan_usb_ = true;
    bool scan_cloud_ = false;

    // Selected printer
    std::string selected_printer_id_;

    // UI components
    std::unique_ptr<PrinterDiscoveryWizard> wizard_;

    // Timers
    double last_discovery_update_ = 0.0;
    double discovery_update_interval_ = 1.0; // seconds

    // UI rendering methods
    void render_header();
    void render_quick_discovery();
    void render_discovery_results();
    void render_recent_discoveries();
    void render_manual_addition();
    void render_discovery_settings();

    // Discovery operations
    void start_quick_discovery();
    void stop_quick_discovery();
    void refresh_discovery_results();

    // Manual printer addition
    void show_manual_add_dialog();
    void add_manual_printer(const std::string& ip, int port, const std::string& name);

    // UI helpers
    void render_discovery_button(const std::string& label, bool enabled, const std::function<void()>& callback);
    void render_printer_status_indicator(const turbo_snail::printer::discovery::DiscoveredPrinter& printer);
    void render_discovery_progress();

    // Event handling
    void setup_discovery_callbacks();
    void cleanup_discovery_callbacks();
};

} // namespace turbo_snail::ui