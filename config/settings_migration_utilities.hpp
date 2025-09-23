/**
 * @file settings_migration_utilities.hpp
 * @brief Settings migration utilities for version compatibility and migration
 */

#ifndef SETTINGS_MIGRATION_UTILITIES_HPP
#define SETTINGS_MIGRATION_UTILITIES_HPP

#include "config_types.hpp"
#include "settings_file_manager.hpp"
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <optional>
#include <memory>

namespace turbo_snail {
namespace config {

/**
 * @brief Migration operation types
 */
enum class MigrationOperation {
    ADD_KEY,          // Add a new configuration key
    REMOVE_KEY,       // Remove an obsolete configuration key
    RENAME_KEY,       // Rename a configuration key
    CHANGE_TYPE,      // Change the type of a configuration value
    CONVERT_VALUE,     // Convert a configuration value to a new format
    MOVE_CATEGORY,    // Move a setting to a different category
    ADD_VALIDATION,   // Add validation rules to a setting
    REMOVE_VALIDATION, // Remove validation rules from a setting
    UPDATE_DEFAULT,   // Update the default value for a setting
    SPLIT_KEY,        // Split a single key into multiple keys
    MERGE_KEYS,       // Merge multiple keys into a single key
    TRANSFORM_VALUE   // Apply a transformation function to a value
};

/**
 * @brief Migration step information
 */
struct MigrationStep {
    std::string step_id;
    MigrationOperation operation;
    std::string description;
    std::string target_version;
    std::vector<std::string> affected_keys;
    bool is_required;
    bool can_rollback;
    std::string rollback_step_id;

    MigrationStep() : operation(MigrationOperation::ADD_KEY), is_required(true),
                    can_rollback(false) {}
};

/**
 * @brief Migration rule for transforming configuration values
 */
struct MigrationRule {
    std::string rule_id;
    MigrationOperation operation;
    std::string source_key;
    std::string target_key;
    std::string source_type;
    std::string target_type;
    std::string transform_function;
    std::unordered_map<std::string, std::string> parameters;
    std::vector<std::string> conditions;

    MigrationRule() : operation(MigrationOperation::TRANSFORM_VALUE) {}
};

/**
 * @brief Migration path information
 */
struct MigrationPath {
    std::string from_version;
    std::string to_version;
    std::vector<MigrationStep> steps;
    std::vector<MigrationRule> rules;
    bool is_direct;
    bool is_reversible;
    std::string description;
    std::chrono::system_clock::time_point created_at;

    MigrationPath() : is_direct(true), is_reversible(false) {}
};

/**
 * @brief Migration result information
 */
struct MigrationResult {
    bool success;
    std::string from_version;
    std::string to_version;
    std::vector<std::string> applied_steps;
    std::vector<std::string> failed_steps;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    size_t keys_modified;
    size_t keys_added;
    size_t keys_removed;
    bool backup_created;
    std::filesystem::path backup_path;

    MigrationResult() : success(false), keys_modified(0), keys_added(0),
                       keys_removed(0), backup_created(false) {}
};

/**
 * @brief Migration statistics
 */
struct MigrationStats {
    size_t total_migrations;
    size_t successful_migrations;
    size_t failed_migrations;
    std::chrono::system_clock::time_point last_migration_time;
    std::chrono::system_clock::time_point first_migration_time;
    double average_migration_time_ms;
    std::unordered_map<std::string, size_t> version_migration_counts;
    std::unordered_map<MigrationOperation, size_t> operation_counts;

    MigrationStats() : total_migrations(0), successful_migrations(0),
                     failed_migrations(0), average_migration_time_ms(0.0) {}
};

/**
 * @brief Settings migration utilities for version compatibility and migration
 */
class SettingsMigrationUtilities {
public:
    SettingsMigrationUtilities();
    ~SettingsMigrationUtilities();

    // Migration path management
    bool register_migration_path(const MigrationPath& path);
    bool unregister_migration_path(const std::string& from_version, const std::string& to_version);
    std::optional<MigrationPath> get_migration_path(const std::string& from_version, const std::string& to_version) const;
    std::vector<MigrationPath> get_all_migration_paths() const;
    std::vector<std::string> get_available_versions() const;

    // Migration execution
    MigrationResult migrate_settings(std::unordered_map<std::string, ConfigValue>& settings,
                                   const std::string& from_version,
                                   const std::string& to_version,
                                   bool create_backup = true);

    MigrationResult migrate_settings_file(const std::filesystem::path& file_path,
                                        const std::string& from_version,
                                        const std::string& to_version,
                                        bool create_backup = true);

    MigrationResult migrate_settings_directory(const std::filesystem::path& directory,
                                             const std::string& from_version,
                                             const std::string& to_version,
                                             bool create_backup = true);

    // Version detection and validation
    std::string detect_settings_version(const std::unordered_map<std::string, ConfigValue>& settings) const;
    std::string detect_file_version(const std::filesystem::path& file_path) const;
    bool is_migration_needed(const std::string& current_version, const std::string& target_version) const;
    bool is_version_compatible(const std::string& version, const std::string& required_version) const;

    // Migration planning and analysis
    std::vector<MigrationStep> plan_migration(const std::string& from_version, const std::string& to_version) const;
    std::vector<std::string> analyze_migration_impact(const std::string& from_version, const std::string& to_version) const;
    bool validate_migration_plan(const std::vector<MigrationStep>& steps) const;

    // Migration rule management
    bool register_migration_rule(const MigrationRule& rule);
    bool unregister_migration_rule(const std::string& rule_id);
    std::optional<MigrationRule> get_migration_rule(const std::string& rule_id) const;
    std::vector<MigrationRule> get_migration_rules_for_version(const std::string& version) const;

    // Rollback operations
    bool can_rollback_migration(const std::string& from_version, const std::string& to_version) const;
    MigrationResult rollback_migration(const std::filesystem::path& file_path,
                                     const std::string& from_version,
                                     const std::string& to_version);

    // Batch migration operations
    std::vector<MigrationResult> batch_migrate_files(const std::vector<std::filesystem::path>& file_paths,
                                                    const std::string& from_version,
                                                    const std::string& to_version);

    std::vector<MigrationResult> migrate_all_settings_files(const std::filesystem::path& directory,
                                                           const std::string& target_version);

    // Legacy format migration
    bool migrate_legacy_config_file(const std::filesystem::path& legacy_file,
                                  const std::filesystem::path& new_file);
    bool migrate_orcaslicer_config(const std::filesystem::path& orca_file,
                                   const std::filesystem::path& new_file);
    bool migrate_prusa_config(const std::filesystem::path& prusa_file,
                             const std::filesystem::path& new_file);

    // Migration validation and testing
    bool validate_migrated_settings(const std::unordered_map<std::string, ConfigValue>& settings,
                                   const std::string& target_version) const;

    std::vector<std::string> find_migration_issues(const std::unordered_map<std::string, ConfigValue>& settings,
                                                 const std::string& from_version,
                                                 const std::string& to_version) const;

    // Migration backup and recovery
    bool create_migration_backup(const std::filesystem::path& file_path,
                               const std::string& migration_id);
    bool restore_migration_backup(const std::filesystem::path& file_path,
                                const std::string& migration_id);
    std::vector<std::filesystem::path> get_migration_backups(const std::filesystem::path& file_path) const;

    // Migration statistics and monitoring
    MigrationStats get_migration_statistics() const;
    void reset_migration_statistics();
    size_t get_migration_count_between_versions(const std::string& from_version, const std::string& to_version) const;
    double get_migration_success_rate() const;

    // Migration diagnostics and debugging
    std::string generate_migration_report(const std::string& from_version, const std::string& to_version) const;
    std::vector<std::string> get_migration_logs(const std::string& migration_id) const;
    bool validate_migration_integrity() const;

    // Configuration version management
    void set_current_version(const std::string& version);
    std::string get_current_version() const;
    void set_minimum_compatible_version(const std::string& version);
    std::string get_minimum_compatible_version() const;

    // Migration automation
    bool enable_auto_migration(bool enable);
    bool is_auto_migration_enabled() const;
    bool auto_migrate_settings_file(const std::filesystem::path& file_path);
    bool auto_migrate_all_files(const std::filesystem::path& directory);

private:
    // Migration paths storage
    std::unordered_map<std::string, std::unordered_map<std::string, MigrationPath>> migration_paths_;
    std::unordered_map<std::string, MigrationRule> migration_rules_;

    // Version information
    std::string current_version_;
    std::string minimum_compatible_version_;
    std::vector<std::string> supported_versions_;

    // Statistics
    MigrationStats statistics_;
    mutable std::mutex stats_mutex_;

    // Configuration
    bool auto_migration_enabled_;
    bool create_backups_enabled_;
    std::filesystem::path backup_directory_;
    std::filesystem::path log_directory_;

    // File management
    std::unique_ptr<SettingsFileManager> file_manager_;

    // Internal methods
    void initialize_builtin_migration_paths();
    void initialize_builtin_migration_rules();
    void initialize_directories();

    // Migration execution helpers
    bool apply_migration_step(std::unordered_map<std::string, ConfigValue>& settings,
                            const MigrationStep& step,
                            MigrationResult& result);

    bool apply_migration_rule(std::unordered_map<std::string, ConfigValue>& settings,
                            const MigrationRule& rule,
                            MigrationResult& result);

    // Step-specific implementations
    bool apply_add_key_step(std::unordered_map<std::string, ConfigValue>& settings,
                           const MigrationStep& step,
                           MigrationResult& result);

    bool apply_remove_key_step(std::unordered_map<std::string, ConfigValue>& settings,
                             const MigrationStep& step,
                             MigrationResult& result);

    bool apply_rename_key_step(std::unordered_map<std::string, ConfigValue>& settings,
                             const MigrationStep& step,
                             MigrationResult& result);

    bool apply_change_type_step(std::unordered_map<std::string, ConfigValue>& settings,
                              const MigrationStep& step,
                              MigrationResult& result);

    bool apply_convert_value_step(std::unordered_map<std::string, ConfigValue>& settings,
                                 const MigrationStep& step,
                                 MigrationResult& result);

    bool apply_transform_value_step(std::unordered_map<std::string, ConfigValue>& settings,
                                  const MigrationRule& rule,
                                  MigrationResult& result);

    // Value transformation helpers
    std::optional<ConfigValue> transform_config_value(const ConfigValue& value,
                                                    const std::string& transform_function,
                                                    const std::unordered_map<std::string, std::string>& parameters);

    std::optional<ConfigValue> convert_config_value_type(const ConfigValue& value,
                                                        const std::string& target_type);

    // Validation helpers
    bool validate_migration_step(const MigrationStep& step) const;
    bool validate_migration_rule(const MigrationRule& rule) const;
    bool check_step_conditions(const std::unordered_map<std::string, ConfigValue>& settings,
                             const MigrationStep& step) const;

    // Path finding helpers
    std::vector<std::string> find_migration_path(const std::string& from_version, const std::string& to_version) const;
    bool is_version_in_range(const std::string& version, const std::string& min_version, const std::string& max_version) const;
    bool compare_versions(const std::string& v1, const std::string& v2) const;

    // Backup helpers
    std::filesystem::path get_migration_backup_path(const std::filesystem::path& original_path,
                                                   const std::string& migration_id) const;
    std::string generate_migration_id() const;
    void cleanup_old_migration_backups();

    // Logging helpers
    void log_migration_event(const std::string& migration_id, const std::string& event_type,
                           const std::string& message);
    void save_migration_log(const std::string& migration_id, const MigrationResult& result);

    // Statistics helpers
    void update_statistics(const MigrationResult& result);
    void load_migration_statistics();
    void save_migration_statistics();

    // Error handling
    MigrationResult create_error_result(const std::string& error_message,
                                     const std::string& from_version,
                                     const std::string& to_version) const;
};

/**
 * @brief Settings migration utility functions
 */
namespace migration_utils {
    // Version management utilities
    std::string normalize_version_string(const std::string& version);
    std::vector<int> parse_version_components(const std::string& version);
    bool is_valid_version_string(const std::string& version);
    std::string get_next_version(const std::string& current_version);
    std::string get_previous_version(const std::string& current_version);

    // Migration planning utilities
    std::vector<std::string> calculate_optimal_migration_path(const std::string& from_version,
                                                             const std::string& to_version,
                                                             const std::vector<MigrationPath>& available_paths);

    std::vector<MigrationStep> consolidate_migration_steps(const std::vector<MigrationStep>& steps);

    // Value transformation utilities
    std::optional<ConfigValue> apply_value_transformation(const ConfigValue& value,
                                                         const std::string& transformation,
                                                         const std::unordered_map<std::string, std::string>& params);

    std::optional<ConfigValue> scale_double_value(const ConfigValue& value, double factor);
    std::optional<ConfigValue> map_string_value(const ConfigValue& value,
                                                const std::unordered_map<std::string, std::string>& mapping);
    std::optional<ConfigValue> convert_units(const ConfigValue& value,
                                             const std::string& from_unit,
                                             const std::string& to_unit);

    // Legacy format utilities
    bool is_legacy_config_file(const std::filesystem::path& file_path);
    std::string detect_legacy_format(const std::filesystem::path& file_path);
    std::vector<std::filesystem::path> find_legacy_config_files(const std::filesystem::path& directory);

    // Migration testing utilities
    bool test_migration_path(const std::string& from_version, const std::string& to_version);
    std::vector<std::string> validate_migration_completeness(const std::string& from_version,
                                                             const std::string& to_version);
    std::string generate_test_migration_report();

    // Backup and recovery utilities
    std::filesystem::path create_migration_safe_backup(const std::filesystem::path& file_path);
    bool verify_migration_backup_integrity(const std::filesystem::path& backup_path);
    std::vector<std::filesystem::path> find_orphaned_migration_backups();

    // Performance optimization utilities
    void optimize_migration_performance();
    void enable_migration_caching(bool enable);
    void clear_migration_cache();

    // Compatibility utilities
    std::vector<std::string> get_incompatible_settings(const std::string& from_version,
                                                       const std::string& to_version);
    bool check_backward_compatibility(const std::string& version);
    bool check_forward_compatibility(const std::string& version);
}

/**
 * @brief Migration events and notifications
 */
class MigrationEventNotifier {
public:
    using MigrationEventCallback = std::function<void(const std::string& migration_id,
                                                      const std::string& event_type,
                                                      const MigrationResult& result)>;

    void register_callback(MigrationEventCallback callback);
    void unregister_callback(MigrationEventCallback callback);
    void notify_migration_event(const std::string& migration_id,
                               const std::string& event_type,
                               const MigrationResult& result);

private:
    std::vector<MigrationEventCallback> callbacks_;
    mutable std::mutex callbacks_mutex_;
};

} // namespace config
} // namespace turbo_snail

#endif // SETTINGS_MIGRATION_UTILITIES_HPP