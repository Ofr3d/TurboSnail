/**
 * @file settings_panel.cpp
 * @brief Implementation of settings panel component
 */

#include "settings_panel.hpp"
#include <imgui.h>
#include <iostream>
#include <algorithm>
#include <sstream>

namespace turbo_snail {

SettingsPanel::SettingsPanel()
    : show_advanced_settings_(false), show_presets_panel_(true),
      presets_modified_(false), current_material_index_(0),
      current_quality_index_(0), current_printer_index_(0) {

    initialize_presets();
}

SettingsPanel::~SettingsPanel() {
    // Cleanup handled automatically
}

void SettingsPanel::initialize_presets() {
    // Initialize default material presets
    material_presets_ = {
        {"PLA Standard", "PLA", 210.0f, 60.0f, 60.0f, ImVec4(1.0f, 0.2f, 0.2f, 1.0f)},
        {"ABS Standard", "ABS", 250.0f, 100.0f, 50.0f, ImVec4(0.2f, 0.2f, 0.8f, 1.0f)},
        {"PETG Standard", "PETG", 230.0f, 80.0f, 50.0f, ImVec4(0.8f, 0.6f, 0.2f, 1.0f)},
        {"TPU Flexible", "TPU", 220.0f, 50.0f, 30.0f, ImVec4(0.6f, 0.2f, 0.8f, 1.0f)},
        {"ASA", "ASA", 260.0f, 100.0f, 45.0f, ImVec4(0.2f, 0.6f, 0.8f, 1.0f)}
    };

    // Initialize default quality presets
    quality_presets_ = {
        {"Extra Fine", 0.08f, 15.0f, 3, 0.12f},
        {"Fine", 0.12f, 20.0f, 3, 0.16f},
        {"Standard", 0.20f, 20.0f, 2, 0.24f},
        {"Draft", 0.28f, 15.0f, 2, 0.32f},
        {"Fast Draft", 0.32f, 10.0f, 1, 0.36f}
    };

    // Initialize default printer profiles
    printer_profiles_ = {
        {"Generic FDM", "Generic", 220.0f, 220.0f, 250.0f, "0.4mm"},
        {"Prusa i3 MK4", "Prusa", 250.0f, 210.0f, 220.0f, "0.4mm"},
        {"Bambu Lab A1", "Bambu Lab", 256.0f, 256.0f, 256.0f, "0.4mm"},
        {"Creality Ender 3", "Creality", 220.0f, 220.0f, 250.0f, "0.4mm"},
        {"Anycubic Kobra", "Anycubic", 235.0f, 235.0f, 250.0f, "0.4mm"}
    };

    // Set current presets
    current_material_ = material_presets_[0];
    current_quality_ = quality_presets_[2]; // Standard quality
    current_printer_ = printer_profiles_[0];
}

bool SettingsPanel::render(float width, float height, SliceSettings& settings,
                            bool model_loaded, bool slicing_in_progress, bool slicing_complete) {
    bool settings_modified = false;

    // Update current settings reference
    current_settings_ = settings;

    // Begin settings panel
    ImGui::BeginChild("SettingsPanel", ImVec2(width, height), true);

    // Header with preset toggle
    ImGui::AlignTextToFramePadding();
    ImGui::Text("⚙️ Print Settings");
    ImGui::SameLine();
    if (ImGui::Button(show_presets_panel_ ? "📋 Hide Presets" : "📋 Show Presets")) {
        show_presets_panel_ = !show_presets_panel_;
    }
    ImGui::SameLine();
    if (ImGui::Button(show_advanced_settings_ ? "🔧 Hide Advanced" : "🔧 Show Advanced")) {
        show_advanced_settings_ = !show_advanced_settings_;
    }

    ImGui::Separator();

    // Show presets panel if enabled
    if (show_presets_panel_) {
        if (render_quality_presets(settings)) settings_modified = true;
        ImGui::Separator();
        if (render_material_presets(settings)) settings_modified = true;
        ImGui::Separator();
        render_printer_profile();
        ImGui::Separator();
    }

    // Basic settings
    if (render_basic_settings(settings)) settings_modified = true;
    ImGui::Separator();

    // Advanced settings (optional)
    if (show_advanced_settings_) {
        // Create tabs for organizing advanced settings
        static int current_tab = 0;
        const char* tab_names[] = {"General", "Extrusion", "Motion", "Surface", "Cooling", "Multi-Material"};

        if (ImGui::BeginTabBar("AdvancedSettingsTabs")) {
            for (int i = 0; i < IM_ARRAYSIZE(tab_names); i++) {
                if (ImGui::TabItem(tab_names[i])) {
                    current_tab = i;
                }
            }
            ImGui::EndTabBar();
        }

        ImGui::Separator();

        // Render the current tab content
        switch (current_tab) {
            case 0: // General
                if (render_advanced_settings(settings)) settings_modified = true;
                break;
            case 1: // Extrusion
                if (render_extrusion_settings(settings)) settings_modified = true;
                break;
            case 2: // Motion
                if (render_motion_settings(settings)) settings_modified = true;
                break;
            case 3: // Surface
                if (render_surface_settings(settings)) settings_modified = true;
                break;
            case 4: // Cooling
                if (render_cooling_settings(settings)) settings_modified = true;
                break;
            case 5: // Multi-Material
                if (render_multimaterial_settings(settings)) settings_modified = true;
                break;
        }
        ImGui::Separator();
    }

    // Action buttons
    render_action_buttons(model_loaded, slicing_in_progress, slicing_complete);

    ImGui::EndChild();

    return settings_modified;
}

bool SettingsPanel::render_basic_settings(SliceSettings& settings) {
    bool modified = false;
    ImGui::Text("📐 Basic Settings");

    // Layer height
    if (ImGui::SliderFloat("Layer Height (mm)", &settings.layer_height, 0.05f, 0.5f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Infill percentage
    if (ImGui::SliderFloat("Infill (%)", &settings.infill_percentage, 5.0f, 100.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Print speed
    if (ImGui::SliderFloat("Print Speed (mm/s)", &settings.print_speed, 20.0f, 150.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Quick material selection
    const char* materials[] = {"PLA", "ABS", "PETG", "TPU", "ASA"};
    static int current_material_type = 0;

    ImGui::Text("Material Type:");
    ImGui::SameLine();
    if (ImGui::Combo("##MaterialType", &current_material_type, materials, IM_ARRAYSIZE(materials))) {
        // Auto-adjust temperatures based on material type
        switch (current_material_type) {
            case 0: // PLA
                settings.nozzle_temp = 210.0f;
                settings.bed_temp = 60.0f;
                break;
            case 1: // ABS
                settings.nozzle_temp = 250.0f;
                settings.bed_temp = 100.0f;
                break;
            case 2: // PETG
                settings.nozzle_temp = 230.0f;
                settings.bed_temp = 80.0f;
                break;
            case 3: // TPU
                settings.nozzle_temp = 220.0f;
                settings.bed_temp = 50.0f;
                break;
            case 4: // ASA
                settings.nozzle_temp = 260.0f;
                settings.bed_temp = 100.0f;
                break;
        }
        modified = true;
        presets_modified_ = true;
    }

    return modified;
}

bool SettingsPanel::render_quality_presets(SliceSettings& settings) {
    bool modified = false;
    ImGui::Text("🎯 Quality Presets");

    // Create combo box for quality presets
    std::vector<const char*> preset_names;
    for (const auto& preset : quality_presets_) {
        preset_names.push_back(preset.name.c_str());
    }

    if (ImGui::Combo("Quality Preset", &current_quality_index_, preset_names.data(), static_cast<int>(preset_names.size()))) {
        apply_quality_preset(quality_presets_[current_quality_index_], settings);
        modified = true;
        presets_modified_ = true;
    }

    // Show preset details
    const auto& current_preset = quality_presets_[current_quality_index_];
    ImGui::Text("Layer: %.2fmm | Infill: %.0f%% | Shells: %d",
                current_preset.layer_height, current_preset.infill_percentage, current_preset.shell_count);

    // Quick apply buttons for common presets
    ImGui::Text("Quick Select:");
    ImGui::SameLine();
    if (ImGui::SmallButton("Fast")) {
        current_quality_index_ = 4; // Fast Draft
        apply_quality_preset(quality_presets_[current_quality_index_], settings);
        modified = true;
        presets_modified_ = true;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Standard")) {
        current_quality_index_ = 2; // Standard
        apply_quality_preset(quality_presets_[current_quality_index_], settings);
        modified = true;
        presets_modified_ = true;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Quality")) {
        current_quality_index_ = 1; // Fine
        apply_quality_preset(quality_presets_[current_quality_index_], settings);
        modified = true;
        presets_modified_ = true;
    }

    return modified;
}

bool SettingsPanel::render_material_presets(SliceSettings& settings) {
    bool modified = false;
    ImGui::Text("🧪 Material Presets");

    // Create combo box for material presets
    std::vector<const char*> material_names;
    for (const auto& preset : material_presets_) {
        material_names.push_back(preset.name.c_str());
    }

    if (ImGui::Combo("Material Preset", &current_material_index_, material_names.data(), static_cast<int>(material_names.size()))) {
        apply_material_preset(material_presets_[current_material_index_], settings);
        modified = true;
        presets_modified_ = true;
    }

    // Show material details
    const auto& current_mat = material_presets_[current_material_index_];
    ImGui::Text("Nozzle: %.0f°C | Bed: %.0f°C | Speed: %.0fmm/s",
                current_mat.nozzle_temp, current_mat.bed_temp, current_mat.print_speed);

    // Temperature controls
    if (ImGui::SliderFloat("Nozzle Temp (°C)", &settings.nozzle_temp, 180.0f, 280.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Bed Temp (°C)", &settings.bed_temp, 40.0f, 120.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    return modified;
}

void SettingsPanel::render_printer_profile() {
    ImGui::Text("🖨️ Printer Profile");

    // Create combo box for printer profiles
    std::vector<const char*> printer_names;
    for (const auto& profile : printer_profiles_) {
        printer_names.push_back(profile.name.c_str());
    }

    ImGui::Combo("Printer", &current_printer_index_, printer_names.data(), static_cast<int>(printer_names.size()));

    // Show printer details
    const auto& current_prof = printer_profiles_[current_printer_index_];
    ImGui::Text("Build Volume: %.0f×%.0f×%.0f mm | Nozzle: %s",
                current_prof.build_volume_x, current_prof.build_volume_y, current_prof.build_volume_z,
                current_prof.nozzle_diameter.c_str());

    // Show nozzle diameter warning for different materials
    if (current_material_.material_type == "TPU" && current_prof.nozzle_diameter != "0.4mm") {
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "⚠️ TPU recommended with 0.4mm+ nozzle");
    }
}

bool SettingsPanel::render_advanced_settings(SliceSettings& settings) {
    bool modified = false;
    ImGui::Text("🔧 Advanced Settings");

    // Shell count
    if (ImGui::SliderInt("Shell Count", &settings.shell_count, 1, 5)) {
        modified = true;
        presets_modified_ = true;
    }

    // First layer height
    if (ImGui::SliderFloat("First Layer Height (mm)", &settings.first_layer_height, 0.1f, 0.8f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Brim width
    if (ImGui::SliderFloat("Brim Width (mm)", &settings.brim_width, 0.0f, 20.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Support settings
    if (ImGui::Checkbox("Enable Supports", &settings.support_enabled)) {
        modified = true;
        presets_modified_ = true;
    }

    if (settings.support_enabled) {
        ImGui::Indent();
        ImGui::Text("Support settings would go here");
        ImGui::Unindent();
    }

    // Infill pattern selection
    const char* infill_patterns[] = {"Grid", "Lines", "Honeycomb", "Gyroid", "3D Infill"};
    static int current_infill_pattern = 0;
    if (ImGui::Combo("Infill Pattern", &current_infill_pattern, infill_patterns, IM_ARRAYSIZE(infill_patterns))) {
        modified = true;
        presets_modified_ = true;
    }

    return modified;
}

void SettingsPanel::render_action_buttons(bool model_loaded, bool slicing_in_progress, bool slicing_complete) {
    ImGui::Separator();

    // Slice button
    if (!model_loaded) {
        ImGui::BeginDisabled();
    }

    if (slicing_in_progress) {
        ImGui::Button("🔄 Slicing...", ImVec2(-1, 40));
    } else if (slicing_complete) {
        if (ImGui::Button("✅ Slicing Complete", ImVec2(-1, 40))) {
            // Could show slice results dialog
        }
    } else {
        if (ImGui::Button("🔪 Slice Model", ImVec2(-1, 40))) {
            if (slice_callback_) {
                slice_callback_();
            }
        }
    }

    if (!model_loaded) {
        ImGui::EndDisabled();
    }

    ImGui::Separator();

    // Export button
    if (!slicing_complete) {
        ImGui::BeginDisabled();
    }

    if (ImGui::Button("💾 Export G-Code", ImVec2(-1, 30))) {
        if (export_callback_) {
            export_callback_();
        }
    }

    if (!slicing_complete) {
        ImGui::EndDisabled();
    }

    // Presets warning
    if (presets_modified_) {
        ImGui::Separator();
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "⚠️ Settings modified from presets");
        if (ImGui::SmallButton("Reset to Selected Presets")) {
            // Re-apply current presets
            apply_quality_preset(quality_presets_[current_quality_index_], settings);
            apply_material_preset(material_presets_[current_material_index_], settings);
            presets_modified_ = false;
        }
    }
}

void SettingsPanel::apply_quality_preset(const QualityPreset& preset, SliceSettings& settings) {
    settings.layer_height = preset.layer_height;
    settings.infill_percentage = preset.infill_percentage;
    settings.shell_count = preset.shell_count;
    settings.first_layer_height = preset.first_layer_height;
    current_quality_ = preset;
}

void SettingsPanel::apply_material_preset(const MaterialPreset& preset, SliceSettings& settings) {
    settings.nozzle_temp = preset.nozzle_temp;
    settings.bed_temp = preset.bed_temp;
    settings.print_speed = preset.print_speed;
    current_material_ = preset;
}

void SettingsPanel::add_material_preset(const MaterialPreset& preset) {
    material_presets_.push_back(preset);
}

void SettingsPanel::add_quality_preset(const QualityPreset& preset) {
    quality_presets_.push_back(preset);
}

void SettingsPanel::add_printer_profile(const PrinterProfile& profile) {
    printer_profiles_.push_back(profile);
}

void SettingsPanel::set_material_preset(const std::string& preset_name) {
    for (size_t i = 0; i < material_presets_.size(); ++i) {
        if (material_presets_[i].name == preset_name) {
            current_material_index_ = static_cast<int>(i);
            current_material_ = material_presets_[i];
            break;
        }
    }
}

void SettingsPanel::set_quality_preset(const std::string& preset_name) {
    for (size_t i = 0; i < quality_presets_.size(); ++i) {
        if (quality_presets_[i].name == preset_name) {
            current_quality_index_ = static_cast<int>(i);
            current_quality_ = quality_presets_[i];
            break;
        }
    }
}

void SettingsPanel::set_printer_profile(const std::string& profile_name) {
    for (size_t i = 0; i < printer_profiles_.size(); ++i) {
        if (printer_profiles_[i].name == profile_name) {
            current_printer_index_ = static_cast<int>(i);
            current_printer_ = printer_profiles_[i];
            break;
        }
    }
}

bool SettingsPanel::render_extrusion_settings(SliceSettings& settings) {
    bool modified = false;
    ImGui::Text("🎛️ Extrusion Control");

    // Extrusion multiplier
    if (ImGui::SliderFloat("Extrusion Multiplier", &settings.extrusion_multiplier, 0.8f, 1.2f)) {
        modified = true;
        presets_modified_ = true;
    }

    // External perimeter speed
    if (ImGui::SliderFloat("External Perimeter Speed (mm/s)", &settings.external_perimeter_speed, 10.0f, 60.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // External perimeter speed factor
    if (ImGui::SliderFloat("External Perimeter Speed Factor", &settings.external_perimeter_speed_factor, 0.3f, 1.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Small perimeter settings
    if (ImGui::SliderFloat("Small Perimeter Speed (mm/s)", &settings.small_perimeter_speed, 10.0f, 40.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Small perimeter threshold
    if (ImGui::SliderFloat("Small Perimeter Threshold (mm)", &settings.small_perimeter_threshold, 3.0f, 15.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Bridge flow ratio
    if (ImGui::SliderFloat("Bridge Flow Ratio", &settings.bridge_flow_ratio, 0.8f, 1.2f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Thin walls
    if (ImGui::Checkbox("Thin Walls", &settings.thin_walls)) {
        modified = true;
        presets_modified_ = true;
    }

    if (settings.thin_walls) {
        if (ImGui::SliderFloat("Thin Walls Min Width (mm)", &settings.thin_walls_min_width, 0.3f, 1.0f)) {
            modified = true;
            presets_modified_ = true;
        }
    }

    // Gap fill
    if (ImGui::Checkbox("Gap Fill", &settings.gap_fill_enabled)) {
        modified = true;
        presets_modified_ = true;
    }

    if (settings.gap_fill_enabled) {
        if (ImGui::SliderFloat("Gap Fill Speed (mm/s)", &settings.gap_fill_speed, 15.0f, 50.0f)) {
            modified = true;
            presets_modified_ = true;
        }
    }

    return modified;
}

bool SettingsPanel::render_motion_settings(SliceSettings& settings) {
    bool modified = false;
    ImGui::Text("🚀 Motion Optimization");

    // Acceleration settings
    if (ImGui::SliderFloat("Acceleration (mm/s²)", &settings.acceleration, 100.0f, 3000.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Top Surface Acceleration (mm/s²)", &settings.top_surface_acceleration, 100.0f, 3000.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Bridge Acceleration (mm/s²)", &settings.bridge_acceleration, 100.0f, 2000.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("First Layer Acceleration (mm/s²)", &settings.first_layer_acceleration, 100.0f, 2000.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Jerk settings
    if (ImGui::SliderFloat("Jerk (mm/s)", &settings.jerk, 3.0f, 20.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Bridge Jerk (mm/s)", &settings.bridge_jerk, 2.0f, 15.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Layer time settings
    if (ImGui::SliderFloat("Minimum Layer Time (s)", &settings.minimum_layer_time, 1.0f, 30.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Minimum Cooling Layer Time (s)", &settings.minimum_cooling_layer_time, 1.0f, 30.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Slow Down Below Layer Time (s)", &settings.slow_down_below_layer_time, 1.0f, 30.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderInt("Slow Down For Layers", &settings.slow_down_for_layers, 1, 10)) {
        modified = true;
        presets_modified_ = true;
    }

    // Pressure advance
    if (ImGui::Checkbox("Pressure Advance", &settings.pressure_advance_enabled)) {
        modified = true;
        presets_modified_ = true;
    }

    if (settings.pressure_advance_enabled) {
        if (ImGui::SliderFloat("Pressure Advance Factor", &settings.pressure_advance_factor, 0.01f, 0.2f)) {
            modified = true;
            presets_modified_ = true;
        }
        if (ImGui::SliderFloat("Pressure Advance Smoothing Time (s)", &settings.pressure_advance_smoothing_time, 0.01f, 0.2f)) {
            modified = true;
            presets_modified_ = true;
        }
    }

    return modified;
}

bool SettingsPanel::render_surface_settings(SliceSettings& settings) {
    bool modified = false;
    ImGui::Text("✨ Surface Quality");

    // Seam position
    const char* seam_positions[] = {"Aligned", "Random", "Rear", "Custom"};
    if (ImGui::Combo("Seam Position", &settings.seam_position, seam_positions, IM_ARRAYSIZE(seam_positions))) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Seam Gap (mm)", &settings.seam_gap, 0.05f, 0.5f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Seam Angle Threshold (°)", &settings.seam_angle_threshold, 10.0f, 90.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Ironing
    if (ImGui::Checkbox("Ironing", &settings.ironing_enabled)) {
        modified = true;
        presets_modified_ = true;
    }

    if (settings.ironing_enabled) {
        if (ImGui::SliderFloat("Ironing Spacing (mm)", &settings.ironing_spacing, 0.05f, 0.5f)) {
            modified = true;
            presets_modified_ = true;
        }
        if (ImGui::SliderFloat("Ironing Speed (mm/s)", &settings.ironing_speed, 5.0f, 30.0f)) {
            modified = true;
            presets_modified_ = true;
        }
        if (ImGui::SliderFloat("Ironing Flow", &settings.ironing_flow, 0.8f, 1.2f)) {
            modified = true;
            presets_modified_ = true;
        }
        if (ImGui::SliderFloat("Ironing Angle (°)", &settings.ironing_angle, 0.0f, 90.0f)) {
            modified = true;
            presets_modified_ = true;
        }
    }

    // Wipe settings
    if (ImGui::Checkbox("Wipe", &settings.wipe_enabled)) {
        modified = true;
        presets_modified_ = true;
    }

    if (settings.wipe_enabled) {
        if (ImGui::SliderFloat("Wipe Distance (mm)", &settings.wipe_distance, 0.5f, 10.0f)) {
            modified = true;
            presets_modified_ = true;
        }
        if (ImGui::SliderFloat("Wipe Speed (mm/s)", &settings.wipe_speed, 20.0f, 100.0f)) {
            modified = true;
            presets_modified_ = true;
        }
        if (ImGui::Checkbox("Wipe Retract", &settings.wipe_retract)) {
            modified = true;
            presets_modified_ = true;
        }
    }

    return modified;
}

bool SettingsPanel::render_cooling_settings(SliceSettings& settings) {
    bool modified = false;
    ImGui::Text("❄️ Cooling Control");

    // Fan settings
    if (ImGui::SliderFloat("Fan Speed (%)", &settings.fan_speed, 0.0f, 100.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Max Fan Speed (%)", &settings.max_fan_speed, 0.0f, 100.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Min Fan Speed (%)", &settings.min_fan_speed, 0.0f, 100.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Bridge Fan Speed (%)", &settings.bridge_fan_speed, 0.0f, 100.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Top Fan Speed (%)", &settings.top_fan_speed, 0.0f, 100.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Fan layer control
    if (ImGui::SliderInt("Disable Fan First Layers", &settings.disable_fan_first_layers, 0, 10)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderInt("Full Fan Speed Layer", &settings.full_fan_speed_layer, 1, 10)) {
        modified = true;
        presets_modified_ = true;
    }

    // Layer time based cooling
    if (ImGui::SliderFloat("Fan Below Layer Time (s)", &settings.fan_below_layer_time, 1.0f, 60.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Fan Cooling Layer Time (s)", &settings.fan_cooling_layer_time, 1.0f, 60.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Speed control for cooling
    if (ImGui::SliderFloat("Min Print Speed (mm/s)", &settings.min_print_speed, 5.0f, 30.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Slow Down Min Speed (mm/s)", &settings.slow_down_min_speed, 5.0f, 30.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    // Maximum volumetric speed
    if (ImGui::SliderFloat("Max Volumetric Speed (mm³/s)", &settings.max_volumetric_speed, 5.0f, 50.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    return modified;
}

bool SettingsPanel::render_multimaterial_settings(SliceSettings& settings) {
    bool modified = false;
    ImGui::Text("🌈 Multi-Material");

    // Wipe tower
    if (ImGui::Checkbox("Wipe Tower", &settings.wipe_tower_enable)) {
        modified = true;
        presets_modified_ = true;
    }

    if (settings.wipe_tower_enable) {
        if (ImGui::SliderFloat("Wipe Tower Width (mm)", &settings.wipe_tower_width, 40.0f, 120.0f)) {
            modified = true;
            presets_modified_ = true;
        }
        if (ImGui::SliderFloat("Wipe Tower Brim Width (mm)", &settings.wipe_tower_brim_width, 2.0f, 15.0f)) {
            modified = true;
            presets_modified_ = true;
        }
        if (ImGui::SliderFloat("Wipe Tower Rotation Angle (°)", &settings.wipe_tower_rotation_angle, 0.0f, 90.0f)) {
            modified = true;
            presets_modified_ = true;
        }
        if (ImGui::SliderInt("Wipe Tower Bridging", &settings.wipe_tower_bridging, 1, 20)) {
            modified = true;
            presets_modified_ = true;
        }
    }

    // Tool change settings
    if (ImGui::SliderFloat("Tool Change Retract (mm)", &settings.tool_change_retract, 5.0f, 20.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Tool Change Retract Speed (mm/s)", &settings.tool_change_retract_speed, 10.0f, 50.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    if (ImGui::SliderFloat("Tool Change Prime Speed (mm/s)", &settings.tool_change_prime_speed, 10.0f, 50.0f)) {
        modified = true;
        presets_modified_ = true;
    }

    return modified;
}

std::unique_ptr<SettingsPanel> create_settings_panel() {
    return std::make_unique<SettingsPanel>();
}

} // namespace turbo_snail