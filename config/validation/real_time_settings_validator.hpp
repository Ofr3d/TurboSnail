/**
 * @file real_time_settings_validator.hpp
 * @brief Real-time settings validation with UI feedback for TurboSnail
 *
 * This module provides real-time validation of settings as users modify them,
 * with immediate visual feedback and suggestions for improvements.
 */

#ifndef REAL_TIME_SETTINGS_VALIDATOR_HPP
#define REAL_TIME_SETTINGS_VALIDATOR_HPP

#include "../validation/settings_validator.hpp"
#include "../../ui/imgui/imgui.h"
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <memory>

namespace turbo_snail {
namespace config {
namespace ui {

/**
 * @brief Validation feedback types for UI display
 */
enum class ValidationFeedbackType {
    NONE,           // No feedback needed
    INFO,           // Informational message
    WARNING,        // Warning with suggestion
    ERROR,          // Error that prevents operation
    SUCCESS         // Validation passed
};

/**
 * @brief UI-friendly validation result
 */
struct ValidationFeedback {
    ValidationFeedbackType type = ValidationFeedbackType::NONE;
    std::string message;
    std::string parameter_name;
    std::string suggestion;
    ImVec4 color;                // Color for UI display
    bool is_fixable = false;
    std::function<void()> fix_action; // Callback to auto-fix

    ValidationFeedback() : color(1.0f, 1.0f, 1.0f, 1.0f) {}
};

/**
 * @brief Real-time settings validator with UI integration
 */
class RealTimeSettingsValidator {
public:
    RealTimeSettingsValidator();
    ~RealTimeSettingsValidator();

    // Main validation interface
    ValidationFeedback validate_parameter(const std::string& parameter_name, double value);
    ValidationFeedback validate_parameter(const std::string& parameter_name, int value);
    ValidationFeedback validate_parameter(const std::string& parameter_name, bool value);
    ValidationFeedback validate_parameter(const std::string& parameter_name, const std::string& value);

    // Comprehensive validation
    std::vector<ValidationFeedback> validate_all_parameters(const PrintConfig& config);
    ValidationFeedback get_overall_status() const;

    // UI rendering
    void render_validation_feedback(const std::string& parameter_name);
    void render_validation_summary();
    void render_parameter_tooltip(const std::string& parameter_name);

    // Configuration
    void set_print_config(const PrintConfig& config);
    void set_printer_profile(const PrinterProfile& printer);
    void set_material_profile(const MaterialProfile& material);

    void enable_real_time_validation(bool enable);
    void set_validation_severity(ValidationSeverity min_severity);
    void enable_auto_fix(bool enable);

    // Validation state
    bool has_errors() const;
    bool has_warnings() const;
    int get_error_count() const;
    int get_warning_count() const;
    std::vector<ValidationFeedback> get_active_feedback() const;

    // Auto-correction
    bool apply_auto_fix(const std::string& parameter_name);
    bool apply_all_auto_fixes();

private:
    // Core validation engine
    std::unique_ptr<validation::SettingsValidator> validator_;

    // Current configuration state
    PrintConfig current_config_;
    PrinterProfile current_printer_;
    MaterialProfile current_material_;

    // Validation state
    std::map<std::string, ValidationFeedback> active_feedback_;
    bool real_time_enabled_;
    bool auto_fix_enabled_;
    ValidationSeverity min_severity_;

    // UI state
    bool show_validation_summary_;
    bool show_parameter_tooltips_;
    float last_validation_time_;
    static constexpr float VALIDATION_THROTTLE_MS = 100.0f; // Throttle validation to 100ms

    // Helper methods
    ValidationFeedback convert_to_feedback(const validation::ValidationResult& result);
    ImVec4 get_feedback_color(ValidationFeedbackType type) const;
    std::string get_parameter_display_name(const std::string& parameter_name) const;
    std::string get_parameter_description(const std::string& parameter_name) const;

    // Parameter-specific validation rules
    ValidationFeedback validate_layer_height(double value);
    ValidationFeedback validate_print_speed(double value);
    ValidationFeedback validate_temperature(double value);
    ValidationFeedback validate_infill_density(double value);
    ValidationFeedback validate_nozzle_diameter(double value);
    ValidationFeedback validate_line_width(double value);
    ValidationFeedback validate_retraction_distance(double value);
    ValidationFeedback validate_acceleration(double value);

    // Throttling and performance
    bool should_validate() const;
    void update_validation_timestamp();

    // Inter-parameter dependencies
    void validate_parameter_dependencies(const std::string& changed_parameter);
    std::vector<std::string> get_dependent_parameters(const std::string& parameter_name) const;

    // UI helpers
    void render_feedback_icon(const ValidationFeedback& feedback);
    void render_feedback_popup(const ValidationFeedback& feedback);
    void render_validation_badge(int error_count, int warning_count);
};

/**
 * @brief Settings panel with integrated real-time validation
 */
class ValidatedSettingsPanel {
public:
    ValidatedSettingsPanel();
    ~ValidatedSettingsPanel();

    // Main rendering
    void render();
    void set_config_manager(ConfigManager* manager);

    // Panel configuration
    void set_panel_size(ImVec2 size);
    void enable_collapsible_sections(bool enable);
    void enable_advanced_mode(bool enable);
    void set_validation_position(ValidationPosition position);

    enum class ValidationPosition {
        INLINE,     // Show feedback next to each parameter
        TOOLTIP,    // Show feedback in tooltips
        SUMMARY,    // Show feedback in summary section
        ALL         // Show all feedback types
    };

private:
    std::unique_ptr<RealTimeSettingsValidator> validator_;
    ConfigManager* config_manager_;

    // UI configuration
    ImVec2 panel_size_;
    bool collapsible_sections_;
    bool advanced_mode_;
    ValidationPosition validation_position_;

    // Rendering state
    bool show_quality_section_;
    bool show_strength_section_;
    bool show_speed_section_;
    bool show_support_section_;
    bool show_advanced_section_;

    // Section rendering methods
    void render_quality_settings();
    void render_strength_settings();
    void render_speed_settings();
    void render_support_settings();
    void render_advanced_settings();
    void render_validation_section();

    // Parameter rendering helpers
    void render_validated_float(const std::string& label, const std::string& param_name,
                                float* value, float min, float max, const char* format = "%.3f");
    void render_validated_int(const std::string& label, const std::string& param_name,
                             int* value, int min, int max);
    void render_validated_bool(const std::string& label, const std::string& param_name,
                              bool* value);
    void render_validated_combo(const std::string& label, const std::string& param_name,
                               const char* items[], int items_count, int* current_item);

    // UI utilities
    void render_parameter_help(const std::string& param_name);
    void render_section_header(const std::string& title, bool* is_open);
    void render_validation_indicator();
};

/**
 * @brief Utility functions for validation UI
 */
namespace validation_ui {
    // Color constants for validation feedback
    const ImVec4 COLOR_INFO = ImVec4(0.3f, 0.6f, 1.0f, 1.0f);      // Blue
    const ImVec4 COLOR_WARNING = ImVec4(1.0f, 0.8f, 0.2f, 1.0f);   // Yellow
    const ImVec4 COLOR_ERROR = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);    // Red
    const ImVec4 COLOR_SUCCESS = ImVec4(0.3f, 1.0f, 0.3f, 1.0f);  // Green

    // Icon rendering
    void render_validation_icon(ValidationFeedbackType type, ImVec2 size = ImVec2(16, 16));
    void render_status_badge(const std::string& text, ImVec4 color, ImVec2 pos);

    // Tooltip helpers
    void begin_validation_tooltip();
    void end_validation_tooltip();
    void render_tooltip_content(const std::vector<ValidationFeedback>& feedback);

    // Animation and effects
    void render_validation_pulse(ImVec2 center, float radius, ImVec4 color, float alpha);
    void render_parameter_highlight(const std::string& param_name, ImVec4 color);

    // Layout utilities
    ImVec2 get_validation_icon_size();
    float get_validation_feedback_width();
    void align_validation_feedback(ImVec2 widget_pos, ImVec2 widget_size);
}

} // namespace ui
} // namespace config
} // namespace turbo_snail

#endif // REAL_TIME_SETTINGS_VALIDATOR_HPP