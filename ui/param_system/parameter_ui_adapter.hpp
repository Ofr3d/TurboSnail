/**
 * @file parameter_ui_adapter.hpp
 * @brief UI integration layer for the parameter system
 *
 * Provides bridge between the parameter registry and Dear ImGui interface
 * with progressive disclosure, search, and real-time validation feedback.
 */

#pragma once

#include "../config/param_system/parameter_registry.hpp"
#include "../config/param_system/parameter_validator.hpp"
#include <functional>
#include <string>
#include <vector>
#include <map>
#include <memory>

namespace turbo_snail {
namespace ui {

/**
 * @brief UI complexity modes
 */
enum class UIMode {
    SIMPLE,     // Essential parameters only
    STANDARD,   // Common parameters
    EXPERT,     // All parameters with advanced options
    DEVELOPER   // Including experimental and debug parameters
};

/**
 * @brief UI organization structure
 */
struct ParameterGroup {
    std::string name;
    std::string display_name;
    std::string icon;
    std::vector<std::string> parameter_keys;
    int ui_order;
    bool is_collapsed = false;
};

/**
 * @brief UI widget types for parameter display
 */
enum class ParameterWidgetType {
    SLIDER,         // Numeric range slider
    INPUT,          // Numeric input field
    CHECKBOX,       // Boolean toggle
    COMBO,          // Dropdown selection
    COLOR_PICKER,   // Color selection
    CUSTOM          // Custom widget
};

/**
 * @brief Parameter UI widget configuration
 */
struct ParameterWidgetConfig {
    ParameterWidgetType widget_type = ParameterWidgetType::INPUT;
    std::string tooltip;
    std::vector<std::string> combo_options;
    bool show_live_preview = false;
    bool show_validation_feedback = true;
    bool show_physics_info = false;
    std::string custom_widget_renderer;
};

/**
 * @brief Search and filter options
 */
struct SearchOptions {
    std::string search_query;
    std::vector<ParameterCategory> category_filters;
    UIMode mode_filter = UIMode::STANDARD;
    bool show_modified_only = false;
    bool show_invalid_only = false;
    bool show_physics_based_only = false;
};

/**
 * @brief UI adapter for parameter system
 */
class ParameterUIAdapter {
public:
    static ParameterUIAdapter& instance() {
        static ParameterUIAdapter instance;
        return instance;
    }

    /**
     * @brief Initialize UI adapter with parameter groups and widget configs
     */
    void initialize() {
        setup_parameter_groups();
        setup_widget_configs();
        setup_search_index();
    }

    /**
     * @brief Get parameter groups for UI organization
     */
    std::vector<ParameterGroup> get_parameter_groups(UIMode mode) const {
        std::vector<ParameterGroup> result;

        for (const auto& [category, group] : groups_) {
            // Filter groups based on UI mode
            if (should_show_in_mode(category, mode)) {
                ParameterGroup filtered_group = group;
                filtered_group.parameter_keys.clear();

                for (const auto& key : group.parameter_keys) {
                    if (should_show_parameter_in_mode(key, mode)) {
                        filtered_group.parameter_keys.push_back(key);
                    }
                }

                if (!filtered_group.parameter_keys.empty()) {
                    result.push_back(filtered_group);
                }
            }
        }

        // Sort by UI order
        std::sort(result.begin(), result.end(),
            [](const ParameterGroup& a, const ParameterGroup& b) {
                return a.ui_order < b.ui_order;
            });

        return result;
    }

    /**
     * @brief Get widget configuration for parameter
     */
    ParameterWidgetConfig get_widget_config(const std::string& key) const {
        auto it = widget_configs_.find(key);
        if (it != widget_configs_.end()) {
            return it->second;
        }

        // Default configuration
        ParameterWidgetConfig default_config;
        default_config.show_validation_feedback = true;

        // Auto-determine widget type based on parameter type
        auto& registry = ParameterRegistry::instance();
        auto param_def = registry.get_definition(key);
        if (param_def) {
            if (std::holds_alternative<bool>(param_def->current_value)) {
                default_config.widget_type = ParameterWidgetType::CHECKBOX;
            } else if (!param_def->constraints.valid_options.empty()) {
                default_config.widget_type = ParameterWidgetType::COMBO;
                default_config.combo_options = param_def->constraints.valid_options;
            } else if (std::holds_alternative<int>(param_def->current_value) ||
                       std::holds_alternative<double>(param_def->current_value)) {
                default_config.widget_type = ParameterWidgetType::SLIDER;
            }
        }

        return default_config;
    }

    /**
     * @brief Search parameters
     */
    std::vector<std::string> search_parameters(const SearchOptions& options) const {
        std::vector<std::string> results;

        for (const auto& key : ParameterRegistry::instance().get_all_parameter_keys()) {
            if (matches_search_criteria(key, options)) {
                results.push_back(key);
            }
        }

        return results;
    }

    /**
     * @brief Get parameter display name with units
     */
    std::string get_parameter_display_name(const std::string& key) const {
        auto& registry = ParameterRegistry::instance();
        auto param_def = registry.get_definition(key);

        if (!param_def) {
            return key;
        }

        std::string display_name = param_def->display_name;
        const auto& constraints = param_def->constraints;

        if (!constraints.unit.empty()) {
            display_name += " (" + constraints.unit + ")";
        }

        return display_name;
    }

    /**
     * @brief Get parameter validation status for UI
     */
    struct ValidationStatus {
        bool is_valid = true;
        bool has_warnings = false;
        std::string status_message;
        std::string status_color;  // ImGui color code
    };

    ValidationStatus get_validation_status(const std::string& key) const {
        auto& registry = ParameterRegistry::instance();
        auto param_def = registry.get_definition(key);

        if (!param_def) {
            return {"Unknown parameter", false, false, "#FF0000"};
        }

        ValidationStatus status;
        auto result = registry.validate_parameter(key, param_def->current_value);

        if (!result) {
            status.is_valid = false;
            status.status_message = result.errors[0];
            status.status_color = "#FF4444";
        } else if (!result.warnings.empty()) {
            status.has_warnings = true;
            status.status_message = result.warnings[0];
            status.status_color = "#FFAA44";
        } else {
            status.status_message = "Valid";
            status.status_color = "#44FF44";
        }

        return status;
    }

    /**
     * @brief Get parameter physics info for tooltips
     */
    std::string get_physics_info(const std::string& key) const {
        auto& registry = ParameterRegistry::instance();
        auto param_def = registry.get_definition(key);

        if (!param_def || !param_def->physics_calculator) {
            return "";
        }

        std::string info = "Physics-calculated parameter\n";
        info += "Dependencies: ";

        // Add dependency information
        if (param_def->physics_calculator) {
            info += "Based on material, nozzle size, and print conditions";
        }

        return info;
    }

    /**
     * @brief Render parameter widget with validation feedback
     */
    template<typename T>
    bool render_parameter_widget(const std::string& key, const std::string& label, T& value) {
        auto config = get_widget_config(key);
        auto validation = get_validation_status(key);
        bool changed = false;

        // Apply validation color
        if (!validation.is_valid) {
            ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(255, 68, 68, 30));
        } else if (validation.has_warnings) {
            ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(255, 170, 68, 30));
        }

        // Render appropriate widget based on type
        switch (config.widget_type) {
            case ParameterWidgetType::SLIDER:
                changed = render_slider_widget(key, label, value);
                break;
            case ParameterWidgetType::INPUT:
                changed = render_input_widget(key, label, value);
                break;
            case ParameterWidgetType::CHECKBOX:
                changed = render_checkbox_widget(key, label, value);
                break;
            case ParameterWidgetType::COMBO:
                changed = render_combo_widget(key, label, value, config.combo_options);
                break;
            default:
                changed = render_input_widget(key, label, value);
        }

        if (!validation.is_valid || validation.has_warnings) {
            ImGui::PopStyleColor();
        }

        // Show validation feedback
        if (config.show_validation_feedback && (!validation.is_valid || validation.has_warnings)) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "⚠");
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", validation.status_message.c_str());
            }
        }

        // Show physics info
        if (config.show_physics_info) {
            auto physics_info = get_physics_info(key);
            if (!physics_info.empty()) {
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.3f, 0.7f, 1.0f, 1.0f), "🔬");
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", physics_info.c_str());
                }
            }
        }

        // Handle value changes
        if (changed) {
            auto& registry = ParameterRegistry::instance();
            registry.set_value(key, value);
        }

        return changed;
    }

    /**
     * @brief Get parameter suggestions based on current settings
     */
    std::vector<std::string> get_parameter_suggestions(const std::string& key) const {
        auto& registry = ParameterRegistry::instance();
        auto validation = ParameterValidator::validate_all_parameters();

        return validation.suggestions;
    }

    /**
     * @brief Check if parameter has been modified from default
     */
    bool is_parameter_modified(const std::string& key) const {
        auto& registry = ParameterRegistry::instance();
        auto param_def = registry.get_definition(key);

        if (!param_def) {
            return false;
        }

        return param_def->current_value != param_def->default_value;
    }

    /**
     * @brief Reset parameter to default value
     */
    void reset_parameter_to_default(const std::string& key) {
        auto& registry = ParameterRegistry::instance();
        auto param_def = registry.get_definition(key);

        if (param_def) {
            registry.set_value(key, param_def->default_value);
        }
    }

private:
    ParameterUIAdapter() = default;

    std::map<ParameterCategory, ParameterGroup> groups_;
    std::map<std::string, ParameterWidgetConfig> widget_configs_;
    std::map<std::string, std::vector<std::string>> search_index_;

    /**
     * @brief Set up parameter groups for UI organization
     */
    void setup_parameter_groups() {
        // Basic Parameters
        groups_[ParameterCategory::BASIC] = {
            "basic",
            "Basic Settings",
            "🔧",
            {"layer_height", "first_layer_height", "line_width", "nozzle_diameter", "print_speed"},
            1
        };

        // Cooling Parameters
        groups_[ParameterCategory::COOLING] = {
            "cooling",
            "Cooling",
            "❄️",
            {"fan_speed", "fan_min_speed", "fan_max_speed", "nozzle_temperature", "bed_temperature",
             "fan_cooling_layer_time", "fan_full_speed_layer_time", "bridge_fan_speed"},
            2
        };

        // Motion Parameters
        groups_[ParameterCategory::MOTION] = {
            "motion",
            "Motion",
            "🚀",
            {"acceleration_print", "acceleration_travel", "jerk_print", "jerk_travel",
             "travel_speed", "z_hop_speed", "vibration_limit"},
            3
        };

        // Quality Parameters
        groups_[ParameterCategory::QUALITY] = {
            "quality",
            "Quality",
            "⭐",
            {"external_perimeter_speed", "bridge_speed", "bridge_flow_ratio", "gap_fill_speed",
             "overhang_speed_factor", "external_perimeter_extrusion_width"},
            4
        };

        // Support Parameters
        groups_[ParameterCategory::SUPPORT] = {
            "support",
            "Support",
            "🏗️",
            {"enable_support", "support_density", "support_overhang_threshold",
             "support_pattern", "support_xy_distance"},
            5
        };

        // Advanced Parameters
        groups_[ParameterCategory::ADVANCED] = {
            "advanced",
            "Advanced",
            "⚙️",
            {"retraction_distance", "retraction_speed", "pressure_advance_factor",
             "infill_overlap", "adaptive_layer_heights"},
            6
        };
    }

    /**
     * @brief Set up widget configurations
     */
    void setup_widget_configs() {
        // Fan speed slider
        widget_configs_["fan_speed"] = {
            ParameterWidgetType::SLIDER,
            "Cooling fan speed percentage",
            {},
            true,
            true,
            true,
            ""
        };

        // Temperature sliders
        widget_configs_["nozzle_temperature"] = {
            ParameterWidgetType::SLIDER,
            "Hotend temperature in Celsius",
            {},
            true,
            true,
            true,
            ""
        };

        widget_configs_["bed_temperature"] = {
            ParameterWidgetType::SLIDER,
            "Bed temperature in Celsius",
            {},
            true,
            true,
            true,
            ""
        };

        // Speed sliders
        widget_configs_["print_speed"] = {
            ParameterWidgetType::SLIDER,
            "General print speed in mm/s",
            {},
            true,
            true,
            true,
            ""
        };

        // Boolean toggles
        widget_configs_["enable_support"] = {
            ParameterWidgetType::CHECKBOX,
            "Enable support structure generation",
            {},
            true,
            true,
            false,
            ""
        };

        // Pattern selection
        widget_configs_["support_pattern"] = {
            ParameterWidgetType::COMBO,
            "Support structure pattern type",
            {"grid", "lines", "tree", "organic", "gyroid"},
            true,
            true,
            false,
            ""
        };
    }

    /**
     * @brief Set up search index
     */
    void setup_search_index() {
        auto& registry = ParameterRegistry::instance();

        for (const auto& key : registry.get_all_parameter_keys()) {
            auto param_def = registry.get_definition(key);
            if (param_def) {
                // Index by display name
                search_index_[param_def->display_name].push_back(key);

                // Index by category
                std::string category_name = get_category_name(param_def->category);
                search_index_[category_name].push_back(key);

                // Index by keywords in description
                const auto& desc = param_def->constraints.description;
                if (!desc.empty()) {
                    std::istringstream iss(desc);
                    std::string word;
                    while (iss >> word) {
                        if (word.length() > 3) {  // Skip short words
                            search_index_[word].push_back(key);
                        }
                    }
                }
            }
        }
    }

    /**
     * @brief Check if category should be shown in UI mode
     */
    bool should_show_in_mode(ParameterCategory category, UIMode mode) const {
        switch (mode) {
            case UIMode::SIMPLE:
                return category == ParameterCategory::BASIC;
            case UIMode::STANDARD:
                return category == ParameterCategory::BASIC ||
                       category == ParameterCategory::COOLING ||
                       category == ParameterCategory::MOTION;
            case UIMode::EXPERT:
                return true;  // Show all categories
            case UIMode::DEVELOPER:
                return true;  // Show all categories
            default:
                return false;
        }
    }

    /**
     * @brief Check if parameter should be shown in UI mode
     */
    bool should_show_parameter_in_mode(const std::string& key, UIMode mode) const {
        auto& registry = ParameterRegistry::instance();
        auto param_def = registry.get_definition(key);

        if (!param_def) {
            return false;
        }

        switch (mode) {
            case UIMode::SIMPLE:
                return param_def->ui_simple_mode;
            case UIMode::STANDARD:
                return param_def->ui_simple_mode || param_def->ui_priority >= 70;
            case UIMode::EXPERT:
                return param_def->ui_expert_mode;
            case UIMode::DEVELOPER:
                return true;  // Show all parameters
            default:
                return false;
        }
    }

    /**
     * @brief Check if parameter matches search criteria
     */
    bool matches_search_criteria(const std::string& key, const SearchOptions& options) const {
        auto& registry = ParameterRegistry::instance();
        auto param_def = registry.get_definition(key);

        if (!param_def) {
            return false;
        }

        // Check UI mode filter
        if (!should_show_parameter_in_mode(key, options.mode_filter)) {
            return false;
        }

        // Check category filter
        if (!options.category_filters.empty()) {
            if (std::find(options.category_filters.begin(), options.category_filters.end(),
                         param_def->category) == options.category_filters.end()) {
                return false;
            }
        }

        // Check modified only filter
        if (options.show_modified_only && !is_parameter_modified(key)) {
            return false;
        }

        // Check physics-based only filter
        if (options.show_physics_based_only && !param_def->physics_calculator) {
            return false;
        }

        // Check search query
        if (!options.search_query.empty()) {
            std::string query_lower = to_lower(options.search_query);
            std::string key_lower = to_lower(key);
            std::string display_lower = to_lower(param_def->display_name);
            std::string desc_lower = to_lower(param_def->constraints.description);

            if (key_lower.find(query_lower) == std::string::npos &&
                display_lower.find(query_lower) == std::string::npos &&
                desc_lower.find(query_lower) == std::string::npos) {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Get category name as string
     */
    std::string get_category_name(ParameterCategory category) const {
        switch (category) {
            case ParameterCategory::BASIC: return "Basic";
            case ParameterCategory::COOLING: return "Cooling";
            case ParameterCategory::MOTION: return "Motion";
            case ParameterCategory::QUALITY: return "Quality";
            case ParameterCategory::SUPPORT: return "Support";
            case ParameterCategory::ADHESION: return "Adhesion";
            case ParameterCategory::ADVANCED: return "Advanced";
            case ParameterCategory::MATERIAL: return "Material";
            case ParameterCategory::PRINTER: return "Printer";
            case ParameterCategory::EXPERIMENTAL: return "Experimental";
            default: return "Unknown";
        }
    }

    /**
     * @brief Convert string to lowercase
     */
    std::string to_lower(const std::string& str) const {
        std::string result = str;
        std::transform(result.begin(), result.end(), result.begin(),
                      [](unsigned char c) { return std::tolower(c); });
        return result;
    }

    /**
     * @brief Render slider widget
     */
    template<typename T>
    bool render_slider_widget(const std::string& key, const std::string& label, T& value) {
        auto& registry = ParameterRegistry::instance();
        auto param_def = registry.get_definition(key);

        if (!param_def) {
            return false;
        }

        const auto& constraints = param_def->constraints;
        double min_val = std::holds_alternative<double>(constraints.min_value) ?
                        std::get<double>(constraints.min_value) :
                        static_cast<double>(std::get<int>(constraints.min_value));
        double max_val = std::holds_alternative<double>(constraints.max_value) ?
                        std::get<double>(constraints.max_value) :
                        static_cast<double>(std::get<int>(constraints.max_value));

        double current_val = static_cast<double>(value);
        bool changed = ImGui::SliderDouble(label.c_str(), &current_val, min_val, max_val, "%.2f");

        if (changed) {
            value = static_cast<T>(current_val);
        }

        return changed;
    }

    /**
     * @brief Render input widget
     */
    template<typename T>
    bool render_input_widget(const std::string& key, const std::string& label, T& value) {
        if constexpr (std::is_same_v<T, bool>) {
            return render_checkbox_widget(key, label, value);
        } else if constexpr (std::is_integral_v<T>) {
            int int_value = static_cast<int>(value);
            bool changed = ImGui::InputInt(label.c_str(), &int_value);
            if (changed) {
                value = static_cast<T>(int_value);
            }
            return changed;
        } else if constexpr (std::is_floating_point_v<T>) {
            double double_value = static_cast<double>(value);
            bool changed = ImGui::InputDouble(label.c_str(), &double_value, 0.1, 1.0, "%.3f");
            if (changed) {
                value = static_cast<T>(double_value);
            }
            return changed;
        } else {
            return false;
        }
    }

    /**
     * @brief Render checkbox widget
     */
    template<typename T>
    bool render_checkbox_widget(const std::string& key, const std::string& label, T& value) {
        if constexpr (std::is_same_v<T, bool>) {
            return ImGui::Checkbox(label.c_str(), &value);
        } else {
            return false;
        }
    }

    /**
     * @brief Render combo widget
     */
    template<typename T>
    bool render_combo_widget(const std::string& key, const std::string& label, T& value,
                            const std::vector<std::string>& options) {
        if constexpr (std::is_same_v<T, std::string>) {
            const char* preview_value = value.c_str();

            if (ImGui::BeginCombo(label.c_str(), preview_value)) {
                for (const auto& option : options) {
                    bool is_selected = (value == option);
                    if (ImGui::Selectable(option.c_str(), is_selected)) {
                        value = option;
                        ImGui::EndCombo();
                        return true;
                    }
                    if (is_selected) {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }
            return false;
        } else {
            return false;
        }
    }
};

} // namespace ui
} // namespace turbo_snail