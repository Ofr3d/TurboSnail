/**
 * @file printer_profile.hpp
 * @brief Backward compatibility header for printer_profile
 * @deprecated Use config/printers/printer_profile.hpp instead
 */

#pragma once

#include "../../config/printers/printer_profile.hpp"

// Re-export all symbols for backward compatibility
namespace turbo_snail {
    // All symbols from config::printers are available through this header
    // This header is deprecated and will be removed in a future version
    // Please update your includes to use config/printers/printer_profile.hpp
}