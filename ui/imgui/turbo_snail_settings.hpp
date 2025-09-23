/**
 * @file turbo_snail_settings.hpp
 * @brief TurboSnail-style settings schema and validation system
 *
 * Implements the complete settings specification from TurboSnail UI reference
 * with validation, undo/redo support, and integration with existing config system.
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <variant>
#include <functional>
#include <memory>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include "../../config/gcode/print_config.hpp"

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

/**
 * @brief Setting value types (matching React component types)
 */
using SettingValue = std::variant<bool, int, double, std::string>;

/**
 * @brief Setting field definition (matches React schema structure)
 */
struct SettingField {
    std::string key;
    std::string title;
    std::string type;  // "range", "toggle", "dropdown", "text"

    // Range-specific
    double min = 0.0;
    double max = 100.0;
    double step = 1.0;
    std::string unit;

    // Dropdown-specific
    std::vector<std::string> options;

    // Default value
    SettingValue default_value;

    // Conditional visibility
    struct VisibilityCondition {
        std::string key;
        SettingValue expected_value;
    };
    std::vector<VisibilityCondition> visible_if;

    // Validation rules
    std::function<std::vector<std::string>(const SettingValue&)> validator;
};

/**
 * @brief Setting group (category within a tab)
 */
struct SettingGroup {
    std::string id;
    std::string title;
    std::vector<SettingField> fields;
    bool default_expanded = true;
};

/**
 * @brief Settings tab (main category)
 */
struct SettingsTab {
    std::string id;
    std::string title;
    std::vector<SettingGroup> groups;
};

/**
 * @brief Complete TurboSnail settings schema
 */
class TurboSnailSettingsSchema {
public:
    static std::vector<SettingsTab> get_schema();

private:
    static std::vector<SettingsTab> create_schema();
};

/**
 * @brief Settings state management with undo/redo support
 */
class SettingsStateManager {
public:
    SettingsStateManager();

    // State management
    void set_value(const std::string& key, const SettingValue& value);
    SettingValue get_value(const std::string& key) const;
    SettingValue get_value(const std::string& key, const SettingValue& default_val) const;

    // Undo/redo functionality
    bool can_undo() const { return !undo_stack_.empty(); }
    bool can_redo() const { return !redo_stack_.empty(); }
    void undo();
    void redo();
    void push_state(const std::map<std::string, SettingValue>& state);

    // Validation
    std::vector<std::string> validate_all() const;
    std::vector<std::string> validate_field(const std::string& key) const;

    // Import/export
    std::string export_to_json() const;
    bool import_from_json(const std::string& json);

    // Preset management
    void save_preset(const std::string& name);
    void load_preset(const std::string& name);
    std::vector<std::string> get_available_presets() const;

private:
    std::map<std::string, SettingValue> current_state_;
    std::vector<std::map<std::string, SettingValue>> undo_stack_;
    std::vector<std::map<std::string, SettingValue>> redo_stack_;
    size_t max_history_size_ = 50;

    void save_to_history();
};

/**
 * @brief Material-specific validation rules
 */
class MaterialValidator {
public:
    struct MaterialRange {
        double min_temp;
        double max_temp;
        double default_temp;
        bool requires_enclosure;
        bool requires_heated_bed;
    };

    static MaterialRange get_material_range(const std::string& material);
    static std::vector<std::string> validate_material_settings(
        const std::string& material,
        double nozzle_temp,
        double bed_temp);

private:
    static const std::map<std::string, MaterialRange> material_ranges_;
};

/**
 * @brief Physics and machine validation
 */
class MachineValidator {
public:
    static std::vector<std::string> validate_layer_height_vs_nozzle(
        double layer_height, double nozzle_diameter);
    static std::vector<std::string> validate_print_speeds(
        double outer_wall_speed, double inner_wall_speed, double travel_speed);
    static std::vector<std::string> validate_temperature_limits(
        double nozzle_temp, double bed_temp, const std::string& material);
};

/**
 * @brief Utility functions for setting conversion and formatting
 */
namespace setting_utils {
    std::string value_to_string(const SettingValue& value);
    SettingValue string_to_value(const std::string& str, const std::string& type);
    double value_to_double(const SettingValue& value);
    int value_to_int(const SettingValue& value);
    bool value_to_bool(const SettingValue& value);
    std::string value_to_string(const SettingValue& value);

    // Format values for display
    std::string format_value(const SettingValue& value, const std::string& unit = "");
    std::string format_range(double min, double max, const std::string& unit);

    // JSON conversion
    std::string value_to_json(const SettingValue& value);
    SettingValue json_to_value(const std::string& json_str, const std::string& type);
}

/**
 * @brief Settings integration with existing PrintConfig
 */
class ConfigIntegration {
public:
    // Convert TurboSnail settings to existing PrintConfig
    static void to_print_config(const SettingsStateManager& turbo_snail_state,
                               turbo_snail::config::PrintConfig& config);

    // Convert existing PrintConfig to TurboSnail settings
    static void from_print_config(const turbo_snail::config::PrintConfig& config,
                                 SettingsStateManager& turbo_snail_state);

    // Sync quality presets
    static void sync_quality_preset(const std::string& preset_name,
                                   SettingsStateManager& turbo_snail_state);
};

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail