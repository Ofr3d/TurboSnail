/**
 * @file complete_tabbed_settings.cpp
 * @brief Implementation of complete tabbed settings interface
 */

#include "complete_tabbed_settings.hpp"
#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <fmt/format.h>

using json = nlohmann::json;

namespace turbo_snail {
namespace gui {
namespace settings {

// ═══════════════════════════════════════════════════════════════════════════
// CompleteTabbedSettings Implementation
// ═══════════════════════════════════════════════════════════════════════════

CompleteTabbedSettings::CompleteTabbedSettings(turbo_snail::config::PrintConfig& config) : config_(config) {
    SettingsStyles::apply_settings_style();
    initialize_schema();
    initialize_presets();
    sync_from_config();
    save_current_state();
}

CompleteTabbedSettings::~CompleteTabbedSettings() {
    // Cleanup if needed
}

void CompleteTabbedSettings::render() {
    // Apply styles
    SettingsStyles::apply_settings_style();

    // Header with controls
    render_header();

    // Search bar
    render_search_bar();

    // Tab bar
    render_tab_bar();

    // Validation summary
    if (show_validation_inline_ && !current_validation_.errors.empty()) {
        render_validation_summary();
    }

    // Active tab content
    for (const auto& tab : tabs_) {
        if (tab.id == active_tab_id_) {
            render_tab(tab);
            break;
        }
    }

    // Preset controls
    render_preset_controls();
}

void CompleteTabbedSettings::set_value(const std::string& key, const SettingValue& value) {
    auto it = current_values_.find(key);
    if (it != current_values_.end()) {
        it->second = value;
        has_unsaved_changes_ = true;
        on_field_changed(key, value);

        if (auto_validate_) {
            update_validation();
        }
    }
}

const SettingValue& CompleteTabbedSettings::get_value(const std::string& key) const {
    static SettingValue default_value = false; // Fallback default
    auto it = current_values_.find(key);
    if (it != current_values_.end()) {
        return it->second;
    }
    return default_value;
}

bool CompleteTabbedSettings::has_value(const std::string& key) const {
    return current_values_.find(key) != current_values_.end();
}

ValidationResult CompleteTabbedSettings::validate_all() {
    ValidationResult result;

    // Validate all fields in all tabs
    for (const auto& tab : tabs_) {
        for (const auto& group : tab.groups) {
            for (const auto& field : group.fields) {
                if (has_value(field.key)) {
                    auto field_result = validate_field(field.key);
                    result.errors.insert(result.errors.end(), field_result.errors.begin(), field_result.errors.end());
                    result.warnings.insert(result.warnings.end(), field_result.warnings.begin(), field_result.warnings.end());
                    result.suggestions.insert(result.suggestions.end(), field_result.suggestions.begin(), field_result.suggestions.end());
                }
            }
        }
    }

    result.is_valid = result.errors.empty();
    current_validation_ = result;

    if (on_validation_changed_) {
        on_validation_changed_(result);
    }

    return result;
}

ValidationResult CompleteTabbedSettings::validate_tab(const std::string& tab_id) {
    ValidationResult result;

    // Find the tab
    auto tab_it = std::find_if(tabs_.begin(), tabs_.end(), [&tab_id](const SettingsTab& tab) {
        return tab.id == tab_id;
    });

    if (tab_it != tabs_.end()) {
        for (const auto& group : tab_it->groups) {
            for (const auto& field : group.fields) {
                if (has_value(field.key)) {
                    auto field_result = validate_field(field.key);
                    result.errors.insert(result.errors.end(), field_result.errors.begin(), field_result.errors.end());
                    result.warnings.insert(result.warnings.end(), field_result.warnings.begin(), field_result.warnings.end());
                    result.suggestions.insert(result.suggestions.end(), field_result.suggestions.begin(), field_result.suggestions.end());
                }
            }
        }
    }

    result.is_valid = result.errors.empty();
    return result;
}

ValidationResult CompleteTabbedSettings::validate_field(const std::string& field_key) {
    ValidationResult result;

    // Find the field
    const SettingField* field = nullptr;
    for (const auto& tab : tabs_) {
        for (const auto& group : tab.groups) {
            auto it = std::find_if(group.fields.begin(), group.fields.end(), [&field_key](const SettingField& f) {
                return f.key == field_key;
            });
            if (it != group.fields.end()) {
                field = &(*it);
                break;
            }
        }
        if (field) break;
    }

    if (!field) {
        result.errors.push_back("Field not found: " + field_key);
        result.is_valid = false;
        return result;
    }

    // Get current value
    const SettingValue& value = get_value(field_key);

    // Custom validator
    if (field->validator) {
        std::string error = field->validator(value);
        if (!error.empty()) {
            result.errors.push_back(error);
        }
    }

    // Range validation
    if (field->type == "range") {
        std::string range_error = validate_range(*field, value);
        if (!range_error.empty()) {
            result.errors.push_back(range_error);
        }
    }

    // Dependency validation
    if (!field->dependency_key.empty()) {
        std::string dependency_error = validate_dependency(*field, value);
        if (!dependency_error.empty()) {
            result.warnings.push_back(dependency_error);
        }
    }

    // Physical constraints validation
    std::string physical_error = validate_physical_constraints(*field, value);
    if (!physical_error.empty()) {
        result.warnings.push_back(physical_error);
    }

    result.is_valid = result.errors.empty();
    return result;
}

void CompleteTabbedSettings::reset_to_defaults() {
    for (const auto& tab : tabs_) {
        for (const auto& group : tab.groups) {
            for (const auto& field : group.fields) {
                if (current_values_.find(field.key) != current_values_.end()) {
                    current_values_[field.key] = field.default_value;
                }
            }
        }
    }
    has_unsaved_changes_ = true;
    update_validation();
    notify_settings_changed();
}

void CompleteTabbedSettings::reset_tab_to_defaults(const std::string& tab_id) {
    auto tab_it = std::find_if(tabs_.begin(), tabs_.end(), [&tab_id](const SettingsTab& tab) {
        return tab.id == tab_id;
    });

    if (tab_it != tabs_.end()) {
        for (const auto& group : tab_it->groups) {
            for (const auto& field : group.fields) {
                if (current_values_.find(field.key) != current_values_.end()) {
                    current_values_[field.key] = field.default_value;
                }
            }
        }
        has_unsaved_changes_ = true;
        update_validation();
        notify_settings_changed();
    }
}

void CompleteTabbedSettings::load_preset(const SettingsPreset& preset) {
    for (const auto& [key, value] : preset.values) {
        if (current_values_.find(key) != current_values_.end()) {
            current_values_[key] = value;
        }
    }
    has_unsaved_changes_ = true;
    update_validation();
    notify_settings_changed();

    if (on_preset_loaded_) {
        on_preset_loaded_(preset);
    }
}

void CompleteTabbedSettings::save_preset(const std::string& name, const std::string& category) {
    SettingsPreset preset = create_preset_from_current(name, category);
    presets_.push_back(preset);
    has_unsaved_changes_ = false;
}

void CompleteTabbedSettings::sync_from_config() {
    // Map PrintConfig to settings values
    current_values_["layer_height"] = config_.layer_height;
    current_values_["first_layer_height"] = config_.first_layer_height;
    current_values_["line_width"] = config_.line_width;
    current_values_["nozzle_diameter"] = config_.nozzle_diameter;
    current_values_["print_speed"] = config_.print_speed;
    current_values_["travel_speed"] = config_.travel_speed;
    current_values_["first_layer_speed"] = config_.first_layer_speed;
    current_values_["outer_perimeter_speed"] = config_.outer_perimeter_speed;
    current_values_["inner_perimeter_speed"] = config_.inner_perimeter_speed;
    current_values_["infill_speed"] = config_.infill_speed;
    current_values_["solid_infill_speed"] = config_.solid_infill_speed;
    current_values_["support_speed"] = config_.support_speed;
    current_values_["bridge_speed"] = config_.bridge_speed;
    current_values_["nozzle_temperature"] = config_.nozzle_temperature;
    current_values_["bed_temperature"] = config_.bed_temperature;
    current_values_["chamber_temperature"] = config_.chamber_temperature;
    current_values_["perimeter_count"] = config_.perimeter_count;
    current_values_["infill_density"] = config_.infill_density;
    current_values_["infill_pattern"] = config_.infill_pattern;
    current_values_["infill_overlap"] = config_.infill_overlap;
    current_values_["enable_support"] = config_.enable_support;
    current_values_["support_overhang_threshold"] = config_.support_overhang_threshold;
    current_values_["support_density"] = config_.support_density;
    current_values_["support_pattern"] = config_.support_pattern;
    current_values_["support_distance"] = config_.support_distance;
    current_values_["enable_support_interface"] = config_.enable_support_interface;
    current_values_["support_interface_layers"] = config_.support_interface_layers;
    current_values_["support_interface_pattern"] = config_.support_interface_pattern;
    current_values_["support_interface_density"] = config_.support_interface_density;
    current_values_["support_xy_distance"] = config_.support_xy_distance;
    current_values_["support_z_distance"] = config_.support_z_distance;
    current_values_["retraction_distance"] = config_.retraction_distance;
    current_values_["retraction_speed"] = config_.retraction_speed;
    current_values_["retraction_lift"] = config_.retraction_lift;
    current_values_["enable_cooling"] = config_.enable_cooling;
    current_values_["fan_speed"] = config_.fan_speed;
    current_values_["max_fan_speed"] = config_.max_fan_speed;
    current_values_["min_fan_speed"] = config_.min_fan_speed;
    current_values_["cooling_start_layer"] = config_.cooling_start_layer;
    current_values_["min_layer_time"] = config_.min_layer_time;
    current_values_["bed_adhesion_type"] = std::to_string(static_cast<int>(config_.bed_adhesion_type));
    current_values_["skirt_line_count"] = config_.skirt_line_count;
    current_values_["skirt_distance"] = config_.skirt_distance;
    current_values_["brim_width"] = config_.brim_width;
    current_values_["enable_ai_optimization"] = config_.enable_ai_optimization;
    current_values_["selected_printer_profile"] = config_.selected_printer_profile;
    current_values_["selected_material_profile"] = config_.selected_material_profile;
    current_values_["selected_material_type"] = config_.selected_material_type;
}

void CompleteTabbedSettings::sync_to_config() {
    // Map settings values back to PrintConfig
    if (auto val = std::get_if<double>(&current_values_["layer_height"])) config_.layer_height = *val;
    if (auto val = std::get_if<double>(&current_values_["first_layer_height"])) config_.first_layer_height = *val;
    if (auto val = std::get_if<double>(&current_values_["line_width"])) config_.line_width = *val;
    if (auto val = std::get_if<double>(&current_values_["nozzle_diameter"])) config_.nozzle_diameter = *val;
    if (auto val = std::get_if<double>(&current_values_["print_speed"])) config_.print_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["travel_speed"])) config_.travel_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["first_layer_speed"])) config_.first_layer_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["outer_perimeter_speed"])) config_.outer_perimeter_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["inner_perimeter_speed"])) config_.inner_perimeter_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["infill_speed"])) config_.infill_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["solid_infill_speed"])) config_.solid_infill_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["support_speed"])) config_.support_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["bridge_speed"])) config_.bridge_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["nozzle_temperature"])) config_.nozzle_temperature = *val;
    if (auto val = std::get_if<double>(&current_values_["bed_temperature"])) config_.bed_temperature = *val;
    if (auto val = std::get_if<double>(&current_values_["chamber_temperature"])) config_.chamber_temperature = *val;
    if (auto val = std::get_if<int>(&current_values_["perimeter_count"])) config_.perimeter_count = *val;
    if (auto val = std::get_if<double>(&current_values_["infill_density"])) config_.infill_density = *val;
    if (auto val = std::get_if<std::string>(&current_values_["infill_pattern"])) config_.infill_pattern = *val;
    if (auto val = std::get_if<double>(&current_values_["infill_overlap"])) config_.infill_overlap = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_support"])) config_.enable_support = *val;
    if (auto val = std::get_if<double>(&current_values_["support_overhang_threshold"])) config_.support_overhang_threshold = *val;
    if (auto val = std::get_if<double>(&current_values_["support_density"])) config_.support_density = *val;
    if (auto val = std::get_if<std::string>(&current_values_["support_pattern"])) config_.support_pattern = *val;
    if (auto val = std::get_if<double>(&current_values_["support_distance"])) config_.support_distance = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_support_interface"])) config_.enable_support_interface = *val;
    if (auto val = std::get_if<int>(&current_values_["support_interface_layers"])) config_.support_interface_layers = *val;
    if (auto val = std::get_if<std::string>(&current_values_["support_interface_pattern"])) config_.support_interface_pattern = *val;
    if (auto val = std::get_if<double>(&current_values_["support_interface_density"])) config_.support_interface_density = *val;
    if (auto val = std::get_if<double>(&current_values_["support_xy_distance"])) config_.support_xy_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["support_z_distance"])) config_.support_z_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["retraction_distance"])) config_.retraction_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["retraction_speed"])) config_.retraction_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["retraction_lift"])) config_.retraction_lift = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_cooling"])) config_.enable_cooling = *val;
    if (auto val = std::get_if<double>(&current_values_["fan_speed"])) config_.fan_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["max_fan_speed"])) config_.max_fan_speed = *val;
    if (auto val = std::get_if<double>(&current_values_["min_fan_speed"])) config_.min_fan_speed = *val;
    if (auto val = std::get_if<int>(&current_values_["cooling_start_layer"])) config_.cooling_start_layer = *val;
    if (auto val = std::get_if<double>(&current_values_["min_layer_time"])) config_.min_layer_time = *val;
    if (auto val = std::get_if<std::string>(&current_values_["bed_adhesion_type"])) {
        config_.bed_adhesion_type = static_cast<turbo_snail::config::PrintConfig::AdhesionType>(std::stoi(*val));
    }
    if (auto val = std::get_if<int>(&current_values_["skirt_line_count"])) config_.skirt_line_count = *val;
    if (auto val = std::get_if<double>(&current_values_["skirt_distance"])) config_.skirt_distance = *val;
    if (auto val = std::get_if<double>(&current_values_["brim_width"])) config_.brim_width = *val;
    if (auto val = std::get_if<bool>(&current_values_["enable_ai_optimization"])) config_.enable_ai_optimization = *val;
    if (auto val = std::get_if<std::string>(&current_values_["selected_printer_profile"])) config_.selected_printer_profile = *val;
    if (auto val = std::get_if<std::string>(&current_values_["selected_material_profile"])) config_.selected_material_profile = *val;
    if (auto val = std::get_if<std::string>(&current_values_["selected_material_type"])) config_.selected_material_type = *val;
}

void CompleteTabbedSettings::render_header() {
    ImGui::BeginGroup();

    // Title
    ImGui::Text("⚙️ Print Settings");
    ImGui::SameLine();

    // Expert mode toggle
    ImVec4 expert_color = expert_mode_ ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) : ImVec4(0.8f, 0.8f, 0.2f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, expert_color);
    if (ImGui::Button(expert_mode_ ? "🧠 Expert Mode" : "👤 Simple Mode")) {
        toggle_expert_mode();
    }
    ImGui::PopStyleColor();

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(expert_mode_ ? "Switch to Simple Mode" : "Switch to Expert Mode for advanced options");
    }

    ImGui::SameLine();

    // Unsaved changes indicator
    if (has_unsaved_changes_) {
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "● Unsaved changes");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("You have unsaved changes");
        }
    }

    // Reset button
    ImGui::SameLine();
    if (ImGui::Button("🔄 Reset All")) {
        if (ImGui::IsPopupOpen("ConfirmReset")) {
            ImGui::CloseCurrentPopup();
        } else {
            ImGui::OpenPopup("ConfirmReset");
        }
    }

    if (ImGui::BeginPopup("ConfirmReset")) {
        ImGui::Text("Are you sure you want to reset all settings to defaults?");
        ImGui::Separator();
        if (ImGui::Button("Yes, reset all")) {
            reset_to_defaults();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::EndGroup();
    ImGui::Spacing();
}

void CompleteTabbedSettings::render_tab_bar() {
    if (ImGui::BeginTabBar("SettingsTabs")) {
        for (const auto& tab : tabs_) {
            ImVec4 tab_color = SettingsStyles::get_tab_color(tab.id == active_tab_id_);
            ImGui::PushStyleColor(ImGuiCol_Text, tab_color);

            if (ImGui::BeginTabItem(tab.title.c_str())) {
                active_tab_id_ = tab.id;
                ImGui::EndTabItem();
            }

            ImGui::PopStyleColor();
        }
        ImGui::EndTabBar();
    }
}

void CompleteTabbedSettings::render_tab(const SettingsTab& tab) {
    ImGui::BeginChild("TabContent", ImVec2(0, 0), false);

    for (const auto& group : tab.groups) {
        if (is_field_visible({group.fields[0]})) { // Check if any field in group is visible
            render_group(group);
        }
    }

    ImGui::EndChild();
}

void CompleteTabbedSettings::render_group(const SettingGroup& group) {
    // Group header with collapse functionality
    ImVec4 header_color = ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, header_color);

    if (ImGui::CollapsingHeader(group.title.c_str(), group.is_collapsed ? 0 : ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PopStyleColor();

        // Group description
        if (!group.icon.empty()) {
            ImGui::SameLine();
            ImGui::Text("%s", group.icon.c_str());
        }

        // Render fields in this group
        for (const auto& field : group.fields) {
            if (is_field_visible(field)) {
                render_field(field);
            }
        }
    } else {
        ImGui::PopStyleColor();
    }
}

void CompleteTabbedSettings::render_field(const SettingField& field) {
    ImGui::PushID(field.key.c_str());

    // Field container
    if (!is_field_enabled(field)) {
        ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
    }

    // Expert mode highlighting
    if (field.is_expert && !expert_mode_) {
        ImGui::PushStyleColor(ImGuiCol_Text, SettingsStyles::get_expert_field_color(true, false));
    }

    // Field label
    render_field_label(field);

    // Field value and controls
    ImGui::SameLine();
    render_field_controls(field);

    // Field description
    if (show_descriptions_ && !field.description.empty()) {
        render_field_description(field);
    }

    // Validation feedback
    if (show_validation_inline_) {
        render_field_validation(field);
    }

    // Real-time preview
    if (real_time_preview_enabled_ && field.has_preview) {
        render_field_preview(field);
    }

    // Cleanup
    if (field.is_expert && !expert_mode_) {
        ImGui::PopStyleColor();
    }

    if (!is_field_enabled(field)) {
        ImGui::PopStyleVar();
        ImGui::PopItemFlag();
    }

    ImGui::PopID();
}

void CompleteTabbedSettings::render_field_label(const SettingField& field) {
    // Label width
    float label_width = 200.0f;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.0f);
    ImGui::SetNextItemWidth(label_width);

    // Expert mode indicator
    std::string label_text = field.title;
    if (field.is_expert) {
        label_text += " 🧠";
    }

    ImGui::Text("%s", label_text.c_str());

    if (ImGui::IsItemHovered() && !field.description.empty()) {
        ImGui::SetTooltip("%s", field.description.c_str());
    }
}

void CompleteTabbedSettings::render_field_controls(const SettingField& field) {
    float control_width = 150.0f;
    ImGui::SetNextItemWidth(control_width);

    const SettingValue& current_value = get_value(field.key);

    if (field.type == "range") {
        render_range_field(field);
    } else if (field.type == "toggle") {
        render_toggle_field(field);
    } else if (field.type == "dropdown") {
        render_dropdown_field(field);
    } else if (field.type == "text") {
        render_text_field(field);
    }
}

void CompleteTabbedSettings::render_range_field(const SettingField& field) {
    auto current_value = std::get_if<double>(&get_value(field.key));
    if (!current_value) return;

    double value = *current_value;
    double min = field.min;
    double max = field.max;
    double step = field.step;

    // Slider
    if (ImGui::SliderScalar(("##" + field.key).c_str(), ImGuiDataType_Double, &value, &min, &max,
                           field.unit.empty() ? "%.3f" : fmt::format("%.3f {}", field.unit).c_str())) {
        set_value(field.key, value);
    }

    // Drag input for precise control
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80.0f);
    if (ImGui::DragScalar(("##drag_" + field.key).c_str(), ImGuiDataType_Double, &value, step, &min, &max,
                         field.unit.empty() ? "%.3f" : fmt::format("%.3f {}", field.unit).c_str())) {
        set_value(field.key, value);
    }
}

void CompleteTabbedSettings::render_toggle_field(const SettingField& field) {
    auto current_value = std::get_if<bool>(&get_value(field.key));
    if (!current_value) return;

    bool value = *current_value;
    if (ImGui::Checkbox(("##" + field.key).c_str(), &value)) {
        set_value(field.key, value);
    }
}

void CompleteTabbedSettings::render_dropdown_field(const SettingField& field) {
    auto current_value = std::get_if<std::string>(&get_value(field.key));
    if (!current_value) return;

    std::string value = *current_value;
    std::string preview = value;

    // Find display text for current value
    auto it = std::find(field.options.begin(), field.options.end(), value);
    if (it != field.options.end()) {
        preview = *it;
    }

    if (ImGui::BeginCombo(("##" + field.key).c_str(), preview.c_str())) {
        for (const auto& option : field.options) {
            bool is_selected = (option == value);
            if (ImGui::Selectable(option.c_str(), is_selected)) {
                set_value(field.key, option);
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
}

void CompleteTabbedSettings::render_text_field(const SettingField& field) {
    auto current_value = std::get_if<std::string>(&get_value(field.key));
    if (!current_value) return;

    std::string value = *current_value;
    char buffer[256];
    strncpy(buffer, value.c_str(), sizeof(buffer));
    buffer[sizeof(buffer) - 1] = '\0';

    if (ImGui::InputText(("##" + field.key).c_str(), buffer, sizeof(buffer))) {
        set_value(field.key, std::string(buffer));
    }
}

void CompleteTabbedSettings::render_field_description(const SettingField& field) {
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s", field.description.c_str());
    }
    ImGui::PopStyleColor();
}

void CompleteTabbedSettings::render_field_validation(const SettingField& field) {
    auto field_result = validate_field(field.key);
    if (!field_result.is_valid) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
        ImGui::Text("⚠️");
        if (ImGui::IsItemHovered()) {
            std::string tooltip = "Validation errors:\n";
            for (const auto& error : field_result.errors) {
                tooltip += "• " + error + "\n";
            }
            ImGui::SetTooltip("%s", tooltip.c_str());
        }
        ImGui::PopStyleColor();
    } else if (!field_result.warnings.empty()) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.2f, 1.0f));
        ImGui::Text("⚡");
        if (ImGui::IsItemHovered()) {
            std::string tooltip = "Validation warnings:\n";
            for (const auto& warning : field_result.warnings) {
                tooltip += "• " + warning + "\n";
            }
            ImGui::SetTooltip("%s", tooltip.c_str());
        }
        ImGui::PopStyleColor();
    }
}

void CompleteTabbedSettings::render_field_preview(const SettingField& field) {
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.8f, 0.4f, 1.0f));
    ImGui::Text("👁️");
    if (ImGui::IsItemHovered()) {
        std::string preview_text = "Preview: " + get_field_display_value(field);
        if (!field.unit.empty()) {
            preview_text += " " + field.unit;
        }
        ImGui::SetTooltip("%s", preview_text.c_str());
    }
    ImGui::PopStyleColor();
}

void CompleteTabbedSettings::render_validation_summary() {
    if (current_validation_.errors.empty()) return;

    ImVec4 error_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, error_color);

    if (ImGui::BeginChild("ValidationSummary", ImVec2(0, 60), true)) {
        ImGui::Text("❌ Validation Errors (%zu)", current_validation_.errors.size());
        ImGui::Text("Please fix the following issues:");
        for (const auto& error : current_validation_.errors) {
            ImGui::BulletText("%s", error.c_str());
        }
    }
    ImGui::EndChild();

    ImGui::PopStyleColor();
}

void CompleteTabbedSettings::render_preset_controls() {
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::BeginGroup();

    // Preset selection
    ImGui::Text("📋 Presets:");
    ImGui::SameLine();

    std::string current_preset = "Custom";
    if (ImGui::BeginCombo("##PresetCombo", current_preset.c_str())) {
        for (const auto& preset : presets_) {
            bool is_selected = (preset.name == current_preset);
            if (ImGui::Selectable(preset.name.c_str(), is_selected)) {
                load_preset(preset);
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    // Save preset button
    ImGui::SameLine();
    if (ImGui::Button("💾 Save Preset")) {
        ImGui::OpenPopup("SavePresetDialog");
    }

    // Save preset dialog
    if (ImGui::BeginPopup("SavePresetDialog")) {
        static char preset_name[256] = "";
        static char preset_desc[512] = "";

        ImGui::Text("Save Current Settings as Preset");
        ImGui::Separator();
        ImGui::InputText("Name", preset_name, sizeof(preset_name));
        ImGui::InputTextMultiline("Description", preset_desc, sizeof(preset_desc));

        if (ImGui::Button("Save")) {
            if (strlen(preset_name) > 0) {
                save_preset(preset_name, "Custom");
                memset(preset_name, 0, sizeof(preset_name));
                memset(preset_desc, 0, sizeof(preset_desc));
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::EndGroup();
}

void CompleteTabbedSettings::render_search_bar() {
    if (ImGui::Button("🔍 Search")) {
        ImGui::OpenPopup("SearchSettings");
    }

    if (ImGui::BeginPopup("SearchSettings")) {
        static char search_buffer[256] = "";
        ImGui::InputText("##SearchBox", search_buffer, sizeof(search_buffer));
        ImGui::SameLine();
        if (ImGui::Button("Clear")) {
            search_buffer[0] = '\0';
            clear_search_filter();
        }

        if (strlen(search_buffer) > 0) {
            set_search_filter(search_buffer);
            ImGui::Text("Results for: %s", search_buffer);
        }

        ImGui::EndPopup();
    }

    ImGui::SameLine();

    if (!search_filter_.empty()) {
        ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "🔍 %s", search_filter_.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("×")) {
            clear_search_filter();
        }
    }
}

bool CompleteTabbedSettings::is_field_visible(const SettingField& field) const {
    // Check search filter
    if (!search_filter_.empty()) {
        return field_matches_search(field);
    }

    // Check expert mode
    if (field.is_expert && !expert_mode_) {
        return false;
    }

    // Check dependencies
    if (!field.dependency_key.empty()) {
        auto dep_it = current_values_.find(field.dependency_key);
        if (dep_it != current_values_.end()) {
            if (field.dependency_check) {
                return field.dependency_check(dep_it->second);
            }
        }
    }

    return true;
}

bool CompleteTabbedSettings::is_field_enabled(const SettingField& field) const {
    // Check dependencies for enabling/disabling
    if (!field.dependency_key.empty()) {
        auto dep_it = current_values_.find(field.dependency_key);
        if (dep_it != current_values_.end()) {
            if (field.dependency_check) {
                return field.dependency_check(dep_it->second);
            }
        }
    }

    return true;
}

std::string CompleteTabbedSettings::get_field_display_value(const SettingField& field) const {
    const SettingValue& value = get_value(field.key);

    if (auto val = std::get_if<double>(&value)) {
        return fmt::format("{:.3f}", *val);
    } else if (auto val = std::get_if<int>(&value)) {
        return fmt::format("{}", *val);
    } else if (auto val = std::get_if<bool>(&value)) {
        return *val ? "Yes" : "No";
    } else if (auto val = std::get_if<std::string>(&value)) {
        return *val;
    }

    return "Unknown";
}

void CompleteTabbedSettings::on_field_changed(const std::string& key, const SettingValue& value) {
    notify_settings_changed();

    // Trigger real-time preview if enabled
    if (real_time_preview_enabled_) {
        // Find the field and trigger preview
        for (const auto& tab : tabs_) {
            for (const auto& group : tab.groups) {
                auto it = std::find_if(group.fields.begin(), group.fields.end(),
                                      [&key](const SettingField& f) { return f.key == key; });
                if (it != group.fields.end()) {
                    trigger_real_time_preview(*it, value);
                    break;
                }
            }
        }
    }
}

void CompleteTabbedSettings::update_validation() {
    current_validation_ = validate_all();
}

void CompleteTabbedSettings::notify_settings_changed() {
    if (on_settings_changed_) {
        on_settings_changed_();
    }
}

void CompleteTabbedSettings::trigger_real_time_preview(const SettingField& field, const SettingValue& value) {
    if (field.on_preview_change) {
        field.on_preview_change(value);
    }
}

void CompleteTabbedSettings::save_current_state() {
    saved_values_ = current_values_;
    has_unsaved_changes_ = false;
}

void CompleteTabbedSettings::restore_last_saved_state() {
    current_values_ = saved_values_;
    has_unsaved_changes_ = false;
    update_validation();
    notify_settings_changed();
}

void CompleteTabbedSettings::initialize_schema() {
    initialize_quality_tab();
    initialize_strength_tab();
    initialize_speed_tab();
    initialize_support_tab();
    initialize_advanced_tab();
    initialize_material_tab();

    // Set default active tab
    if (!tabs_.empty()) {
        active_tab_id_ = tabs_[0].id;
    }
}

void CompleteTabbedSettings::initialize_quality_tab() {
    SettingsTab quality_tab;
    quality_tab.id = "quality";
    quality_tab.title = "Quality";
    quality_tab.icon = "⭐";
    quality_tab.order = 1;

    SettingGroup quality_group;
    quality_group.id = "quality_settings";
    quality_group.title = "Quality Settings";
    quality_group.icon = "🎯";

    // Layer height
    SettingField layer_height;
    layer_height.key = "layer_height";
    layer_height.title = "Layer Height";
    layer_height.description = "Height of each layer. Smaller values give better quality but longer print times.";
    layer_height.type = "range";
    layer_height.min = 0.05;
    layer_height.max = 0.4;
    layer_height.step = 0.01;
    layer_height.unit = "mm";
    layer_height.default_value = 0.2;
    layer_height.has_preview = true;
    quality_group.fields.push_back(layer_height);

    // First layer height
    SettingField first_layer_height;
    first_layer_height.key = "first_layer_height";
    first_layer_height.title = "First Layer Height";
    first_layer_height.description = "Height of the first layer. Thicker layers improve bed adhesion.";
    first_layer_height.type = "range";
    first_layer_height.min = 0.1;
    first_layer_height.max = 0.5;
    first_layer_height.step = 0.01;
    first_layer_height.unit = "mm";
    first_layer_height.default_value = 0.3;
    quality_group.fields.push_back(first_layer_height);

    // Line width
    SettingField line_width;
    line_width.key = "line_width";
    line_width.title = "Line Width";
    line_width.description = "Width of extruded lines. Should be slightly larger than nozzle diameter.";
    line_width.type = "range";
    line_width.min = 0.1;
    line_width.max = 1.0;
    line_width.step = 0.01;
    line_width.unit = "mm";
    line_width.default_value = 0.4;
    quality_group.fields.push_back(line_width);

    // Resolution
    SettingField resolution;
    resolution.key = "resolution";
    resolution.title = "Resolution";
    resolution.description = "Maximum detail resolution. Smaller values capture more detail but increase file size.";
    resolution.type = "range";
    resolution.min = 0.001;
    resolution.max = 0.1;
    resolution.step = 0.001;
    resolution.unit = "mm";
    resolution.default_value = 0.01;
    resolution.is_expert = true;
    quality_group.fields.push_back(resolution);

    // Adaptive layer heights
    SettingField adaptive_layer_heights;
    adaptive_layer_heights.key = "adaptive_layer_heights";
    adaptive_layer_heights.title = "Adaptive Layer Heights";
    adaptive_layer_heights.description = "Automatically adjust layer height based on model geometry for optimal quality.";
    adaptive_layer_heights.type = "toggle";
    adaptive_layer_heights.default_value = false;
    adaptive_layer_heights.is_expert = true;
    quality_group.fields.push_back(adaptive_layer_heights);

    quality_tab.groups.push_back(quality_group);
    tabs_.push_back(quality_tab);
}

void CompleteTabbedSettings::initialize_strength_tab() {
    SettingsTab strength_tab;
    strength_tab.id = "strength";
    strength_tab.title = "Strength";
    strength_tab.icon = "💪";
    strength_tab.order = 2;

    SettingGroup strength_group;
    strength_group.id = "strength_settings";
    strength_group.title = "Strength Settings";
    strength_group.icon = "🛡️";

    // Perimeter count
    SettingField perimeter_count;
    perimeter_count.key = "perimeter_count";
    perimeter_count.title = "Perimeter Count";
    perimeter_count.description = "Number of perimeter walls. More walls increase strength but print time.";
    perimeter_count.type = "range";
    perimeter_count.min = 1;
    perimeter_count.max = 10;
    perimeter_count.step = 1;
    perimeter_count.default_value = 2;
    strength_group.fields.push_back(perimeter_count);

    // Infill density
    SettingField infill_density;
    infill_density.key = "infill_density";
    infill_density.title = "Infill Density";
    infill_density.description = "Density of internal infill structure. Higher values make stronger but heavier parts.";
    infill_density.type = "range";
    infill_density.min = 0.05;
    infill_density.max = 1.0;
    infill_density.step = 0.05;
    infill_density.unit = "%";
    infill_density.default_value = 0.15;
    infill_density.has_preview = true;
    strength_group.fields.push_back(infill_density);

    // Infill pattern
    SettingField infill_pattern;
    infill_pattern.key = "infill_pattern";
    infill_pattern.title = "Infill Pattern";
    infill_pattern.description = "Pattern used for internal infill structure.";
    infill_pattern.type = "dropdown";
    infill_pattern.options = {"grid", "lines", "triangles", "honeycomb", "gyroid", "3d_honeycomb"};
    infill_pattern.default_value = std::string("grid");
    strength_group.fields.push_back(infill_pattern);

    // Infill overlap
    SettingField infill_overlap;
    infill_overlap.key = "infill_overlap";
    infill_overlap.title = "Infill Overlap";
    infill_overlap.description = "How much infill overlaps with perimeters. Too much can cause over-extrusion.";
    infill_overlap.type = "range";
    infill_overlap.min = 0.0;
    infill_overlap.max = 0.5;
    infill_overlap.step = 0.01;
    infill_overlap.unit = "mm";
    infill_overlap.default_value = 0.1;
    infill_overlap.is_expert = true;
    strength_group.fields.push_back(infill_overlap);

    strength_tab.groups.push_back(strength_group);
    tabs_.push_back(strength_tab);
}

void CompleteTabbedSettings::initialize_speed_tab() {
    SettingsTab speed_tab;
    speed_tab.id = "speed";
    speed_tab.title = "Speed";
    speed_tab.icon = "⚡";
    speed_tab.order = 3;

    SettingGroup speed_group;
    speed_group.id = "speed_settings";
    speed_group.title = "Speed Settings";
    speed_group.icon = "🏃";

    // Print speed
    SettingField print_speed;
    print_speed.key = "print_speed";
    print_speed.title = "Print Speed";
    print_speed.description = "Default speed for printing moves. Higher values are faster but may reduce quality.";
    print_speed.type = "range";
    print_speed.min = 10.0;
    print_speed.max = 150.0;
    print_speed.step = 1.0;
    print_speed.unit = "mm/s";
    print_speed.default_value = 50.0;
    print_speed.has_preview = true;
    speed_group.fields.push_back(print_speed);

    // Travel speed
    SettingField travel_speed;
    travel_speed.key = "travel_speed";
    travel_speed.title = "Travel Speed";
    travel_speed.description = "Speed for non-printing moves. Higher values reduce print time.";
    travel_speed.type = "range";
    travel_speed.min = 50.0;
    travel_speed.max = 300.0;
    travel_speed.step = 5.0;
    travel_speed.unit = "mm/s";
    travel_speed.default_value = 150.0;
    speed_group.fields.push_back(travel_speed);

    // First layer speed
    SettingField first_layer_speed;
    first_layer_speed.key = "first_layer_speed";
    first_layer_speed.title = "First Layer Speed";
    first_layer_speed.description = "Speed for the first layer. Slower speeds improve bed adhesion.";
    first_layer_speed.type = "range";
    first_layer_speed.min = 10.0;
    first_layer_speed.max = 50.0;
    first_layer_speed.step = 1.0;
    first_layer_speed.unit = "mm/s";
    first_layer_speed.default_value = 25.0;
    speed_group.fields.push_back(first_layer_speed);

    // Outer perimeter speed
    SettingField outer_perimeter_speed;
    outer_perimeter_speed.key = "outer_perimeter_speed";
    outer_perimeter_speed.title = "Outer Perimeter Speed";
    outer_perimeter_speed.description = "Speed for outer perimeters. Slower speeds improve surface quality.";
    outer_perimeter_speed.type = "range";
    outer_perimeter_speed.min = 10.0;
    outer_perimeter_speed.max = 80.0;
    outer_perimeter_speed.step = 1.0;
    outer_perimeter_speed.unit = "mm/s";
    outer_perimeter_speed.default_value = 30.0;
    outer_perimeter_speed.is_expert = true;
    speed_group.fields.push_back(outer_perimeter_speed);

    speed_tab.groups.push_back(speed_group);
    tabs_.push_back(speed_tab);
}

void CompleteTabbedSettings::initialize_support_tab() {
    SettingsTab support_tab;
    support_tab.id = "support";
    support_tab.title = "Support";
    support_tab.icon = "🏗️";
    support_tab.order = 4;

    SettingGroup support_group;
    support_group.id = "support_settings";
    support_group.title = "Support Settings";
    support_group.icon = "🆘";

    // Enable support
    SettingField enable_support;
    enable_support.key = "enable_support";
    enable_support.title = "Generate Support";
    enable_support.description = "Automatically generate support structures for overhangs.";
    enable_support.type = "toggle";
    enable_support.default_value = true;
    enable_support.has_preview = true;
    support_group.fields.push_back(enable_support);

    // Support overhang threshold
    SettingField support_overhang_threshold;
    support_overhang_threshold.key = "support_overhang_threshold";
    support_overhang_threshold.title = "Support Overhang Threshold";
    support_overhang_threshold.description = "Angle at which supports are generated. Smaller values generate more supports.";
    support_overhang_threshold.type = "range";
    support_overhang_threshold.min = 20.0;
    support_overhang_threshold.max = 70.0;
    support_overhang_threshold.step = 1.0;
    support_overhang_threshold.unit = "°";
    support_overhang_threshold.default_value = 45.0;
    support_overhang_threshold.dependency_key = "enable_support";
    support_overhang_threshold.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_group.fields.push_back(support_overhang_threshold);

    // Support density
    SettingField support_density;
    support_density.key = "support_density";
    support_density.title = "Support Density";
    support_density.description = "Density of support structure. Lower values are easier to remove.";
    support_density.type = "range";
    support_density.min = 0.05;
    support_density.max = 0.5;
    support_density.step = 0.05;
    support_density.unit = "%";
    support_density.default_value = 0.15;
    support_density.dependency_key = "enable_support";
    support_density.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_group.fields.push_back(support_density);

    // Support pattern
    SettingField support_pattern;
    support_pattern.key = "support_pattern";
    support_pattern.title = "Support Pattern";
    support_pattern.description = "Pattern used for support structure.";
    support_pattern.type = "dropdown";
    support_pattern.options = {"grid", "lines", "rectilinear", "honeycomb", "gyroid"};
    support_pattern.default_value = std::string("grid");
    support_pattern.dependency_key = "enable_support";
    support_pattern.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_group.fields.push_back(support_pattern);

    // Support distance
    SettingField support_distance;
    support_distance.key = "support_distance";
    support_distance.title = "Support Distance";
    support_distance.description = "Distance between support and model. Smaller values give better support but are harder to remove.";
    support_distance.type = "range";
    support_distance.min = 0.1;
    support_distance.max = 1.0;
    support_distance.step = 0.05;
    support_distance.unit = "mm";
    support_distance.default_value = 0.2;
    support_distance.dependency_key = "enable_support";
    support_distance.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    support_group.fields.push_back(support_distance);

    support_tab.groups.push_back(support_group);
    tabs_.push_back(support_tab);
}

void CompleteTabbedSettings::initialize_advanced_tab() {
    SettingsTab advanced_tab;
    advanced_tab.id = "advanced";
    advanced_tab.title = "Advanced";
    advanced_tab.icon = "🧪";
    advanced_tab.order = 5;

    SettingGroup advanced_group;
    advanced_group.id = "advanced_settings";
    advanced_group.title = "Advanced Settings";
    advanced_group.icon = "⚙️";

    // AI optimization
    SettingField enable_ai_optimization;
    enable_ai_optimization.key = "enable_ai_optimization";
    enable_ai_optimization.title = "AI Optimization";
    enable_ai_optimization.description = "Use AI to optimize print parameters for best results.";
    enable_ai_optimization.type = "toggle";
    enable_ai_optimization.default_value = false;
    enable_ai_optimization.is_expert = true;
    advanced_group.fields.push_back(enable_ai_optimization);

    // Nozzle diameter
    SettingField nozzle_diameter;
    nozzle_diameter.key = "nozzle_diameter";
    nozzle_diameter.title = "Nozzle Diameter";
    nozzle_diameter.description = "Diameter of the printer nozzle. Affects extrusion calculations.";
    nozzle_diameter.type = "range";
    nozzle_diameter.min = 0.1;
    nozzle_diameter.max = 1.2;
    nozzle_diameter.step = 0.05;
    nozzle_diameter.unit = "mm";
    nozzle_diameter.default_value = 0.4;
    nozzle_diameter.is_expert = true;
    advanced_group.fields.push_back(nozzle_diameter);

    // Retraction settings
    SettingField retraction_distance;
    retraction_distance.key = "retraction_distance";
    retraction_distance.title = "Retraction Distance";
    retraction_distance.description = "Distance to retract filament during travel moves. Reduces oozing.";
    retraction_distance.type = "range";
    retraction_distance.min = 0.0;
    retraction_distance.max = 10.0;
    retraction_distance.step = 0.1;
    retraction_distance.unit = "mm";
    retraction_distance.default_value = 2.0;
    retraction_distance.is_expert = true;
    advanced_group.fields.push_back(retraction_distance);

    // Retraction speed
    SettingField retraction_speed;
    retraction_speed.key = "retraction_speed";
    retraction_speed.title = "Retraction Speed";
    retraction_speed.description = "Speed of filament retraction. Higher values reduce stringing but may cause grinding.";
    retraction_speed.type = "range";
    retraction_speed.min = 10.0;
    retraction_speed.max = 100.0;
    retraction_speed.step = 1.0;
    retraction_speed.unit = "mm/s";
    retraction_speed.default_value = 40.0;
    retraction_speed.is_expert = true;
    advanced_group.fields.push_back(retraction_speed);

    advanced_tab.groups.push_back(advanced_group);
    tabs_.push_back(advanced_tab);
}

void CompleteTabbedSettings::initialize_material_tab() {
    SettingsTab material_tab;
    material_tab.id = "material";
    material_tab.title = "Material";
    material_tab.icon = "🧬";
    material_tab.order = 6;

    SettingGroup material_group;
    material_group.id = "material_settings";
    material_group.title = "Material Settings";
    material_group.icon = "🌡️";

    // Nozzle temperature
    SettingField nozzle_temperature;
    nozzle_temperature.key = "nozzle_temperature";
    nozzle_temperature.title = "Nozzle Temperature";
    nozzle_temperature.description = "Temperature of the hotend. Varies by material type.";
    nozzle_temperature.type = "range";
    nozzle_temperature.min = 150.0;
    nozzle_temperature.max = 300.0;
    nozzle_temperature.step = 1.0;
    nozzle_temperature.unit = "°C";
    nozzle_temperature.default_value = 210.0;
    material_group.fields.push_back(nozzle_temperature);

    // Bed temperature
    SettingField bed_temperature;
    bed_temperature.key = "bed_temperature";
    bed_temperature.title = "Bed Temperature";
    bed_temperature.description = "Temperature of the heated bed. Improves adhesion for many materials.";
    bed_temperature.type = "range";
    bed_temperature.min = 0.0;
    bed_temperature.max = 120.0;
    bed_temperature.step = 1.0;
    bed_temperature.unit = "°C";
    bed_temperature.default_value = 60.0;
    material_group.fields.push_back(bed_temperature);

    // Chamber temperature
    SettingField chamber_temperature;
    chamber_temperature.key = "chamber_temperature";
    chamber_temperature.title = "Chamber Temperature";
    chamber_temperature.description = "Temperature of the enclosed chamber. Helps with high-temperature materials.";
    chamber_temperature.type = "range";
    chamber_temperature.min = 0.0;
    chamber_temperature.max = 80.0;
    chamber_temperature.step = 1.0;
    chamber_temperature.unit = "°C";
    chamber_temperature.default_value = 0.0;
    chamber_temperature.is_expert = true;
    material_group.fields.push_back(chamber_temperature);

    // Cooling settings
    SettingField enable_cooling;
    enable_cooling.key = "enable_cooling";
    enable_cooling.title = "Enable Cooling";
    enable_cooling.description = "Enable part cooling fan. Essential for PLA and other fast-cooling materials.";
    enable_cooling.type = "toggle";
    enable_cooling.default_value = true;
    material_group.fields.push_back(enable_cooling);

    // Fan speed
    SettingField fan_speed;
    fan_speed.key = "fan_speed";
    fan_speed.title = "Fan Speed";
    fan_speed.description = "Speed of the part cooling fan.";
    fan_speed.type = "range";
    fan_speed.min = 0.0;
    fan_speed.max = 100.0;
    fan_speed.step = 1.0;
    fan_speed.unit = "%";
    fan_speed.default_value = 100.0;
    fan_speed.dependency_key = "enable_cooling";
    fan_speed.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    material_group.fields.push_back(fan_speed);

    // Minimum layer time
    SettingField min_layer_time;
    min_layer_time.key = "min_layer_time";
    min_layer_time.title = "Minimum Layer Time";
    min_layer_time.description = "Minimum time to spend on each layer. Ensures proper cooling.";
    min_layer_time.type = "range";
    min_layer_time.min = 1.0;
    min_layer_time.max = 60.0;
    min_layer_time.step = 1.0;
    min_layer_time.unit = "s";
    min_layer_time.default_value = 10.0;
    min_layer_time.dependency_key = "enable_cooling";
    min_layer_time.dependency_check = [](const SettingValue& val) {
        return std::get<bool>(val);
    };
    material_group.fields.push_back(min_layer_time);

    material_tab.groups.push_back(material_group);
    tabs_.push_back(material_tab);
}

void CompleteTabbedSettings::initialize_presets() {
    // Quality presets
    SettingsPreset draft_quality;
    draft_quality.id = "draft";
    draft_quality.name = "Draft Quality";
    draft_quality.description = "Fast printing with lower quality";
    draft_quality.category = "Quality";
    draft_quality.is_built_in = true;
    draft_quality.values = {
        {"layer_height", 0.3},
        {"infill_density", 0.15},
        {"print_speed", 80.0},
        {"perimeter_count", 2}
    };
    presets_.push_back(draft_quality);

    SettingsPreset normal_quality;
    normal_quality.id = "normal";
    normal_quality.name = "Normal Quality";
    normal_quality.description = "Balanced speed and quality";
    normal_quality.category = "Quality";
    normal_quality.is_built_in = true;
    normal_quality.values = {
        {"layer_height", 0.2},
        {"infill_density", 0.2},
        {"print_speed", 50.0},
        {"perimeter_count", 3}
    };
    presets_.push_back(normal_quality);

    SettingsPreset high_quality;
    high_quality.id = "high";
    high_quality.name = "High Quality";
    high_quality.description = "Slow printing with best quality";
    high_quality.category = "Quality";
    high_quality.is_built_in = true;
    high_quality.values = {
        {"layer_height", 0.1},
        {"infill_density", 0.25},
        {"print_speed", 30.0},
        {"perimeter_count", 4}
    };
    presets_.push_back(high_quality);

    // Material presets
    SettingsPreset pla_material;
    pla_material.id = "pla";
    pla_material.name = "PLA Standard";
    pla_material.description = "Standard PLA settings";
    pla_material.category = "Material";
    pla_material.is_built_in = true;
    pla_material.values = {
        {"nozzle_temperature", 210.0},
        {"bed_temperature", 60.0},
        {"fan_speed", 100.0},
        {"enable_cooling", true}
    };
    presets_.push_back(pla_material);

    SettingsPreset abs_material;
    abs_material.id = "abs";
    abs_material.name = "ABS Standard";
    abs_material.description = "Standard ABS settings";
    abs_material.category = "Material";
    abs_material.is_built_in = true;
    abs_material.values = {
        {"nozzle_temperature", 250.0},
        {"bed_temperature", 100.0},
        {"fan_speed", 30.0},
        {"enable_cooling", false}
    };
    presets_.push_back(abs_material);

    // Strength presets
    SettingsPreset strong_part;
    strong_part.id = "strong";
    strong_part.name = "Strong Part";
    strong_part.description = "Maximum strength settings";
    strong_part.category = "Strength";
    strong_part.is_built_in = true;
    strong_part.values = {
        {"infill_density", 0.4},
        {"perimeter_count", 5},
        {"layer_height", 0.15},
        {"print_speed", 30.0}
    };
    presets_.push_back(strong_part);

    // Speed presets
    SettingsPreset fast_print;
    fast_print.id = "fast";
    fast_print.name = "Fast Print";
    fast_print.description = "Maximum speed settings";
    fast_print.category = "Speed";
    fast_print.is_built_in = true;
    fast_print.values = {
        {"layer_height", 0.3},
        {"print_speed", 100.0},
        {"travel_speed", 200.0},
        {"infill_density", 0.1}
    };
    presets_.push_back(fast_print);
}

SettingsPreset CompleteTabbedSettings::create_preset_from_current(const std::string& name, const std::string& category) {
    SettingsPreset preset;
    preset.id = name;
    preset.name = name;
    preset.description = "Custom preset";
    preset.category = category;
    preset.is_built_in = false;
    preset.values = current_values_;
    return preset;
}

void CompleteTabbedSettings::add_preset(const SettingsPreset& preset) {
    // Remove existing preset with same ID
    auto it = std::remove_if(presets_.begin(), presets_.end(),
                           [&preset](const SettingsPreset& p) { return p.id == preset.id; });
    presets_.erase(it, presets_.end());

    presets_.push_back(preset);
}

void CompleteTabbedSettings::remove_preset(const std::string& preset_id) {
    presets_.erase(
        std::remove_if(presets_.begin(), presets_.end(),
                      [&preset_id](const SettingsPreset& p) { return p.id == preset_id; }),
        presets_.end()
    );
}

std::vector<SettingsPreset> CompleteTabbedSettings::get_presets_for_category(const std::string& category) const {
    std::vector<SettingsPreset> result;
    for (const auto& preset : presets_) {
        if (preset.category == category) {
            result.push_back(preset);
        }
    }
    return result;
}

std::string CompleteTabbedSettings::validate_range(const SettingField& field, const SettingValue& value) {
    if (auto val = std::get_if<double>(&value)) {
        if (*val < field.min || *val > field.max) {
            return fmt::format("Value must be between {} and {}", field.min, field.max);
        }
    } else if (auto val = std::get_if<int>(&value)) {
        if (*val < field.min || *val > field.max) {
            return fmt::format("Value must be between {} and {}", static_cast<int>(field.min), static_cast<int>(field.max));
        }
    }
    return "";
}

std::string CompleteTabbedSettings::validate_dependency(const SettingField& field, const SettingValue& value) {
    if (!field.dependency_key.empty()) {
        auto dep_it = current_values_.find(field.dependency_key);
        if (dep_it != current_values_.end()) {
            if (field.dependency_check && !field.dependency_check(dep_it->second)) {
                return "This setting is disabled by its dependencies";
            }
        }
    }
    return "";
}

std::string CompleteTabbedSettings::validate_physical_constraints(const SettingField& field, const SettingValue& value) {
    // Custom physical constraint validations
    if (field.key == "layer_height") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 0.5) {
                return "Layer heights above 0.5mm may cause quality issues";
            }
        }
    } else if (field.key == "print_speed") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 120.0) {
                return "High speeds may cause quality issues on some printers";
            }
        }
    } else if (field.key == "infill_density") {
        if (auto val = std::get_if<double>(&value)) {
            if (*val > 0.8) {
                return "High infill density may cause overheating and long print times";
            }
        }
    }
    return "";
}

bool CompleteTabbedSettings::field_matches_search(const SettingField& field) const {
    std::string search_lower = search_filter_;
    std::transform(search_lower.begin(), search_lower.end(), search_lower.begin(), ::tolower);

    std::string title_lower = field.title;
    std::transform(title_lower.begin(), title_lower.end(), title_lower.begin(), ::tolower);

    std::string desc_lower = field.description;
    std::transform(desc_lower.begin(), desc_lower.end(), desc_lower.begin(), ::tolower);

    return title_lower.find(search_lower) != std::string::npos ||
           desc_lower.find(search_lower) != std::string::npos ||
           field.key.find(search_lower) != std::string::npos;
}

// ═══════════════════════════════════════════════════════════════════════════
// SettingsStyles Implementation
// ═══════════════════════════════════════════════════════════════════════════

bool SettingsStyles::styles_initialized_ = false;

void SettingsStyles::apply_settings_style() {
    if (!styles_initialized_) {
        initialize_styles();
        styles_initialized_ = true;
    }

    ImGuiStyle& style = ImGui::GetStyle();

    // Settings-specific colors
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.0f);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.08f, 0.08f, 0.08f, 1.0f);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.25f, 0.25f, 0.25f, 1.0f);
    style.Colors[ImGuiCol_TabActive] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.2f, 0.2f, 0.2f, 1.0f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
}

void SettingsStyles::apply_tab_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Tab-specific styling
    style.TabRounding = 4.0f;
    style.TabBorderSize = 1.0f;
    style.TabMinWidthForCloseButton = 0.0f;
}

void SettingsStyles::apply_field_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Field-specific styling
    style.FramePadding = ImVec2(8.0f, 4.0f);
    style.FrameRounding = 4.0f;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(8.0f, 4.0f);
}

void SettingsStyles::apply_validation_style() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Validation-specific styling
    style.Colors[ImGuiCol_Text] = ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
}

ImVec4 SettingsStyles::get_tab_color(bool is_active) {
    if (is_active) {
        return ImVec4(0.4f, 0.8f, 0.4f, 1.0f);
    } else {
        return ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
    }
}

ImVec4 SettingsStyles::get_validation_color(bool is_valid) {
    if (is_valid) {
        return ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    } else {
        return ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    }
}

ImVec4 SettingsStyles::get_expert_field_color(bool is_expert, bool is_expert_mode) {
    if (is_expert) {
        if (is_expert_mode) {
            return ImVec4(0.6f, 0.4f, 0.8f, 1.0f);
        } else {
            return ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
        }
    } else {
        return ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    }
}

ImVec4 SettingsStyles::get_dependency_color(bool is_enabled) {
    if (is_enabled) {
        return ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
    } else {
        return ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
    }
}

void SettingsStyles::initialize_styles() {
    // Initialize custom styles here
}

} // namespace settings
} // namespace gui
} // namespace turbo_snail