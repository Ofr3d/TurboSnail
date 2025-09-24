/**
 * @file professional_toolbar.hpp
 * @brief Professional Toolbar System for TurboSnail
 *
 * Implements OrcaSlicer/PrusaSlicer-style toolbar with:
 * - File operations
 * - View controls
 * - Print actions
 * - Analysis tools
 * - Settings management
 */

#pragma once

#include <imgui.h>
#include <functional>
#include <string>
#include <vector>

namespace turbo_snail {
namespace gui {

struct ToolbarAction {
    std::string icon;
    std::string label;
    std::string tooltip;
    std::function<void()> callback;
    bool enabled = true;
    bool separator = false;
};

class ProfessionalToolbar {
public:
    ProfessionalToolbar();
    ~ProfessionalToolbar() = default;

    // Initialize toolbar
    void initialize();

    // Main render function
    void render();

    // Action management
    void addAction(const ToolbarAction& action);
    void addSeparator();
    void enableAction(const std::string& label, bool enabled);

    // Callback setters
    void setFileOpenCallback(std::function<void(const std::string&)> callback);
    void setFileSaveCallback(std::function<void()> callback);
    void setSliceCallback(std::function<void()> callback);
    void setExportCallback(std::function<void()> callback);
    void setViewResetCallback(std::function<void()> callback);
    void setSettingsCallback(std::function<void()> callback);

private:
    std::vector<ToolbarAction> m_actions;

    // Core callbacks
    std::function<void(const std::string&)> m_fileOpenCallback;
    std::function<void()> m_fileSaveCallback;
    std::function<void()> m_sliceCallback;
    std::function<void()> m_exportCallback;
    std::function<void()> m_viewResetCallback;
    std::function<void()> m_settingsCallback;

    // UI state
    bool m_showFileMenu = false;
    bool m_showViewMenu = false;
    bool m_showSettingsMenu = false;

    // Render methods
    void renderFileSection();
    void renderViewSection();
    void renderPrintSection();
    void renderToolsSection();
    void renderHelpSection();

    // Icon rendering helpers
    void renderToolbarButton(const ToolbarAction& action);
    bool renderMenuButton(const std::string& icon, const std::string& label, bool& isOpen);
};

} // namespace gui
} // namespace turbo_snail