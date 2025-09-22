#pragma once

#include "minimal_settings.hpp"
#include <string>
#include <functional>
#include <memory>
#include <windows.h>

namespace turbo_snail {
namespace gui {

void render_minimal_sidebar(float sidebar_width, 
                           std::unique_ptr<MinimalSettingsManager>& settings_manager,
                           HWND hwnd,
                           std::function<void(const std::string&)> on_model_loaded);

} // namespace gui
} // namespace turbo_snail