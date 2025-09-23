/**
 * @file preset_management_interface.hpp
 * @brief Preset management interface for TurboSnail
 *
 * Provides a comprehensive interface for managing quality, material, and printer presets
 * with user-friendly GUI components and advanced features.
 */

#ifndef PRESET_MANAGEMENT_INTERFACE_HPP
#define PRESET_MANAGEMENT_INTERFACE_HPP

#include "orcaslicer_preset_database.hpp"
#include "../validation/real_time_settings_validator.hpp"
#include "../../ui/imgui/imgui.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace turbo_snail {
namespace config {
namespace presets {

/**
 * @brief Preset management actions
 */
enum class PresetAction {
    CREATE,      // Create new preset
    EDIT,        // Edit existing preset
    DUPLICATE,   // Duplicate existing preset
    DELETE,      // Delete preset
    EXPORT,      // Export preset to file
    IMPORT,      // Import preset from file
    SHARE,       // Share preset (online/community)
    RESET        // Reset to default
};

/**
 * @brief Preset categories for organization
 */
enum class PresetCategory {
    QUALITY,     // Quality presets (Fine, Standard, Draft)
    MATERIAL,    // Material presets (PLA, ABS, PETG, etc.)
    PRINTER,     // Printer presets (specific printers)
    USER         // User-defined custom presets
};

/**
 * @brief Preset management interface
 */
class PresetManagementInterface {
public:
    PresetManagementInterface();
    ~PresetManagementInterface();

    // Main rendering
    void render();
    void render_as_window(const char* title, bool* p_open = nullptr);
    void render_as_child();

    // Configuration
    void set_config_manager(ConfigManager* manager);
    void set_validation_manager(RealTimeSettingsValidator* validator);
    void set_window_size(ImVec2 size);
    void enable_advanced_features(bool enable);

    // Preset operations
    bool create_preset(PresetCategory category, const std::string& name);
    bool edit_preset(PresetCategory category, const std::string& name);
    bool delete_preset(PresetCategory category, const std::string& name);
    bool duplicate_preset(PresetCategory category, const std::string& name, const std::string& new_name);
    bool export_preset(PresetCategory category, const std::string& name, const std::string& filepath);
    bool import_preset(PresetCategory category, const std::string& filepath);

    // Preset application
    bool apply_preset(const std::string& quality_id, const std::string& material_id, const std::string& printer_id);
    bool apply_quality_preset(const std::string& preset_id);
    bool apply_material_preset(const std::string& preset_id);
    bool apply_printer_preset(const std::string& preset_id);

    // State queries
    bool has_unsaved_changes() const;
    bool is_preset_compatible(const std::string& quality_id, const std::string& material_id, const std::string& printer_id) const;
    std::vector<std::string> get_compatible_materials(const std::string& printer_id) const;
    std::vector<std::string> get_compatible_qualities(const std::string& material_id) const;

    // Callbacks
    using PresetChangeCallback = std::function<void(PresetCategory, const std::string&)>;
    void set_preset_change_callback(PresetChangeCallback callback);

    using ValidationCallback = std::function<void(const std::vector<std::string>&)>;
    void set_validation_callback(ValidationCallback callback);

private:
    // Core components
    std::unique_ptr<OrcaSlicerPresetDatabase> preset_db_;
    ConfigManager* config_manager_;
    RealTimeSettingsValidator* validator_;

    // UI state
    ImVec2 window_size_;
    bool advanced_features_enabled_;
    bool show_advanced_options_;
    bool show_validation_results_;
    bool show_preset_preview_;
    bool compact_mode_;

    // Current selection
    PresetCategory current_category_;
    std::string selected_quality_;
    std::string selected_material_;
    std::string selected_printer_;
    std::string search_filter_;

    // Editing state
    bool editing_preset_;
    PresetCategory editing_category_;
    std::string editing_name_;
    bool has_unsaved_changes_;

    // Callbacks
    PresetChangeCallback preset_change_callback_;
    ValidationCallback validation_callback_;

    // UI rendering sections
    void render_header();
    void render_category_tabs();
    void render_quality_presets();
    void render_material_presets();
    void render_printer_presets();
    void render_user_presets();
    void render_preset_preview();
    void render_validation_panel();
    void render_action_buttons();
    void render_search_filter();

    // Preset list rendering
    void render_preset_list(const std::vector<std::string>& preset_names, PresetCategory category);
    void render_preset_item(const std::string& preset_name, PresetCategory category);
    void render_preset_details(PresetCategory category, const std::string& preset_name);

    // Editing interfaces
    void render_preset_editor();
    void render_quality_editor();
    void render_material_editor();
    void render_printer_editor();

    // Action dialogs
    void render_create_dialog();
    void render_delete_dialog();
    void render_export_dialog();
    void render_import_dialog();

    // Utility methods
    std::vector<std::string> get_filtered_presets(PresetCategory category) const;
    std::string get_preset_description(PresetCategory category, const std::string& preset_name) const;
    ImVec4 get_preset_color(PresetCategory category) const;
    bool is_preset_modified(PresetCategory category, const std::string& preset_name) const;

    // Validation and compatibility
    void validate_current_selection();
    std::vector<std::string> get_validation_warnings() const;
    void render_compatibility_indicator();

    // File operations
    std::string get_preset_file_path(PresetCategory category, const std::string& preset_name) const;
    bool save_preset_to_file(PresetCategory category, const std::string& preset_name, const std::string& filepath);
    bool load_preset_from_file(PresetCategory category, const std::string& filepath);

    // Dialog state
    bool show_create_dialog_;
    bool show_delete_dialog_;
    bool show_export_dialog_;
    bool show_import_dialog_;
    std::string dialog_input_buffer_;
    std::string dialog_file_path_;

    // Performance optimization
    float last_render_time_;
    bool needs_refresh_;
};

/**
 * @brief Quick preset selector widget
 */
class QuickPresetSelector {
public:
    QuickPresetSelector();
    ~QuickPresetSelector();

    void render();
    void set_preset_database(OrcaSlicerPresetDatabase* db);
    void set_config_manager(ConfigManager* manager);

    // Selection access
    std::string get_selected_quality() const;
    std::string get_selected_material() const;
    std::string get_selected_printer() const;

    // Configuration
    void set_compact_mode(bool compact);
    void show_labels(bool show);
    void enable_tooltips(bool enable);

private:
    OrcaSlicerPresetDatabase* preset_db_;
    ConfigManager* config_manager_;

    // UI state
    bool compact_mode_;
    bool show_labels_;
    bool enable_tooltips_;

    // Selection state
    std::string selected_quality_;
    std::string selected_material_;
    std::string selected_printer_;

    // Rendering helpers
    void render_quality_selector();
    void render_material_selector();
    void render_printer_selector();
    void render_apply_button();
    void render_compatibility_status();

    // Utility methods
    ImVec2 get_selector_size() const;
    const char* get_quality_label(const std::string& preset_id) const;
    const char* get_material_label(const std::string& preset_id) const;
    const char* get_printer_label(const std::string& preset_id) const;
};

/**
 * @brief Preset sharing and community features
 */
class PresetSharingManager {
public:
    PresetSharingManager();
    ~PresetSharingManager();

    // Community features
    void render_community_browser();
    void render_upload_dialog();
    void render_download_dialog();

    // Sharing operations
    bool upload_preset(PresetCategory category, const std::string& preset_name, const std::string& description);
    bool download_preset(const std::string& preset_id, const std::string& author);
    bool rate_preset(const std::string& preset_id, int rating);
    bool comment_on_preset(const std::string& preset_id, const std::string& comment);

    // Discovery
    std::vector<std::string> search_community_presets(const std::string& query);
    std::vector<std::string> get_trending_presets();
    std::vector<std::string> get_recommended_presets();

    // User content
    std::vector<std::string> get_user_uploads();
    bool delete_user_upload(const std::string& preset_id);

private:
    // Network and community state
    bool is_online_;
    std::string user_token_;
    std::vector<std::string> cached_presets_;

    // UI state
    bool show_browser_;
    bool show_upload_dialog_;
    bool show_download_dialog_;
    std::string search_query_;
    std::string selected_community_preset_;

    // Rendering helpers
    void render_preset_card(const std::string& preset_id);
    void render_rating_stars(int rating);
    void render_preset_stats(const std::string& preset_id);

    // Network operations
    bool fetch_community_presets();
    bool submit_preset_rating(const std::string& preset_id, int rating);
    std::string generate_preset_share_code(PresetCategory category, const std::string& preset_name);
};

/**
 * @brief Utility functions for preset management
 */
namespace preset_utils {
    // File operations
    std::string generate_preset_filename(PresetCategory category, const std::string& name);
    bool backup_preset(PresetCategory category, const std::string& name);
    bool restore_preset_from_backup(PresetCategory category, const std::string& name);

    // Conversion utilities
    std::string preset_to_shareable_link(PresetCategory category, const std::string& name);
    bool import_from_shareable_link(const std::string& link);

    // Validation and compatibility
    bool validate_preset_structure(const nlohmann::json& preset_json);
    std::vector<std::string> check_preset_compatibility_with_config(const PrintConfig& config, PresetCategory category);

    // Metadata utilities
    std::string generate_preset_hash(PresetCategory category, const std::string& name);
    std::string get_preset_creation_date(PresetCategory category, const std::string& name);
    std::string get_preset_last_modified(PresetCategory category, const std::string& name);

    // UI helpers
    void render_preset_thumbnail(PresetCategory category, const std::string& name);
    void render_preset_tags(const std::vector<std::string>& tags);
    void render_preset_author_info(const std::string& author, const std::string& date);
}

} // namespace presets
} // namespace config
} // namespace turbo_snail

#endif // PRESET_MANAGEMENT_INTERFACE_HPP