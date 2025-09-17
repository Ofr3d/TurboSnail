#pragma once

#include <vector>
#include <string>
#include <memory>
#include <map>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <atomic>
#include <variant>
#include <optional>
#include <functional>

namespace TurboSnail {

// Data collection privacy levels
enum class PrivacyLevel {
    NONE,           // No data collection
    MINIMAL,        // Only essential parameters
    STANDARD,       // Recommended parameters
    DETAILED        // All relevant parameters
};

// Data profile types that users can enable/disable
enum class DataProfile {
    MACHINE_PROFILE,
    FILAMENT_PROFILE,
    PRINT_SETTINGS
};

// Data collection consent status
enum class ConsentStatus {
    NOT_ASKED,
    GRANTED,
    DENIED,
    REVOKED
};

// Machine profile parameters that directly influence print quality
struct MachineProfile {
    // Core specifications
    std::string printer_model;
    std::string firmware_version;
    std::string manufacturer;

    // Print chamber specifications
    double build_volume_x_mm;
    double build_volume_y_mm;
    double build_volume_z_mm;
    bool has_heated_chamber;
    double max_chamber_temp_celsius;

    // Extruder specifications
    int num_extruders;
    double nozzle_diameter_mm;
    double max_extruder_temp_celsius;
    std::string hotend_type;

    // Bed specifications
    std::string bed_type;
    double max_bed_temp_celsius;
    bool has_auto_bed_leveling;
    bool has_bed_mesh;

    // Motion system
    std::string kinematics_type; // Cartesian, CoreXY, Delta, etc.
    double max_feedrate_mm_s;
    double max_acceleration_mm_s2;
    double max_jerk_mm_s;

    // Cooling capabilities
    bool has_part_cooling_fan;
    bool has_heatsink_fan;
    bool has_chamber_fan;

    // Direct influence parameters
    std::string firmware_retraction_settings;
    std::string pressure_advance_settings;
    std::string linear_advance_settings;

    std::chrono::system_clock::time_point collected_at;
};

// Filament profile parameters that directly influence print quality
struct FilamentProfile {
    // Material properties
    std::string material_type;
    std::string brand;
    std::string color_name;

    // Physical properties affecting print
    double diameter_mm;
    double density_g_cm3;
    double glass_transition_temp_celsius;
    double melting_temp_celsius;
    double flow_coefficient;

    // Print temperature range
    double min_temp_celsius;
    double max_temp_celsius;
    double recommended_temp_celsius;

    // Bed temperature requirements
    double min_bed_temp_celsius;
    double max_bed_temp_celsius;
    double recommended_bed_temp_celsius;

    // Cooling requirements
    double min_fan_speed_percent;
    double max_fan_speed_percent;
    bool requires_enclosure;

    // Material behavior
    double shrinkage_percentage;
    double retraction_distance_mm;
    double retraction_speed_mm_s;
    bool is_flexible;
    bool is_conductive;
    bool is_food_safe;

    // Moisture sensitivity
    double moisture_sensitivity; // 0.0 to 1.0
    bool requires_drying;
    double drying_temp_celsius;
    double drying_time_hours;

    std::chrono::system_clock::time_point collected_at;
};

// Print settings parameters that directly influence print quality
struct PrintSettingsProfile {
    // Quality settings
    double layer_height_mm;
    double line_width_mm;
    double wall_thickness_mm;
    int wall_line_count;
    double bottom_thickness_mm;
    double top_thickness_mm;
    double infill_density_percent;
    std::string infill_pattern;

    // Speed settings
    double print_speed_mm_s;
    double travel_speed_mm_s;
    double initial_layer_speed_mm_s;
    double outer_wall_speed_mm_s;
    double inner_wall_speed_mm_s;
    double infill_speed_mm_s;

    // Temperature settings
    double nozzle_temp_celsius;
    double bed_temp_celsius;
    std::map<std::string, double> material_temperatures; // For multi-material

    // Cooling settings
    double fan_speed_percent;
    double initial_layer_fan_speed_percent;
    double regular_fan_speed_percent;
    double max_fan_speed_percent;
    double min_fan_speed_percent;

    // Adhesion and support
    std::string build_plate_adhesion_type; // None, Skirt, Brim, Raft
    double skirt_line_count;
    double skirt_distance_mm;
    bool generate_support;
    std::string support_pattern;
    double support_density_percent;
    double support_z_distance_mm;

    // Retraction settings
    bool enable_retraction;
    double retraction_distance_mm;
    double retraction_speed_mm_s;
    double retraction_prime_speed_mm_s;
    double retraction_min_travel_mm;

    // Advanced settings affecting quality
    double xy_compensation_mm;
    double z_seam_alignment; // Random, Sharpest corner, etc.
    bool enable_ironing;
    double ironing_spacing_mm;
    double ironing_flow_percent;
    bool enable_coasting;
    double coasting_volume_mm3;

    std::chrono::system_clock::time_point collected_at;
};

// User privacy preferences
struct PrivacyPreferences {
    // Individual profile controls
    std::map<DataProfile, bool> profile_enabled;
    std::map<DataProfile, PrivacyLevel> privacy_levels;

    // Global controls
    bool data_collection_enabled;
    bool share_anonymously;
    bool allow_research_use;
    bool allow_commercial_use;

    // Data retention
    std::chrono::days retention_period;
    bool auto_delete_expired;

    // Consent tracking
    ConsentStatus general_consent;
    std::map<DataProfile, ConsentStatus> profile_consents;
    std::chrono::system_clock::time_point last_consent_update;

    // User preferences
    std::string data_sharing_scope; // "none", "community", "research", "public"
    bool receive_data_benefits;
    bool receive_analytics;
};

// Anonymized data record
struct AnonymizedDataRecord {
    std::string data_id;
    std::string profile_type;
    std::map<std::string, std::variant<double, int, bool, std::string>> parameters;
    std::chrono::system_clock::time_point collected_at;
    std::chrono::system_clock::time_point anonymized_at;
    std::string hash_identifier; // Non-reversible hash of user identifier
};

// Data collection statistics
struct DataCollectionStats {
    size_t total_records_collected;
    size_t total_records_shared;
    std::map<DataProfile, size_t> profile_counts;
    std::map<PrivacyLevel, size_t> privacy_level_counts;
    std::chrono::system_clock::time_point last_collection;
    std::chrono::system_clock::time_point last_sharing;
};

class DataCollector {
public:
    DataCollector();
    ~DataCollector();

    // Privacy control methods
    bool initialize();
    bool start_data_collection();
    bool stop_data_collection();

    // User consent management
    bool set_consent(DataProfile profile, ConsentStatus consent);
    bool set_general_consent(ConsentStatus consent);
    ConsentStatus get_consent(DataProfile profile) const;
    ConsentStatus get_general_consent() const;

    // Profile enable/disable controls
    bool enable_profile(DataProfile profile, bool enabled);
    bool is_profile_enabled(DataProfile profile) const;
    std::vector<DataProfile> get_enabled_profiles() const;

    // Privacy level management
    bool set_privacy_level(DataProfile profile, PrivacyLevel level);
    PrivacyLevel get_privacy_level(DataProfile profile) const;

    // Data collection methods
    bool collect_machine_profile(const MachineProfile& profile);
    bool collect_filament_profile(const FilamentProfile& profile);
    bool collect_print_settings(const PrintSettingsProfile& settings);

    // Data retrieval (for user viewing)
    std::vector<MachineProfile> get_machine_profiles() const;
    std::vector<FilamentProfile> get_filament_profiles() const;
    std::vector<PrintSettingsProfile> get_print_settings() const;

    // Data management
    bool export_data(const std::string& filepath, DataProfile profile);
    bool delete_data(DataProfile profile);
    bool delete_all_data();
    bool clear_expired_data();

    // Privacy features
    std::vector<AnonymizedDataRecord> get_anonymized_data(DataProfile profile) const;
    bool anonymize_and_share_data(DataProfile profile);
    bool request_data_deletion();

    // User preferences management
    bool set_privacy_preferences(const PrivacyPreferences& preferences);
    PrivacyPreferences get_privacy_preferences() const;

    // Statistics and reporting
    DataCollectionStats get_statistics() const;
    std::string generate_privacy_report() const;
    std::string generate_data_report(DataProfile profile) const;

    // Compliance features
    bool is_gdpr_compliant() const;
    bool is_ccpa_compliant() const;
    std::vector<std::string> get_data_policies() const;

private:
    struct DataStorage {
        std::vector<MachineProfile> machine_profiles;
        std::vector<FilamentProfile> filament_profiles;
        std::vector<PrintSettingsProfile> print_settings_profiles;
        std::chrono::system_clock::time_point last_cleaned;
    };

    mutable std::mutex data_mutex_;
    mutable std::mutex preferences_mutex_;
    std::atomic<bool> is_running_{false};
    std::thread collection_thread_;

    DataStorage data_storage_;
    PrivacyPreferences preferences_;
    DataCollectionStats stats_;

    // Configuration
    std::chrono::seconds collection_interval_{3600}; // 1 hour
    std::chrono::days default_retention_{365}; // 1 year
    std::string user_identifier_hash_;
    std::string encryption_key_;

    // Private methods
    void collection_worker();
    void anonymize_worker();

    // Data validation and filtering
    MachineProfile filter_machine_data(const MachineProfile& profile, PrivacyLevel level) const;
    FilamentProfile filter_filament_data(const FilamentProfile& profile, PrivacyLevel level) const;
    PrintSettingsProfile filter_print_settings(const PrintSettingsProfile& settings, PrivacyLevel level) const;

    // Anonymization functions
    std::string anonymize_string(const std::string& input) const;
    double anonymize_numeric(double value, double range) const;
    std::string generate_data_id() const;
    std::string hash_user_identifier() const;

    // Privacy checks
    bool can_collect_data(DataProfile profile) const;
    bool can_share_data(DataProfile profile) const;
    bool has_valid_consent(DataProfile profile) const;

    // Data validation
    bool validate_machine_profile(const MachineProfile& profile) const;
    bool validate_filament_profile(const FilamentProfile& profile) const;
    bool validate_print_settings(const PrintSettingsProfile& settings) const;

    // Encryption and security
    std::string encrypt_data(const std::string& data) const;
    std::string decrypt_data(const std::string& encrypted) const;
    void secure_erase_data();

    // Compliance helpers
    void log_consent_change(DataProfile profile, ConsentStatus old_status, ConsentStatus new_status);
    void generate_audit_trail(const std::string& action, const std::string& details);

    // Storage management
    void save_preferences();
    void load_preferences();
    void cleanup_expired_data();
    void update_statistics();
};

}