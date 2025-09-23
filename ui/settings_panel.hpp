/**
 * @file settings_panel.hpp
 * @brief Unified Settings Panel
 *
 * Consolidates 8+ settings variants:
 * - turbo_snail_settings_simple.hpp/cpp
 * - minimal_settings.hpp/cpp
 * - complete_tabbed_settings.hpp/cpp
 * - orcaslicer_settings.hpp/cpp
 * - enhanced_sidebar.hpp/cpp
 */

#pragma once

#include <imgui.h>
#include <functional>
#include "../config/print_config.hpp"

namespace turbo_snail {
namespace gui {

class SettingsPanel {
public:
    SettingsPanel();
    ~SettingsPanel() = default;

    // Initialize with configuration
    void initialize(config::PrintConfig& config);

    // Main render function
    void render();

    // Set callback for settings changes
    void setSettingsChangedCallback(std::function<void()> callback);

    // Get current configuration
    const config::PrintConfig& getConfig() const;

private:
    config::PrintConfig* m_config = nullptr;
    std::function<void()> m_settingsChangedCallback;

    // UI state
    bool m_showAdvanced = false;
    int m_currentTab = 0;

    // Temporary values for ImGui controls
    float m_layerHeight;
    float m_infillDensity;
    float m_printSpeed;
    float m_nozzleTemperature;
    float m_bedTemperature;

    // Render methods
    void renderBasicSettings();
    void renderAdvancedSettings();
    void renderQualityTab();
    void renderStrengthTab();
    void renderSpeedTab();
    void renderMaterialTab();

    // Sync methods
    void syncFromConfig();
    void syncToConfig();
};

} // namespace gui
} // namespace turbo_snail