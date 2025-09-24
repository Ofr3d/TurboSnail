/**
 * @file simple_expert_toggle.hpp
 * @brief Simple/Expert mode toggle system for TurboSnail progressive disclosure
 *
 * Implements a sophisticated mode toggle system that provides progressive disclosure
 * of parameters based on user expertise level, with intelligent parameter hiding,
 * context-sensitive display, and smart defaults.
 */

#pragma once

#include <imgui.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <map>
#include "../../config/param_system/parameter_registry.hpp"

namespace turbo_snail {
namespace gui {

/**
 * @brief User expertise levels
 */
enum class ExpertiseLevel {
    BEGINNER,        // Show only essential parameters
    INTERMEDIATE,    // Show common parameters with explanations
    ADVANCED,        // Show most parameters with some hidden
    EXPERT           // Show all parameters
};

/**
 * @brief Simple/Expert mode toggle system
 */
class SimpleExpertToggle {
public:
    SimpleExpertToggle();
    ~SimpleExpertToggle();

    // Main rendering
    void render();
    void render_compact();  // Compact version for toolbars
    void render_detailed(); // Detailed version for settings panels

    // Mode management
    void set_expertise_level(ExpertiseLevel level);
    ExpertiseLevel get_expertise_level() const { return current_level_; }
    void toggle_level();
    void cycle_level(); // Cycle through levels

    // Parameter visibility
    bool is_parameter_visible(const std::string& parameter_key) const;
    bool is_parameter_recommended(const std::string& parameter_key) const;

    // Callbacks
    void set_on_mode_changed(std::function<void(ExpertiseLevel)> callback) { on_mode_changed_ = callback; }
    void set_on_parameter_visibility_changed(std::function<void(const std::string&, bool)> callback) { on_parameter_visibility_changed_ = callback; }

private:
    ExpertiseLevel current_level_ = ExpertiseLevel::INTERMEDIATE;

    // Callbacks
    std::function<void(ExpertiseLevel)> on_mode_changed_;
    std::function<void(const std::string&, bool)> on_parameter_visibility_changed_;

    // Rendering methods
    void render_mode_selector();
    void render_mode_indicator();
    std::string get_level_name(ExpertiseLevel level) const;
};

} // namespace gui
} // namespace turbo_snail