#include "imgui.h"
#include "../../config/settings.h" // Include your settings header

// Assume 'g_Settings' is a global struct holding all slicer settings
extern SlicerSettings g_Settings;

void render_settings_panel() {
    // Define the style for our floating panel
    ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.35f); // Transparent background

    // Create the window
    ImGui::Begin("Quality");

    // Helper to align values to the right
    float value_column_width = 100.0f;
    
    // Layer Height
    ImGui::Text("Layer height");
    ImGui::SameLine(ImGui::GetWindowWidth() - value_column_width);
    ImGui::InputFloat("##layer_height", &g_Settings.layer_height, 0.01f, 0.1f, "%.2f mm");

    // Seam Position (Dropdown)
    const char* items[] = { "aligned", "nearest", "random", "back" };
    ImGui::Text("Seam position");
    ImGui::SameLine(ImGui::GetWindowWidth() - value_column_width);
    ImGui::Combo("##seam", &g_Settings.seam_position, items, IM_ARRAYSIZE(items));
    
    // Scarf Joint (Toggle)
    ImGui::Checkbox("Scarf joint", &g_Settings.scarf_joint_enabled);

    ImGui::End();
}
