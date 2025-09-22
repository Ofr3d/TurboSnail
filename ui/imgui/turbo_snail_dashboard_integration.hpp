/**
 * @file turbo_snail_dashboard_integration.hpp
 * @brief Integration layer between TurboSnail and main dashboard
 *
 * Provides the interface for integrating TurboSnail components
 * into the main TurboSnail dashboard.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include "turbo_snail_bed_interaction.hpp"
#include "turbo_snail_settings_panel.hpp"

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

/**
 * @brief Integration manager for TurboSnail components
 *
 * Handles the coordination between TurboSnail bed interaction,
 * settings, and the main dashboard interface.
 */
class TurboSnailDashboardIntegration {
private:
    std::unique_ptr<BedInteractionSystem> bed_system_;
    std::unique_ptr<TurboSnailSettingsPanel> settings_panel_;
    bool is_initialized_ = false;
    bool use_turbo_snail_controls_ = false;

public:
    TurboSnailDashboardIntegration();
    ~TurboSnailDashboardIntegration();

    // Initialization and shutdown
    bool Initialize();
    void Shutdown();

    // Dashboard integration
    void RenderDashboardControls();
    void RenderRightPanel();
    void HandleKeyboardInput();

    // System control
    void SetUseTurboSnailControls(bool use_turbo_snail) { use_turbo_snail_controls_ = use_turbo_snail; }
    bool GetUseTurboSnailControls() const { return use_turbo_snail_controls_; }

    // Access to subsystems
    BedInteractionSystem* GetBedSystem() { return bed_system_.get(); }
    TurboSnailSettingsPanel* GetSettingsPanel() { return settings_panel_.get(); }

    // File operations
    bool LoadModel(const std::string& file_path);
    void SaveModel(const std::string& file_path);

    // View management
    void ResetView();
    void SetViewMode(BedViewportConfig::ViewMode mode);

    // State management
    bool IsInitialized() const { return is_initialized_; }
    void Update();
};

// Global instance accessor
TurboSnailDashboardIntegration& GetTurboSnailIntegration();

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail