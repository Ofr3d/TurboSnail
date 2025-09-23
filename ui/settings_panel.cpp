/**
 * @file settings_panel.cpp
 * @brief Unified Settings Panel Implementation
 */

#include "settings_panel.hpp"

namespace turbo_snail {
namespace gui {

SettingsPanel::SettingsPanel() = default;

void SettingsPanel::initialize(config::PrintConfig& config) {
    m_config = &config;
    syncFromConfig();
}

void SettingsPanel::render() {
    if (!m_config) return;

    ImGui::Text("⚙️ Print Settings");
    ImGui::Separator();

    // Basic/Advanced toggle
    ImGui::Text("Mode:");
    ImGui::SameLine();
    if (ImGui::RadioButton("Basic", !m_showAdvanced)) {
        m_showAdvanced = false;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Advanced", m_showAdvanced)) {
        m_showAdvanced = true;
    }

    ImGui::Spacing();

    if (m_showAdvanced) {
        renderAdvancedSettings();
    } else {
        renderBasicSettings();
    }
}

void SettingsPanel::setSettingsChangedCallback(std::function<void()> callback) {
    m_settingsChangedCallback = callback;
}

const config::PrintConfig& SettingsPanel::getConfig() const {
    return *m_config;
}

void SettingsPanel::renderBasicSettings() {
    // Layer height
    if (ImGui::SliderFloat("Layer Height (mm)", &m_layerHeight, 0.05f, 0.50f, "%.2f")) {
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Infill density
    if (ImGui::SliderFloat("Infill (%)", &m_infillDensity, 0.0f, 100.0f, "%.0f%%")) {
        m_infillDensity /= 100.0f; // Convert to 0-1 range
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Print speed
    if (ImGui::SliderFloat("Print Speed (mm/s)", &m_printSpeed, 10.0f, 150.0f, "%.0f")) {
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Nozzle temperature
    if (ImGui::SliderFloat("Nozzle Temp (°C)", &m_nozzleTemperature, 180.0f, 300.0f, "%.0f")) {
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Bed temperature
    if (ImGui::SliderFloat("Bed Temp (°C)", &m_bedTemperature, 40.0f, 120.0f, "%.0f")) {
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    ImGui::Spacing();
    ImGui::Text("Presets:");
    ImGui::Spacing();

    // Quick preset buttons
    if (ImGui::Button("Quality (0.1mm)")) {
        m_layerHeight = 0.1f;
        m_printSpeed = 50.0f;
        m_infillDensity = 25.0f;
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }
    ImGui::SameLine();
    if (ImGui::Button("Standard (0.2mm)")) {
        m_layerHeight = 0.2f;
        m_printSpeed = 60.0f;
        m_infillDensity = 20.0f;
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }
    ImGui::SameLine();
    if (ImGui::Button("Fast (0.3mm)")) {
        m_layerHeight = 0.3f;
        m_printSpeed = 80.0f;
        m_infillDensity = 15.0f;
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }
}

void SettingsPanel::renderAdvancedSettings() {
    // Tab system
    const char* tabs[] = { "Quality", "Strength", "Speed", "Material" };
    if (ImGui::BeginTabBar("SettingsTabs")) {
        for (int i = 0; i < 4; i++) {
            if (ImGui::TabItemButton(tabs[i])) {
                m_currentTab = i;
            }
        }
        ImGui::EndTabBar();
    }

    ImGui::Spacing();

    switch (m_currentTab) {
        case 0: renderQualityTab(); break;
        case 1: renderStrengthTab(); break;
        case 2: renderSpeedTab(); break;
        case 3: renderMaterialTab(); break;
    }
}

void SettingsPanel::renderQualityTab() {
    ImGui::Text("Layer Settings");
    ImGui::Separator();

    if (ImGui::SliderFloat("Layer Height (mm)", &m_layerHeight, 0.05f, 0.50f, "%.2f")) {
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // First layer height
    float firstLayerHeight = m_config->first_layer_height;
    if (ImGui::SliderFloat("First Layer Height (mm)", &firstLayerHeight, m_layerHeight, m_layerHeight * 2.0f, "%.2f")) {
        m_config->first_layer_height = firstLayerHeight;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Line width
    float lineWidth = m_config->line_width;
    if (ImGui::SliderFloat("Line Width (mm)", &lineWidth, 0.1f, 1.0f, "%.2f")) {
        m_config->line_width = lineWidth;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    ImGui::Spacing();
    ImGui::Text("Surface Quality");
    ImGui::Separator();

    // Top/bottom layers
    int topLayers = m_config->top_layers;
    if (ImGui::SliderInt("Top Layers", &topLayers, 1, 10)) {
        m_config->top_layers = topLayers;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    int bottomLayers = m_config->bottom_layers;
    if (ImGui::SliderInt("Bottom Layers", &bottomLayers, 1, 10)) {
        m_config->bottom_layers = bottomLayers;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }
}

void SettingsPanel::renderStrengthTab() {
    ImGui::Text("Infill Settings");
    ImGui::Separator();

    if (ImGui::SliderFloat("Infill Density (%)", &m_infillDensity, 0.0f, 100.0f, "%.0f%%")) {
        m_infillDensity /= 100.0f; // Convert to 0-1 range
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Infill pattern
    const char* patterns[] = { "Rectilinear", "Grid", "Triangles", "Honeycomb", "Gyroid" };
    int currentPattern = 0; // Default to rectilinear
    if (ImGui::Combo("Infill Pattern", &currentPattern, patterns, IM_ARRAYSIZE(patterns))) {
        // Update infill pattern in config
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Shell thickness
    float shellThickness = m_config->perimeters * m_config->line_width;
    if (ImGui::SliderFloat("Shell Thickness (mm)", &shellThickness, 0.4f, 3.0f, "%.2f")) {
        // Update perimeter count based on desired thickness
        m_config->perimeters = static_cast<int>(shellThickness / m_config->line_width);
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    ImGui::Spacing();
    ImGui::Text("Support Settings");
    ImGui::Separator();

    bool generateSupport = m_config->generate_support;
    if (ImGui::Checkbox("Generate Support", &generateSupport)) {
        m_config->generate_support = generateSupport;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    if (generateSupport) {
        float supportDensity = m_config->support_density * 100.0f;
        if (ImGui::SliderFloat("Support Density (%)", &supportDensity, 5.0f, 50.0f, "%.0f%%")) {
            m_config->support_density = supportDensity / 100.0f;
            if (m_settingsChangedCallback) m_settingsChangedCallback();
        }
    }
}

void SettingsPanel::renderSpeedTab() {
    ImGui::Text("Print Speeds");
    ImGui::Separator();

    if (ImGui::SliderFloat("Print Speed (mm/s)", &m_printSpeed, 10.0f, 150.0f, "%.0f")) {
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // First layer speed
    float firstLayerSpeed = m_config->first_layer_speed;
    if (ImGui::SliderFloat("First Layer Speed (mm/s)", &firstLayerSpeed, 10.0f, 50.0f, "%.0f")) {
        m_config->first_layer_speed = firstLayerSpeed;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Travel speed
    float travelSpeed = m_config->travel_speed;
    if (ImGui::SliderFloat("Travel Speed (mm/s)", &travelSpeed, 50.0f, 200.0f, "%.0f")) {
        m_config->travel_speed = travelSpeed;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    ImGui::Spacing();
    ImGui::Text("Acceleration Settings");
    ImGui::Separator();

    // Acceleration
    float acceleration = m_config->acceleration;
    if (ImGui::SliderFloat("Acceleration (mm/s²)", &acceleration, 100.0f, 3000.0f, "%.0f")) {
        m_config->acceleration = acceleration;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Jerk
    float jerk = m_config->jerk;
    if (ImGui::SliderFloat("Jerk (mm/s)", &jerk, 5.0f, 30.0f, "%.1f")) {
        m_config->jerk = jerk;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }
}

void SettingsPanel::renderMaterialTab() {
    ImGui::Text("Temperature Settings");
    ImGui::Separator();

    if (ImGui::SliderFloat("Nozzle Temperature (°C)", &m_nozzleTemperature, 180.0f, 300.0f, "%.0f")) {
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    if (ImGui::SliderFloat("Bed Temperature (°C)", &m_bedTemperature, 40.0f, 120.0f, "%.0f")) {
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    ImGui::Spacing();
    ImGui::Text("Material Profiles");
    ImGui::Separator();

    const char* materials[] = { "PLA", "PETG", "ABS", "TPU", "ASA" };
    static int currentMaterial = 0;

    if (ImGui::Combo("Material Type", &currentMaterial, materials, IM_ARRAYSIZE(materials))) {
        // Apply material preset
        switch (currentMaterial) {
            case 0: // PLA
                m_nozzleTemperature = 200.0f;
                m_bedTemperature = 60.0f;
                m_printSpeed = 60.0f;
                break;
            case 1: // PETG
                m_nozzleTemperature = 230.0f;
                m_bedTemperature = 80.0f;
                m_printSpeed = 50.0f;
                break;
            case 2: // ABS
                m_nozzleTemperature = 250.0f;
                m_bedTemperature = 100.0f;
                m_printSpeed = 40.0f;
                break;
            case 3: // TPU
                m_nozzleTemperature = 220.0f;
                m_bedTemperature = 50.0f;
                m_printSpeed = 25.0f;
                break;
            case 4: // ASA
                m_nozzleTemperature = 240.0f;
                m_bedTemperature = 95.0f;
                m_printSpeed = 45.0f;
                break;
        }
        syncToConfig();
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    ImGui::Spacing();
    ImGui::Text("Filament Settings");
    ImGui::Separator();

    // Filament diameter
    float filamentDiameter = m_config->filament_diameter;
    if (ImGui::SliderFloat("Filament Diameter (mm)", &filamentDiameter, 1.5f, 3.0f, "%.2f")) {
        m_config->filament_diameter = filamentDiameter;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }

    // Flow rate
    float flowRate = m_config->flow_rate;
    if (ImGui::SliderFloat("Flow Rate (%)", &flowRate, 90.0f, 110.0f, "%.0f%%")) {
        m_config->flow_rate = flowRate;
        if (m_settingsChangedCallback) m_settingsChangedCallback();
    }
}

void SettingsPanel::syncFromConfig() {
    if (!m_config) return;

    m_layerHeight = static_cast<float>(m_config->layer_height);
    m_infillDensity = static_cast<float>(m_config->infill_density * 100.0f); // Convert to percentage
    m_printSpeed = static_cast<float>(m_config->print_speed);
    m_nozzleTemperature = static_cast<float>(m_config->nozzle_temperature);
    m_bedTemperature = static_cast<float>(m_config->bed_temperature);
}

void SettingsPanel::syncToConfig() {
    if (!m_config) return;

    m_config->layer_height = m_layerHeight;
    m_config->infill_density = m_infillDensity / 100.0f; // Convert from percentage
    m_config->print_speed = m_printSpeed;
    m_config->nozzle_temperature = m_nozzleTemperature;
    m_config->bed_temperature = m_bedTemperature;
}

} // namespace gui
} // namespace turbo_snail