/**
 * @file turbo_snail_settings_simple.cpp
 * @brief Simplified working version of TurboSnail settings (C++17 compatible)
 */

#include "turbo_snail_settings_simple.hpp"
#include "../../utils/logging.hpp"
#include <imgui.h>
#include <algorithm>

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

// Simplified settings schema - just core parameters
std::vector<SettingTab> create_simple_settings_schema() {
    std::vector<SettingTab> tabs;

    // Quality Tab
    SettingTab quality_tab;
    quality_tab.id = "quality";
    quality_tab.title = "Quality";

    SettingGroup quality_core;
    quality_core.id = "quality-core";
    quality_core.title = "Core Quality";

    quality_core.fields = {
        {"layer_height", "Layer Height", "range", 0.05, 0.4, 0.01, "mm", 0.2},
        {"first_layer_height", "First Layer Height", "range", 0.05, 0.4, 0.01, "mm", 0.2},
        {"line_width", "Line Width", "range", 0.1, 1.0, 0.01, "mm", 0.42},
        {"perimeters", "Perimeters", "range", 1, 10, 1, "", 3.0}
    };

    quality_tab.groups.push_back(quality_core);
    tabs.push_back(quality_tab);

    // Speed Tab
    SettingTab speed_tab;
    speed_tab.id = "speed";
    speed_tab.title = "Speed";

    SettingGroup speed_core;
    speed_core.id = "speed-core";
    speed_core.title = "Core Speed";

    speed_core.fields = {
        {"print_speed", "Print Speed", "range", 10.0, 150.0, 1.0, "mm/s", 50.0},
        {"travel_speed", "Travel Speed", "range", 50.0, 300.0, 5.0, "mm/s", 150.0},
        {"first_layer_speed", "First Layer Speed", "range", 5.0, 50.0, 1.0, "mm/s", 25.0}
    };

    speed_tab.groups.push_back(speed_core);
    tabs.push_back(speed_tab);

    // Material Tab
    SettingTab material_tab;
    material_tab.id = "material";
    material_tab.title = "Material";

    SettingGroup material_core;
    material_core.id = "material-core";
    material_core.title = "Core Material";

    material_core.fields = {
        {"nozzle_temperature", "Nozzle Temperature", "range", 150.0, 300.0, 1.0, "°C", 200.0},
        {"bed_temperature", "Bed Temperature", "range", 0.0, 120.0, 1.0, "°C", 60.0},
        {"fan_speed", "Fan Speed", "range", 0.0, 100.0, 1.0, "%", 100.0}
    };

    material_tab.groups.push_back(material_core);
    tabs.push_back(material_tab);

    return tabs;
}

// Simple state manager
SettingsStateManager::SettingsStateManager() {
    schema_ = create_simple_settings_schema();
    initialize_defaults();
}

void SettingsStateManager::initialize_defaults() {
    for (const auto& tab : schema_) {
        for (const auto& group : tab.groups) {
            for (const auto& field : group.fields) {
                current_values_[field.key] = field.default_value;
                original_values_[field.key] = field.default_value;
            }
        }
    }
}

const SettingValue& SettingsStateManager::get_value(const std::string& key) const {
    auto it = current_values_.find(key);
    if (it != current_values_.end()) {
        return it->second;
    }
    static SettingValue empty_value = double(0.0);
    return empty_value;
}

void SettingsStateManager::set_value(const std::string& key, const SettingValue& value) {
    current_values_[key] = value;
    if (change_callback_) {
        change_callback_();
    }
}

bool SettingsStateManager::has_unsaved_changes() const {
    for (const auto& [key, current_value] : current_values_) {
        auto it = original_values_.find(key);
        if (it != original_values_.end()) {
            const SettingValue& original_value = it->second;
            if (std::holds_alternative<double>(current_value) && std::holds_alternative<double>(original_value)) {
                if (std::abs(std::get<double>(current_value) - std::get<double>(original_value)) > 0.001) {
                    return true;
                }
            }
            else if (std::holds_alternative<int>(current_value) && std::holds_alternative<int>(original_value)) {
                if (std::get<int>(current_value) != std::get<int>(original_value)) {
                    return true;
                }
            }
            else if (std::holds_alternative<bool>(current_value) && std::holds_alternative<bool>(original_value)) {
                if (std::get<bool>(current_value) != std::get<bool>(original_value)) {
                    return true;
                }
            }
            else if (std::holds_alternative<std::string>(current_value) && std::holds_alternative<std::string>(original_value)) {
                if (std::get<std::string>(current_value) != std::get<std::string>(original_value)) {
                    return true;
                }
            }
        }
    }
    return false;
}

void SettingsStateManager::save_changes() {
    original_values_ = current_values_;
}

void SettingsStateManager::revert_changes() {
    current_values_ = original_values_;
}

// Simple rendering functions
void render_simple_field(const SettingField& field, SettingsStateManager& state) {
    ImGui::PushID(field.key.c_str());

    if (field.type == "range") {
        double value = std::get<double>(state.get_value(field.key));
        float float_value = static_cast<float>(value);
        if (ImGui::SliderFloat(field.title.c_str(), &float_value, static_cast<float>(field.min), static_cast<float>(field.max), ("%.2f " + field.unit).c_str())) {
            state.set_value(field.key, static_cast<double>(float_value));
        }
    }
    else if (field.type == "toggle") {
        bool value = std::get<bool>(state.get_value(field.key));
        if (ImGui::Checkbox(field.title.c_str(), &value)) {
            state.set_value(field.key, value);
        }
    }

    ImGui::PopID();
}

void render_simple_tab(const SettingTab& tab, SettingsStateManager& state) {
    if (ImGui::BeginTabItem(tab.title.c_str())) {
        for (const auto& group : tab.groups) {
            if (ImGui::CollapsingHeader(group.title.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                for (const auto& field : group.fields) {
                    render_simple_field(field, state);
                }
            }
        }
        ImGui::EndTabItem();
    }
}

// Simple panel
TurboSnailSettingsPanel::TurboSnailSettingsPanel(turbo_snail::config::PrintConfig& config)
    : config_(config), state_manager_(std::make_unique<SettingsStateManager>()) {

    // Sync initial values from PrintConfig
    ConfigIntegration::from_print_config(config, *state_manager_);
}

TurboSnailSettingsPanel::~TurboSnailSettingsPanel() = default;

void TurboSnailSettingsPanel::set_settings_changed_callback(std::function<void()> callback) {
    settings_changed_callback_ = callback;

    // Set the callback on the state manager
    state_manager_->set_change_callback([this]() {
        if (settings_changed_callback_) {
            settings_changed_callback_();
        }
    });
}

void TurboSnailSettingsPanel::render() {
    if (ImGui::BeginTabBar("SettingsTabs")) {
        for (const auto& tab : state_manager_->get_schema()) {
            render_simple_tab(tab, *state_manager_);
        }
        ImGui::EndTabBar();
    }

    // Action buttons
    if (state_manager_->has_unsaved_changes()) {
        if (ImGui::Button("Apply")) {
            ConfigIntegration::to_print_config(*state_manager_, config_);
            state_manager_->save_changes();
        }
        ImGui::SameLine();
        if (ImGui::Button("Revert")) {
            state_manager_->revert_changes();
        }
    }
}

// Config Integration - simplified version
void ConfigIntegration::to_print_config(const SettingsStateManager& turbo_snail_state,
                                      turbo_snail::config::PrintConfig& config) {
    // Quality settings
    config.layer_height = std::get<double>(turbo_snail_state.get_value("layer_height"));
    config.first_layer_height = std::get<double>(turbo_snail_state.get_value("first_layer_height"));
    config.line_width = std::get<double>(turbo_snail_state.get_value("line_width"));

    // Speed settings
    config.print_speed = std::get<double>(turbo_snail_state.get_value("print_speed"));
    config.travel_speed = std::get<double>(turbo_snail_state.get_value("travel_speed"));
    config.first_layer_speed = std::get<double>(turbo_snail_state.get_value("first_layer_speed"));

    // Material settings
    config.nozzle_temperature = std::get<double>(turbo_snail_state.get_value("nozzle_temperature"));
    config.bed_temperature = std::get<double>(turbo_snail_state.get_value("bed_temperature"));
    config.fan_speed = std::get<double>(turbo_snail_state.get_value("fan_speed"));

    utils::Logger::instance().info("Settings synced to PrintConfig");
}

void ConfigIntegration::from_print_config(const turbo_snail::config::PrintConfig& config,
                                          SettingsStateManager& turbo_snail_state) {
    // Quality settings
    turbo_snail_state.set_value("layer_height", config.layer_height);
    turbo_snail_state.set_value("first_layer_height", config.first_layer_height);
    turbo_snail_state.set_value("line_width", config.line_width);

    // Speed settings
    turbo_snail_state.set_value("print_speed", config.print_speed);
    turbo_snail_state.set_value("travel_speed", config.travel_speed);
    turbo_snail_state.set_value("first_layer_speed", config.first_layer_speed);

    // Material settings
    turbo_snail_state.set_value("nozzle_temperature", config.nozzle_temperature);
    turbo_snail_state.set_value("bed_temperature", config.bed_temperature);
    turbo_snail_state.set_value("fan_speed", config.fan_speed);

    turbo_snail_state.save_changes();

    utils::Logger::instance().info("Settings loaded from PrintConfig");
}

void ConfigIntegration::sync_quality_preset(const std::string& preset_name,
                                          SettingsStateManager& turbo_snail_state) {
    // Simple quality presets
    if (preset_name == "Fine") {
        turbo_snail_state.set_value("layer_height", 0.1);
        turbo_snail_state.set_value("perimeters", 4.0);
        turbo_snail_state.set_value("print_speed", 30.0);
    }
    else if (preset_name == "Standard") {
        turbo_snail_state.set_value("layer_height", 0.2);
        turbo_snail_state.set_value("perimeters", 3.0);
        turbo_snail_state.set_value("print_speed", 50.0);
    }
    else if (preset_name == "Draft") {
        turbo_snail_state.set_value("layer_height", 0.3);
        turbo_snail_state.set_value("perimeters", 2.0);
        turbo_snail_state.set_value("print_speed", 80.0);
    }

    utils::Logger::instance().info("Quality preset applied: " + preset_name);
}

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail