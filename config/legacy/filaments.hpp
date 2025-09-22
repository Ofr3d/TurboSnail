#pragma once

#include "../engine/types.hpp"

// MINIMAL FILAMENT CONFIG - Just essential data
namespace turbo_snail {
namespace config {

struct FilamentConfig {
    const char* name;
    Color color;
    float nozzle_temp;
    float bed_temp;
};

// SMART: Static data, no complex management needed
class Filaments {
public:
    static const FilamentConfig* get_preset(int index);
    static int get_count();
    static const char** get_names();
    
private:
    static const FilamentConfig PRESETS[];
};

} // namespace config
} // namespace turbo_snail