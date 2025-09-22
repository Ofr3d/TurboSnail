#pragma once

#include <imgui.h>
#include <string>
#include <vector>
#include <map>
#include "../../engine/config/print_config.hpp"

namespace turbo_snail {
namespace gui {
namespace orca_settings {

// OrcaSlicer-compatible settings structure
struct OrcaSlicerSettings {
    // Quality Settings
    float layer_height = 0.2f;              // 0.05-0.8mm
    float initial_layer_height = 0.2f;       // 50%-300% of layer height
    int wall_loops = 2;                      // 1-10 loops
    int top_layers = 4;                      // 2-10 layers
    int bottom_layers = 3;                   // 2-10 layers
    
    // Speed Settings
    float outer_wall_speed = 45.0f;          // 10-80mm/s
    float inner_wall_speed = 80.0f;          // 20-150mm/s
    float sparse_infill_speed = 120.0f;      // 50-300mm/s
    float solid_infill_speed = 80.0f;        // 30-200mm/s
    float top_surface_speed = 45.0f;         // 15-80mm/s
    float travel_speed = 200.0f;             // 100-500mm/s
    float first_layer_speed = 20.0f;         // 5-30mm/s
    
    // Acceleration Settings
    float default_acceleration = 2000.0f;    // 500-5000mm/s²
    float outer_wall_acceleration = 1000.0f; // 300-2000mm/s²
    float travel_acceleration = 3000.0f;     // 1000-10000mm/s²
    float first_layer_acceleration = 500.0f; // 200-1000mm/s²
    
    // Infill Settings
    float infill_density = 15.0f;            // 0-100%
    int infill_pattern = 0;                  // 0=rectilinear, 1=grid, 2=triangular, etc.
    float infill_overlap = 20.0f;            // 0-50%
    
    // Support Settings
    bool enable_support = false;
    float support_threshold = 45.0f;         // 30-70°
    float support_density = 15.0f;           // 5-30%
    float support_xy_distance = 0.7f;        // 0.2-2.0mm
    float support_z_distance = 0.2f;         // 0.1-0.5mm
    
    // Temperature Settings
    float nozzle_temperature = 210.0f;       // Material dependent
    float bed_temperature = 60.0f;           // Material dependent
    float first_layer_temp_offset = 5.0f;    // +0 to +15°C
    
    // Flow and Extrusion
    float flow_ratio = 100.0f;               // 80-120%
    float first_layer_flow = 100.0f;         // 90-110%
    
    // Retraction Settings
    float retraction_length = 1.0f;          // 0.5-8mm
    float retraction_speed = 45.0f;          // 20-80mm/s
    float z_hop_height = 0.4f;               // 0-2mm
    
    // Cooling Settings
    bool enable_cooling = true;
    float max_fan_speed = 100.0f;            // 0-100%
    float min_fan_speed = 50.0f;             // 0-50%
    int disable_fan_first_layers = 1;        // 1-5 layers
    
    // Advanced Settings
    bool enable_ironing = false;
    float ironing_flow_rate = 15.0f;         // 5-20%
    float ironing_speed = 20.0f;             // 10-50mm/s
    
    bool enable_fuzzy_skin = false;
    float fuzzy_skin_thickness = 0.3f;       // 0.1-1.0mm
    float fuzzy_skin_density = 25.0f;        // 5-50%
    
    // Seam Settings
    int seam_position = 0;                   // 0=random, 1=nearest, 2=aligned, 3=rear
    int seam_corner_preference = 0;          // 0=none, 1=inner, 2=outer
    
    // Current material and printer
    std::string material_type = "PLA";
    std::string printer_type = "Generic";
    
    // Preset management
    std::string current_preset = "Standard";
};

// Settings panel class
class OrcaSlicerSettingsPanel {
public:
    OrcaSlicerSettingsPanel();
    ~OrcaSlicerSettingsPanel();
    
    void Render();
    void LoadPreset(const std::string& preset_name);
    void SavePreset(const std::string& preset_name);
    
    OrcaSlicerSettings& GetSettings() { return settings_; }
    const OrcaSlicerSettings& GetSettings() const { return settings_; }
    
    // Convert to TurboSnail internal format
    turbo_snail::config::PrintConfig ToInternalConfig() const;
    
private:
    void RenderQualityTab();
    void RenderSpeedTab();
    void RenderSupportTab();
    void RenderMaterialTab();
    void RenderAdvancedTab();
    void RenderCoolingTab();
    
    // Preset management
    void LoadDefaultPresets();
    
private:
    OrcaSlicerSettings settings_;
    int current_tab_ = 0;
    std::map<std::string, OrcaSlicerSettings> presets_;
    
    // UI state
    bool show_advanced_settings_ = false;
    char preset_name_buffer_[64] = {0};
};

// Material profiles (PLA, PETG, ABS, TPU)
struct MaterialProfile {
    std::string name;
    float nozzle_temp_min;
    float nozzle_temp_max;
    float nozzle_temp_default;
    float bed_temp_min;
    float bed_temp_max;
    float bed_temp_default;
    float max_fan_speed;
    float retraction_length;
    bool requires_enclosure;
};

// Predefined material profiles
extern const std::vector<MaterialProfile> g_material_profiles;

} // namespace orca_settings
} // namespace gui
} // namespace turbo_snail