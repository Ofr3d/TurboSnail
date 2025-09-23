/**
 * @file profile_persistence_manager.hpp
 * @brief Profile persistence manager for handling multiple user configuration profiles
 */

#ifndef PROFILE_PERSISTENCE_MANAGER_HPP
#define PROFILE_PERSISTENCE_MANAGER_HPP

#include "config_types.hpp"
#include "profile_manager.hpp"
#include "settings_file_manager.hpp"
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <optional>

namespace turbo_snail {
namespace config {

/**
 * @brief Profile types for persistence management
 */
enum class ProfilePersistenceType {
    QUALITY_PRESET,    // Quality preset profiles
    MATERIAL_PROFILE,  // Material configuration profiles
    PRINTER_PROFILE,   // Printer-specific profiles
    USER_PROFILE,      // User preference profiles
    SYSTEM_PROFILE,    // System configuration profiles
    WORKSPACE_PROFILE, // Workspace-specific profiles
    CUSTOM_PROFILE     // Custom user-defined profiles
};

/**
 * @brief Profile persistence information
 */
struct ProfilePersistenceInfo {
    std::string profile_id;
    std::string profile_name;
    ProfilePersistenceType type;
    std::filesystem::path file_path;
    std::filesystem::path backup_path;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
    std::chrono::system_clock::time_point last_accessed;
    size_t file_size;
    std::string checksum;
    bool is_active;
    bool is_builtin;
    bool is_read_only;
    bool is_corrupted;
    std::string version;
    std::vector<std::string> tags;
    std::string description;

    ProfilePersistenceInfo() : type(ProfilePersistenceType::CUSTOM_PROFILE), file_size(0),
                              is_active(false), is_builtin(false), is_read_only(false),
                              is_corrupted(false) {}
};

/**
 * @brief Profile persistence operation result
 */
struct ProfilePersistenceResult {
    bool success;
    std::string error_message;
    std::string profile_id;
    ProfilePersistenceInfo profile_info;
    std::vector<std::string> warnings;
    std::chrono::system_clock::time_point timestamp;

    ProfilePersistenceResult() : success(false) {}
};

/**
 * @brief Profile search criteria
 */
struct ProfileSearchCriteria {
    std::string name_pattern;
    ProfilePersistenceType type;
    std::vector<std::string> tags;
    std::chrono::system_clock::time_point created_after;
    std::chrono::system_clock::time_point created_before;
    std::chrono::system_clock::time_point modified_after;
    std::chrono::system_clock::time_point modified_before;
    size_t min_file_size;
    size_t max_file_size;
    bool active_only;
    bool builtin_only;
    bool custom_only;
    bool corrupted_only;
    std::string version_pattern;

    ProfileSearchCriteria() : type(ProfilePersistenceType::CUSTOM_PROFILE),
                            min_file_size(0), max_file_size(std::numeric_limits<size_t>::max()),
                            active_only(false), builtin_only(false), custom_only(false),
                            corrupted_only(false) {}
};

/**
 * @brief Profile backup information
 */
struct ProfileBackupInfo {
    std::string backup_id;
    std::filesystem::path backup_path;
    std::chrono::system_clock::time_point created_at;
    std::string reason;
    size_t file_size;
    std::string checksum;
    bool is_auto_backup;
    bool is_manual_backup;

    ProfileBackupInfo() : file_size(0), is_auto_backup(false), is_manual_backup(false) {}
};

/**
 * @brief Profile export format options
 */
struct ProfileExportOptions {
    bool include_metadata;
    bool include_history;
    bool include_backups;
    bool compress_output;
    std::string encryption_key;
    std::string target_format; // "json", "ini", "toml", "yaml"
    std::vector<std::string> exclude_fields;
    std::vector<std::string> include_only_fields;

    ProfileExportOptions() : include_metadata(true), include_history(false),
                            include_backups(false), compress_output(false),
                            target_format("json") {}
};

/**
 * @brief Profile import options
 */
struct ProfileImportOptions {
    bool validate_on_import;
    bool create_backup;
    bool overwrite_existing;
    bool merge_with_existing;
    std::string import_prefix;
    std::vector<std::string> required_fields;
    std::vector<std::string> excluded_fields;

    ProfileImportOptions() : validate_on_import(true), create_backup(true),
                            overwrite_existing(false), merge_with_existing(false) {}
};

/**
 * @brief Profile persistence manager for handling multiple configuration profiles
 */
class ProfilePersistenceManager {
public:
    ProfilePersistenceManager();
    ~ProfilePersistenceManager();

    // Profile discovery and management
    std::vector<ProfilePersistenceInfo> discover_profiles();
    std::vector<ProfilePersistenceInfo> get_profiles_by_type(ProfilePersistenceType type);
    std::vector<ProfilePersistenceInfo> search_profiles(const ProfileSearchCriteria& criteria);
    std::optional<ProfilePersistenceInfo> get_profile_info(const std::string& profile_id);

    // Profile operations
    ProfilePersistenceResult create_profile(const std::string& profile_name,
                                          ProfilePersistenceType type,
                                          const std::unordered_map<std::string, ConfigValue>& settings,
                                          const std::string& description = "");

    ProfilePersistenceResult update_profile(const std::string& profile_id,
                                          const std::unordered_map<std::string, ConfigValue>& settings);

    ProfilePersistenceResult delete_profile(const std::string& profile_id);
    ProfilePersistenceResult duplicate_profile(const std::string& source_id,
                                             const std::string& new_name);
    ProfilePersistenceResult rename_profile(const std::string& profile_id,
                                          const std::string& new_name);

    // Profile activation and deactivation
    ProfilePersistenceResult activate_profile(const std::string& profile_id);
    ProfilePersistenceResult deactivate_profile(const std::string& profile_id);
    bool is_profile_active(const std::string& profile_id) const;
    std::string get_active_profile(ProfilePersistenceType type) const;

    // Profile loading and saving
    ProfilePersistenceResult save_profile(const std::string& profile_id,
                                        const std::unordered_map<std::string, ConfigValue>& settings);

    ProfilePersistenceResult load_profile(const std::string& profile_id,
                                        std::unordered_map<std::string, ConfigValue>& settings);

    // Profile backup and recovery
    ProfilePersistenceResult create_profile_backup(const std::string& profile_id,
                                                 const std::string& reason = "");
    ProfilePersistenceResult restore_profile_from_backup(const std::string& profile_id,
                                                       const std::string& backup_id);
    std::vector<ProfileBackupInfo> get_profile_backups(const std::string& profile_id) const;
    bool delete_profile_backup(const std::string& profile_id, const std::string& backup_id);

    // Profile export and import
    ProfilePersistenceResult export_profile(const std::string& profile_id,
                                          const std::filesystem::path& export_path,
                                          const ProfileExportOptions& options = ProfileExportOptions{});

    ProfilePersistenceResult import_profile(const std::filesystem::path& import_path,
                                          const ProfileImportOptions& options = ProfileImportOptions{});

    // Batch operations
    std::vector<ProfilePersistenceResult> batch_create_profiles(
        const std::vector<std::tuple<std::string, ProfilePersistenceType,
                                   std::unordered_map<std::string, ConfigValue>>>& profiles);

    std::vector<ProfilePersistenceResult> batch_delete_profiles(
        const std::vector<std::string>& profile_ids);

    std::vector<ProfilePersistenceResult> batch_export_profiles(
        const std::vector<std::string>& profile_ids,
        const std::filesystem::path& export_directory,
        const ProfileExportOptions& options = ProfileExportOptions{});

    // Profile validation and repair
    bool validate_profile(const std::string& profile_id, std::vector<std::string>& errors) const;
    ProfilePersistenceResult repair_profile(const std::string& profile_id);
    std::vector<std::string> find_corrupted_profiles() const;

    // Profile statistics and information
    size_t get_profile_count(ProfilePersistenceType type) const;
    size_t get_total_profile_count() const;
    std::chrono::system_clock::time_point get_oldest_profile_time() const;
    std::chrono::system_clock::time_point get_newest_profile_time() const;
    size_t get_total_profile_storage_size() const;

    // Profile versioning and migration
    bool upgrade_profile_version(const std::string& profile_id, const std::string& target_version);
    bool is_profile_version_compatible(const std::string& profile_id, const std::string& required_version) const;
    std::string get_profile_version(const std::string& profile_id) const;

    // Profile synchronization
    bool sync_profiles_with_directory(const std::filesystem::path& directory);
    bool sync_profiles_with_remote(const std::string& remote_url);
    ProfilePersistenceResult merge_profiles(const std::string& target_id, const std::string& source_id);

    // Profile templates and presets
    ProfilePersistenceResult create_profile_from_template(const std::string& template_name,
                                                        const std::string& profile_name,
                                                        ProfilePersistenceType type);

    std::vector<std::string> get_available_templates() const;
    bool delete_template(const std::string& template_name);

    // Profile security and integrity
    bool verify_profile_integrity(const std::string& profile_id) const;
    std::string calculate_profile_checksum(const std::string& profile_id) const;
    bool encrypt_profile(const std::string& profile_id, const std::string& encryption_key);
    bool decrypt_profile(const std::string& profile_id, const std::string& encryption_key);

    // Profile optimization
    bool optimize_profile_storage(const std::string& profile_id);
    bool compact_profile_file(const std::string& profile_id);
    bool cleanup_profile_backups(const std::string& profile_id, size_t keep_count = 5);

    // Profile metadata management
    bool update_profile_metadata(const std::string& profile_id,
                               const std::string& key,
                               const std::string& value);

    bool add_profile_tag(const std::string& profile_id, const std::string& tag);
    bool remove_profile_tag(const std::string& profile_id, const std::string& tag);
    std::vector<std::string> get_profile_tags(const std::string& profile_id) const;

    // Profile dependency management
    bool add_profile_dependency(const std::string& profile_id, const std::string& dependency_id);
    bool remove_profile_dependency(const std::string& profile_id, const std::string& dependency_id);
    std::vector<std::string> get_profile_dependencies(const std::string& profile_id) const;
    bool check_profile_dependencies(const std::string& profile_id, std::vector<std::string>& missing_deps) const;

    // Profile lifecycle management
    void on_profile_created(const std::string& profile_id);
    void on_profile_modified(const std::string& profile_id);
    void on_profile_accessed(const std::string& profile_id);
    void on_profile_deleted(const std::string& profile_id);

private:
    // Core components
    std::unique_ptr<SettingsFileManager> file_manager_;
    std::unique_ptr<ProfileManager> profile_manager_;

    // Profile storage
    std::unordered_map<std::string, ProfilePersistenceInfo> profile_info_;
    std::unordered_map<std::string, std::vector<ProfileBackupInfo>> profile_backups_;
    std::unordered_map<std::string, std::unordered_map<std::string, ConfigValue>> profile_cache_;

    // Directory structure
    std::filesystem::path profiles_root_dir_;
    std::filesystem::path profiles_dir_;
    std::filesystem::path backups_dir_;
    std::filesystem::path templates_dir_;
    std::unordered_map<ProfilePersistenceType, std::filesystem::path> type_directories_;

    // Active profiles
    std::unordered_map<ProfilePersistenceType, std::string> active_profiles_;
    mutable std::mutex profiles_mutex_;

    // Cache management
    size_t cache_size_;
    std::chrono::seconds cache_expiry_;
    std::chrono::system_clock::time_point last_cache_refresh_;

    // Internal methods
    void initialize_directories();
    void scan_profiles();
    void load_profile_metadata();
    void create_type_directories();

    // File operations
    std::filesystem::path get_profile_file_path(const std::string& profile_id) const;
    std::filesystem::path get_profile_backup_path(const std::string& profile_id, const std::string& backup_id) const;
    std::filesystem::path get_type_directory(ProfilePersistenceType type) const;
    std::string generate_profile_id(const std::string& name, ProfilePersistenceType type) const;
    std::string generate_backup_id() const;

    // Profile validation
    bool validate_profile_file(const std::filesystem::path& file_path, std::vector<std::string>& errors) const;
    bool validate_profile_structure(const std::unordered_map<std::string, ConfigValue>& settings,
                                   ProfilePersistenceType type, std::vector<std::string>& errors) const;

    // Profile serialization
    nlohmann::json profile_to_json(const std::unordered_map<std::string, ConfigValue>& settings,
                                  const ProfilePersistenceInfo& info) const;

    bool json_to_profile(const nlohmann::json& json,
                        std::unordered_map<std::string, ConfigValue>& settings,
                        ProfilePersistenceInfo& info) const;

    // Backup management
    void cleanup_old_backups(const std::string& profile_id);
    std::vector<ProfileBackupInfo> load_profile_backups(const std::string& profile_id) const;
    void save_profile_backups(const std::string& profile_id);

    // Cache management
    void update_profile_cache(const std::string& profile_id, const std::unordered_map<std::string, ConfigValue>& settings);
    std::optional<std::unordered_map<std::string, ConfigValue>> get_from_cache(const std::string& profile_id) const;
    void clear_profile_cache();
    bool is_cache_expired() const;

    // Utility methods
    ProfilePersistenceType guess_profile_type(const std::filesystem::path& file_path) const;
    bool is_profile_file(const std::filesystem::path& file_path) const;
    std::string type_to_string(ProfilePersistenceType type) const;
    ProfilePersistenceType string_to_type(const std::string& type_str) const;
    void update_profile_timestamps(const std::string& profile_id);

    // Error handling
    ProfilePersistenceResult create_error_result(const std::string& error_message,
                                               const std::string& profile_id = "") const;

    // Thread safety
    mutable std::mutex cache_mutex_;
    mutable std::mutex backup_mutex_;
};

/**
 * @brief Profile persistence utility functions
 */
namespace profile_persistence_utils {
    // Path utilities
    std::filesystem::path get_default_profiles_directory();
    std::filesystem::path get_user_profiles_directory();
    std::filesystem::path get_system_profiles_directory();
    std::filesystem::path get_portable_profiles_directory();

    // Profile naming utilities
    std::string sanitize_profile_name(const std::string& name);
    bool is_valid_profile_name(const std::string& name);
    std::string generate_unique_profile_name(const std::string& base_name, ProfilePersistenceType type);
    std::string generate_profile_display_name(const std::string& profile_id);

    // File format utilities
    std::string get_profile_file_extension(ProfilePersistenceType type);
    bool is_supported_profile_format(const std::string& extension);
    std::vector<std::string> get_supported_profile_formats();

    // Version management utilities
    std::string get_current_profile_version();
    bool is_profile_version_supported(const std::string& version);
    std::vector<std::string> get_profile_migration_path(const std::string& from_version, const std::string& to_version);

    // Profile conversion utilities
    bool convert_profile_format(const std::filesystem::path& input_path,
                               const std::filesystem::path& output_path,
                               const std::string& target_format);

    // Template management utilities
    bool create_builtin_templates();
    std::vector<std::string> get_builtin_template_names();
    bool validate_template(const std::string& template_name);

    // Profile analysis utilities
    std::vector<std::string> analyze_profile_dependencies(const std::string& profile_id);
    std::vector<std::string> find_unused_profiles();
    std::vector<std::string> find_duplicate_profiles();
    size_t estimate_profile_memory_usage(const std::string& profile_id);

    // Performance optimization utilities
    void optimize_profile_directory(const std::filesystem::path& directory);
    void compact_profile_storage();
    void cleanup_temporary_files();
}

/**
 * @brief Profile events and notifications
 */
class ProfilePersistenceEventNotifier {
public:
    using ProfileEventCallback = std::function<void(const std::string& profile_id, const std::string& event_type)>;

    void register_callback(ProfileEventCallback callback);
    void unregister_callback(ProfileEventCallback callback);
    void notify_profile_event(const std::string& profile_id, const std::string& event_type);

private:
    std::vector<ProfileEventCallback> callbacks_;
    mutable std::mutex callbacks_mutex_;
};

} // namespace config
} // namespace turbo_snail

#endif // PROFILE_PERSISTENCE_MANAGER_HPP