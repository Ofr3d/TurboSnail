/**
 * @file macro_system.hpp
 * @brief Backward compatibility header for macro_system
 * @deprecated Use config/gcode/macro_system.hpp instead
 */

#pragma once

#include "../../config/gcode/macro_system.hpp"

// Re-export all symbols for backward compatibility
namespace turbo_snail {
    // All symbols from config::gcode are available through this header
    // This header is deprecated and will be removed in a future version
    // Please update your includes to use config/gcode/macro_system.hpp
}