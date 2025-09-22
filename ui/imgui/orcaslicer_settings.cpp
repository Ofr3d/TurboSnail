#include "orcaslicer_settings.hpp"
#include "../../utils/logging.hpp"
#include <imgui.h>
#include <algorithm>

namespace turbo_snail {
namespace gui {
namespace orca_settings {

// Material profiles database
const std::vector<MaterialProfile> g_material_profiles = {
    {"PLA", 190.0f, 220.0f, 210.0f, 50.0f, 70.0f, 60.0f, 100.0f, 1.0f, false},
    {"PETG", 220.0f, 250.0f, 235.0f, 70.0f, 90.0f, 80.0f, 50.0f, 1.5f, false},
    {"ABS", 230.0f, 260.0f, 245.0f, 90.0f, 110.0f, 100.0f, 30.0f, 2.0f, true},
    {"TPU", 210.0f, 230.0f, 220.0f, 40.0f, 60.0f, 50.0f, 60.0f, 0.5f, false}
};

OrcaSlicerSettingsPanel::OrcaSlicerSettingsPanel() {
    LoadDefaultPresets();
}

OrcaSlicerSettingsPanel::~OrcaSlicerSettingsPanel() {
}

void OrcaSlicerSettingsPanel::Render() {
    if (ImGui::Begin("OrcaSlicer Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        
        // Preset selection at the top
        ImGui::Text("Quality Preset:");
        ImGui::SameLine();
        if (ImGui::BeginCombo("##preset", settings_.current_preset.c_str())) {
            for (const auto& preset : presets_) {
                bool is_selected = (settings_.current_preset == preset.first);
                if (ImGui::Selectable(preset.first.c_str(), is_selected)) {
                    LoadPreset(preset.first);
                }
                if (is_selected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }
        
        ImGui::Separator();
        
        // Tabbed interface
        if (ImGui::BeginTabBar("SettingsTabs")) {
            if (ImGui::BeginTabItem("Quality")) {
                RenderQualityTab();
                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Speed")) {
                RenderSpeedTab();
                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Support")) {
                RenderSupportTab();
                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Material")) {
                RenderMaterialTab();
                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Cooling")) {
                RenderCoolingTab();
                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Advanced")) {
                RenderAdvancedTab();
                ImGui::EndTabItem();
            }
            
            ImGui::EndTabBar();
        }
        
        ImGui::Separator();
        
        // Action buttons
        if (ImGui::Button("Apply Settings")) {
            TURBO_LOG_INFO("Applying OrcaSlicer settings");
            // Settings are automatically applied through GetSettings()
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset to Defaults")) {
            LoadPreset("Standard");
            TURBO_LOG_INFO("Reset settings to Standard preset");
        }
        ImGui::SameLine();
        if (ImGui::Button("Save as Preset...")) {
            ImGui::OpenPopup("SavePreset");
        }
        
        // Save preset modal
        if (ImGui::BeginPopupModal("SavePreset", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Enter preset name:");
            ImGui::InputText("##presetname", preset_name_buffer_, sizeof(preset_name_buffer_));
            
            if (ImGui::Button("Save")) {
                if (strlen(preset_name_buffer_) > 0) {
                    SavePreset(preset_name_buffer_);
                    ImGui::CloseCurrentPopup();
                    memset(preset_name_buffer_, 0, sizeof(preset_name_buffer_));
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
                memset(preset_name_buffer_, 0, sizeof(preset_name_buffer_));
            }
            ImGui::EndPopup();
        }
    }
    ImGui::End();
}

void OrcaSlicerSettingsPanel::RenderQualityTab() {
    ImGui::Text("Layer Settings");
    ImGui::Separator();
    
    // Layer Height
    ImGui::SliderFloat("Layer Height (mm)", &settings_.layer_height, 0.05f, 0.8f, "%.3f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Primary quality vs speed trade-off\\n0.1mm = high quality\\n0.2mm = standard\\n0.3mm = draft");
    }
    
    // Initial Layer Height
    ImGui::SliderFloat("Initial Layer Height (mm)", &settings_.initial_layer_height, 0.1f, 0.6f, "%.3f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("First layer height for better bed adhesion");
    }
    
    ImGui::Spacing();
    ImGui::Text("Wall Settings");
    ImGui::Separator();
    
    // Wall Loops
    ImGui::SliderInt("Wall Loops", &settings_.wall_loops, 1, 10);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Number of perimeter walls\\nMore walls = stronger parts");
    }
    
    // Top/Bottom Layers
    ImGui::SliderInt("Top Layers", &settings_.top_layers, 2, 10);
    ImGui::SliderInt("Bottom Layers", &settings_.bottom_layers, 2, 10);
    
    ImGui::Spacing();
    ImGui::Text("Infill Settings");
    ImGui::Separator();
    
    // Infill Density
    ImGui::SliderFloat("Infill Density (%)", &settings_.infill_density, 0.0f, 100.0f, "%.1f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("10-20% functional, 5-15% decorative, 30-100% mechanical");
    }
    
    // Infill Pattern
    const char* infill_patterns[] = {"Rectilinear", "Grid", "Triangular", "Stars", "Cubic", "Line", "Honeycomb", "3D Honeycomb", "Gyroid", "Hilbert Curve"};
    ImGui::Combo("Infill Pattern", &settings_.infill_pattern, infill_patterns, IM_ARRAYSIZE(infill_patterns));
    
    // Infill Overlap
    ImGui::SliderFloat("Infill Overlap (%)", &settings_.infill_overlap, 0.0f, 50.0f, "%.1f");
}

void OrcaSlicerSettingsPanel::RenderSpeedTab() {
    ImGui::Text("Print Speeds");
    ImGui::Separator();
    
    // Wall Speeds
    ImGui::SliderFloat("Outer Wall Speed (mm/s)", &settings_.outer_wall_speed, 10.0f, 80.0f, "%.1f");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Most critical for surface quality");
    }
    
    ImGui::SliderFloat("Inner Wall Speed (mm/s)", &settings_.inner_wall_speed, 20.0f, 150.0f, "%.1f");
    ImGui::SliderFloat("Sparse Infill Speed (mm/s)", &settings_.sparse_infill_speed, 50.0f, 300.0f, "%.1f");
    ImGui::SliderFloat("Solid Infill Speed (mm/s)", &settings_.solid_infill_speed, 30.0f, 200.0f, "%.1f");
    ImGui::SliderFloat("Top Surface Speed (mm/s)", &settings_.top_surface_speed, 15.0f, 80.0f, "%.1f");
    
    ImGui::Spacing();
    ImGui::Text("Movement Speeds");
    ImGui::Separator();
    
    ImGui::SliderFloat("Travel Speed (mm/s)", &settings_.travel_speed, 100.0f, 500.0f, "%.1f");
    ImGui::SliderFloat("First Layer Speed (mm/s)", &settings_.first_layer_speed, 5.0f, 30.0f, "%.1f");
    
    ImGui::Spacing();
    ImGui::Text("Acceleration Settings");
    ImGui::Separator();
    
    ImGui::SliderFloat("Default Acceleration (mm/s²)", &settings_.default_acceleration, 500.0f, 5000.0f, "%.0f");
    ImGui::SliderFloat("Outer Wall Acceleration (mm/s²)", &settings_.outer_wall_acceleration, 300.0f, 2000.0f, "%.0f");
    ImGui::SliderFloat("Travel Acceleration (mm/s²)", &settings_.travel_acceleration, 1000.0f, 10000.0f, "%.0f");
    ImGui::SliderFloat("First Layer Acceleration (mm/s²)", &settings_.first_layer_acceleration, 200.0f, 1000.0f, "%.0f");
}

void OrcaSlicerSettingsPanel::RenderSupportTab() {
    ImGui::Checkbox("Enable Support Material", &settings_.enable_support);
    
    if (settings_.enable_support) {
        ImGui::Separator();
        
        ImGui::SliderFloat("Support Threshold (°)", &settings_.support_threshold, 30.0f, 70.0f, "%.1f");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Overhang angle requiring support");
        }
        
        ImGui::SliderFloat("Support Density (%)", &settings_.support_density, 5.0f, 30.0f, "%.1f");
        
        ImGui::Spacing();
        ImGui::Text("Support Clearance");
        ImGui::Separator();
        
        ImGui::SliderFloat("XY Distance (mm)", &settings_.support_xy_distance, 0.2f, 2.0f, "%.2f");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Horizontal gap between support and part");
        }
        
        ImGui::SliderFloat("Z Distance (mm)", &settings_.support_z_distance, 0.1f, 0.5f, "%.2f");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Vertical gap between support and part");
        }
    }
}

void OrcaSlicerSettingsPanel::RenderMaterialTab() {
    // Material Type Selection
    ImGui::Text("Material Type:");
    ImGui::SameLine();
    if (ImGui::BeginCombo("##material", settings_.material_type.c_str())) {
        for (const auto& material : g_material_profiles) {
            bool is_selected = (settings_.material_type == material.name);
            if (ImGui::Selectable(material.name.c_str(), is_selected)) {
                settings_.material_type = material.name;
                // Auto-update temperatures based on material
                settings_.nozzle_temperature = material.nozzle_temp_default;
                settings_.bed_temperature = material.bed_temp_default;
                settings_.max_fan_speed = material.max_fan_speed;
                settings_.retraction_length = material.retraction_length;
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    
    ImGui::Separator();
    ImGui::Text("Temperature Settings");
    ImGui::Separator();
    
    // Find current material profile for limits
    const MaterialProfile* current_material = nullptr;
    for (const auto& mat : g_material_profiles) {
        if (mat.name == settings_.material_type) {
            current_material = &mat;
            break;
        }
    }
    
    if (current_material) {
        ImGui::SliderFloat("Nozzle Temperature (°C)", &settings_.nozzle_temperature, 
                          current_material->nozzle_temp_min, current_material->nozzle_temp_max, "%.0f");
        ImGui::SliderFloat("Bed Temperature (°C)", &settings_.bed_temperature,
                          current_material->bed_temp_min, current_material->bed_temp_max, "%.0f");
        
        if (current_material->requires_enclosure) {
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "⚠ This material requires an enclosure");
        }
    } else {
        // Generic ranges
        ImGui::SliderFloat("Nozzle Temperature (°C)", &settings_.nozzle_temperature, 180.0f, 300.0f, "%.0f");
        ImGui::SliderFloat("Bed Temperature (°C)", &settings_.bed_temperature, 0.0f, 120.0f, "%.0f");
    }
    
    ImGui::SliderFloat("First Layer Temp Offset (°C)", &settings_.first_layer_temp_offset, 0.0f, 20.0f, "%.0f");
    
    ImGui::Spacing();
    ImGui::Text("Flow Settings");
    ImGui::Separator();
    
    ImGui::SliderFloat("Flow Ratio (%)", &settings_.flow_ratio, 80.0f, 120.0f, "%.1f");
    ImGui::SliderFloat("First Layer Flow (%)", &settings_.first_layer_flow, 90.0f, 110.0f, "%.1f");
    
    ImGui::Spacing();
    ImGui::Text("Retraction Settings");
    ImGui::Separator();
    
    ImGui::SliderFloat("Retraction Length (mm)", &settings_.retraction_length, 0.5f, 8.0f, "%.2f");
    ImGui::SliderFloat("Retraction Speed (mm/s)", &settings_.retraction_speed, 20.0f, 80.0f, "%.1f");
    ImGui::SliderFloat("Z-Hop Height (mm)", &settings_.z_hop_height, 0.0f, 2.0f, "%.2f");
}

void OrcaSlicerSettingsPanel::RenderCoolingTab() {
    ImGui::Checkbox("Enable Part Cooling", &settings_.enable_cooling);
    
    if (settings_.enable_cooling) {
        ImGui::Separator();
        
        ImGui::SliderFloat("Maximum Fan Speed (%)", &settings_.max_fan_speed, 0.0f, 100.0f, "%.0f");
        ImGui::SliderFloat("Minimum Fan Speed (%)", &settings_.min_fan_speed, 0.0f, 50.0f, "%.0f");
        ImGui::SliderInt("Disable Fan First Layers", &settings_.disable_fan_first_layers, 1, 5);
        
        // Material-specific fan speed recommendations
        if (settings_.material_type == "PLA") {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "✓ PLA: 80-100%% fan recommended");
        } else if (settings_.material_type == "PETG") {
            ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.0f, 1.0f), "⚠ PETG: 30-50%% fan recommended");
        } else if (settings_.material_type == "ABS") {
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "⚠ ABS: 10-30%% fan recommended");
        } else if (settings_.material_type == "TPU") {
            ImGui::TextColored(ImVec4(0.0f, 0.8f, 1.0f, 1.0f), "ℹ TPU: 20-60%% fan recommended");
        }
    }
}

void OrcaSlicerSettingsPanel::RenderAdvancedTab() {
    ImGui::Text("Advanced Features");
    ImGui::Separator();
    
    // Ironing
    ImGui::Checkbox("Enable Ironing", &settings_.enable_ironing);
    if (settings_.enable_ironing) {
        ImGui::Indent();
        ImGui::SliderFloat("Ironing Flow Rate (%)", &settings_.ironing_flow_rate, 5.0f, 20.0f, "%.1f");
        ImGui::SliderFloat("Ironing Speed (mm/s)", &settings_.ironing_speed, 10.0f, 50.0f, "%.1f");
        ImGui::Unindent();
    }
    
    ImGui::Spacing();
    
    // Fuzzy Skin
    ImGui::Checkbox("Enable Fuzzy Skin", &settings_.enable_fuzzy_skin);
    if (settings_.enable_fuzzy_skin) {
        ImGui::Indent();
        ImGui::SliderFloat("Fuzzy Skin Thickness (mm)", &settings_.fuzzy_skin_thickness, 0.1f, 1.0f, "%.2f");
        ImGui::SliderFloat("Fuzzy Skin Density (%)", &settings_.fuzzy_skin_density, 5.0f, 50.0f, "%.1f");
        ImGui::Unindent();
    }
    
    ImGui::Spacing();
    ImGui::Text("Seam Settings");
    ImGui::Separator();
    
    const char* seam_positions[] = {"Random", "Nearest", "Aligned", "Rear"};
    ImGui::Combo("Seam Position", &settings_.seam_position, seam_positions, IM_ARRAYSIZE(seam_positions));
    
    const char* corner_preferences[] = {"None", "Inner Corners", "Outer Corners"};
    ImGui::Combo("Corner Preference", &settings_.seam_corner_preference, corner_preferences, IM_ARRAYSIZE(corner_preferences));
}

void OrcaSlicerSettingsPanel::LoadDefaultPresets() {
    // Ultra Quality (0.1mm)
    OrcaSlicerSettings ultra;
    ultra.current_preset = "Ultra Quality";
    ultra.layer_height = 0.1f;
    ultra.outer_wall_speed = 30.0f;
    ultra.inner_wall_speed = 60.0f;
    ultra.sparse_infill_speed = 80.0f;
    ultra.top_surface_speed = 30.0f;
    presets_["Ultra Quality"] = ultra;
    
    // High Quality (0.15mm) 
    OrcaSlicerSettings high;
    high.current_preset = "High Quality";
    high.layer_height = 0.15f;
    high.outer_wall_speed = 40.0f;
    high.inner_wall_speed = 80.0f;
    high.sparse_infill_speed = 100.0f;
    high.top_surface_speed = 40.0f;
    presets_["High Quality"] = high;
    
    // Standard Quality (0.2mm) - Default
    OrcaSlicerSettings standard;
    standard.current_preset = "Standard";
    standard.layer_height = 0.2f;
    standard.outer_wall_speed = 50.0f;
    standard.inner_wall_speed = 100.0f;
    standard.sparse_infill_speed = 120.0f;
    standard.top_surface_speed = 50.0f;
    presets_["Standard"] = standard;
    
    // Fast Print (0.25mm)
    OrcaSlicerSettings fast;
    fast.current_preset = "Fast Print";
    fast.layer_height = 0.25f;
    fast.outer_wall_speed = 60.0f;
    fast.inner_wall_speed = 120.0f;
    fast.sparse_infill_speed = 150.0f;
    fast.top_surface_speed = 60.0f;
    presets_["Fast Print"] = fast;
    
    // Draft Quality (0.3mm)
    OrcaSlicerSettings draft;
    draft.current_preset = "Draft Quality";
    draft.layer_height = 0.3f;
    draft.outer_wall_speed = 70.0f;
    draft.inner_wall_speed = 140.0f;
    draft.sparse_infill_speed = 200.0f;
    draft.top_surface_speed = 70.0f;
    presets_["Draft Quality"] = draft;
    
    // Load standard as default
    settings_ = standard;
}

void OrcaSlicerSettingsPanel::LoadPreset(const std::string& preset_name) {
    auto it = presets_.find(preset_name);
    if (it != presets_.end()) {
        settings_ = it->second;
        TURBO_LOG_INFO("Loaded preset: {}", preset_name);
    }
}

void OrcaSlicerSettingsPanel::SavePreset(const std::string& preset_name) {
    settings_.current_preset = preset_name;
    presets_[preset_name] = settings_;
    TURBO_LOG_INFO("Saved preset: {}", preset_name);
}

turbo_snail::config::PrintConfig OrcaSlicerSettingsPanel::ToInternalConfig() const {
    turbo_snail::config::PrintConfig config;
    
    // Map OrcaSlicer settings to internal format
    config.layer_height = settings_.layer_height;
    config.print_speed = settings_.outer_wall_speed;
    config.infill_density = settings_.infill_density / 100.0f;
    config.nozzle_temperature = settings_.nozzle_temperature;
    config.bed_temperature = settings_.bed_temperature;
    config.wall_loops = settings_.wall_loops;
    config.top_layers = settings_.top_layers;
    config.bottom_layers = settings_.bottom_layers;
    config.enable_support = settings_.enable_support;
    config.support_threshold = settings_.support_threshold;
    config.retraction_length = settings_.retraction_length;
    config.retraction_speed = settings_.retraction_speed;
    
    return config;
}

} // namespace orca_settings
} // namespace gui
} // namespace turbo_snail