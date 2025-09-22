#include "filament_colors.hpp"

namespace turbo_snail {
namespace gui {
namespace filaments {

// Professional filament presets with realistic colors and properties
const FilamentPreset FILAMENT_PRESETS[] = {
    {"Generic PLA White",         ImVec4(0.95f, 0.95f, 0.95f, 1.0f), 210.0f, 60.0f},  // Clean White
    {"Bambu PLA Basic Blue",      ImVec4(0.15f, 0.6f, 0.95f, 1.0f),  220.0f, 60.0f},  // Professional Blue  
    {"eSUN PLA+ Orange",          ImVec4(1.0f, 0.45f, 0.1f, 1.0f),   215.0f, 65.0f},  // Vibrant Orange
    {"Prusament PETG Green",      ImVec4(0.2f, 0.75f, 0.3f, 1.0f),   250.0f, 85.0f},  // Forest Green
    {"TPU Flexible Purple",       ImVec4(0.7f, 0.25f, 0.8f, 1.0f),   230.0f, 50.0f},  // Deep Purple
    {"PLA Silk Gold",             ImVec4(1.0f, 0.84f, 0.0f, 1.0f),   205.0f, 60.0f},  // Metallic Gold
    {"PETG Crystal Clear",        ImVec4(0.9f, 0.95f, 1.0f, 0.3f),   250.0f, 80.0f},  // Transparent
    {"Carbon Fiber Black",        ImVec4(0.15f, 0.15f, 0.15f, 1.0f), 260.0f, 80.0f},  // Carbon Black
    {"Wood PLA Natural",          ImVec4(0.8f, 0.6f, 0.4f, 1.0f),    200.0f, 60.0f},  // Wood Tone
    {"Glow in Dark Green",        ImVec4(0.5f, 0.9f, 0.5f, 1.0f),    220.0f, 60.0f},  // Phosphorescent
    {"Metal Copper",              ImVec4(0.8f, 0.4f, 0.2f, 1.0f),    200.0f, 50.0f},  // Copper Metallic
    {"ABS Professional Red",      ImVec4(0.85f, 0.1f, 0.15f, 1.0f),  250.0f, 100.0f}, // Engineering Red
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