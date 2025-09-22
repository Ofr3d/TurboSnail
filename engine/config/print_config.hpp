/**
 * @file print_config.hpp
 * @brief Backward compatibility header for print_config
 * @deprecated Use config/gcode/print_config.hpp instead
 */

#pragma once

#include "../../config/gcode/print_config.hpp"

// Re-export all symbols for backward compatibility
namespace turbo_snail {
    // All symbols from config::gcode are available through this header
    // This header is deprecated and will be removed in a future version
    // Please update your includes to use config/gcode/print_config.hpp
}