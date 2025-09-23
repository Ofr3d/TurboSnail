/**
 * @file settings_persistence_manager.hpp
 * @brief Main settings persistence manager that orchestrates all persistence components
 */

#ifndef SETTINGS_PERSISTENCE_MANAGER_HPP
#define SETTINGS_PERSISTENCE_MANAGER_HPP

#include "config_types.hpp"
#include "settings_file_manager.hpp"
#include "auto_save_system.hpp"
#include "profile_persistence_manager.hpp"
#include "settings_migration_utilities.hpp"
#include "backup_recovery_system.hpp"
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace config {

/**
 * @brief Persistence manager configuration
 */
struct PersistenceManagerConfig {
    // File management
    std::filesystem::path config_directory;
    std::filesystem::path profile_directory;
    std::filesystem::path backup_directory;
    std::filesystem::path temp_directory;
    std::string default_config_file;
    std::string config_file_extension;

    // Auto-save configuration
    bool auto_save_enabled;
    std::chrono::seconds auto_save_interval;
    std::vector<AutoSaveTrigger> auto_save_triggers;
    int max_auto_saves;

    // Backup configuration
    bool backup_enabled;
    size_t max_backups;
    std::chrono::seconds backup_retention;
    BackupCompression backup_compression;
    BackupEncryption backup_encryption;

    // Migration configuration
    bool auto_migration_enabled;
    std::string current_version;
    std::string minimum_compatible_version;
    bool create_migration_backups;

    // Profile configuration
    bool profile_management_enabled;
    size_t max_profiles_per_type;
    bool profile_backups_enabled;

    // Performance configuration
    bool compression_enabled;
    bool caching_enabled;
    size_t cache_size_mb;
    size_t max_file_size_mb;
    bool parallel_operations_enabled;

    // Security configuration
    bool encryption_enabled;
    std::string encryption_key;
    bool integrity_verification_enabled;

    // Monitoring configuration
    bool monitoring_enabled;
    bool diagnostic_logging_enabled;
    bool performance_tracking_enabled;

    PersistenceManagerConfig() : auto_save_enabled(true), auto_save_interval(std::chrono::seconds(300)),
                                max_auto_saves(10), backup_enabled(true), max_backups(50),
                                backup_retention(std::chrono::hours(24 * 30)),
                                backup_compression(BackupCompression::BALANCED),
                                backup_encryption(BackupEncryption::STANDARD),
                                auto_migration_enabled(true), current_version("1.0.0"),
                                minimum_compatible_version("1.0.0"), create_migration_backups(true),
                                profile_management_enabled(true), max_profiles_per_type(100),
                                profile_backups_enabled(true), compression_enabled(true),
                                caching_enabled(true), cache_size_mb(100), max_file_size_mb(10),
                                parallel_operations_enabled(true), encryption_enabled(false),
                                integrity_verification_enabled(true), monitoring_enabled(true),
                                diagnostic_logging_enabled(true), performance_tracking_enabled(true) {}
};

/**
 * @brief Persistence operation result
 */
struct PersistenceOperationResult {
    bool success;
    std::string operation_id;
    std::string operation_type;
    std::string error_message;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::chrono::milliseconds duration;
    std::vector<std::string> warnings;
    std::vector<std::string> affected_files;
    size_t bytes_processed;

    PersistenceOperationResult() : success(false), bytes_processed(0) {}
};

/**
 * @brief Persistence manager statistics
 */
struct PersistenceManagerStats {
    size_t total_operations;
    size_t successful_operations;
    size_t failed_operations;
    std::chrono::system_clock::time_point last_operation_time;
    std::chrono::system_clock::time_point first_operation_time;
    double average_operation_time_ms;
    size_t total_bytes_processed;
    size_t total_files_managed;
    std::unordered_map<std::string, size_t> operation_counts;
    std::unordered_map<std::string, size_t> file_operation_counts;

    PersistenceManagerStats() : total_operations(0), successful_operations(0),
                              failed_operations(0), average_operation_time_ms(0.0),
                              total_bytes_processed(0), total_files_managed(0) {}
};

/**
 * @brief Settings persistence manager - main orchestrator for all persistence components
 */
class SettingsPersistenceManager {
public:
    SettingsPersistenceManager();
    ~SettingsPersistenceManager();

    // System initialization and configuration
    void initialize(const PersistenceManagerConfig& config = PersistenceManagerConfig{});
    void shutdown();
    bool is_initialized() const;
    PersistenceManagerConfig get_configuration() const;
    void update_configuration(const PersistenceManagerConfig& config);

    // Core settings operations
    PersistenceOperationResult save_settings(const std::unordered_map<std::string, ConfigValue>& settings,
                                           const std::filesystem::path& file_path,
                                           const std::string& operation_id = "");

    PersistenceOperationResult load_settings(std::unordered_map<std::string, ConfigValue>& settings,
                                           const std::filesystem::path& file_path,
                                           const std::string& operation_id = "");

    PersistenceOperationResult save_default_settings(const std::unordered_map<std::string, ConfigValue>& settings);
    PersistenceOperationResult load_default_settings(std::unordered_map<std::string, ConfigValue>& settings);

    // Auto-save management
    void enable_auto_save(bool enable);
    void set_auto_save_interval(std::chrono::seconds interval);
    void add_auto_save_trigger(AutoSaveTrigger trigger);
    void remove_auto_save_trigger(AutoSaveTrigger trigger);
    bool trigger_immediate_auto_save();
    void update_settings_for_auto_save(const std::unordered_map<std::string, ConfigValue>& settings);

    // Profile management
    PersistenceOperationResult create_profile(const std::string& profile_name,
                                            ProfilePersistenceType type,
                                            const std::unordered_map<std::string, ConfigValue>& settings);

    PersistenceOperationResult load_profile(const std::string& profile_id,
                                          std::unordered_map<std::string, ConfigValue>& settings);

    PersistenceOperationResult save_profile(const std::string& profile_id,
                                          const std::unordered_map<std::string, ConfigValue>& settings);

    PersistenceOperationResult delete_profile(const std::string& profile_id);
    std::vector<std::string> get_available_profiles(ProfilePersistenceType type) const;

    // Migration management
    bool migrate_settings(const std::string& from_version, const std::string& to_version);
    bool migrate_settings_file(const std::filesystem::path& file_path,
                               const std::string& from_version,
                               const std::string& to_version);

    bool check_migration_needed(const std::filesystem::path& file_path) const;
    std::string detect_settings_version(const std::filesystem::path& file_path) const;

    // Backup and recovery
    PersistenceOperationResult create_backup(const std::filesystem::path& file_path);
    PersistenceOperationResult restore_backup(const std::string& backup_id,
                                             const std::filesystem::path& target_path);

    std::vector<std::string> get_available_backups() const;
    bool delete_backup(const std::string& backup_id);

    // System-wide operations
    PersistenceOperationResult save_all_settings();
    PersistenceOperationResult backup_all_settings();
    PersistenceOperationResult restore_all_settings();

    // Configuration validation and repair
    bool validate_all_settings_files(std::vector<std::string>& errors) const;
    PersistenceOperationResult repair_settings_file(const std::filesystem::path& file_path);
    PersistenceOperationResult optimize_settings_storage();

    // Import/Export operations
    PersistenceOperationResult export_settings(const std::filesystem::path& export_path,
                                             const std::unordered_map<std::string, ConfigValue>& settings,
                                             const std::string& format = "json");

    PersistenceOperationResult import_settings(const std::filesystem::path& import_path,
                                             std::unordered_map<std::string, ConfigValue>& settings,
                                             const std::string& format = "auto");

    // Configuration synchronization
    bool sync_with_remote(const std::string& remote_url);
    bool sync_profiles();
    bool sync_backups();

    // Performance optimization
    void enable_performance_optimization(bool enable);
    void set_cache_size(size_t size_mb);
    void enable_parallel_operations(bool enable);
    void cleanup_cache();
    void optimize_storage();

    // Security and integrity
    void enable_encryption(bool enable, const std::string& key = "");
    void enable_integrity_verification(bool enable);
    bool verify_system_integrity() const;
    bool verify_settings_integrity(const std::filesystem::path& file_path) const;

    // Monitoring and diagnostics
    PersistenceManagerStats get_statistics() const;
    std::string generate_system_report() const;
    std::string generate_performance_report() const;
    std::vector<std::string> get_system_alerts() const;
    std::string get_diagnostics_info() const;

    // Event handling and callbacks
    using SettingsChangedCallback = std::function<void(const std::string& key, const ConfigValue& value)>;
    using OperationCompletedCallback = std::function<void(const PersistenceOperationResult& result)>;

    void register_settings_changed_callback(SettingsChangedCallback callback);
    void register_operation_completed_callback(OperationCompletedCallback callback);

    // Lifecycle management
    void on_application_start();
    void on_application_exit();
    void on_settings_changed(const std::string& key, const ConfigValue& old_value, const ConfigValue& new_value);
    void on_before_critical_operation();
    void on_after_critical_operation();

    // Testing and debugging
    PersistenceOperationResult test_system_operation();
    void enable_debug_logging(bool enable);
    void simulate_system_load();
    std::string run_system_diagnostics();

private:
    // Core components
    std::unique_ptr<SettingsFileManager> file_manager_;
    std::unique_ptr<AutoSaveSystem> auto_save_system_;
    std::unique_ptr<ProfilePersistenceManager> profile_manager_;
    std::unique_ptr<SettingsMigrationUtilities> migration_utils_;
    std::unique_ptr<BackupRecoverySystem> backup_system_;

    // Configuration
    PersistenceManagerConfig config_;
    bool initialized_;
    mutable std::mutex config_mutex_;

    // Statistics
    PersistenceManagerStats stats_;
    mutable std::mutex stats_mutex_;

    // Callbacks
    std::vector<SettingsChangedCallback> settings_changed_callbacks_;
    std::vector<OperationCompletedCallback> operation_completed_callbacks_;
    mutable std::mutex callbacks_mutex_;

    // Operation tracking
    std::string generate_operation_id() const;
    void update_statistics(const PersistenceOperationResult& result);

    // Initialization helpers
    void initialize_components();
    void initialize_directories();
    void initialize_default_settings();
    void setup_component_callbacks();

    // Operation helpers
    PersistenceOperationResult create_operation_result(const std::string& operation_type,
                                                     bool success,
                                                     const std::string& error_message = "");

    void notify_settings_changed(const std::string& key, const ConfigValue& value);
    void notify_operation_completed(const PersistenceOperationResult& result);

    // Validation helpers
    bool validate_operation_id(const std::string& operation_id) const;
    bool validate_file_path(const std::filesystem::path& file_path) const;
    bool validate_settings_data(const std::unordered_map<std::string, ConfigValue>& settings) const;

    // Utility methods
    std::filesystem::path get_default_config_path() const;
    std::filesystem::path get_temp_file_path(const std::string& prefix) const;
    void cleanup_temporary_files();

    // Thread safety
    mutable std::mutex operation_mutex_;
    mutable std::mutex initialization_mutex_;
};

/**
 * @brief Global settings persistence manager instance
 */
SettingsPersistenceManager& get_persistence_manager();

/**
 * @brief Settings persistence utility functions
 */
namespace persistence_utils {
    // Path utilities
    std::filesystem::path get_user_config_directory();
    std::filesystem::path get_system_config_directory();
    std::filesystem::path get_portable_config_directory();
    std::filesystem::path get_temp_config_directory();

    // Configuration utilities
    PersistenceManagerConfig create_default_config();
    PersistenceManagerConfig create_minimal_config();
    PersistenceManagerConfig create_maximal_config();
    PersistenceManagerConfig create_enterprise_config();

    // Format utilities
    std::vector<std::string> get_supported_export_formats();
    std::vector<std::string> get_supported_import_formats();
    bool is_supported_format(const std::string& format);

    // Migration utilities
    bool needs_migration(const std::filesystem::path& file_path);
    std::string get_latest_supported_version();
    std::vector<std::string> get_available_migration_paths();

    // Performance utilities
    void optimize_persistence_performance();
    void enable_persistence_caching(bool enable);
    void set_persistence_thread_count(size_t count);
    std::string generate_performance_metrics();

    // Security utilities
    bool verify_persistence_security();
    bool check_file_permissions(const std::filesystem::path& file_path);
    bool check_directory_permissions(const std::filesystem::path& directory);
    std::string generate_security_report();

    // Backup utilities
    bool create_system_backup_point();
    bool restore_system_backup_point();
    std::vector<std::string> get_system_backup_points();

    // Monitoring utilities
    void enable_persistence_monitoring(bool enable);
    std::vector<std::string> get_persistence_alerts();
    std::string get_persistence_system_status();
    bool is_persistence_system_healthy();

    // Testing utilities
    bool run_persistence_tests();
    std::string generate_test_report();
    bool validate_persistence_integration();
}

/**
 * @brief Settings persistence events and notifications
 */
class PersistenceEventNotifier {
public:
    using SettingsEventCallback = std::function<void(const std::string& event_type, const std::string& details)>;
    using SystemEventCallback = std::function<void(const std::string& event_type, const std::string& details)>;

    void register_settings_callback(SettingsEventCallback callback);
    void unregister_settings_callback(SettingsEventCallback callback);
    void register_system_callback(SystemEventCallback callback);
    void unregister_system_callback(SystemEventCallback callback);

    void notify_settings_event(const std::string& event_type, const std::string& details);
    void notify_system_event(const std::string& event_type, const std::string& details);

private:
    std::vector<SettingsEventCallback> settings_callbacks_;
    std::vector<SystemEventCallback> system_callbacks_;
    mutable std::mutex callbacks_mutex_;
};

} // namespace config
} // namespace turbo_snail

#endif // SETTINGS_PERSISTENCE_MANAGER_HPP