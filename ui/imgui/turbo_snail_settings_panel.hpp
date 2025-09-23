/**
 * @file turbo_snail_settings_panel.hpp
 * @brief TurboSnail-style tabbed settings panel for ImGui
 *
 * Provides a complete tabbed settings interface matching the TurboSnail UI design
 * with right-aligned values, validation, and undo/redo support.
 */

#pragma once

#include "turbo_snail_settings.hpp"
#include "../../engine/config/print_config.hpp"
#include <imgui.h>
#include <functional>

namespace turbo_snail {
namespace gui {
namespace turbo_snail_settings {

/**
 * @brief TurboSnail-style settings panel component
 */
class TurboSnailSettingsPanel {
public:
    TurboSnailSettingsPanel(turbo_snail::config::PrintConfig& config);
    ~TurboSnailSettingsPanel();

    // Main rendering interface
    void render();

    // State management
    void reset_to_defaults();
    void load_preset(const std::string& preset_name);
    void save_preset(const std::string& preset_name);

    // Undo/redo
    bool can_undo() const { return state_manager_.can_undo(); }
    bool can_redo() const { return state_manager_.can_redo(); }
    void undo();
    void redo();

    // Validation status
    bool has_validation_errors() const { return !validation_warnings_.empty(); }
    const std::vector<std::string>& get_validation_warnings() const { return validation_warnings_; }

    // Settings access
    SettingsStateManager& get_state_manager() { return state_manager_; }
    const SettingsStateManager& get_state_manager() const { return state_manager_; }

    // Event callbacks
    void set_on_settings_changed(std::function<void()> callback) {
        on_settings_changed_ = callback;
    }

    // Convenience alias for consistency
    void set_settings_changed_callback(std::function<void()> callback) {
        set_on_settings_changed(callback);
    }

    void set_on_validation_error(std::function<void(const std::string&)> callback) {
        on_validation_error_ = callback;
    }

private:
    // Core components
    SettingsStateManager state_manager_;
    turbo_snail::config::PrintConfig& config_;
    std::vector<SettingsTab> schema_;

    // UI state
    std::string active_tab_id_;
    std::vector<std::string> validation_warnings_;
    std::string search_filter_;
    bool show_search_bar_ = true;

    // Event callbacks
    std::function<void()> on_settings_changed_;
    std::function<void(const std::string&)> on_validation_error_;

    // Rendering methods
    void render_header();
    void render_validation_warnings();
    void render_tab_bar();
    void render_tab(const SettingsTab& tab);
    void render_group(const SettingGroup& group);
    void render_field(const SettingField& field);
    void render_field_controls(const SettingField& field);

    // Field-specific rendering
    void render_range_field(const SettingField& field);
    void render_toggle_field(const SettingField& field);
    void render_dropdown_field(const SettingField& field);
    void render_text_field(const SettingField& field);

    // Utility methods
    bool is_field_visible(const SettingField& field) const;
    std::string get_field_display_value(const SettingField& field) const;
    void on_field_changed(const std::string& key, const SettingValue& value);
    void update_validation();
    void sync_with_config();

    // Styling helpers
    void setup_field_layout();
    void render_field_label(const std::string& title);
    void render_field_value(const SettingValue& value, const std::string& unit);
    void render_field_range_info(const SettingField& field);
};

/**
 * @brief Settings field widget for rendering individual controls
 */
class SettingsFieldWidget {
public:
    static bool render_range_control(const std::string& label, double* value,
                                   double min, double max, double step,
                                   const std::string& unit = "");
    static bool render_int_control(const std::string& label, int* value,
                                  int min, int max, const std::string& unit = "");
    static bool render_toggle_control(const std::string& label, bool* value);
    static bool render_dropdown_control(const std::string& label, std::string* value,
                                       const std::vector<std::string>& options);
    static bool render_text_control(const std::string& label, std::string* value);
};

/**
 * @brief Validation warning display widget
 */
class ValidationWidget {
public:
    static void render_warnings(const std::vector<std::string>& warnings);
    static void render_warning_icon(int count);
    static bool render_warning_popup(const std::vector<std::string>& warnings);
};

/**
 * @brief Undo/redo controls widget
 */
class UndoRedoWidget {
public:
    static void render_controls(TurboSnailSettingsPanel& panel);
    static void render_shortcut_info();
};

/**
 * @brief Preset management widget
 */
class PresetWidget {
public:
    static void render_controls(TurboSnailSettingsPanel& panel);
    static void render_preset_dropdown(TurboSnailSettingsPanel& panel);
    static void render_preset_management(TurboSnailSettingsPanel& panel);
};

} // namespace turbo_snail_settings
} // namespace gui
} // namespace turbo_snail