#pragma once

#include <imgui.h>

// Filament Color Management
namespace turbo_snail {
namespace gui {
namespace filaments {

// Filament definitions
struct FilamentPreset {
    const char* name;
    ImVec4 color;
    float nozzle_temp;
    float bed_temp;
};

// Available filament presets
extern const FilamentPreset FILAMENT_PRESETS[];
extern const int FILAMENT_COUNT;

// Get filament names for combo box
const char** GetFilamentNames();

// Get selected filament color
ImVec4 GetSelectedFilamentColor(int preset_index);

// Get filament properties  
const FilamentPreset& GetFilamentPreset(int preset_index);

} // namespace filaments
} // namespace gui
} // namespace turbo_snail