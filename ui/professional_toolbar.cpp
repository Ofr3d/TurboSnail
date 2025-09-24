/**
 * @file professional_toolbar.cpp
 * @brief Professional Toolbar Implementation
 */

#include "professional_toolbar.hpp"
#include <iostream>

namespace turbo_snail {
namespace gui {

ProfessionalToolbar::ProfessionalToolbar() {
    initialize();
}

void ProfessionalToolbar::initialize() {
    // Default toolbar actions
    m_actions = {
        {"📁", "Open", "Open 3D model file", nullptr, true},
        {"💾", "Save", "Save current project", nullptr, true, true},
        {"📤", "Export", "Export G-code", nullptr, false, true},
        {"", "", "", nullptr, false, true}, // Separator
        {"🔄", "Slice", "Slice model for printing", nullptr, false},
        {"🖨️", "Print", "Send to printer", nullptr, false},
        {"", "", "", nullptr, false, true}, // Separator
        {"🏠", "Reset", "Reset view to default", nullptr, true},
        {"🎯", "Center", "Center model on build plate", nullptr, false},
        {"", "", "", nullptr, false, true}, // Separator
        {"⚙️", "Settings", "Advanced settings", nullptr, true},
        {"📊", "Metrics", "Print analysis", nullptr, true},
        {"🔧", "Tools", "Model tools", nullptr, true}
    };
}

void ProfessionalToolbar::render() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 4.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));

    if (ImGui::Begin("##MainToolbar", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_MenuBar)) {

        ImGui::SetWindowPos(ImVec2(0, 19)); // Below menu bar
        ImGui::SetWindowSize(ImVec2(ImGui::GetIO().DisplaySize.x, 40));

        ImGui::BeginMenuBar();
        renderFileSection();
        renderViewSection();
        renderPrintSection();
        renderToolsSection();
        renderHelpSection();
        ImGui::EndMenuBar();

        // Status info on the right
        ImGui::SameLine(ImGui::GetWindowWidth() - 200);
        ImGui::TextColored(ImVec4(0.3f, 0.8f, 0.3f, 1.0f), "🐙 Ready");
        ImGui::SameLine();
        ImGui::Text("%.1f FPS", ImGui::GetIO().Framerate);
    }

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}

void ProfessionalToolbar::renderFileSection() {
    if (renderMenuButton("📁", "File", m_showFileMenu)) {
        m_showFileMenu = !m_showFileMenu;
    }

    if (m_showFileMenu) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Open Model...", "Ctrl+O")) {
                if (m_fileOpenCallback) {
                    // TODO: Implement file dialog
                    std::cout << "File open callback" << std::endl;
                }
            }
            if (ImGui::MenuItem("Import Settings...")) {}
            ImGui::Separator();
            if (ImGui::MenuItem("Save Project", "Ctrl+S")) {
                if (m_fileSaveCallback) m_fileSaveCallback();
            }
            if (ImGui::MenuItem("Save Project As...")) {}
            ImGui::Separator();
            if (ImGui::MenuItem("Export G-Code...", "Ctrl+E", false, false)) {
                if (m_exportCallback) m_exportCallback();
            }
            if (ImGui::MenuItem("Export Settings...")) {}
            ImGui::Separator();
            if (ImGui::MenuItem("Exit", "Alt+F4")) {}
            ImGui::EndMenu();
        }
        m_showFileMenu = false;
    }
}

void ProfessionalToolbar::renderViewSection() {
    ImGui::SameLine();
    if (ImGui::Button("🔄 Reset View")) {
        if (m_viewResetCallback) m_viewResetCallback();
    }
    ImGui::SameLine();
    if (ImGui::Button("🎯 Center")) {
        // Center model
    }
    ImGui::SameLine();
    if (ImGui::Button("🔍 Fit")) {
        // Fit to screen
    }
}

void ProfessionalToolbar::renderPrintSection() {
    ImGui::SameLine();
    ImGui::BeginDisabled(!false); // TODO: Check if model loaded
    if (ImGui::Button("🔄 Slice")) {
        if (m_sliceCallback) m_sliceCallback();
    }
    ImGui::SameLine();
    if (ImGui::Button("🖨️ Export G-Code")) {
        if (m_exportCallback) m_exportCallback();
    }
    ImGui::EndDisabled();
}

void ProfessionalToolbar::renderToolsSection() {
    ImGui::SameLine();
    if (ImGui::Button("🔧 Settings")) {
        if (m_settingsCallback) m_settingsCallback();
    }
    ImGui::SameLine();
    if (ImGui::Button("📊 Metrics")) {
        // Show metrics panel
    }
}

void ProfessionalToolbar::renderHelpSection() {
    ImGui::SameLine();
    if (ImGui::Button("?")) {
        // Show help
    }
}

bool ProfessionalToolbar::renderMenuButton(const std::string& icon, const std::string& label, bool& isOpen) {
    bool clicked = false;
    ImVec2 buttonSize = ImGui::CalcTextSize((icon + " " + label).c_str());
    buttonSize.x += 20.0f;
    buttonSize.y = 30.0f;

    if (ImGui::Button((icon + " " + label).c_str(), buttonSize)) {
        clicked = true;
    }

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%s menu", label.c_str());
    }

    return clicked;
}

void ProfessionalToolbar::addAction(const ToolbarAction& action) {
    m_actions.push_back(action);
}

void ProfessionalToolbar::addSeparator() {
    m_actions.push_back({"", "", "", nullptr, false, true});
}

void ProfessionalToolbar::enableAction(const std::string& label, bool enabled) {
    for (auto& action : m_actions) {
        if (action.label == label) {
            action.enabled = enabled;
            break;
        }
    }
}

void ProfessionalToolbar::setFileOpenCallback(std::function<void(const std::string&)> callback) {
    m_fileOpenCallback = callback;
}

void ProfessionalToolbar::setFileSaveCallback(std::function<void()> callback) {
    m_fileSaveCallback = callback;
}

void ProfessionalToolbar::setSliceCallback(std::function<void()> callback) {
    m_sliceCallback = callback;
}

void ProfessionalToolbar::setExportCallback(std::function<void()> callback) {
    m_exportCallback = callback;
}

void ProfessionalToolbar::setViewResetCallback(std::function<void()> callback) {
    m_viewResetCallback = callback;
}

void ProfessionalToolbar::setSettingsCallback(std::function<void()> callback) {
    m_settingsCallback = callback;
}

} // namespace gui
} // namespace turbo_snail