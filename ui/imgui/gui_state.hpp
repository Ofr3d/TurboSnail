#pragma once

#include "../../engine/geometry/geometry_types.hpp"
#include <string>

// Global GUI State Management
namespace turbo_snail {
namespace gui {

struct ModelState {
    std::string loaded_model_path;
    std::string loaded_model_name; 
    bool model_loaded = false;
    geometry::Mesh loaded_mesh;
    geometry::Mesh::BoundingBox model_bounds;
    int triangle_count = 0;
};

struct UISettings {
    int filament_preset = 0;
    int view_mode = 0;
    int current_theme = 0;
    bool material_settings_open = false;
    bool advanced_settings_open = true;
    bool quality_settings_open = true;
    float sidebar_width = 350.0f;
};

struct PrintStats {
    char current_model[256] = "No model loaded";
    char output_file[256] = "";
    int layers_generated = 0;
    float slice_time = 0.0f;
    float estimated_print_time = 0.0f;
    float filament_used = 0.0f;
    float gpu_usage = 0.0f;
    int active_jobs = 0;
};

// Global state instances
extern ModelState g_model_state;
extern UISettings g_ui_settings;
extern PrintStats g_print_stats;

} // namespace gui  
} // namespace turbo_snail