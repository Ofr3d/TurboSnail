#pragma once

// Turbo Snail Version Information
#define TURBO_SNAIL_VERSION_MAJOR 1
#define TURBO_SNAIL_VERSION_MINOR 0
#define TURBO_SNAIL_VERSION_PATCH 0
#define TURBO_SNAIL_VERSION_BUILD 0

// String representations
#define TURBO_SNAIL_VERSION "1.0.0"
#define TURBO_SNAIL_VERSION_FULL "1.0.0.0"

// Product information
#define TURBO_SNAIL_PRODUCT_NAME "Turbo Snail"
#define TURBO_SNAIL_COMPANY_NAME "Mako Technologies"
#define TURBO_SNAIL_COPYRIGHT "© 2025 Mako Technologies"
#define TURBO_SNAIL_DESCRIPTION "Professional GPU-Accelerated 3D Slicer"

// Build information
#define TURBO_SNAIL_BUILD_DATE __DATE__
#define TURBO_SNAIL_BUILD_TIME __TIME__

// Update server configuration
#define UPDATE_SERVER_URL "https://api.github.com/repos/MakoTechnologies/TurboSnail/releases/latest"
#define UPDATE_CHECK_INTERVAL_DAYS 7

// Installation paths
#define DEFAULT_INSTALL_PATH "C:\\Program Files\\Turbo Snail"
#define CONFIG_DIRECTORY "AppData\\Roaming\\TurboSnail"
#define PROFILES_DIRECTORY "profiles"

// Feature flags
#define ENABLE_GPU_ACCELERATION 1
#define ENABLE_AUTO_UPDATES 1
#define ENABLE_TELEMETRY 0  // Disabled by default
#define ENABLE_CRASH_REPORTING 1