#include "minimal_sidebar.hpp"
#include "minimal_settings.hpp"
#include "../../engine/config/print_config.hpp"
#include <imgui.h>
#include <commdlg.h>

namespace turbo_snail {
namespace gui {

void render_minimal_sidebar(float sidebar_width, 
                           std::unique_ptr<MinimalSettingsManager>& settings_manager,
                           HWND hwnd,
                           std::function<void(const std::string&)> on_model_loaded) {
    
    // Make sidebar resizable with scroll support for settings
    ImGui::BeginChild("MinimalSidebar", ImVec2(sidebar_width, 0), true);
    
    // Clean minimal header
    ImGui::SetCursorPosY(10.0f);
    ImGui::SetCursorPosX(15.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::Text("TURBO SNAIL");
    ImGui::PopStyleColor();
    
    ImGui::Spacing();
    
    // Single Load Model button (clean and functional)
    if (ImGui::Button("📁 Load Model", ImVec2(sidebar_width - 30.0f, 30.0f))) {
        // Open Windows file dialog
        OPENFILENAMEA ofn;
        char szFile[260] = {0};
        
        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = szFile;
        ofn.nMaxFile = sizeof(szFile);
        ofn.lpstrFilter = "3D Models\0*.stl;*.obj;*.3mf;*.ply\0STL Files\0*.stl\0OBJ Files\0*.obj\0All Files\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrFileTitle = NULL;
        ofn.nMaxFileTitle = 0;
        ofn.lpstrInitialDir = NULL;
        ofn.lpstrTitle = "Select 3D Model File";
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
        
        if (GetOpenFileNameA(&ofn) == TRUE) {
            if (on_model_loaded) {
                on_model_loaded(std::string(szFile));
            }
        }
    }
    
    ImGui::Separator();
    
    // ═══════════════════════════════════════════════════════════
    // MINIMAL TEXT-BASED SETTINGS - PRIMARY FOCUS
    // Complete OrcaSlicer parity with clean, professional design
    // ═══════════════════════════════════════════════════════════
    
    if (settings_manager) {
        settings_manager->render_settings_panel();
    } else {
        ImGui::Text("Settings manager not available");
    }
    
    ImGui::EndChild();
}

} // namespace gui
} // namespace turbo_snail