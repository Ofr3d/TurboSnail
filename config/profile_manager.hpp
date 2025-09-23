/**
 * @file profile_manager.hpp
 * @brief Profile management system for quality, material, and printer profiles
 */

#ifndef PROFILE_MANAGER_HPP
#define PROFILE_MANAGER_HPP

#include "config_types.hpp"
#include "gcode/print_config.hpp"
#include "materials/material_profile.hpp"
#include "printers/printer_profile.hpp"
#include "presets/quality_preset.hpp"
#include <unordered_map>
#include <memory>
#include <vector>
#include <string>
#include <filesystem>

namespace turbo_snail {
namespace config {

/**
 * @brief Profile types
 */
enum class ProfileType {
    QUALITY,    // Quality presets (Fine, Standard, Draft)
    MATERIAL,   // Material profiles (PLA, ABS, PETG, etc.)
    PRINTER,    // Printer profiles (specific printers)
    CUSTOM      // User-defined profiles
};

/**
 * @brief Profile information
 */
struct ProfileInfo {
    std::string name;
    std::string display_name;
    std::string description;
    ProfileType type;
    std::string category;
    std::string version;
    std::string author;
    std::filesystem::path file_path;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
    bool is_builtin;
    bool is_read_only;
    std::vector<std::string> tags;
    double compatibility_score;  // 0.0-1.0

    ProfileInfo() : type(ProfileType::CUSTOM), is_builtin(false), is_read_only(false), compatibility_score(1.0) {}
};

/**
 * @brief Profile compatibility result
 */
struct ProfileCompatibility {
    bool is_compatible;
    std::vector<std::string> issues;
    std::vector<std::string> warnings;
    double score;  // 0.0-1.0
    std::vector<std::string> suggestions;

    ProfileCompatibility() : is_compatible(true), score(1.0) {}
};

/**
 * @brief Profile application result
 */
struct ProfileApplicationResult {
    bool success;
    std::string error_message;
    std::vector<std::string> applied_settings;
    std::vector<std::string> skipped_settings;
    std::vector<std::string> modified_settings;
    ProfileCompatibility compatibility;

    ProfileApplicationResult() : success(false) {}
};

/**
 * @brief Profile search criteria
 */
struct ProfileSearchCriteria {
    std::string name_pattern;
    ProfileType type;
    std::string category;
    std::string author;
    std::vector<std::string> tags;
    double min_compatibility_score;
    bool builtin_only;
    bool custom_only;

    ProfileSearchCriteria() : type(ProfileType::CUSTOM), min_compatibility_score(0.0),
                              builtin_only(false), custom_only(false) {}
};

/**
 * @brief Main profile manager
 */
class ProfileManager {
public:
    ProfileManager();
    ~ProfileManager();

    // Profile loading and discovery
    std::vector<ProfileInfo> discover_profiles();
    std::vector<ProfileInfo> get_profiles_by_type(ProfileType type);
    std::vector<ProfileInfo> search_profiles(const ProfileSearchCriteria& criteria);
    std::optional<ProfileInfo> get_profile_info(const std::string& profile_name, ProfileType type);

    // Profile loading
    std::optional<PrintConfig> load_quality_preset(const std::string& preset_name);
    std::optional<MaterialProfile> load_material_profile(const std::string& profile_name);
    std::optional<PrinterProfile> load_printer_profile(const std::string& profile_name);

    // Profile application
    ProfileApplicationResult apply_quality_preset(PrintConfig& config, const std::string& preset_name);
    ProfileApplicationResult apply_material_profile(PrintConfig& config, const std::string& profile_name);
    ProfileApplicationResult apply_printer_profile(PrintConfig& config, const std::string& profile_name);

    // Profile compatibility checking
    ProfileCompatibility check_compatibility(const std::string& quality_name,
                                            const std::string& material_name,
                                            const std::string& printer_name);
    ProfileCompatibility check_profile_compatibility(const std::string& profile_name, ProfileType type,
                                                    const PrintConfig& current_config);

    // Profile management
    bool save_profile(const std::string& name, ProfileType type, const PrintConfig& config);
    bool delete_profile(const std::string& name, ProfileType type);
    bool duplicate_profile(const std::string& source_name, ProfileType type,
                          const std::string& new_name);
    bool rename_profile(const std::string& old_name, ProfileType type,
                       const std::string& new_name);

    // Profile import/export
    bool import_profile(const std::filesystem::path& file_path, ProfileType type);
    bool export_profile(const std::string& name, ProfileType type,
                        const std::filesystem::path& file_path);
    bool import_orcaslicer_preset(const std::filesystem::path& file_path);
    bool export_orcaslicer_preset(const std::string& name, ProfileType type,
                                 const std::filesystem::path& file_path);

    // Profile validation
    bool validate_profile(const std::string& name, ProfileType type,
                         std::vector<std::string>& errors);
    bool validate_profile_file(const std::filesystem::path& file_path,
                               ProfileType type, std::vector<std::string>& errors);

    // Built-in profile management
    void initialize_builtin_profiles();
    void reload_builtin_profiles();
    std::vector<ProfileInfo> get_builtin_profiles(ProfileType type);
    std::vector<ProfileInfo> get_custom_profiles(ProfileType type);

    // Profile metadata
    std::vector<std::string> get_profile_tags(ProfileType type);
    std::vector<std::string> get_profile_categories(ProfileType type);
    std::unordered_map<std::string, std::string> get_profile_descriptions(ProfileType type);

    // Profile statistics
    size_t get_profile_count(ProfileType type) const;
    std::chrono::system_clock::time_point get_last_modified(ProfileType type) const;
    std::vector<std::string> get_most_used_profiles(size_t limit = 10) const;

    // Profile recommendations
    std::vector<std::string> get_recommended_quality_presets(const std::string& material_name) const;
    std::vector<std::string> get_recommended_material_profiles(const std::string& printer_name) const;
    std::vector<std::string> get_compatible_profiles(const std::string& profile_name, ProfileType type) const;

    // Profile versioning
    bool upgrade_profile(const std::string& name, ProfileType type);
    bool is_profile_version_compatible(const std::string& name, ProfileType type) const;
    std::string get_profile_version(const std::string& name, ProfileType type) const;

    // Cache management
    void clear_cache();
    void refresh_cache();
    void enable_cache(bool enable);
    void set_cache_expiry(std::chrono::seconds expiry);

private:
    // Profile storage
    std::unordered_map<std::string, ProfileInfo> quality_presets_;
    std::unordered_map<std::string, ProfileInfo> material_profiles_;
    std::unordered_map<std::string, ProfileInfo> printer_profiles_;
    std::unordered_map<std::string, PrintConfig> quality_preset_cache_;
    std::unordered_map<std::string, MaterialProfile> material_profile_cache_;
    std::unordered_map<std::string, PrinterProfile> printer_profile_cache_;

    // Profile directories
    std::filesystem::path profiles_dir_;
    std::filesystem::path quality_presets_dir_;
    std::filesystem::path material_profiles_dir_;
    std::filesystem::path printer_profiles_dir_;
    std::filesystem::path custom_profiles_dir_;

    // Cache settings
    bool cache_enabled_;
    std::chrono::seconds cache_expiry_;
    std::chrono::system_clock::time_point last_cache_refresh_;

    // Helper methods
    void initialize_directories();
    void scan_profiles();
    void load_profiles_from_directory(const std::filesystem::path& directory, ProfileType type);
    void create_builtin_quality_presets();
    void create_builtin_material_profiles();
    void create_builtin_printer_profiles();

    // File operations
    bool save_profile_to_file(const std::string& name, ProfileType type,
                             const PrintConfig& config, const std::filesystem::path& file_path);
    bool load_profile_from_file(const std::filesystem::path& file_path, ProfileType type,
                               std::string& name, PrintConfig& config);
    std::filesystem::path get_profile_file_path(const std::string& name, ProfileType type) const;
    std::filesystem::path get_profile_directory(ProfileType type) const;

    // Compatibility checking
    ProfileCompatibility check_quality_material_compatibility(const std::string& quality_name,
                                                             const std::string& material_name);
    ProfileCompatibility check_material_printer_compatibility(const std::string& material_name,
                                                             const std::string& printer_name);
    ProfileCompatibility check_quality_printer_compatibility(const std::string& quality_name,
                                                            const std::string& printer_name);

    // Profile application helpers
    void apply_quality_settings(PrintConfig& config, const PrintConfig& preset,
                               ProfileApplicationResult& result);
    void apply_material_settings(PrintConfig& config, const MaterialProfile& profile,
                                ProfileApplicationResult& result);
    void apply_printer_settings(PrintConfig& config, const PrinterProfile& profile,
                               ProfileApplicationResult& result);

    // Validation helpers
    bool validate_quality_preset(const PrintConfig& preset, std::vector<std::string>& errors) const;
    bool validate_material_profile(const MaterialProfile& profile, std::vector<std::string>& errors) const;
    bool validate_printer_profile(const PrinterProfile& profile, std::vector<std::string>& errors) const;

    // Cache management
    void update_cache_timestamp();
    bool is_cache_expired() const;
    void clear_profile_cache(ProfileType type);

    // Utility methods
    std::string generate_profile_id(const std::string& name, ProfileType type) const;
    ProfileType guess_profile_type_from_file(const std::filesystem::path& file_path) const;
    bool is_profile_file(const std::filesystem::path& file_path) const;
    std::vector<std::string> parse_profile_tags(const nlohmann::json& metadata) const;
};

/**
 * @brief Profile utility functions
 */
namespace profile_utils {
    // Profile name utilities
    std::string sanitize_profile_name(const std::string& name);
    bool is_valid_profile_name(const std::string& name);
    std::string generate_unique_profile_name(const std::string& base_name, ProfileType type);

    // Profile conversion utilities
    PrintConfig orcaslicer_preset_to_config(const nlohmann::json& preset);
    nlohmann::json config_to_orcaslicer_preset(const PrintConfig& config, ProfileType type);

    // Profile migration utilities
    bool migrate_legacy_profile(const std::filesystem::path& legacy_file,
                              const std::filesystem::path& new_file, ProfileType type);
    std::vector<std::string> find_legacy_profiles();

    // Profile backup utilities
    bool backup_profile(const std::string& name, ProfileType type);
    bool restore_profile_from_backup(const std::string& name, ProfileType type);
    std::vector<std::string> get_profile_backups(const std::string& name, ProfileType type);
}

/**
 * @brief Profile events and notifications
 */
class ProfileEventNotifier {
public:
    using ProfileChangeCallback = std::function<void(const std::string& name, ProfileType type)>;

    void register_callback(ProfileChangeCallback callback);
    void unregister_callback(ProfileChangeCallback callback);
    void notify_profile_added(const std::string& name, ProfileType type);
    void notify_profile_modified(const std::string& name, ProfileType type);
    void notify_profile_deleted(const std::string& name, ProfileType type);

private:
    std::vector<ProfileChangeCallback> callbacks_;
};

} // namespace config
} // namespace turbo_snail

#endif // PROFILE_MANAGER_HPP