/**
 * @file turbo_snail_settings_simple.hpp
 * @brief Simplified TurboSnail settings header (C++17 compatible)
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <variant>
#include <functional>
#include <memory>
#include "../../config/gcode/print_config.hpp"

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

/**
 * @brief Setting value types (C++17 compatible)
 */
using SettingValue = std::variant<bool, int, double, std::string>;

/**
 * @brief Setting field definition (simplified)
 */
struct SettingField {
    std::string key;
    std::string title;
    std::string type;  // "range", "toggle"

    // Range-specific
    double min = 0.0;
    double max = 100.0;
    double step = 1.0;
    std::string unit;

    // Default value
    SettingValue default_value;
};

/**
 * @brief Setting group (category within a tab)
 */
struct SettingGroup {
    std::string id;
    std::string title;
    std::vector<SettingField> fields;
};

/**
 * @brief Settings tab (main category)
 */
struct SettingTab {
    std::string id;
    std::string title;
    std::vector<SettingGroup> groups;
};

/**
 * @brief Simplified settings state manager
 */
class SettingsStateManager {
public:
    SettingsStateManager();

    // Schema access
    const std::vector<SettingTab>& get_schema() const { return schema_; }

    // State management
    const SettingValue& get_value(const std::string& key) const;
    void set_value(const std::string& key, const SettingValue& value);

    // Change tracking
    bool has_unsaved_changes() const;
    void save_changes();
    void revert_changes();

    // Change callback
    void set_change_callback(std::function<void()> callback) { change_callback_ = callback; }

private:
    std::vector<SettingTab> schema_;
    std::map<std::string, SettingValue> current_values_;
    std::map<std::string, SettingValue> original_values_;
    std::function<void()> change_callback_;

    void initialize_defaults();
};

/**
 * @brief Simplified settings panel
 */
class TurboSnailSettingsPanel {
public:
    TurboSnailSettingsPanel(turbo_snail::config::PrintConfig& config);
    ~TurboSnailSettingsPanel();

    void render();
    void set_settings_changed_callback(std::function<void()> callback);

    SettingsStateManager& get_state_manager() { return *state_manager_; }
    const SettingsStateManager& get_state_manager() const { return *state_manager_; }

private:
    turbo_snail::config::PrintConfig& config_;
    std::unique_ptr<SettingsStateManager> state_manager_;
    std::function<void()> settings_changed_callback_;
};

/**
 * @brief Simplified config integration
 */
class ConfigIntegration {
public:
    // Convert simplified settings to existing PrintConfig
    static void to_print_config(const SettingsStateManager& turbo_snail_state,
                               turbo_snail::config::PrintConfig& config);

    // Convert existing PrintConfig to simplified settings
    static void from_print_config(const turbo_snail::config::PrintConfig& config,
                                 SettingsStateManager& turbo_snail_state);

    // Sync quality presets
    static void sync_quality_preset(const std::string& preset_name,
                                   SettingsStateManager& turbo_snail_state);
};

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail