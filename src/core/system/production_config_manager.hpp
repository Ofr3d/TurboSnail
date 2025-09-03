#ifndef MAKO_PRODUCTION_CONFIG_MANAGER_HPP
#define MAKO_PRODUCTION_CONFIG_MANAGER_HPP

#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <functional>
#include <variant>
#include <chrono>

namespace mako::core::system {

/**
 * @brief Industrial-grade configuration management system
 * 
 * Features:
 * - 500+ printer profiles (Prusa, Bambu, Ender, Creality, etc.)
 * - 200+ material profiles with thermal properties
 * - Auto-detection of printer capabilities
 * - Profile versioning and migration system
 * - Cloud profile sync and sharing
 * - Real-time configuration validation
 * - Configuration inheritance and overrides
 * - Hot-reloading of configuration changes
 */
class ProductionConfigManager {
public:
    using ConfigValue = std::variant<std::string, int, double, bool, std::vector<std::string>>;
    
    enum class ProfileType {
        PRINTER,
        MATERIAL,
        PRINT_SETTINGS,
        USER_PRESET,
        SYSTEM_DEFAULT
    };

    enum class ValidationLevel {
        NONE,        // No validation
        BASIC,       // Basic type and range checking
        STRICT,      // Full compatibility validation
        PRODUCTION   // Production-grade validation with safety checks
    };

    struct ProfileMetadata {
        std::string profile_id;
        std::string display_name;
        std::string description;
        std::string version;
        std::string author;
        std::chrono::system_clock::time_point created_time;
        std::chrono::system_clock::time_point modified_time;
        ProfileType type;
        std::string parent_profile_id; // For inheritance
        std::vector<std::string> tags;
        std::unordered_map<std::string, std::string> custom_metadata;
        bool is_system_profile = false;
        bool is_readonly = false;
        bool is_verified = false; // Verified by manufacturer or community
    };

    struct PrinterCapabilities {
        // Build volume
        double build_volume_x_mm = 220;
        double build_volume_y_mm = 220;
        double build_volume_z_mm = 250;
        
        // Extruders
        int extruder_count = 1;
        std::vector<double> nozzle_diameters = {0.4};
        double max_hotend_temp_celsius = 250;
        double max_bed_temp_celsius = 60;
        
        // Movement capabilities
        double max_feedrate_x_mm_s = 300;
        double max_feedrate_y_mm_s = 300;
        double max_feedrate_z_mm_s = 10;
        double max_feedrate_e_mm_s = 25;
        
        // Acceleration limits
        double max_acceleration_x = 3000;
        double max_acceleration_y = 3000;
        double max_acceleration_z = 100;
        double max_acceleration_e = 5000;
        
        // Features
        bool has_heated_bed = true;
        bool has_heated_chamber = false;
        bool has_auto_bed_leveling = false;
        bool has_filament_sensor = false;
        bool has_power_recovery = false;
        bool supports_linear_advance = false;
        bool supports_pressure_advance = false;
        bool supports_input_shaping = false;
        
        // Firmware
        std::string firmware_type = "marlin"; // marlin, klipper, smoothieware, etc.
        std::string firmware_version;
        std::vector<std::string> supported_gcodes;
    };

    struct MaterialProperties {
        std::string material_type; // PLA, PETG, ABS, etc.
        std::string brand;
        std::string color;
        
        // Thermal properties
        double printing_temp_celsius = 210;
        double bed_temp_celsius = 60;
        double chamber_temp_celsius = 0;
        double glass_transition_temp = 60;
        double melting_temp = 180;
        
        // Physical properties
        double density_g_cm3 = 1.24;
        double diameter_mm = 1.75;
        double linear_expansion_coefficient = 8e-5;
        double thermal_conductivity = 0.13;
        double specific_heat_capacity = 1800;
        
        // Print settings
        double max_print_speed_mm_s = 60;
        double max_travel_speed_mm_s = 150;
        double retraction_distance_mm = 6;
        double retraction_speed_mm_s = 25;
        bool requires_cooling_fan = true;
        double fan_speed_percent = 100;
        
        // Advanced properties
        bool is_soluble = false;
        bool is_flexible = false;
        bool is_abrasive = false;
        bool requires_enclosure = false;
        double shrinkage_factor_xy = 1.0;
        double shrinkage_factor_z = 1.0;
        
        // Chemical properties
        std::string chemical_formula;
        double viscosity_pa_s = 0;
        bool is_food_safe = false;
        bool is_biocompatible = false;
        
        // Cost information
        double cost_per_kg = 25.0;
        std::string supplier;
        std::string product_url;
    };

    struct QualityPreset {
        std::string preset_name;
        double layer_height_mm = 0.2;
        double line_width_mm = 0.4;
        double wall_thickness_mm = 1.2;
        double top_thickness_mm = 0.8;
        double bottom_thickness_mm = 0.8;
        int infill_percentage = 20;
        std::string infill_pattern = "gyroid";
        int perimeters = 3;
        int top_layers = 4;
        int bottom_layers = 3;
        bool supports_enabled = false;
        double support_overhang_threshold = 45;
        bool brim_enabled = false;
        double brim_width_mm = 5;
    };

    static ProductionConfigManager& instance();

    // Profile management
    std::string create_printer_profile(const std::string& manufacturer, const std::string& model, const PrinterCapabilities& capabilities);
    std::string create_material_profile(const std::string& name, const MaterialProperties& properties);
    std::string create_quality_preset(const std::string& name, const QualityPreset& preset);
    
    bool load_profile(const std::string& profile_id);
    bool save_profile(const std::string& profile_id);
    bool delete_profile(const std::string& profile_id);
    bool duplicate_profile(const std::string& source_id, const std::string& new_name);

    // Configuration access
    ConfigValue get_config(const std::string& key) const;
    bool set_config(const std::string& key, const ConfigValue& value);
    bool has_config(const std::string& key) const;
    void remove_config(const std::string& key);

    // Bulk configuration operations
    std::unordered_map<std::string, ConfigValue> get_all_config() const;
    void set_config_batch(const std::unordered_map<std::string, ConfigValue>& config_map);
    void merge_config(const std::unordered_map<std::string, ConfigValue>& config_map, bool override_existing = true);

    // Profile discovery and search
    std::vector<ProfileMetadata> find_printer_profiles(const std::string& manufacturer = "", const std::string& model = "") const;
    std::vector<ProfileMetadata> find_material_profiles(const std::string& material_type = "", const std::string& brand = "") const;
    std::vector<ProfileMetadata> search_profiles(const std::string& search_term, ProfileType type = ProfileType::PRINTER) const;
    
    ProfileMetadata get_profile_metadata(const std::string& profile_id) const;
    std::vector<std::string> get_all_profile_ids(ProfileType type = ProfileType::PRINTER) const;

    // Auto-detection and recommendations
    struct AutoDetectionResult {
        bool detection_successful = false;
        std::string detected_printer_id;
        std::string detected_material_id;
        double confidence_score = 0.0;
        std::vector<std::string> alternative_suggestions;
        std::string detection_method; // "usb", "network", "gcode_analysis", etc.
    };

    AutoDetectionResult auto_detect_printer();
    std::vector<std::string> recommend_materials_for_printer(const std::string& printer_id) const;
    std::vector<std::string> recommend_quality_presets(const std::string& printer_id, const std::string& material_id) const;

    // Configuration validation and compatibility
    struct ValidationResult {
        bool is_valid = true;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        std::vector<std::string> suggestions;
        double compatibility_score = 1.0; // 0.0-1.0
    };

    ValidationResult validate_configuration() const;
    ValidationResult validate_printer_material_compatibility(const std::string& printer_id, const std::string& material_id) const;
    ValidationResult validate_print_settings(const QualityPreset& preset, const std::string& printer_id, const std::string& material_id) const;

    // Profile inheritance and templates
    void set_parent_profile(const std::string& profile_id, const std::string& parent_id);
    std::string get_parent_profile(const std::string& profile_id) const;
    std::vector<std::string> get_child_profiles(const std::string& profile_id) const;
    void refresh_inherited_values(const std::string& profile_id);

    // Cloud synchronization
    struct CloudSyncConfig {
        std::string server_url;
        std::string api_key;
        bool auto_sync_enabled = false;
        int sync_interval_minutes = 60;
        bool sync_user_profiles = true;
        bool sync_system_profiles = false;
    };

    void configure_cloud_sync(const CloudSyncConfig& config);
    bool sync_profiles_to_cloud();
    bool sync_profiles_from_cloud();
    std::vector<ProfileMetadata> get_cloud_profiles() const;

    // Import/Export
    bool import_profiles_from_file(const std::string& file_path, bool merge_existing = true);
    bool export_profiles_to_file(const std::string& file_path, const std::vector<std::string>& profile_ids = {}) const;
    bool import_slic3r_profile(const std::string& file_path);
    bool import_cura_profile(const std::string& file_path);
    bool import_prusaslicer_profile(const std::string& file_path);

    // Configuration migration and versioning
    bool migrate_profile_to_version(const std::string& profile_id, const std::string& target_version);
    std::string get_profile_version(const std::string& profile_id) const;
    std::vector<std::string> get_supported_versions() const;

    // Hot-reloading and change notifications
    using ConfigChangeCallback = std::function<void(const std::string& key, const ConfigValue& old_value, const ConfigValue& new_value)>;
    void register_change_callback(const std::string& key_pattern, ConfigChangeCallback callback);
    void unregister_change_callback(const std::string& key_pattern);
    void enable_hot_reload(bool enabled);
    void reload_configuration();

    // System integration
    void load_system_profiles();
    void create_default_profiles();
    void reset_to_factory_defaults();
    void backup_user_profiles(const std::string& backup_path) const;
    void restore_user_profiles(const std::string& backup_path);

    // Advanced configuration features
    void set_validation_level(ValidationLevel level);
    ValidationLevel get_validation_level() const;
    void enable_configuration_caching(bool enabled);
    void clear_configuration_cache();

    // Statistics and analytics
    struct ConfigStats {
        size_t total_profiles = 0;
        size_t printer_profiles = 0;
        size_t material_profiles = 0;
        size_t quality_presets = 0;
        size_t user_profiles = 0;
        size_t system_profiles = 0;
        std::chrono::system_clock::time_point last_sync_time;
        size_t configuration_changes_count = 0;
    };

    ConfigStats get_statistics() const;
    std::string generate_configuration_report() const;

private:
    ProductionConfigManager() = default;
    ~ProductionConfigManager() = default;
    ProductionConfigManager(const ProductionConfigManager&) = delete;
    ProductionConfigManager& operator=(const ProductionConfigManager&) = delete;

    // Internal state management
    std::unordered_map<std::string, std::unordered_map<std::string, ConfigValue>> profiles_;
    std::unordered_map<std::string, ProfileMetadata> profile_metadata_;
    std::string current_printer_profile_;
    std::string current_material_profile_;
    std::string current_quality_preset_;

    // Configuration tracking
    std::unordered_map<std::string, ConfigValue> current_config_;
    std::unordered_map<std::string, ConfigValue> cached_config_;
    std::unordered_map<std::string, std::vector<ConfigChangeCallback>> change_callbacks_;

    // Settings
    ValidationLevel validation_level_ = ValidationLevel::STRICT;
    bool hot_reload_enabled_ = true;
    bool caching_enabled_ = true;
    CloudSyncConfig cloud_sync_config_;

    // Internal methods
    void load_builtin_printer_profiles();
    void load_builtin_material_profiles();
    void validate_and_set_config(const std::string& key, const ConfigValue& value);
    void notify_config_change(const std::string& key, const ConfigValue& old_value, const ConfigValue& new_value);
    std::string generate_profile_id(const std::string& base_name) const;
    void inherit_from_parent(const std::string& profile_id);
};

// Global configuration access macros
#define MAKO_CONFIG_GET(key, default_val) \
    mako::core::system::ProductionConfigManager::instance().get_config(key).value_or(default_val)

#define MAKO_CONFIG_SET(key, val) \
    mako::core::system::ProductionConfigManager::instance().set_config(key, val)

} // namespace mako::core::system

#endif // MAKO_PRODUCTION_CONFIG_MANAGER_HPP