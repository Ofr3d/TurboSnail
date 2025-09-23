/**
 * @file real_time_settings_validator.cpp
 * @brief Implementation of real-time settings validation with UI feedback
 */

#include "real_time_settings_validator.hpp"
#include "../validation/settings_validator.hpp"
#include "../../utils/logging.hpp"
#include <chrono>
#include <algorithm>
#include <sstream>

namespace turbo_snail {
namespace config {
namespace ui {

// RealTimeSettingsValidator implementation
RealTimeSettingsValidator::RealTimeSettingsValidator()
    : validator_(std::make_unique<validation::SettingsValidator>()),
      real_time_enabled_(true),
      auto_fix_enabled_(true),
      min_severity_(ValidationSeverity::WARNING),
      show_validation_summary_(true),
      show_parameter_tooltips_(true),
      last_validation_time_(0.0f) {

    validator_->enable_auto_correction(auto_fix_enabled_);
    validator_->set_validation_level(min_severity_);
}

RealTimeSettingsValidator::~RealTimeSettingsValidator() = default;

ValidationFeedback RealTimeSettingsValidator::validate_parameter(const std::string& parameter_name, double value) {
    if (!should_validate()) {
        return ValidationFeedback();
    }

    // Create temporary config with the new value
    PrintConfig temp_config = current_config_;

    // Update the specific parameter
    if (parameter_name == "layer_height") {
        temp_config.layer_height = value;
        return validate_layer_height(value);
    } else if (parameter_name == "print_speed") {
        temp_config.print_speed = value;
        return validate_print_speed(value);
    } else if (parameter_name == "nozzle_temperature") {
        temp_config.nozzle_temperature = value;
        return validate_temperature(value);
    } else if (parameter_name == "infill_density") {
        temp_config.infill_density = value;
        return validate_infill_density(value);
    } else if (parameter_name == "nozzle_diameter") {
        temp_config.nozzle_diameter = value;
        return validate_nozzle_diameter(value);
    } else if (parameter_name == "line_width") {
        temp_config.line_width = value;
        return validate_line_width(value);
    } else if (parameter_name == "retraction_distance") {
        temp_config.retraction_distance = value;
        return validate_retraction_distance(value);
    } else if (parameter_name == "max_acceleration") {
        temp_config.max_acceleration = value;
        return validate_acceleration(value);
    }

    // Generic validation for other parameters
    auto report = validator_->validate_print_config(temp_config);

    // Find the result for this specific parameter
    for (const auto& result : report.results) {
        if (result.parameter_name == parameter_name) {
            auto feedback = convert_to_feedback(result);
            active_feedback_[parameter_name] = feedback;
            update_validation_timestamp();
            return feedback;
        }
    }

    update_validation_timestamp();
    return ValidationFeedback(); // No issues found
}

ValidationFeedback RealTimeSettingsValidator::validate_parameter(const std::string& parameter_name, int value) {
    // Convert to double and use double validation
    return validate_parameter(parameter_name, static_cast<double>(value));
}

ValidationFeedback RealTimeSettingsValidator::validate_parameter(const std::string& parameter_name, bool value) {
    // For boolean parameters, perform basic validation
    ValidationFeedback feedback;
    feedback.parameter_name = parameter_name;
    feedback.type = ValidationFeedbackType::INFO;
    feedback.color = validation_ui::COLOR_INFO;

    if (parameter_name == "enable_support") {
        feedback.message = value ? "Support generation enabled" : "Support generation disabled";
        if (value) {
            feedback.suggestion = "Consider support interface settings for better quality";
            feedback.type = ValidationFeedbackType::WARNING;
            feedback.color = validation_ui::COLOR_WARNING;
        }
    } else if (parameter_name == "enable_cooling") {
        feedback.message = value ? "Part cooling enabled" : "Part cooling disabled";
        if (!value && current_config_.nozzle_temperature > 200.0) {
            feedback.suggestion = "Consider enabling cooling for high-temperature materials";
            feedback.type = ValidationFeedbackType::WARNING;
            feedback.color = validation_ui::COLOR_WARNING;
        }
    }

    active_feedback_[parameter_name] = feedback;
    update_validation_timestamp();
    return feedback;
}

ValidationFeedback RealTimeSettingsValidator::validate_parameter(const std::string& parameter_name, const std::string& value) {
    // For string parameters, perform basic validation
    ValidationFeedback feedback;
    feedback.parameter_name = parameter_name;
    feedback.type = ValidationFeedbackType::INFO;
    feedback.color = validation_ui::COLOR_INFO;
    feedback.message = "Parameter set to: " + value;

    if (parameter_name == "infill_pattern") {
        if (value == "gyroid" || value == "honeycomb") {
            feedback.suggestion = "Complex patterns increase print time significantly";
            feedback.type = ValidationFeedbackType::WARNING;
            feedback.color = validation_ui::COLOR_WARNING;
        }
    } else if (parameter_name == "support_pattern") {
        if (value == "tree") {
            feedback.suggestion = "Tree supports require more calculation time";
            feedback.type = ValidationFeedbackType::INFO;
        }
    }

    active_feedback_[parameter_name] = feedback;
    update_validation_timestamp();
    return feedback;
}

std::vector<ValidationFeedback> RealTimeSettingsValidator::validate_all_parameters(const PrintConfig& config) {
    std::vector<ValidationFeedback> all_feedback;

    auto report = validator_->validate_comprehensive(config, current_printer_, current_material_);

    for (const auto& result : report.results) {
        if (static_cast<int>(result.severity) >= static_cast<int>(min_severity_)) {
            auto feedback = convert_to_feedback(result);
            all_feedback.push_back(feedback);
            active_feedback_[result.parameter_name] = feedback;
        }
    }

    update_validation_timestamp();
    return all_feedback;
}

ValidationFeedback RealTimeSettingsValidator::get_overall_status() const {
    int error_count = 0;
    int warning_count = 0;

    for (const auto& [param, feedback] : active_feedback_) {
        if (feedback.type == ValidationFeedbackType::ERROR) {
            error_count++;
        } else if (feedback.type == ValidationFeedbackType::WARNING) {
            warning_count++;
        }
    }

    ValidationFeedback overall;
    overall.parameter_name = "overall_status";

    if (error_count > 0) {
        overall.type = ValidationFeedbackType::ERROR;
        overall.color = validation_ui::COLOR_ERROR;
        overall.message = "Configuration has " + std::to_string(error_count) + " error(s)";
    } else if (warning_count > 0) {
        overall.type = ValidationFeedbackType::WARNING;
        overall.color = validation_ui::COLOR_WARNING;
        overall.message = "Configuration has " + std::to_string(warning_count) + " warning(s)";
    } else {
        overall.type = ValidationFeedbackType::SUCCESS;
        overall.color = validation_ui::COLOR_SUCCESS;
        overall.message = "Configuration is valid";
    }

    return overall;
}

void RealTimeSettingsValidator::render_validation_feedback(const std::string& parameter_name) {
    auto it = active_feedback_.find(parameter_name);
    if (it != active_feedback_.end()) {
        const auto& feedback = it->second;

        ImGui::SameLine();
        render_feedback_icon(feedback);

        if (ImGui::IsItemHovered()) {
            render_feedback_popup(feedback);
        }
    }
}

void RealTimeSettingsValidator::render_validation_summary() {
    if (!show_validation_summary_) {
        return;
    }

    int error_count = get_error_count();
    int warning_count = get_warning_count();

    if (error_count > 0 || warning_count > 0) {
        ImGui::Separator();
        ImGui::TextUnformatted("Validation Summary:");

        if (error_count > 0) {
            ImGui::SameLine();
            ImGui::TextColored(validation_ui::COLOR_ERROR, "%d Error(s)", error_count);
        }

        if (warning_count > 0) {
            ImGui::SameLine();
            ImGui::TextColored(validation_ui::COLOR_WARNING, "%d Warning(s)", warning_count);
        }

        if (auto_fix_enabled_ && (error_count > 0 || warning_count > 0)) {
            ImGui::SameLine();
            if (ImGui::Button("Auto-Fix All")) {
                apply_all_auto_fixes();
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Automatically apply suggested fixes where possible");
            }
        }
    }
}

void RealTimeSettingsValidator::render_parameter_tooltip(const std::string& parameter_name) {
    if (!show_parameter_tooltips_) {
        return;
    }

    auto it = active_feedback_.find(parameter_name);
    if (it != active_feedback_.end()) {
        const auto& feedback = it->second;

        if (feedback.type != ValidationFeedbackType::NONE && feedback.type != ValidationFeedbackType::SUCCESS) {
            if (ImGui::IsItemHovered()) {
                validation_ui::begin_validation_tooltip();
                ImGui::TextColored(feedback.color, "%s", feedback.message.c_str());
                if (!feedback.suggestion.empty()) {
                    ImGui::TextUnformatted("Suggestion:");
                    ImGui::TextWrapped("%s", feedback.suggestion.c_str());
                }
                validation_ui::end_validation_tooltip();
            }
        }
    }
}

void RealTimeSettingsValidator::set_print_config(const PrintConfig& config) {
    current_config_ = config;
    // Re-validate all parameters when config changes
    validate_all_parameters(config);
}

void RealTimeSettingsValidator::set_printer_profile(const PrinterProfile& printer) {
    current_printer_ = printer;
}

void RealTimeSettingsValidator::set_material_profile(const MaterialProfile& material) {
    current_material_ = material;
}

void RealTimeSettingsValidator::enable_real_time_validation(bool enable) {
    real_time_enabled_ = enable;
}

void RealTimeSettingsValidator::set_validation_severity(ValidationSeverity min_severity) {
    min_severity_ = min_severity;
    validator_->set_validation_level(min_severity);
}

void RealTimeSettingsValidator::enable_auto_fix(bool enable) {
    auto_fix_enabled_ = enable;
    validator_->enable_auto_correction(enable);
}

bool RealTimeSettingsValidator::has_errors() const {
    return get_error_count() > 0;
}

bool RealTimeSettingsValidator::has_warnings() const {
    return get_warning_count() > 0;
}

int RealTimeSettingsValidator::get_error_count() const {
    return std::count_if(active_feedback_.begin(), active_feedback_.end(),
                         [](const auto& pair) { return pair.second.type == ValidationFeedbackType::ERROR; });
}

int RealTimeSettingsValidator::get_warning_count() const {
    return std::count_if(active_feedback_.begin(), active_feedback_.end(),
                         [](const auto& pair) { return pair.second.type == ValidationFeedbackType::WARNING; });
}

std::vector<ValidationFeedback> RealTimeSettingsValidator::get_active_feedback() const {
    std::vector<ValidationFeedback> feedback;
    for (const auto& [param, fb] : active_feedback_) {
        if (fb.type != ValidationFeedbackType::NONE) {
            feedback.push_back(fb);
        }
    }
    return feedback;
}

bool RealTimeSettingsValidator::apply_auto_fix(const std::string& parameter_name) {
    auto it = active_feedback_.find(parameter_name);
    if (it != active_feedback_.end() && it->second.is_fixable && it->second.fix_action) {
        it->second.fix_action();
        // Re-validate after fixing
        validate_all_parameters(current_config_);
        return true;
    }
    return false;
}

bool RealTimeSettingsValidator::apply_all_auto_fixes() {
    bool any_fixes_applied = false;
    std::vector<std::string> params_to_fix;

    // Collect all fixable parameters
    for (const auto& [param, feedback] : active_feedback_) {
        if (feedback.is_fixable && feedback.fix_action) {
            params_to_fix.push_back(param);
        }
    }

    // Apply fixes
    for (const auto& param : params_to_fix) {
        if (apply_auto_fix(param)) {
            any_fixes_applied = true;
        }
    }

    return any_fixes_applied;
}

// Private helper methods
ValidationFeedback RealTimeSettingsValidator::convert_to_feedback(const validation::ValidationResult& result) {
    ValidationFeedback feedback;
    feedback.parameter_name = result.parameter_name;
    feedback.message = result.message;
    feedback.suggestion = result.suggestion;
    feedback.is_fixable = result.is_fixable;

    switch (result.severity) {
        case ValidationSeverity::CRITICAL:
        case ValidationSeverity::ERROR:
            feedback.type = ValidationFeedbackType::ERROR;
            feedback.color = validation_ui::COLOR_ERROR;
            break;
        case ValidationSeverity::WARNING:
            feedback.type = ValidationFeedbackType::WARNING;
            feedback.color = validation_ui::COLOR_WARNING;
            break;
        case ValidationSeverity::INFO:
            feedback.type = ValidationFeedbackType::INFO;
            feedback.color = validation_ui::COLOR_INFO;
            break;
    }

    return feedback;
}

ImVec4 RealTimeSettingsValidator::get_feedback_color(ValidationFeedbackType type) const {
    switch (type) {
        case ValidationFeedbackType::ERROR:    return validation_ui::COLOR_ERROR;
        case ValidationFeedbackType::WARNING:  return validation_ui::COLOR_WARNING;
        case ValidationFeedbackType::INFO:     return validation_ui::COLOR_INFO;
        case ValidationFeedbackType::SUCCESS:  return validation_ui::COLOR_SUCCESS;
        default: return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

// Parameter-specific validation methods
ValidationFeedback RealTimeSettingsValidator::validate_layer_height(double value) {
    ValidationFeedback feedback;
    feedback.parameter_name = "layer_height";
    feedback.actual_value = value;

    // Basic range check
    if (value <= 0.0 || value > 1.0) {
        feedback.type = ValidationFeedbackType::ERROR;
        feedback.color = validation_ui::COLOR_ERROR;
        feedback.message = "Layer height must be between 0.01mm and 1.0mm";
        feedback.suggestion = "Set layer height between 0.1mm and 0.4mm for best results";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.layer_height = 0.2; };
        return feedback;
    }

    // Nozzle diameter ratio check
    if (current_config_.nozzle_diameter > 0.0) {
        double ratio = value / current_config_.nozzle_diameter;
        if (ratio > 0.75) {
            feedback.type = ValidationFeedbackType::WARNING;
            feedback.color = validation_ui::COLOR_WARNING;
            feedback.message = "Layer height is large for nozzle diameter";
            feedback.suggestion = "Consider reducing layer height or using larger nozzle";
            feedback.is_fixable = true;
            feedback.fix_action = [this]() { current_config_.layer_height = current_config_.nozzle_diameter * 0.5; };
            return feedback;
        }
    }

    // Quality recommendations
    if (value <= 0.1) {
        feedback.type = ValidationFeedbackType::INFO;
        feedback.color = validation_ui::COLOR_INFO;
        feedback.message = "Ultra-fine detail - long print time expected";
        feedback.suggestion = "Consider 0.15-0.2mm for better speed/quality balance";
    } else if (value >= 0.3) {
        feedback.type = ValidationFeedbackType::INFO;
        feedback.color = validation_ui::COLOR_INFO;
        feedback.message = "Fast printing - reduced detail resolution";
        feedback.suggestion = "Consider 0.2mm for better surface quality";
    } else {
        feedback.type = ValidationFeedbackType::SUCCESS;
        feedback.color = validation_ui::COLOR_SUCCESS;
        feedback.message = "Good layer height for quality and speed";
    }

    return feedback;
}

ValidationFeedback RealTimeSettingsValidator::validate_print_speed(double value) {
    ValidationFeedback feedback;
    feedback.parameter_name = "print_speed";
    feedback.actual_value = value;

    if (value <= 0.0 || value > 300.0) {
        feedback.type = ValidationFeedbackType::ERROR;
        feedback.color = validation_ui::COLOR_ERROR;
        feedback.message = "Print speed outside safe range";
        feedback.suggestion = "Set speed between 10mm/s and 150mm/s";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.print_speed = 50.0; };
        return feedback;
    }

    // Speed quality recommendations
    if (value < 20.0) {
        feedback.type = ValidationFeedbackType::INFO;
        feedback.color = validation_ui::COLOR_INFO;
        feedback.message = "Very slow printing - excellent quality but time-consuming";
        feedback.suggestion = "Consider 30-50mm/s for better efficiency";
    } else if (value > 100.0) {
        feedback.type = ValidationFeedbackType::WARNING;
        feedback.color = validation_ui::COLOR_WARNING;
        feedback.message = "High speed may reduce quality";
        feedback.suggestion = "Consider reducing to 50-80mm/s for better results";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.print_speed = 60.0; };
    } else {
        feedback.type = ValidationFeedbackType::SUCCESS;
        feedback.color = validation_ui::COLOR_SUCCESS;
        feedback.message = "Good print speed for quality and efficiency";
    }

    return feedback;
}

ValidationFeedback RealTimeSettingsValidator::validate_temperature(double value) {
    ValidationFeedback feedback;
    feedback.parameter_name = "nozzle_temperature";
    feedback.actual_value = value;

    if (value < 150.0 || value > 350.0) {
        feedback.type = ValidationFeedbackType::ERROR;
        feedback.color = validation_ui::COLOR_ERROR;
        feedback.message = "Temperature outside safe range";
        feedback.suggestion = "Set temperature between 180°C and 250°C";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.nozzle_temperature = 200.0; };
        return feedback;
    }

    // Material-specific recommendations
    if (value < 180.0) {
        feedback.type = ValidationFeedbackType::WARNING;
        feedback.color = validation_ui::COLOR_WARNING;
        feedback.message = "Low temperature may cause under-extrusion";
        feedback.suggestion = "Increase temperature for better flow";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.nozzle_temperature = 200.0; };
    } else if (value > 250.0) {
        feedback.type = ValidationFeedbackType::WARNING;
        feedback.color = validation_ui::COLOR_WARNING;
        feedback.message = "High temperature may cause stringing";
        feedback.suggestion = "Reduce temperature or enable cooling";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.nozzle_temperature = 220.0; };
    } else {
        feedback.type = ValidationFeedbackType::SUCCESS;
        feedback.color = validation_ui::COLOR_SUCCESS;
        feedback.message = "Good temperature range for most materials";
    }

    return feedback;
}

ValidationFeedback RealTimeSettingsValidator::validate_infill_density(double value) {
    ValidationFeedback feedback;
    feedback.parameter_name = "infill_density";
    feedback.actual_value = value;

    if (value < 0.0 || value > 1.0) {
        feedback.type = ValidationFeedbackType::ERROR;
        feedback.color = validation_ui::COLOR_ERROR;
        feedback.message = "Infill density must be between 0% and 100%";
        feedback.suggestion = "Set density between 0.1 (10%) and 0.4 (40%)";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.infill_density = 0.2; };
        return feedback;
    }

    // Strength recommendations
    if (value < 0.1) {
        feedback.type = ValidationFeedbackType::WARNING;
        feedback.color = validation_ui::COLOR_WARNING;
        feedback.message = "Very low infill - parts may be fragile";
        feedback.suggestion = "Use at least 15% infill for structural parts";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.infill_density = 0.15; };
    } else if (value > 0.6) {
        feedback.type = ValidationFeedbackType::INFO;
        feedback.color = validation_ui::COLOR_INFO;
        feedback.message = "High infill density - long print time";
        feedback.suggestion = "Consider 40% infill for most applications";
    } else {
        feedback.type = ValidationFeedbackType::SUCCESS;
        feedback.color = validation_ui::COLOR_SUCCESS;
        feedback.message = "Good infill density for strength and efficiency";
    }

    return feedback;
}

ValidationFeedback RealTimeSettingsValidator::validate_nozzle_diameter(double value) {
    ValidationFeedback feedback;
    feedback.parameter_name = "nozzle_diameter";
    feedback.actual_value = value;

    if (value <= 0.0 || value > 2.0) {
        feedback.type = ValidationFeedbackType::ERROR;
        feedback.color = validation_ui::COLOR_ERROR;
        feedback.message = "Nozzle diameter outside reasonable range";
        feedback.suggestion = "Use 0.4mm nozzle for standard printing";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.nozzle_diameter = 0.4; };
        return feedback;
    }

    feedback.type = ValidationFeedbackType::SUCCESS;
    feedback.color = validation_ui::COLOR_SUCCESS;
    feedback.message = "Valid nozzle diameter";
    return feedback;
}

ValidationFeedback RealTimeSettingsValidator::validate_line_width(double value) {
    ValidationFeedback feedback;
    feedback.parameter_name = "line_width";
    feedback.actual_value = value;

    if (value <= 0.0 || value > 2.0) {
        feedback.type = ValidationFeedbackType::ERROR;
        feedback.color = validation_ui::COLOR_ERROR;
        feedback.message = "Line width outside reasonable range";
        feedback.suggestion = "Set line width close to nozzle diameter";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.line_width = current_config_.nozzle_diameter; };
        return feedback;
    }

    // Nozzle diameter ratio check
    if (current_config_.nozzle_diameter > 0.0) {
        double ratio = value / current_config_.nozzle_diameter;
        if (ratio < 0.8 || ratio > 1.5) {
            feedback.type = ValidationFeedbackType::WARNING;
            feedback.color = validation_ui::COLOR_WARNING;
            feedback.message = "Line width very different from nozzle diameter";
            feedback.suggestion = "Set line width close to nozzle diameter (100-120%)";
            feedback.is_fixable = true;
            feedback.fix_action = [this]() { current_config_.line_width = current_config_.nozzle_diameter * 1.2; };
            return feedback;
        }
    }

    feedback.type = ValidationFeedbackType::SUCCESS;
    feedback.color = validation_ui::COLOR_SUCCESS;
    feedback.message = "Good line width setting";
    return feedback;
}

ValidationFeedback RealTimeSettingsValidator::validate_retraction_distance(double value) {
    ValidationFeedback feedback;
    feedback.parameter_name = "retraction_distance";
    feedback.actual_value = value;

    if (value < 0.0 || value > 10.0) {
        feedback.type = ValidationFeedbackType::ERROR;
        feedback.color = validation_ui::COLOR_ERROR;
        feedback.message = "Retraction distance outside safe range";
        feedback.suggestion = "Set retraction between 0.5mm and 6.0mm";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.retraction_distance = 1.0; };
        return feedback;
    }

    if (value == 0.0) {
        feedback.type = ValidationFeedbackType::WARNING;
        feedback.color = validation_ui::COLOR_WARNING;
        feedback.message = "No retraction - may cause stringing";
        feedback.suggestion = "Enable retraction for better quality";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.retraction_distance = 1.0; };
    } else if (value > 5.0) {
        feedback.type = ValidationFeedbackType::INFO;
        feedback.color = validation_ui::COLOR_INFO;
        feedback.message = "High retraction distance - may cause clogging";
        feedback.suggestion = "Consider reducing to 1-3mm for reliability";
    } else {
        feedback.type = ValidationFeedbackType::SUCCESS;
        feedback.color = validation_ui::COLOR_SUCCESS;
        feedback.message = "Good retraction distance";
    }

    return feedback;
}

ValidationFeedback RealTimeSettingsValidator::validate_acceleration(double value) {
    ValidationFeedback feedback;
    feedback.parameter_name = "max_acceleration";
    feedback.actual_value = value;

    if (value <= 0.0 || value > 10000.0) {
        feedback.type = ValidationFeedbackType::ERROR;
        feedback.color = validation_ui::COLOR_ERROR;
        feedback.message = "Acceleration outside safe range";
        feedback.suggestion = "Set acceleration between 500mm/s² and 3000mm/s²";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.max_acceleration = 1000.0; };
        return feedback;
    }

    if (value > 5000.0) {
        feedback.type = ValidationFeedbackType::WARNING;
        feedback.color = validation_ui::COLOR_WARNING;
        feedback.message = "Very high acceleration - may cause vibration";
        feedback.suggestion = "Consider 1000-3000mm/s² for better quality";
        feedback.is_fixable = true;
        feedback.fix_action = [this]() { current_config_.max_acceleration = 2000.0; };
    } else if (value < 500.0) {
        feedback.type = ValidationFeedbackType::INFO;
        feedback.color = validation_ui::COLOR_INFO;
        feedback.message = "Low acceleration - slower but smoother printing";
    } else {
        feedback.type = ValidationFeedbackType::SUCCESS;
        feedback.color = validation_ui::COLOR_SUCCESS;
        feedback.message = "Good acceleration setting";
    }

    return feedback;
}

bool RealTimeSettingsValidator::should_validate() const {
    if (!real_time_enabled_) {
        return false;
    }

    auto now = std::chrono::high_resolution_clock::now();
    auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    return (now_ms - last_validation_time_) > VALIDATION_THROTTLE_MS;
}

void RealTimeSettingsValidator::update_validation_timestamp() {
    auto now = std::chrono::high_resolution_clock::now();
    last_validation_time_ = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
}

void RealTimeSettingsValidator::render_feedback_icon(const ValidationFeedback& feedback) {
    validation_ui::render_validation_icon(feedback.type);
}

void RealTimeSettingsValidator::render_feedback_popup(const ValidationFeedback& feedback) {
    validation_ui::begin_validation_tooltip();
    ImGui::TextColored(feedback.color, "%s", feedback.message.c_str());
    if (!feedback.suggestion.empty()) {
        ImGui::TextUnformatted("Suggestion:");
        ImGui::TextWrapped("%s", feedback.suggestion.c_str());
    }
    validation_ui::end_validation_tooltip();
}

// UI utility implementations
namespace validation_ui {

void render_validation_icon(ValidationFeedbackType type, ImVec2 size) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    switch (type) {
        case ValidationFeedbackType::ERROR:
            // Red X icon
            draw_list->AddLine(ImVec2(pos.x, pos.y), ImVec2(pos.x + size.x, pos.y + size.y), COLOR_ERROR, 2.0f);
            draw_list->AddLine(ImVec2(pos.x + size.x, pos.y), ImVec2(pos.x, pos.y + size.y), COLOR_ERROR, 2.0f);
            break;
        case ValidationFeedbackType::WARNING:
            // Yellow triangle with exclamation
            draw_list->AddTriangleFilled(
                ImVec2(pos.x + size.x / 2, pos.y),
                ImVec2(pos.x, pos.y + size.y),
                ImVec2(pos.x + size.x, pos.y + size.y),
                COLOR_WARNING
            );
            draw_list->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.8f,
                             ImVec2(pos.x + size.x / 2 - 2, pos.y + size.y / 4),
                             IM_COL32(0, 0, 0, 255), "!");
            break;
        case ValidationFeedbackType::INFO:
            // Blue circle with i
            draw_list->AddCircleFilled(ImVec2(pos.x + size.x / 2, pos.y + size.y / 2), size.x / 2, COLOR_INFO);
            draw_list->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.8f,
                             ImVec2(pos.x + size.x / 2 - 3, pos.y + size.y / 4),
                             IM_COL32(255, 255, 255, 255), "i");
            break;
        case ValidationFeedbackType::SUCCESS:
            // Green checkmark
            draw_list->AddLine(ImVec2(pos.x, pos.y + size.y / 2), ImVec2(pos.x + size.x / 3, pos.y + size.y), COLOR_SUCCESS, 2.0f);
            draw_list->AddLine(ImVec2(pos.x + size.x / 3, pos.y + size.y), ImVec2(pos.x + size.x, pos.y), COLOR_SUCCESS, 2.0f);
            break;
        default:
            // No icon
            break;
    }

    ImGui::Dummy(size);
}

void render_status_badge(const std::string& text, ImVec4 color, ImVec2 pos) {
    ImDrawList* draw_list = ImGui::GetForegroundDrawList();

    // Calculate text size
    ImVec2 text_size = ImGui::CalcTextSize(text.c_str());
    ImVec2 badge_size = ImVec2(text_size.x + 8.0f, text_size.y + 4.0f);

    // Draw background
    draw_list->AddRectFilled(pos, ImVec2(pos.x + badge_size.x, pos.y + badge_size.y),
                            ImGui::ColorConvertFloat4ToU32(color), 3.0f);

    // Draw text
    draw_list->AddText(ImVec2(pos.x + 4.0f, pos.y + 2.0f), IM_COL32(255, 255, 255, 255), text.c_str());
}

void begin_validation_tooltip() {
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
}

void end_validation_tooltip() {
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

void render_tooltip_content(const std::vector<ValidationFeedback>& feedback) {
    for (const auto& fb : feedback) {
        ImGui::TextColored(fb.color, "%s", fb.message.c_str());
        if (!fb.suggestion.empty()) {
            ImGui::TextUnformatted("Suggestion:");
            ImGui::TextWrapped("%s", fb.suggestion.c_str());
            ImGui::Spacing();
        }
    }
}

void render_validation_pulse(ImVec2 center, float radius, ImVec4 color, float alpha) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImU32 color_u32 = ImGui::ColorConvertFloat4ToU32(color);
    color_u32 = (color_u32 & 0x00FFFFFF) | (static_cast<ImU32>(alpha * 255) << 24);

    draw_list->AddCircle(center, radius, color_u32, 0, 2.0f);
}

void render_parameter_highlight(const std::string& param_name, ImVec4 color) {
    // This would need to be implemented with ImGui's item tracking system
    // For now, it's a placeholder for future enhancement
    (void)param_name;
    (void)color;
}

ImVec2 get_validation_icon_size() {
    return ImVec2(16.0f, 16.0f);
}

float get_validation_feedback_width() {
    return 20.0f; // Width for validation icons and spacing
}

void align_validation_feedback(ImVec2 widget_pos, ImVec2 widget_size) {
    float feedback_width = get_validation_feedback_width();
    ImVec2 feedback_pos = ImVec2(widget_pos.x + widget_size.x + 5.0f, widget_pos.y);
    ImGui::SetCursorScreenPos(feedback_pos);
}

} // namespace validation_ui

} // namespace ui
} // namespace config
} // namespace turbo_snail