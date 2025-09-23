#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <chrono>
#include <functional>

#include "../../printer/management/printer_manager.hpp"
#include "../../config/printers/printer_profile.hpp"
#include "../imgui/imgui.h"
#include "../imgui/imgui_stdlib.h"

namespace turbo_snail::ui {

// Configuration categories
enum class ConfigCategory {
    CONNECTION,
    GENERAL,
    EXTRUDERS,
    BUILD_PLATFORM,
    MOTION,
    TEMPERATURES,
    FEATURES,
    GCODE,
    MAINTENANCE,
    ADVANCED
};

// Configuration validation result
struct ConfigValidationResult {
    bool is_valid = true;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::map<std::string, std::string> recommendations;
};

// Configuration backup
struct ConfigBackup {
    std::string id;
    std::string name;
    std::string description;
    std::chrono::system_clock::time_point created_at;
    std::string printer_id;
    std::string printer_name;
    size_t config_size;
    bool is_auto_backup = false;
};

// Synchronization status
struct SyncStatus {
    bool is_syncing = false;
    double progress = 0.0;
    std::string current_operation;
    std::string status_message;
    std::chrono::system_clock::time_point last_sync;
    bool sync_successful = true;
    std::string last_error;
};

// Main printer configuration panel
class PrinterConfigurationPanel {
public:
    PrinterConfigurationPanel();
    ~PrinterConfigurationPanel();

    void render();
    void set_visible(bool visible) { visible_ = visible; }
    bool is_visible() const { return visible_; }

    // Printer management
    void set_selected_printer(const std::string& printer_id);
    std::string get_selected_printer() const;
    void refresh_configuration();

    // Configuration management
    bool save_configuration();
    bool load_configuration(const std::string& config_path);
    bool reset_to_defaults();
    bool create_backup(const std::string& name = "");
    bool restore_backup(const std::string& backup_id);
    bool export_configuration(const std::string& file_path);
    bool import_configuration(const std::string& file_path);

    // Validation and testing
    ConfigValidationResult validate_configuration();
    bool test_configuration();
    bool apply_configuration();

    // Event callbacks
    using ConfigChangedCallback = std::function<void(const std::string&)>;
    using ConfigSavedCallback = std::function<void(const std::string&)>;
    using ConfigSyncCallback = std::function<void(const std::string&, bool)>;

    void set_config_changed_callback(ConfigChangedCallback callback);
    void set_config_saved_callback(ConfigSavedCallback callback);
    void set_config_sync_callback(ConfigSyncCallback callback);

private:
    // UI state
    bool visible_ = false;
    std::string selected_printer_id_;
    ConfigCategory current_category_ = ConfigCategory::CONNECTION;

    // Configuration data
    turbo_snail::printer::management::ManagedPrinter current_printer_;
    turbo_snail::config::PrinterProfile current_profile_;
    std::map<std::string, std::string> modified_settings_;

    // Modified state tracking
    bool has_unsaved_changes_ = false;
    std::chrono::system_clock::time_point last_change_time_;

    // Validation state
    ConfigValidationResult last_validation_;
    bool show_validation_results_ = false;

    // Synchronization state
    SyncStatus sync_status_;
    bool auto_sync_enabled_ = true;
    std::chrono::seconds sync_interval_{300}; // 5 minutes

    // Backup management
    std::vector<ConfigBackup> available_backups_;
    bool show_backup_dialog_ = false;
    std::string backup_name_;
    std::string backup_description_;

    // UI layout
    ImVec2 panel_size_{800, 600};
    float sidebar_width_ = 200.0f;
    bool show_presets_ = true;
    bool show_advanced_ = false;
    bool show_tooltips_ = true;

    // Form inputs
    struct ConnectionConfig {
        std::string ip_address;
        int port = 80;
        std::string serial_port;
        int baud_rate = 115200;
        std::string connection_type;
        std::string access_code;
        bool enable_ssl = false;
        int timeout = 30;
    } connection_config_;

    struct GeneralConfig {
        std::string name;
        std::string manufacturer;
        std::string model;
        std::string firmware_version;
        std::string location;
        std::string group;
        std::vector<std::string> tags;
        std::string notes;
    } general_config_;

    // Event callbacks
    ConfigChangedCallback config_changed_callback_;
    ConfigSavedCallback config_saved_callback_;
    ConfigSyncCallback config_sync_callback_;

    // Printer manager reference
    turbo_snail::printer::management::PrinterManager& printer_manager_;

    // UI rendering methods
    void render_header();
    void render_sidebar();
    void render_main_content();
    void render_footer();

    // Category rendering
    void render_connection_config();
    void render_general_config();
    void render_extruders_config();
    void render_build_platform_config();
    void render_motion_config();
    void render_temperatures_config();
    void render_features_config();
    void render_gcode_config();
    void render_maintenance_config();
    void render_advanced_config();

    // Connection configuration
    void render_connection_type_selector();
    void render_network_settings();
    void render_usb_settings();
    void render_cloud_settings();
    void render_connection_test();

    // Extruder configuration
    void render_extruder_list();
    void render_extruder_details(int extruder_index);
    void render_extruder_capabilities(int extruder_index);
    void render_extruder_materials(int extruder_index);

    // Build platform configuration
    void render_bed_settings();
    void render_leveling_options();
    void render_surface_options();
    void render_bed_mesh_visualization();

    // Motion configuration
    void render_axis_settings();
    void render_acceleration_settings();
    void render_jerk_settings();
    void render_linear_advance_settings();

    // Temperature configuration
    void render_hotend_settings();
    void render_bed_settings();
    void render_chamber_settings();
    void render_cooling_settings();

    // Features configuration
    void render_feature_toggles();
    void render_multi_material_settings();
    void render_camera_settings();
    void render_safety_features();

    // G-code configuration
    void render_start_gcode_editor();
    void render_end_gcode_editor();
    void render_layer_change_gcode();
    void render_macro_settings();

    // Maintenance configuration
    void render_maintenance_schedule();
    void render_calibration_settings();
    void render_diagnostic_tools();
    void render_firmware_update();

    // Advanced configuration
    void render_expert_settings();
    void render_developer_options();
    void render_network_advanced();
    void render_debug_options();

    // UI controls
    void render_action_buttons();
    void render_validation_results();
    void render_sync_status();
    void render_backup_controls();

    // Presets and profiles
    void render_preset_selector();
    void render_profile_management();
    void render_config_comparison();

    // Dialogs
    void render_backup_dialog();
    void render_import_dialog();
    void render_export_dialog();
    void render_reset_confirmation();

    // Configuration management
    void load_printer_configuration();
    void save_printer_configuration();
    void apply_configuration_changes();
    void sync_configuration_with_printer();
    void create_configuration_backup();

    // Validation
    ConfigValidationResult validate_connection_config();
    ConfigValidationResult validate_general_config();
    ConfigValidationResult validate_extruder_config();
    ConfigValidationResult validate_motion_config();
    ConfigValidationResult validate_temperature_config();

    // Backup management
    void load_available_backups();
    void delete_backup(const std::string& backup_id);
    void restore_from_backup(const std::string& backup_id);

    // Profile integration
    void sync_with_printer_profile();
    void create_custom_profile();
    void apply_profile_preset(const std::string& preset_name);

    // Input handling
    void handle_config_change(const std::string& key, const std::string& value);
    void handle_form_change();
    void mark_configuration_dirty();
    void clear_dirty_flag();

    // UI helpers
    void render_category_button(const std::string& label, ConfigCategory category, const std::string& icon);
    void render_setting_row(const std::string& label, const std::string& tooltip, const std::function<void()>& content);
    void render_text_input(const std::string& label, std::string& value, const std::string& tooltip = "");
    void render_number_input(const std::string& label, int& value, int min, int max, const std::string& tooltip = "");
    void render_float_input(const std::string& label, double& value, double min, double max, const std::string& tooltip = "");
    void render_checkbox(const std::string& label, bool& value, const std::string& tooltip = "");
    void render_combo_box(const std::string& label, std::string& value, const std::vector<std::string>& options, const std::string& tooltip = "");
    void render_color_picker(const std::string& label, ImVec4& color, const std::string& tooltip = "");

    void render_validation_indicator(const ConfigValidationResult& result);
    void render_sync_indicator(const SyncStatus& status);
    void render_backup_item(const ConfigBackup& backup);

    // Tooltips and help
    void render_config_tooltip(const std::string& tooltip);
    void render_help_button(const std::string& help_text);

    // Formatting and display
    std::string format_file_size(size_t size) const;
    std::string format_time_point(const std::chrono::system_clock::time_point& time) const;
    ImVec4 get_status_color(bool is_good) const;

    // Synchronization
    void start_sync();
    void stop_sync();
    void update_sync_status();
    void schedule_auto_sync();

    // Configuration conversion
    turbo_snail::config::PrinterProfile convert_to_profile(const turbo_snail::printer::management::ManagedPrinter& printer) const;
    turbo_snail::printer::management::ManagedPrinter apply_profile_to_printer(
        const turbo_snail::printer::management::ManagedPrinter& printer,
        const turbo_snail::config::PrinterProfile& profile) const;

    // Error handling
    void show_error_dialog(const std::string& title, const std::string& message);
    void show_warning_dialog(const std::string& title, const std::string& message);
    void show_info_dialog(const std::string& title, const std::string& message);

    // Utility methods
    bool has_unsaved_changes() const;
    bool is_configuration_valid() const;
    std::string generate_backup_name() const;
    std::string get_config_file_path(const std::string& printer_id) const;
    std::vector<std::string> get_available_presets() const;
    std::map<std::string, std::string> get_config_differences() const;

    // Persistence
    bool save_configuration_to_file(const std::string& file_path);
    bool load_configuration_from_file(const std::string& file_path);
    void load_configuration_defaults();
};

// Configuration comparison tool
class ConfigComparisonTool {
public:
    struct ConfigDifference {
        std::string key;
        std::string label;
        std::string old_value;
        std::string new_value;
        bool is_significant = false;
        std::string category;
    };

    static void render_comparison_dialog(const std::map<std::string, std::string>& old_config,
                                        const std::map<std::string, std::string>& new_config);
    static std::vector<ConfigDifference> find_differences(const std::map<std::string, std::string>& old_config,
                                                          const std::map<std::string, std::string>& new_config);
    static bool apply_differences(std::map<std::string, std::string>& target_config,
                                 const std::vector<ConfigDifference>& differences);

private:
    static void render_difference_row(const ConfigDifference& diff);
    static void render_diff_summary(const std::vector<ConfigDifference>& differences);
};

// Configuration preset manager
class ConfigPresetManager {
public:
    struct ConfigPreset {
        std::string id;
        std::string name;
        std::string description;
        std::string category;
        std::map<std::string, std::string> settings;
        std::string compatible_printer_type;
        std::string author;
        std::chrono::system_clock::time_point created_at;
        bool is_builtin = false;
        int usage_count = 0;
    };

    static void render_preset_dialog();
    static std::vector<ConfigPreset> get_available_presets();
    static bool apply_preset(const std::string& preset_id, std::map<std::string, std::string>& config);
    static bool create_preset(const std::string& name, const std::string& description,
                             const std::map<std::string, std::string>& config);
    static bool delete_preset(const std::string& preset_id);

private:
    static std::vector<ConfigPreset> presets_;
    static void load_presets();
    static void save_presets();
    static void render_preset_list();
    static void render_preset_details(const ConfigPreset& preset);
};

// Configuration sync service
class ConfigSyncService {
public:
    static void start_sync_service();
    static void stop_sync_service();
    static bool sync_printer_config(const std::string& printer_id);
    static bool backup_config_to_cloud(const std::string& printer_id);
    static bool restore_config_from_cloud(const std::string& printer_id);
    static std::vector<std::string> get_cloud_backups(const std::string& printer_id);

private:
    static std::thread sync_thread_;
    static std::atomic<bool> running_;
    static void sync_worker();
    static bool upload_to_cloud(const std::string& printer_id, const std::string& config_data);
    static bool download_from_cloud(const std::string& printer_id, std::string& config_data);
};

} // namespace turbo_snail::ui