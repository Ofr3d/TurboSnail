#include "filament_colors.hpp"

namespace turbo_snail {
namespace gui {
namespace filaments {

// Filament presets with colors and properties
const FilamentPreset FILAMENT_PRESETS[] = {
    {"Generic PLA",     ImVec4(1.0f, 1.0f, 1.0f, 1.0f), 210.0f, 60.0f},  // White
    {"Bambu PLA Basic", ImVec4(0.2f, 0.7f, 1.0f, 1.0f), 220.0f, 60.0f},  // Light Blue  
    {"eSUN PLA+",       ImVec4(0.9f, 0.3f, 0.2f, 1.0f), 215.0f, 65.0f},  // Red/Orange
    {"Prusament PETG",  ImVec4(0.3f, 0.8f, 0.4f, 1.0f), 250.0f, 85.0f},  // Green
    {"TPU Flexible",    ImVec4(0.8f, 0.2f, 0.8f, 1.0f), 230.0f, 50.0f}   // Purple
};

const int FILAMENT_COUNT = sizeof(FILAMENT_PRESETS) / sizeof(FILAMENT_PRESETS[0]);

const char** GetFilamentNames() {
    static const char* names[FILAMENT_COUNT];
    for (int i = 0; i < FILAMENT_COUNT; i++) {
        names[i] = FILAMENT_PRESETS[i].name;
    }
    return names;
}

ImVec4 GetSelectedFilamentColor(int preset_index) {
    if (preset_index >= 0 && preset_index < FILAMENT_COUNT) {
        return FILAMENT_PRESETS[preset_index].color;
    }
    return ImVec4(1.0f, 1.0f, 1.0f, 1.0f); // Default white
}

const FilamentPreset& GetFilamentPreset(int preset_index) {
    if (preset_index >= 0 && preset_index < FILAMENT_COUNT) {
        return FILAMENT_PRESETS[preset_index];
    }
    return FILAMENT_PRESETS[0]; // Default to first preset
}

} // namespace filaments
} // namespace gui
} // namespace turbo_snail