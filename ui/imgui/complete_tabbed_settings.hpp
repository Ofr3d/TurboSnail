/**
 * @file complete_tabbed_settings.hpp
 * @brief Complete tabbed settings interface with progressive disclosure and validation
 *
 * Provides a comprehensive settings interface with Quality/Strength/Speed/Support/Advanced/Material tabs,
 * progressive disclosure (simple/expert mode), settings validation, and real-time preview.
 */

#pragma once

#include <imgui.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <variant>
#include "../../config/gcode/print_config.hpp"

namespace turbo_snail {
namespace gui {
namespace settings {

/**
 * @brief Setting value types
 */
using SettingValue = std::variant<bool, int, double, std::string>;

/**
 * @brief Setting field definition
 */
struct SettingField {
    std::string key;
    std::string title;
    std::string description;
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

    // Validation
    std::function<std::string(const SettingValue&)> validator;
    std::string validation_error;

    // UI properties
    bool is_expert = false;
    bool depends_on_advanced = false;
    std::string dependency_key;
    std::function<bool(const SettingValue&)> dependency_check;

    // Category for grouping
    std::string category;

    // Real-time preview
    bool has_preview = false;
    std::function<void(const SettingValue&)> on_preview_change;
};

/**
 * @brief Setting group (category within a tab)
 */
struct SettingGroup {
    std::string id;
    std::string title;
    std::string icon;
    std::vector<SettingField> fields;
    bool is_collapsed = false;
};

/**
 * @brief Settings tab (main category)
 */
struct SettingsTab {
    std::string id;
    std::string title;
    std::string icon;
    std::vector<SettingGroup> groups;
    int order = 0;
};

/**
 * @brief Validation result
 */
struct ValidationResult {
    bool is_valid = true;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::vector<std::string> suggestions;
};

/**
 * @brief Settings preset
 */
struct SettingsPreset {
    std::string id;
    std::string name;
    std::string description;
    std::map<std::string, SettingValue> values;
    std::string category;
    bool is_built_in = true;
};

/**
 * @brief Complete tabbed settings interface
 */
class CompleteTabbedSettings {
public:
    CompleteTabbedSettings(turbo_snail::config::PrintConfig& config);
    ~CompleteTabbedSettings();

    // Main rendering
    void render();

    // Mode management
    void set_expert_mode(bool expert) { expert_mode_ = expert; }
    bool is_expert_mode() const { return expert_mode_; }
    void toggle_expert_mode() { expert_mode_ = !expert_mode_; }

    // Settings management
    void reset_to_defaults();
    void reset_tab_to_defaults(const std::string& tab_id);
    void load_preset(const SettingsPreset& preset);
    void save_preset(const std::string& name, const std::string& category = "Custom");

    // Validation
    ValidationResult validate_all();
    ValidationResult validate_tab(const std::string& tab_id);
    ValidationResult validate_field(const std::string& field_key);
    bool has_validation_errors() const { return !current_validation_.errors.empty(); }
    const ValidationResult& get_current_validation() const { return current_validation_; }

    // Search and filtering
    void set_search_filter(const std::string& filter) { search_filter_ = filter; }
    void clear_search_filter() { search_filter_.clear(); }
    const std::string& get_search_filter() const { return search_filter_; }

    // Settings access
    const SettingValue& get_value(const std::string& key) const;
    void set_value(const std::string& key, const SettingValue& value);
    bool has_value(const std::string& key) const;

    // State management
    bool has_unsaved_changes() const { return has_unsaved_changes_; }
    void mark_as_saved() { has_unsaved_changes_ = false; }
    void save_current_state();
    void restore_last_saved_state();

    // Configuration synchronization
    void sync_from_config();
    void sync_to_config();

    // Callbacks
    void set_on_settings_changed(std::function<void()> callback) { on_settings_changed_ = callback; }
    void set_on_validation_changed(std::function<void(const ValidationResult&)> callback) { on_validation_changed_ = callback; }
    void set_on_preset_loaded(std::function<void(const SettingsPreset&)> callback) { on_preset_loaded_ = callback; }

    // Additional callbacks for integration
    void set_validation_callback(std::function<void(const ValidationResult&)> callback) { on_validation_changed_ = callback; }
    void set_field_change_callback(std::function<void(const std::string&, const SettingValue&)> callback) { on_field_changed_ = callback; }

    // Preset management
    const std::vector<SettingsPreset>& get_presets() const { return presets_; }
    void add_preset(const SettingsPreset& preset);
    void remove_preset(const std::string& preset_id);
    std::vector<SettingsPreset> get_presets_for_category(const std::string& category) const;

    // Real-time preview
    void enable_real_time_preview(bool enable) { real_time_preview_enabled_ = enable; }
    bool is_real_time_preview_enabled() const { return real_time_preview_enabled_; }

    // UI configuration
    void set_show_descriptions(bool show) { show_descriptions_ = show; }
    void set_show_validation_inline(bool show) { show_validation_inline_ = show; }
    void set_auto_validate(bool auto_validate) { auto_validate_ = auto_validate_; }

private:
    // Core data
    turbo_snail::config::PrintConfig& config_;
    std::vector<SettingsTab> tabs_;
    std::map<std::string, SettingValue> current_values_;
    std::map<std::string, SettingValue> original_values_;
    std::map<std::string, SettingValue> saved_values_;
    std::vector<SettingsPreset> presets_;

    // UI state
    std::string active_tab_id_;
    bool expert_mode_ = false;
    bool has_unsaved_changes_ = false;
    std::string search_filter_;
    bool show_descriptions_ = true;
    bool show_validation_inline_ = true;
    bool auto_validate_ = true;
    bool real_time_preview_enabled_ = true;

    // Validation
    ValidationResult current_validation_;

    // Callbacks
    std::function<void()> on_settings_changed_;
    std::function<void(const ValidationResult&)> on_validation_changed_;
    std::function<void(const SettingsPreset&)> on_preset_loaded_;
    std::function<void(const std::string&, const SettingValue&)> on_field_changed_;

    // Rendering methods
    void render_header();
    void render_tab_bar();
    void render_tab(const SettingsTab& tab);
    void render_group(const SettingGroup& group);
    void render_field(const SettingField& field);
    void render_validation_summary();
    void render_preset_controls();
    void render_search_bar();

    // Field rendering
    void render_range_field(const SettingField& field);
    void render_toggle_field(const SettingField& field);
    void render_dropdown_field(const SettingField& field);
    void render_text_field(const SettingField& field);
    void render_field_description(const SettingField& field);
    void render_field_validation(const SettingField& field);
    void render_field_preview(const SettingField& field);

    // Utility methods
    bool is_field_visible(const SettingField& field) const;
    bool is_field_enabled(const SettingField& field) const;
    std::string get_field_display_value(const SettingField& field) const;
    void on_field_changed(const std::string& key, const SettingValue& value);
    void update_validation();
    void notify_settings_changed();
    void trigger_real_time_preview(const SettingField& field, const SettingValue& value);

    // Schema initialization
    void initialize_schema();
    void initialize_quality_tab();
    void initialize_strength_tab();
    void initialize_speed_tab();
    void initialize_support_tab();
    void initialize_advanced_tab();
    void initialize_material_tab();
    void initialize_profile_tab();

    // Preset management
    void initialize_presets();
    SettingsPreset create_preset_from_current(const std::string& name, const std::string& category);

    // Validation helpers
    std::string validate_range(const SettingField& field, const SettingValue& value);
    std::string validate_dependency(const SettingField& field, const SettingValue& value);
    std::string validate_physical_constraints(const SettingField& field, const SettingValue& value);

    // Search and filtering
    bool field_matches_search(const SettingField& field) const;
    std::string get_search_highlight(const std::string& text) const;

    // Styling helpers
    void setup_field_layout();
    void render_field_label(const SettingField& field);
    void render_field_value(const SettingField& field);
    void render_field_controls(const SettingField& field);
};

/**
 * @brief Settings search widget
 */
class SettingsSearchWidget {
public:
    SettingsSearchWidget();
    ~SettingsSearchWidget();

    void render();
    void set_on_search_changed(std::function<void(const std::string&)> callback) { on_search_changed_ = callback; }
    void set_on_search_cleared(std::function<void()> callback) { on_search_cleared_ = callback; }

    const std::string& get_search_text() const { return search_text_; }
    void clear_search() { search_text_.clear(); }

private:
    std::string search_text_;
    std::function<void(const std::string&)> on_search_changed_;
    std::function<void()> on_search_cleared_;

    void render_search_box();
    void render_search_results();
    void render_search_suggestions();
};

/**
 * @brief Preset management widget
 */
class PresetManagementWidget {
public:
    PresetManagementWidget();
    ~PresetManagementWidget();

    void render(const std::vector<SettingsPreset>& presets,
               std::function<void(const SettingsPreset&)> on_load_preset,
               std::function<void(const std::string&)> on_save_preset,
               std::function<void(const std::string&)> on_delete_preset);

    void set_current_category(const std::string& category) { current_category_ = category; }
    const std::string& get_current_category() const { return current_category_; }

private:
    std::string current_category_;
    std::string new_preset_name_;
    std::string new_preset_description_;

    void render_preset_dropdown(const std::vector<SettingsPreset>& presets,
                               std::function<void(const SettingsPreset&)> on_load_preset);
    void render_preset_creation(std::function<void(const std::string&)> on_save_preset);
    void render_preset_deletion(const std::vector<SettingsPreset>& presets,
                               std::function<void(const std::string&)> on_delete_preset);
};

/**
 * @brief Validation summary widget
 */
class ValidationSummaryWidget {
public:
    ValidationSummaryWidget();
    ~ValidationSummaryWidget();

    void render(const ValidationResult& validation);
    void set_on_fix_errors(std::function<void()> callback) { on_fix_errors_ = callback; }
    void set_on_ignore_warnings(std::function<void()> callback) { on_ignore_warnings_ = callback; }

private:
    std::function<void()> on_fix_errors_;
    std::function<void()> on_ignore_warnings_;

    void render_error_count(const ValidationResult& validation);
    void render_warning_count(const ValidationResult& validation);
    void render_validation_details(const ValidationResult& validation);
    void render_action_buttons();
};

/**
 * @brief Real-time preview widget
 */
class RealTimePreviewWidget {
public:
    RealTimePreviewWidget();
    ~RealTimePreviewWidget();

    void render(const std::string& field_key, const SettingValue& value, const std::string& unit = "");
    void set_preview_data(const std::map<std::string, std::string>& data) { preview_data_ = data; }

private:
    std::map<std::string, std::string> preview_data_;

    void render_preview_text(const std::string& field_key, const SettingValue& value, const std::string& unit);
    void render_preview_visual(const std::string& field_key, const SettingValue& value);
    void render_preview_calculation(const std::string& field_key, const SettingValue& value);
};

/**
 * @brief Settings styling utilities
 */
class SettingsStyles {
public:
    static void apply_settings_style();
    static void apply_tab_style();
    static void apply_field_style();
    static void apply_validation_style();

    // Color helpers
    static ImVec4 get_tab_color(bool is_active);
    static ImVec4 get_validation_color(bool is_valid);
    static ImVec4 get_expert_field_color(bool is_expert, bool is_expert_mode);
    static ImVec4 get_dependency_color(bool is_enabled);

private:
    static bool styles_initialized_;
    static void initialize_styles();
};

/**
 * @brief Settings export/import utilities
 */
class SettingsIO {
public:
    static bool export_to_json(const CompleteTabbedSettings& settings, const std::string& filepath);
    static bool import_from_json(const std::string& filepath, CompleteTabbedSettings& settings);
    static bool export_to_ini(const CompleteTabbedSettings& settings, const std::string& filepath);
    static bool import_from_ini(const std::string& filepath, CompleteTabbedSettings& settings);

    // Preset management
    static bool save_preset(const SettingsPreset& preset, const std::string& filepath);
    static bool load_preset(const std::string& filepath, SettingsPreset& preset);
    static std::vector<SettingsPreset> load_presets_from_directory(const std::string& directory);
    static bool save_presets_to_directory(const std::vector<SettingsPreset>& presets, const std::string& directory);
};

} // namespace settings
} // namespace gui
} // namespace turbo_snail