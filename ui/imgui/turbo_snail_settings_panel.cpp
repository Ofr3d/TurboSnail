/**
 * @file turbo_snail_settings_panel.cpp
 * @brief Implementation of TurboSnail-style tabbed settings panel
 */

#include "turbo_snail_settings_panel.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <sstream>

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

// ================================================================
// MAIN SETTINGS PANEL IMPLEMENTATION
// ================================================================

TurboSnailSettingsPanel::TurboSnailSettingsPanel(turbo_snail::config::PrintConfig& config)
    : config_(config), schema_(TurboSnailSettingsSchema::get_schema()) {

    // Set initial active tab
    if (!schema_.empty()) {
        active_tab_id_ = schema_[0].id;
    }

    // Initialize with current config values
    sync_with_config();

    auto& logger = utils::Logger::instance();
    logger.debug("TurboSnailSettingsPanel initialized with " + std::to_string(schema_.size()) + " tabs");
}

TurboSnailSettingsPanel::~TurboSnailSettingsPanel() {
}

void TurboSnailSettingsPanel::render() {
    if (ImGui::Begin("Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        render_header();
        render_validation_warnings();
        render_tab_bar();
    }
    ImGui::End();
}

void TurboSnailSettingsPanel::render_header() {
    // Header with preset controls and undo/redo
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 4));

    // Title row
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("🎛️ TurboSnail Settings");
    ImGui::SameLine();

    // Preset controls
    PresetWidget::render_controls(*this);

    // Undo/Redo controls
    ImGui::SameLine();
    UndoRedoWidget::render_controls(*this);

    ImGui::PopStyleVar();

    ImGui::Separator();
    ImGui::Spacing();
}

void TurboSnailSettingsPanel::render_validation_warnings() {
    if (!validation_warnings_.empty()) {
        ValidationWidget::render_warnings(validation_warnings_);
    }
}

void TurboSnailSettingsPanel::render_tab_bar() {
    if (ImGui::BeginTabBar("SettingsTabs", ImGuiTabBarFlags_None)) {
        for (const auto& tab : schema_) {
            if (ImGui::BeginTabItem(tab.title.c_str())) {
                active_tab_id_ = tab.id;
                render_tab(tab);
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }
}

void TurboSnailSettingsPanel::render_tab(const SettingsTab& tab) {
    ImGui::PushID(tab.id.c_str());

    for (const auto& group : tab.groups) {
        render_group(group);
    }

    ImGui::PopID();
}

void TurboSnailSettingsPanel::render_group(const SettingGroup& group) {
    // Group header
    bool group_visible = true;

    if (!group.title.empty()) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 4));
        ImGui::SetNextItemOpen(group.default_expanded, ImGuiCond_Once);
        group_visible = ImGui::CollapsingHeader(group.title.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
        ImGui::PopStyleVar();
    }

    if (group_visible) {
        ImGui::PushID(group.id.c_str());

        // Render fields in the group
        for (const auto& field : group.fields) {
            if (is_field_visible(field)) {
                render_field(field);
            }
        }

        ImGui::PopID();
    }
}

void TurboSnailSettingsPanel::render_field(const SettingField& field) {
    ImGui::PushID(field.key.c_str());

    // Setup consistent field layout
    setup_field_layout();

    // Field label (left-aligned)
    render_field_label(field.title);

    // Field controls (right-aligned)
    ImGui::SameLine();
    render_field_controls(field);

    // Range info (for range fields)
    if (field.type == "range") {
        ImGui::SameLine();
        render_field_range_info(field);
    }

    ImGui::PopID();
}

void TurboSnailSettingsPanel::render_field_controls(const SettingField& field) {
    SettingValue current_value = state_manager_.get_value(field.key);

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

void TurboSnailSettingsPanel::render_range_field(const SettingField& field) {
    double value = setting_utils::value_to_double(state_manager_.get_value(field.key));
    double min = field.min;
    double max = field.max;
    double step = field.step;

    // Try integer conversion if step is integer
    if (step == 1.0 && fmod(min, 1.0) == 0.0 && fmod(max, 1.0) == 0.0) {
        int int_value = static_cast<int>(value);
        int int_min = static_cast<int>(min);
        int int_max = static_cast<int>(max);

        if (SettingsFieldWidget::render_int_control("##range", &int_value, int_min, int_max, field.unit)) {
            on_field_changed(field.key, int_value);
        }
    } else {
        if (SettingsFieldWidget::render_range_control("##range", &value, min, max, step, field.unit)) {
            on_field_changed(field.key, value);
        }
    }
}

void TurboSnailSettingsPanel::render_toggle_field(const SettingField& field) {
    bool value = setting_utils::value_to_bool(state_manager_.get_value(field.key));

    if (SettingsFieldWidget::render_toggle_control("##toggle", &value)) {
        on_field_changed(field.key, value);
    }
}

void TurboSnailSettingsPanel::render_dropdown_field(const SettingField& field) {
    std::string value = setting_utils::value_to_string(state_manager_.get_value(field.key));

    if (SettingsFieldWidget::render_dropdown_control("##dropdown", &value, field.options)) {
        on_field_changed(field.key, value);
    }
}

void TurboSnailSettingsPanel::render_text_field(const SettingField& field) {
    std::string value = setting_utils::value_to_string(state_manager_.get_value(field.key));

    if (SettingsFieldWidget::render_text_control("##text", &value)) {
        on_field_changed(field.key, value);
    }
}

// ================================================================
// UTILITY METHODS
// ================================================================

bool TurboSnailSettingsPanel::is_field_visible(const SettingField& field) const {
    for (const auto& condition : field.visible_if) {
        SettingValue current_value = state_manager_.get_value(condition.key);

        // Compare values
        bool condition_met = false;
        std::visit([&condition_met, &condition](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, bool>) {
                condition_met = (arg == std::get<bool>(condition.expected_value));
            } else if constexpr (std::is_same_v<T, int>) {
                condition_met = (arg == std::get<int>(condition.expected_value));
            } else if constexpr (std::is_same_v<T, double>) {
                condition_met = (arg == std::get<double>(condition.expected_value));
            } else if constexpr (std::is_same_v<T, std::string>) {
                condition_met = (arg == std::get<std::string>(condition.expected_value));
            }
        }, current_value);

        if (!condition_met) {
            return false;
        }
    }

    return true;
}

std::string TurboSnailSettingsPanel::get_field_display_value(const SettingField& field) const {
    SettingValue value = state_manager_.get_value(field.key);
    return setting_utils::format_value(value, field.unit);
}

void TurboSnailSettingsPanel::on_field_changed(const std::string& key, const SettingValue& value) {
    state_manager_.set_value(key, value);
    update_validation();

    if (on_settings_changed_) {
        on_settings_changed_();
    }
}

void TurboSnailSettingsPanel::update_validation() {
    validation_warnings_ = state_manager_.validate_all();

    if (!validation_warnings_.empty() && on_validation_error_) {
        for (const auto& warning : validation_warnings_) {
            on_validation_error_(warning);
        }
    }
}

void TurboSnailSettingsPanel::sync_with_config() {
    // Sync from existing PrintConfig to TurboSnail settings
    ConfigIntegration::from_print_config(config_, state_manager_);
    update_validation();
}

void TurboSnailSettingsPanel::setup_field_layout() {
    // Consistent layout for all fields
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 4));
}

void TurboSnailSettingsPanel::render_field_label(const std::string& title) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(title.c_str());
}

void TurboSnailSettingsPanel::render_field_value(const SettingValue& value, const std::string& unit) {
    ImGui::AlignTextToFramePadding();
    std::string display = setting_utils::format_value(value, unit);
    ImGui::TextUnformatted(display.c_str());
}

void TurboSnailSettingsPanel::render_field_range_info(const SettingField& field) {
    if (field.type == "range") {
        std::string range_info = setting_utils::format_range(field.min, field.max, field.unit);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f, 0.6f, 0.6f, 1.0f));
        ImGui::TextUnformatted(range_info.c_str());
        ImGui::PopStyleColor();
    }
}

// ================================================================
// PRESET MANAGEMENT
// ================================================================

void TurboSnailSettingsPanel::reset_to_defaults() {
    auto schema = TurboSnailSettingsSchema::get_schema();
    std::map<std::string, SettingValue> defaults;

    for (const auto& tab : schema) {
        for (const auto& group : tab.groups) {
            for (const auto& field : group.fields) {
                defaults[field.key] = field.default_value;
            }
        }
    }

    state_manager_.push_state(defaults);
    update_validation();

    if (on_settings_changed_) {
        on_settings_changed_();
    }
}

void TurboSnailSettingsPanel::load_preset(const std::string& preset_name) {
    state_manager_.load_preset(preset_name);
    update_validation();

    if (on_settings_changed_) {
        on_settings_changed_();
    }
}

void TurboSnailSettingsPanel::save_preset(const std::string& preset_name) {
    state_manager_.save_preset(preset_name);
}

void TurboSnailSettingsPanel::undo() {
    state_manager_.undo();
    update_validation();

    if (on_settings_changed_) {
        on_settings_changed_();
    }
}

void TurboSnailSettingsPanel::redo() {
    state_manager_.redo();
    update_validation();

    if (on_settings_changed_) {
        on_settings_changed_();
    }
}

// ================================================================
// FIELD WIDGET IMPLEMENTATIONS
// ================================================================

bool SettingsFieldWidget::render_range_control(const std::string& label, double* value,
                                            double min, double max, double step,
                                            const std::string& unit) {
    bool changed = false;

    ImGui::PushItemWidth(120.0f);
    if (ImGui::DragScalar(label.c_str(), ImGuiDataType_Double, value, step, &min, &max,
                         unit.empty() ? "%.3f" : ("%.3f " + unit).c_str())) {
        changed = true;
    }
    ImGui::PopItemWidth();

    return changed;
}

bool SettingsFieldWidget::render_int_control(const std::string& label, int* value,
                                           int min, int max, const std::string& unit) {
    bool changed = false;

    ImGui::PushItemWidth(120.0f);
    if (ImGui::DragInt(label.c_str(), value, 1, min, max,
                      unit.empty() ? "%d" : ("%d " + unit).c_str())) {
        changed = true;
    }
    ImGui::PopItemWidth();

    return changed;
}

bool SettingsFieldWidget::render_toggle_control(const std::string& label, bool* value) {
    return ImGui::Checkbox(label.c_str(), value);
}

bool SettingsFieldWidget::render_dropdown_control(const std::string& label, std::string* value,
                                                const std::vector<std::string>& options) {
    bool changed = false;

    ImGui::PushItemWidth(150.0f);
    if (ImGui::BeginCombo(label.c_str(), value->c_str())) {
        for (const auto& option : options) {
            bool is_selected = (*value == option);
            if (ImGui::Selectable(option.c_str(), is_selected)) {
                *value = option;
                changed = true;
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();

    return changed;
}

bool SettingsFieldWidget::render_text_control(const std::string& label, std::string* value) {
    bool changed = false;

    ImGui::PushItemWidth(150.0f);
    char buffer[256];
    strncpy(buffer, value->c_str(), sizeof(buffer));
    buffer[sizeof(buffer) - 1] = 0;

    if (ImGui::InputText(label.c_str(), buffer, sizeof(buffer))) {
        *value = buffer;
        changed = true;
    }
    ImGui::PopItemWidth();

    return changed;
}

// ================================================================
// VALIDATION WIDGET IMPLEMENTATIONS
// ================================================================

void ValidationWidget::render_warnings(const std::vector<std::string>& warnings) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));

    ImGui::TextUnformatted("⚠️ Validation Warnings:");
    ImGui::Indent();
    for (const auto& warning : warnings) {
        ImGui::Bullet();
        ImGui::TextWrapped("%s", warning.c_str());
    }
    ImGui::Unindent();

    ImGui::PopStyleColor();
    ImGui::Spacing();
}

void ValidationWidget::render_warning_icon(int count) {
    if (count > 0) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
        ImGui::Text("⚠️ %d", count);
        ImGui::PopStyleColor();

        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("%d validation warnings", count);
            ImGui::EndTooltip();
        }
    }
}

bool ValidationWidget::render_warning_popup(const std::vector<std::string>& warnings) {
    if (warnings.empty()) return false;

    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.1f, 0.1f, 0.1f, 0.95f));
    if (ImGui::BeginPopup("ValidationWarnings")) {
        ImGui::TextUnformatted("Validation Warnings:");
        ImGui::Separator();

        ImGui::BeginChild("WarningsList", ImVec2(300, 200), false);
        for (const auto& warning : warnings) {
            ImGui::Bullet();
            ImGui::TextWrapped("%s", warning.c_str());
        }
        ImGui::EndChild();

        ImGui::EndPopup();
    }
    ImGui::PopStyleColor();

    return true;
}

// ================================================================
// UNDO/REDO WIDGET IMPLEMENTATIONS
// ================================================================

void UndoRedoWidget::render_controls(TurboSnailSettingsPanel& panel) {
    ImGui::BeginDisabled(!panel.can_undo());
    if (ImGui::Button("↶ Undo")) {
        panel.undo();
    }
    ImGui::EndDisabled();

    ImGui::SameLine();

    ImGui::BeginDisabled(!panel.can_redo());
    if (ImGui::Button("↷ Redo")) {
        panel.redo();
    }
    ImGui::EndDisabled();

    // Show shortcuts on hover
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        render_shortcut_info();
        ImGui::EndTooltip();
    }
}

void UndoRedoWidget::render_shortcut_info() {
    ImGui::Text("Ctrl+Z: Undo");
    ImGui::Text("Ctrl+Y: Redo");
}

// ================================================================
// PRESET WIDGET IMPLEMENTATIONS
// ================================================================

void PresetWidget::render_controls(TurboSnailSettingsPanel& panel) {
    render_preset_dropdown(panel);

    ImGui::SameLine();

    if (ImGui::Button("💾 Save Preset")) {
        // TODO: Show dialog to enter preset name
        ImGui::OpenPopup("SavePresetDialog");
    }

    // Render save preset dialog
    if (ImGui::BeginPopup("SavePresetDialog")) {
        static char preset_name[256] = "";
        ImGui::InputText("Preset Name", preset_name, sizeof(preset_name));

        if (ImGui::Button("Save") && strlen(preset_name) > 0) {
            panel.save_preset(preset_name);
            memset(preset_name, 0, sizeof(preset_name));
            ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            memset(preset_name, 0, sizeof(preset_name));
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void PresetWidget::render_preset_dropdown(TurboSnailSettingsPanel& panel) {
    auto presets = panel.get_state_manager().get_available_presets();

    ImGui::PushItemWidth(150.0f);
    if (ImGui::BeginCombo("##Presets", "Select Preset")) {
        for (const auto& preset : presets) {
            if (ImGui::Selectable(preset.c_str())) {
                panel.load_preset(preset);
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopItemWidth();
}

void PresetWidget::render_preset_management(TurboSnailSettingsPanel& panel) {
    // TODO: Implement preset management interface
    ImGui::Text("Preset management not yet implemented");
}

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail