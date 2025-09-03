#pragma once

/**
 * @file profile_manager.hpp
 * @brief Professional Profile Management System
 * 
 * Handles print profiles, material profiles, and printer profiles like OrcaSlicer:
 * - Hierarchical profile inheritance
 * - Profile validation and compatibility checking  
 * - Import/export from other slicers
 * - Cloud sync and backup
 * - Version control and history
 */

#include "comprehensive_settings_framework.hpp"
#include <filesystem>
#include <chrono>

namespace mako::settings {

// Profile types
enum class ProfileType {
    PRINT,      // Print settings (quality, speed, support, etc.)
    MATERIAL,   // Material/filament settings
    PRINTER     // Printer hardware settings
};

// Profile metadata
struct ProfileInfo {
    std::string name;
    std::string display_name;
    std::string description;
    std::string author;
    std::string version;
    ProfileType type;
    
    // Timestamps
    std::chrono::system_clock::time_point created;
    std::chrono::system_clock::time_point modified;
    std::chrono::system_clock::time_point last_used;
    
    // Inheritance and compatibility
    std::string parent_profile;         // Inherits from this profile
    std::vector<std::string> compatible_materials;  // For print profiles
    std::vector<std::string> compatible_printers;   // For print/material profiles
    
    // Usage statistics
    int usage_count = 0;
    double average_print_time = 0.0;    // Hours
    double success_rate = 100.0;        // %
    
    // Flags
    bool is_system = false;             // Built-in profile
    bool is_custom = false;             // User-created
    bool is_favorite = false;           // User favorite
    bool needs_update = false;          // Newer version available
    
    // Cloud sync
    std::string cloud_id;               // For cloud synchronization
    bool is_shared = false;             // Shared with community
    int download_count = 0;             // Community downloads
    double rating = 0.0;                // Community rating (0-5)
};

// Profile data container
struct Profile {
    ProfileInfo info;
    std::map<std::string, SettingValue> settings;
    
    // Custom metadata
    std::map<std::string, std::string> custom_fields;
    
    // Validation results
    std::vector<std::string> validation_warnings;
    std::vector<std::string> validation_errors;
    bool is_valid = true;
    
    // Performance metrics (for print profiles)
    struct PerformanceMetrics {
        double estimated_print_time = 0.0;     // hours
        double estimated_material_usage = 0.0; // grams
        double estimated_cost = 0.0;            // currency
        double strength_rating = 0.0;           // 1-10
        double surface_quality_rating = 0.0;   // 1-10
    } metrics;
};

// Profile change tracking
struct ProfileChange {
    std::string setting_key;
    SettingValue old_value;
    SettingValue new_value;
    std::chrono::system_clock::time_point timestamp;
    std::string reason;     // "user_edit", "import", "auto_update", etc.
};

class ProfileManager {
public:
    ProfileManager();
    ~ProfileManager();
    
    // Initialization
    bool initialize(const std::filesystem::path& profiles_directory);
    bool scan_profiles();
    bool load_system_profiles();
    
    // Profile CRUD operations
    std::vector<std::string> list_profiles(ProfileType type);
    std::shared_ptr<Profile> get_profile(const std::string& name, ProfileType type);
    bool create_profile(const std::string& name, ProfileType type, const std::string& parent = "");
    bool duplicate_profile(const std::string& source, const std::string& target, ProfileType type);
    bool rename_profile(const std::string& old_name, const std::string& new_name, ProfileType type);
    bool delete_profile(const std::string& name, ProfileType type);
    
    // Profile saving and loading
    bool save_profile(const Profile& profile);
    bool save_profile_as(const Profile& profile, const std::string& new_name);
    bool load_profile(const std::string& name, ProfileType type, Profile& profile);
    bool reload_profile(const std::string& name, ProfileType type);
    
    // Profile inheritance
    bool set_parent_profile(const std::string& name, ProfileType type, const std::string& parent);
    std::vector<std::string> get_child_profiles(const std::string& name, ProfileType type);
    Profile resolve_inherited_profile(const std::string& name, ProfileType type);
    bool update_inherited_profiles(const std::string& parent_name, ProfileType type);
    
    // Profile validation
    bool validate_profile(Profile& profile);
    bool check_profile_compatibility(const std::string& print_profile, 
                                   const std::string& material_profile,
                                   const std::string& printer_profile);
    std::vector<std::string> get_compatible_materials(const std::string& print_profile);
    std::vector<std::string> get_compatible_printers(const std::string& profile_name, ProfileType type);
    
    // Profile search and filtering
    std::vector<std::string> search_profiles(const std::string& query, ProfileType type = ProfileType::PRINT);
    std::vector<std::string> filter_profiles_by_tag(const std::string& tag, ProfileType type);
    std::vector<std::string> get_favorite_profiles(ProfileType type);
    std::vector<std::string> get_recent_profiles(ProfileType type, int count = 10);
    
    // Import/Export
    bool import_profile(const std::filesystem::path& file_path, ProfileType type);
    bool export_profile(const std::string& name, ProfileType type, const std::filesystem::path& file_path);
    bool import_orca_slicer_profiles(const std::filesystem::path& orca_config_dir);
    bool import_prusa_slicer_profiles(const std::filesystem::path& prusa_config_dir);
    bool import_cura_profiles(const std::filesystem::path& cura_config_dir);
    
    // Backup and restore
    bool backup_profiles(const std::filesystem::path& backup_path);
    bool restore_profiles(const std::filesystem::path& backup_path);
    bool create_automatic_backup();
    std::vector<std::filesystem::path> list_backup_files();
    
    // Version control and history
    bool enable_profile_history(const std::string& name, ProfileType type);
    std::vector<ProfileChange> get_profile_history(const std::string& name, ProfileType type);
    bool revert_profile_change(const std::string& name, ProfileType type, 
                              const std::chrono::system_clock::time_point& timestamp);
    bool create_profile_checkpoint(const std::string& name, ProfileType type, const std::string& description);
    
    // Cloud synchronization
    bool enable_cloud_sync();
    bool sync_profile_to_cloud(const std::string& name, ProfileType type);
    bool sync_all_profiles_to_cloud();
    bool download_community_profile(const std::string& cloud_id);
    std::vector<ProfileInfo> browse_community_profiles(const std::string& category = "");
    
    // Statistics and analytics
    ProfileInfo get_profile_stats(const std::string& name, ProfileType type);
    void record_profile_usage(const std::string& name, ProfileType type, double print_time, bool success);
    std::map<std::string, int> get_usage_statistics();
    
    // Smart recommendations
    std::string recommend_print_profile(const std::string& material, const std::string& printer, 
                                       const std::string& use_case = "general");
    std::string recommend_material_profile(const std::string& filament_brand, const std::string& color);
    std::vector<std::string> get_similar_profiles(const std::string& name, ProfileType type);
    
    // Profile optimization
    bool optimize_profile_for_speed(Profile& profile);
    bool optimize_profile_for_quality(Profile& profile);
    bool optimize_profile_for_material_usage(Profile& profile);
    bool auto_tune_profile(Profile& profile, const std::vector<std::string>& failed_prints);
    
    // Events and callbacks
    using ProfileChangeCallback = std::function<void(const std::string&, ProfileType, const std::string&)>;
    void set_profile_change_callback(ProfileChangeCallback callback);
    
private:
    std::filesystem::path profiles_directory_;
    std::map<ProfileType, std::map<std::string, std::shared_ptr<Profile>>> profiles_;
    std::map<std::string, std::vector<ProfileChange>> profile_history_;
    ProfileChangeCallback change_callback_;
    
    // Helper methods
    std::filesystem::path get_profile_path(const std::string& name, ProfileType type);
    std::string get_profile_extension(ProfileType type);
    bool load_profile_from_file(const std::filesystem::path& file_path, Profile& profile);
    bool save_profile_to_file(const Profile& profile, const std::filesystem::path& file_path);
    
    // Inheritance helpers
    void apply_parent_settings(Profile& profile, const Profile& parent);
    std::vector<std::string> get_changed_settings(const Profile& profile, const Profile& parent);
    
    // Validation helpers
    bool validate_print_profile(Profile& profile);
    bool validate_material_profile(Profile& profile);
    bool validate_printer_profile(Profile& profile);
    
    // File format parsers
    bool parse_ini_format(const std::filesystem::path& file_path, std::map<std::string, SettingValue>& settings);
    bool parse_json_format(const std::filesystem::path& file_path, std::map<std::string, SettingValue>& settings);
    bool write_ini_format(const std::map<std::string, SettingValue>& settings, const std::filesystem::path& file_path);
    bool write_json_format(const std::map<std::string, SettingValue>& settings, const std::filesystem::path& file_path);
    
    // Helper methods for parsing
    SettingValue parse_setting_value(const std::string& value_str);
    std::string format_setting_value(const SettingValue& value);
    std::string format_setting_value_json(const SettingValue& value);
    bool parse_json_object(const std::string& json_str, std::map<std::string, SettingValue>& settings, const std::string& prefix);
    std::string escape_json_string(const std::string& str);
    std::string trim_string(const std::string& str);
    std::string get_current_timestamp();
    
    // System profile definitions
    void create_default_print_profiles();
    void create_default_material_profiles();
    void create_default_printer_profiles();
    
    // Migration helpers
    std::map<std::string, std::string> orca_to_mako_setting_map_;
    std::map<std::string, std::string> prusa_to_mako_setting_map_;
    std::map<std::string, std::string> cura_to_mako_setting_map_;
    void initialize_setting_mappings();
};

// Utility functions
namespace profile_utils {
    std::string generate_profile_id();
    std::string sanitize_profile_name(const std::string& name);
    bool is_valid_profile_name(const std::string& name);
    std::string get_profile_type_string(ProfileType type);
    ProfileType get_profile_type_from_string(const std::string& type_str);
    
    // Profile comparison
    double calculate_profile_similarity(const Profile& a, const Profile& b);
    std::vector<std::string> get_profile_differences(const Profile& a, const Profile& b);
    
    // Performance estimation
    double estimate_print_time(const Profile& print_profile, const Profile& material_profile, double model_volume);
    double estimate_material_usage(const Profile& print_profile, double model_volume);
    double estimate_print_cost(double material_usage, const Profile& material_profile);
    
    // Quality metrics
    double calculate_strength_rating(const Profile& print_profile, const Profile& material_profile);
    double calculate_surface_quality_rating(const Profile& print_profile);
}

} // namespace mako::settings