/**
 * @file quality_preset.hpp
 * @brief Backward compatibility header for quality_preset
 * @deprecated Use config/presets/quality_preset.hpp instead
 */

#pragma once

#include "../../config/presets/quality_preset.hpp"

// Re-export all symbols for backward compatibility
namespace turbo_snail {
    // All symbols from config::presets are available through this header
    // This header is deprecated and will be removed in a future version
    // Please update your includes to use config/presets/quality_preset.hpp
}