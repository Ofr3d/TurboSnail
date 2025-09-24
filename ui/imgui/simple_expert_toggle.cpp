/**
 * @file simple_expert_toggle.cpp
 * @brief Simple/Expert mode toggle system with progressive disclosure
 *
 * Implements a progressive disclosure interface that adapts parameter visibility
 * based on user experience level, providing a clean interface for beginners
 * while maintaining access to all parameters for experts.
 */

#include "simple_expert_toggle.hpp"
#include "../../config/param_system/advanced_parameter_manager.hpp"
#include "../../config/param_system/parameter_registry.hpp"
#include <imgui.h>
#include <algorithm>
#include <sstream>

namespace turbo_snail {
namespace ui {

SimpleExpertToggle& SimpleExpertToggle::instance() {
    static SimpleExpertToggle instance;
    return instance;
}

SimpleExpertToggle::SimpleExpertToggle() {
    load_user_preferences();
    setup_experience_level_detection();
    setup_parameter_grouping();
}

void SimpleExpertToggle::load_user_preferences() {
    // Load saved preferences (in a real implementation, this would load from file)
    current_mode_ = UserExperienceMode::SIMPLE;
    automatic_mode_detection_ = true;
    user_experience_score_ = 0.0f;

    // Load manual overrides
    manually_hidden_parameters_.clear();
    manually_shown_parameters_.clear();
}

void SimpleExpertToggle::setup_experience_level_detection() {
    // Parameters that indicate advanced usage when modified
    advanced_usage_indicators_ = {
        "pressure_advance",
        "retract_length_toolchange",
        "arc_fitting",
        "curve_smoothing",
        "machine_max_acceleration_x",
        "bridge_flow_ratio",
        "extrusion_axis",
        "use_relative_e_distances",
        "support_material_closing_radius",
        "support_tree_angle",
        "variable_layer_height",
        "gcode_substitutions",
        "wipe_tower",
        "complete_objects"
    };

    // Score weights for different actions
    score_weights_ = {
        {"modify_advanced_parameter", 10.0f},
        {"use_custom_settings", 5.0f},
        {"import_external_config", 15.0f},
        {"modify_physics_parameter", 8.0f},
        {"use_experimental_features", 20.0f},
        {"create_custom_preset", 12.0f},
        {"adjust_calibration_parameters", 15.0f}
    };
}

void SimpleExpertToggle::setup_parameter_grouping() {
    // Define parameter groups for progressive disclosure
    parameter_groups_ = {
        {"Essential", {
            "layer_height", "first_layer_height", "infill_density", "print_speed",
            "nozzle_temperature", "bed_temperature", "perimeters", "support_material"
        }, 0},

        {"Common", {
            "line_width", "nozzle_diameter", "first_layer_speed", "travel_speed",
            "external_perimeter_speed", "infill_speed", "bridge_speed", "cooling",
            "min_fan_speed", "max_fan_speed", "bridge_fan_speed", "filament_type"
        }, 1},

        {"Quality", {
            "top_solid_layers", "bottom_solid_layers", "infill_pattern", "top_fill_pattern",
            "bottom_fill_pattern", "external_perimeter_extrusion_width", "seam_position",
            "stitch", "adaptive_layer_height", "resolution"
        }, 2},

        {"Motion", {
            "acceleration", "jerk", "retract_length", "retract_speed", "retract_lift",
            "retract_before_travel", "wipe", "deretract_speed", "retract_restart_extra"
        }, 3},

        {"Advanced Motion", {
            "pressure_advance", "first_layer_acceleration", "travel_acceleration",
            "external_perimeter_acceleration", "infill_acceleration", "bridge_acceleration",
            "travel_jerk", "external_perimeter_jerk", "first_layer_jerk"
        }, 4},

        {"Material Science", {
            "extrusion_multiplier", "filament_diameter", "filament_density",
            "first_layer_temperature", "first_layer_bed_temperature", "bridge_flow_ratio",
            "infill_overlap", "fan_below_layer_time", "slowdown_below_layer_time"
        }, 4},

        {"Support Advanced", {
            "support_material_threshold", "support_material_spacing", "support_material_angle",
            "support_material_interface_layers", "support_material_interface_spacing",
            "support_material_xy_distance", "support_material_z_distance",
            "support_material_pattern", "support_material_with_sheath"
        }, 5},

        {"Cooling Advanced", {
            "disable_fan_first_layers", "fan_kickstart", "min_print_speed",
            "fan_below_layer_time", "slowdown_below_layer_time", "min_skirt_length"
        }, 3},

        {"Experimental", {
            "arc_fitting", "curve_smoothing", "wipe_tower", "complete_objects",
            "single_extruder_multi_material", "colorprint_heights", "post_process"
        }, 6},

        {"Printer Specific", {
            "machine_max_feedrate_x", "machine_max_feedrate_y", "machine_max_feedrate_z",
            "machine_max_acceleration_x", "machine_max_acceleration_y", "machine_max_acceleration_z",
            "machine_max_jerk_x", "machine_max_jerk_y", "machine_max_jerk_z",
            "extruder_clearance_height", "extruder_clearance_radius"
        }, 5}
    };

    // Sort groups by priority
    std::sort(parameter_groups_.begin(), parameter_groups_.end(),
        [](const ParameterGroup& a, const ParameterGroup& b) {
            return a.priority < b.priority;
        });
}

void SimpleExpertToggle::render() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 10.0f));

    if (ImGui::Begin("Experience Mode")) {
        render_mode_selector();
        ImGui::Separator();
        render_experience_indicator();
        ImGui::Separator();
        render_progressive_settings();
        ImGui::Separator();
        render_parameter_visibility_controls();
    }

    ImGui::End();
    ImGui::PopStyleVar();
}

void SimpleExpertToggle::render_mode_selector() {
    ImGui::Text("User Experience Mode");
    ImGui::Spacing();

    const char* mode_names[] = {"Simple", "Intermediate", "Expert", "Professional"};
    int current_mode_int = static_cast<int>(current_mode_);

    if (ImGui::Combo("##ModeSelector", &current_mode_int, mode_names, IM_ARRAYSIZE(mode_names))) {
        set_user_experience_mode(static_cast<UserExperienceMode>(current_mode_int));
    }

    ImGui::SameLine();
    ImGui::HelpMarker("Controls which parameters are shown based on your experience level");

    ImGui::Spacing();

    // Automatic mode detection toggle
    if (ImGui::Checkbox("Automatic Mode Detection", &automatic_mode_detection_)) {
        if (automatic_mode_detection_) {
            // Trigger immediate evaluation
            evaluate_user_experience_level();
        }
    }

    if (automatic_mode_detection_) {
        ImGui::SameLine();
        ImGui::Text("(AI-powered)");
    }
}

void SimpleExpertToggle::render_experience_indicator() {
    if (!automatic_mode_detection_) {
        return;
    }

    ImGui::Text("Experience Score: %.1f/100", user_experience_score_);

    // Experience progress bar
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.3f, 0.7f, 0.3f, 1.0f));
    ImGui::ProgressBar(user_experience_score_ / 100.0f, ImVec2(-1, 0), "");
    ImGui::PopStyleColor();

    // Experience level description
    std::string experience_desc = get_experience_description();
    ImGui::TextWrapped("%s", experience_desc.c_str());

    // Recent activity indicator
    if (!recent_activity_.empty()) {
        ImGui::Spacing();
        ImGui::Text("Recent Activity:");
        ImGui::BeginDisabled();
        for (size_t i = 0; i < std::min(recent_activity_.size(), size_t(3)); ++i) {
            ImGui::BulletText("%s", recent_activity_[i].c_str());
        }
        ImGui::EndDisabled();
    }
}

void SimpleExpertToggle::render_progressive_settings() {
    if (ImGui::CollapsingHeader("Progressive Disclosure Settings")) {
        // Group visibility settings
        ImGui::Text("Parameter Group Visibility:");

        for (const auto& group : parameter_groups_) {
            bool should_show = should_show_parameter_group(group.name);
            bool was_showing = group_visibility_cache_[group.name];

            if (ImGui::Checkbox(group.name.c_str(), &should_show)) {
                group_visibility_cache_[group.name] = should_show;
                if (!should_show) {
                    // Hide all parameters in this group
                    for (const auto& param : group.parameters) {
                        manually_hidden_parameters_.insert(param);
                        manually_shown_parameters_.erase(param);
                    }
                } else {
                    // Show parameters appropriate for current mode
                    for (const auto& param : group.parameters) {
                        if (should_show_parameter(param)) {
                            manually_hidden_parameters_.erase(param);
                            manually_shown_parameters_.insert(param);
                        }
                    }
                }
            }

            ImGui::SameLine();
            ImGui::TextDisabled("(%zu params)", group.parameters.size());
        }

        ImGui::Spacing();

        // Individual parameter overrides
        if (ImGui::TreeNode("Individual Parameter Overrides")) {
            ImGui::Text("Manually Hidden Parameters:");
            for (const auto& param : manually_hidden_parameters_) {
                ImGui::BulletText("%s", param.c_str());
            }

            ImGui::Spacing();
            ImGui::Text("Manually Shown Parameters:");
            for (const auto& param : manually_shown_parameters_) {
                ImGui::BulletText("%s", param.c_str());
            }

            if (ImGui::Button("Clear All Overrides")) {
                manually_hidden_parameters_.clear();
                manually_shown_parameters_.clear();
                group_visibility_cache_.clear();
            }

            ImGui::TreePop();
        }
    }
}

void SimpleExpertToggle::render_parameter_visibility_controls() {
    if (ImGui::CollapsingHeader("Quick Visibility Controls")) {
        // Quick presets
        if (ImGui::Button("Show Only Essential")) {
            set_user_experience_mode(UserExperienceMode::SIMPLE);
        }
        ImGui::SameLine();
        if (ImGui::Button("Show Common + Quality")) {
            set_user_experience_mode(UserExperienceMode::INTERMEDIATE);
        }
        ImGui::SameLine();
        if (ImGui::Button("Show All Parameters")) {
            set_user_experience_mode(UserExperienceMode::EXPERT);
        }

        ImGui::Spacing();

        // Search and filter
        static char search_buffer[256] = "";
        ImGui::InputText("Search Parameters", search_buffer, sizeof(search_buffer));
        ImGui::SameLine();
        if (ImGui::Button("Filter")) {
            // Implement search functionality
        }

        // Category filter
        const char* categories[] = {"All", "Basic", "Motion", "Quality", "Material", "Support", "Cooling", "Advanced", "Printer", "Experimental"};
        static int selected_category = 0;
        ImGui::Combo("Filter by Category", &selected_category, categories, IM_ARRAYSIZE(categories));
    }
}

bool SimpleExpertToggle::should_show_parameter(const std::string& parameter_key) const {
    // Check manual overrides first
    if (manually_hidden_parameters_.count(parameter_key)) {
        return false;
    }
    if (manually_shown_parameters_.count(parameter_key)) {
        return true;
    }

    // Check current mode requirements
    switch (current_mode_) {
        case UserExperienceMode::SIMPLE:
            return is_simple_mode_parameter(parameter_key);

        case UserExperienceMode::INTERMEDIATE:
            return is_intermediate_mode_parameter(parameter_key);

        case UserExperienceMode::EXPERT:
            return is_expert_mode_parameter(parameter_key);

        case UserExperienceMode::PROFESSIONAL:
            return true; // Show all parameters in professional mode

        default:
            return false;
    }
}

bool SimpleExpertToggle::should_show_parameter_group(const std::string& group_name) const {
    auto it = std::find_if(parameter_groups_.begin(), parameter_groups_.end(),
        [&group_name](const ParameterGroup& group) {
            return group.name == group_name;
        });

    if (it == parameter_groups_.end()) {
        return false;
    }

    // Check cache first
    auto cache_it = group_visibility_cache_.find(group_name);
    if (cache_it != group_visibility_cache_.end()) {
        return cache_it->second;
    }

    // Determine visibility based on mode and group priority
    switch (current_mode_) {
        case UserExperienceMode::SIMPLE:
            return it->priority <= 1; // Essential + Common

        case UserExperienceMode::INTERMEDIATE:
            return it->priority <= 3; // + Quality + Motion

        case UserExperienceMode::EXPERT:
            return it->priority <= 5; // + Advanced groups

        case UserExperienceMode::PROFESSIONAL:
            return true; // All groups

        default:
            return false;
    }
}

bool SimpleExpertToggle::is_simple_mode_parameter(const std::string& parameter_key) const {
    static const std::vector<std::string> simple_params = {
        "layer_height", "first_layer_height", "infill_density", "print_speed",
        "nozzle_temperature", "bed_temperature", "perimeters", "support_material",
        "line_width", "nozzle_diameter", "filament_type", "cooling",
        "first_layer_speed", "infill_pattern"
    };

    return std::find(simple_params.begin(), simple_params.end(), parameter_key) != simple_params.end();
}

bool SimpleExpertToggle::is_intermediate_mode_parameter(const std::string& parameter_key) const {
    if (is_simple_mode_parameter(parameter_key)) {
        return true;
    }

    static const std::vector<std::string> intermediate_params = {
        "external_perimeter_speed", "infill_speed", "bridge_speed", "travel_speed",
        "top_solid_layers", "bottom_solid_layers", "seam_position", "stitch",
        "min_fan_speed", "max_fan_speed", "bridge_fan_speed", "extrusion_multiplier",
        "retract_length", "retract_speed", "retract_lift", "acceleration", "jerk"
    };

    return std::find(intermediate_params.begin(), intermediate_params.end(), parameter_key) != intermediate_params.end();
}

bool SimpleExpertToggle::is_expert_mode_parameter(const std::string& parameter_key) const {
    if (is_intermediate_mode_parameter(parameter_key)) {
        return true;
    }

    static const std::vector<std::string> expert_exclusions = {
        "machine_max_feedrate_x", "machine_max_feedrate_y", "machine_max_feedrate_z",
        "extruder_clearance_height_to_lid", "extruder_clearance_height_to_rod",
        "gcode_substitutions", "post_process", "extruder_to_inlet_bridge",
        "extruder_to_inlet_max_rotation_speed", "extruder_to_inlet_max_acceleration"
    };

    return std::find(expert_exclusions.begin(), expert_exclusions.end(), parameter_key) == expert_exclusions.end();
}

void SimpleExpertToggle::set_user_experience_mode(UserExperienceMode mode) {
    if (current_mode_ != mode) {
        current_mode_ = mode;
        automatic_mode_detection_ = false; // Disable auto-detection when manually set

        // Clear manual overrides when changing modes
        manually_hidden_parameters_.clear();
        manually_shown_parameters_.clear();
        group_visibility_cache_.clear();

        notify_mode_change_listeners(mode);
    }
}

void SimpleExpertToggle::record_parameter_change(const std::string& parameter_key, const std::variant<bool, int, double, std::string>& old_value, const std::variant<bool, int, double, std::string>& new_value) {
    if (!automatic_mode_detection_) {
        return;
    }

    // Check if this is an advanced parameter modification
    bool is_advanced = std::find(advanced_usage_indicators_.begin(), advanced_usage_indicators_.end(), parameter_key) != advanced_usage_indicators_.end();

    if (is_advanced) {
        update_experience_score("modify_advanced_parameter");
    }

    // Record recent activity
    std::string activity = "Modified: " + parameter_key;
    recent_activity_.push_front(activity);
    if (recent_activity_.size() > 10) {
        recent_activity_.pop_back();
    }

    // Check if we should upgrade the user's experience level
    evaluate_user_experience_level();
}

void SimpleExpertToggle::record_user_action(const std::string& action_type) {
    if (!automatic_mode_detection_) {
        return;
    }

    update_experience_score(action_type);
    evaluate_user_experience_level();
}

void SimpleExpertToggle::update_experience_score(const std::string& action_type) {
    auto it = score_weights_.find(action_type);
    if (it != score_weights_.end()) {
        user_experience_score_ = std::min(100.0f, user_experience_score_ + it->second);
    }
}

void SimpleExpertToggle::evaluate_user_experience_level() {
    if (!automatic_mode_detection_) {
        return;
    }

    UserExperienceMode recommended_mode = UserExperienceMode::SIMPLE;

    if (user_experience_score_ >= 80.0f) {
        recommended_mode = UserExperienceMode::PROFESSIONAL;
    } else if (user_experience_score_ >= 60.0f) {
        recommended_mode = UserExperienceMode::EXPERT;
    } else if (user_experience_score_ >= 30.0f) {
        recommended_mode = UserExperienceMode::INTERMEDIATE;
    }

    if (recommended_mode != current_mode_) {
        set_user_experience_mode(recommended_mode);
    }
}

std::string SimpleExpertToggle::get_experience_description() const {
    if (user_experience_score_ < 15.0f) {
        return "Beginner - Focus on basic printing parameters for successful prints.";
    } else if (user_experience_score_ < 30.0f) {
        return "Learning - You're starting to explore more advanced settings.";
    } else if (user_experience_score_ < 50.0f) {
        return "Intermediate - Comfortable with most common parameters.";
    } else if (user_experience_score_ < 70.0f) {
        return "Advanced - Experienced with complex parameter tuning.";
    } else if (user_experience_score_ < 85.0f) {
        return "Expert - Mastery of most slicing parameters and techniques.";
    } else {
        return "Professional - Expert-level understanding and optimization skills.";
    }
}

void SimpleExpertToggle::register_mode_change_callback(std::function<void(UserExperienceMode)> callback) {
    mode_change_callbacks_.push_back(callback);
}

void SimpleExpertToggle::notify_mode_change_listeners(UserExperienceMode new_mode) {
    for (const auto& callback : mode_change_callbacks_) {
        callback(new_mode);
    }
}

void SimpleExpertToggle::save_user_preferences() {
    // In a real implementation, this would save to a configuration file
    // Save current mode, manual overrides, experience score, etc.
}

void SimpleExpertToggle::reset_to_defaults() {
    current_mode_ = UserExperienceMode::SIMPLE;
    automatic_mode_detection_ = true;
    user_experience_score_ = 0.0f;
    manually_hidden_parameters_.clear();
    manually_shown_parameters_.clear();
    group_visibility_cache_.clear();
    recent_activity_.clear();
}

} // namespace ui
} // namespace turbo_snail