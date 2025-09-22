/**
 * @file turbo_snail_purge.hpp
 * @brief Backward compatibility header for turbo_snail_purge
 * @deprecated Use config/gcode/turbo_snail_purge.hpp instead
 */

#pragma once

#include "../../config/gcode/turbo_snail_purge.hpp"

// Re-export all symbols for backward compatibility
namespace turbo_snail {
    // All symbols from config::gcode are available through this header
    // This header is deprecated and will be removed in a future version
    // Please update your includes to use config/gcode/turbo_snail_purge.hpp
}