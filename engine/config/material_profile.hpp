/**
 * @file material_profile.hpp
 * @brief Backward compatibility header for material_profile
 * @deprecated Use config/materials/material_profile.hpp instead
 */

#pragma once

#include "../../config/materials/material_profile.hpp"

// Re-export all symbols for backward compatibility
namespace turbo_snail {
    // All symbols from config::materials are available through this header
    // This header is deprecated and will be removed in a future version
    // Please update your includes to use config/materials/material_profile.hpp
}