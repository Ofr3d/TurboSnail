/**
 * @file turbo_snail_dashboard_integration.cpp
 * @brief Implementation of TurboSnail dashboard integration
 */

#include "turbo_snail_dashboard_integration.hpp"
#include "../../utils/logging.hpp"

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

TurboSnailDashboardIntegration::TurboSnailDashboardIntegration()
    : is_initialized_(false), use_turbo_snail_controls_(false) {
}

TurboSnailDashboardIntegration::~TurboSnailDashboardIntegration() {
    Shutdown();
}

bool TurboSnailDashboardIntegration::Initialize() {
    auto& logger = utils::Logger::instance();

    try {
        logger.info("🐙 Initializing TurboSnail Dashboard Integration");

        // Create bed interaction system
        bed_system_ = std::make_unique<BedInteractionSystem>();
        if (!bed_system_) {
            logger.error("Failed to create bed interaction system");
            return false;
        }

        // Create settings panel
        settings_panel_ = std::make_unique<TurboSnailSettingsPanel>();
        if (!settings_panel_) {
            logger.error("Failed to create settings panel");
            return false;
        }

        // Configure default bed size (Bambu A1)
        bed_system_->set_bed_size(220.0f, 220.0f, 250.0f);

        is_initialized_ = true;
        logger.info("✅ TurboSnail dashboard integration initialized successfully");
        return true;

    } catch (const std::exception& e) {
        logger.error("❌ Failed to initialize TurboSnail integration: " + std::string(e.what()));
        return false;
    }
}

void TurboSnailDashboardIntegration::Shutdown() {
    if (is_initialized_) {
        auto& logger = utils::Logger::instance();
        logger.info("🐙 Shutting down TurboSnail Dashboard Integration");

        bed_system_.reset();
        settings_panel_.reset();
        is_initialized_ = false;

        logger.info("✅ TurboSnail dashboard integration shutdown complete");
    }
}

    void TurboSnailDashboardIntegration::RenderDashboardControls() {
    if (!is_initialized_ || !use_turbo_snail_controls_) {
        return;
    }

    // Render TurboSnail-specific dashboard controls
    ImGui::Spacing();

    // TurboSnail status indicator
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "🐙 TurboSnail Active");
    ImGui::SameLine();
    ImGui::TextDisabled("Advanced 3D manipulation enabled");

    ImGui::Separator();
    ImGui::Spacing();
}

void TurboSnailDashboardIntegration::RenderRightPanel() {
    if (!is_initialized_ || !use_turbo_snail_controls_) {
        return;
    }

    // Render TurboSnail right panel with settings and metrics
    if (settings_panel_) {
        settings_panel_->render();
    }
}

void TurboSnailDashboardIntegration::HandleKeyboardInput() {
    // Handle TurboSnail-specific keyboard shortcuts
    // This will be expanded based on requirements
}

bool TurboSnailDashboardIntegration::LoadModel(const std::string& file_path) {
    if (!is_initialized_ || !bed_system_) {
        return false;
    }

    // Delegate to bed interaction system
    // This is a placeholder - actual implementation will depend on bed system API
    return true;
}

void TurboSnailDashboardIntegration::SaveModel(const std::string& file_path) {
    // Save model functionality
    // This will be implemented based on requirements
}

void TurboSnailDashboardIntegration::ResetView() {
    if (bed_system_) {
        bed_system_->reset_camera();
    }
}

void TurboSnailDashboardIntegration::SetViewMode(BedViewportConfig::ViewMode mode) {
    if (bed_system_) {
        bed_system_->set_view_mode(mode);
    }
}

void TurboSnailDashboardIntegration::Update() {
    if (!is_initialized_) {
        return;
    }

    // Update TurboSnail systems
    if (bed_system_) {
        bed_system_->update();
    }

    if (settings_panel_) {
        settings_panel_->update();
    }
}

// Global instance accessor
TurboSnailDashboardIntegration& GetTurboSnailIntegration() {
    static TurboSnailDashboardIntegration instance;
    return instance;
}

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail