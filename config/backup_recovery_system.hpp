/**
 * @file backup_recovery_system.hpp
 * @brief Backup and recovery system for settings and configurations
 */

#ifndef BACKUP_RECOVERY_SYSTEM_HPP
#define BACKUP_RECOVERY_SYSTEM_HPP

#include "config_types.hpp"
#include "settings_file_manager.hpp"
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <chrono>

namespace turbo_snail {
namespace config {

/**
 * @brief Backup types and triggers
 */
enum class BackupType {
    AUTOMATIC,     // Automatic backups (scheduled or event-triggered)
    MANUAL,        // User-initiated backups
    PRE_UPDATE,    // Backup before configuration updates
    POST_UPDATE,   // Backup after successful configuration updates
    CRASH_RECOVERY,// Backup for crash recovery
    VERSION_MIGRATION, // Backup before version migrations
    USER_ACTION,   // Backup triggered by specific user actions
    SYSTEM_EVENT,  // Backup triggered by system events
    SCHEDULED      // Regular scheduled backups
};

/**
 * @brief Backup priority levels
 */
enum class BackupPriority {
    CRITICAL,      // Critical backups (crash recovery, pre-migration)
    HIGH,          // High priority backups (pre-update)
    NORMAL,        // Normal priority backups (scheduled)
    LOW            // Low priority backups (post-update)
};

/**
 * @brief Backup compression levels
 */
enum class BackupCompression {
    NONE,          // No compression
    FAST,          // Fast compression (lower compression ratio)
    BALANCED,      // Balanced compression and speed
    MAXIMUM        // Maximum compression (slower but smaller files)
};

/**
 * @brief Backup encryption levels
 */
enum class BackupEncryption {
    NONE,          // No encryption
    BASIC,         // Basic encryption (faster, less secure)
    STANDARD,      // Standard encryption (good balance)
    HIGH           // High encryption (slower, very secure)
};

/**
 * @brief Backup information
 */
struct BackupInfo {
    std::string backup_id;
    std::string original_file_path;
    std::filesystem::path backup_path;
    BackupType backup_type;
    BackupPriority priority;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point expires_at;
    size_t file_size;
    size_t compressed_size;
    std::string checksum;
    std::string encryption_algorithm;
    std::string compression_algorithm;
    std::string description;
    std::vector<std::string> tags;
    bool is_encrypted;
    bool is_compressed;
    bool is_corrupted;
    bool is_expired;
    size_t access_count;
    std::chrono::system_clock::time_point last_accessed;
    std::string version;
    std::string session_id;

    BackupInfo() : backup_type(BackupType::MANUAL), priority(BackupPriority::NORMAL),
                  file_size(0), compressed_size(0), is_encrypted(false),
                  is_compressed(false), is_corrupted(false), is_expired(false),
                  access_count(0) {}
};

/**
 * @brief Backup configuration
 */
struct BackupConfig {
    bool enabled;
    std::filesystem::path backup_directory;
    size_t max_backup_count;
    size_t max_total_size_mb;
    std::chrono::seconds retention_period;
    BackupCompression compression_level;
    BackupEncryption encryption_level;
    std::string encryption_key;
    bool auto_cleanup;
    std::chrono::seconds cleanup_interval;
    bool verify_integrity;
    std::vector<BackupType> automatic_triggers;
    std::chrono::seconds scheduled_interval;
    std::vector<std::string> exclude_patterns;
    std::vector<std::string> include_patterns;

    BackupConfig() : enabled(true), max_backup_count(50), max_total_size_mb(1024),
                    retention_period(std::chrono::hours(24 * 30)), // 30 days
                    compression_level(BackupCompression::BALANCED),
                    encryption_level(BackupEncryption::STANDARD),
                    auto_cleanup(true), cleanup_interval(std::chrono::hours(24)),
                    verify_integrity(true), scheduled_interval(std::chrono::hours(6)) {}
};

/**
 * @brief Backup operation result
 */
struct BackupResult {
    bool success;
    std::string backup_id;
    std::string error_message;
    BackupInfo backup_info;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::chrono::milliseconds duration;
    std::vector<std::string> warnings;
    size_t bytes_processed;

    BackupResult() : success(false), bytes_processed(0) {}
};

/**
 * @brief Recovery operation result
 */
struct RecoveryResult {
    bool success;
    std::string recovery_id;
    std::string error_message;
    std::filesystem::path recovered_file_path;
    std::filesystem::path backup_file_path;
    BackupInfo backup_info;
    std::chrono::system_clock::time_point recovery_time;
    std::vector<std::string> recovered_files;
    std::vector<std::string> failed_files;
    bool integrity_verified;
    std::string verification_result;

    RecoveryResult() : success(false), integrity_verified(false) {}
};

/**
 * @brief Backup search criteria
 */
struct BackupSearchCriteria {
    std::string file_pattern;
    BackupType backup_type;
    BackupPriority priority;
    std::chrono::system_clock::time_point created_after;
    std::chrono::system_clock::time_point created_before;
    std::vector<std::string> tags;
    size_t min_file_size;
    size_t max_file_size;
    bool encrypted_only;
    bool compressed_only;
    bool corrupted_only;
    bool uncorrupted_only;
    std::string version_pattern;
    std::string session_id;

    BackupSearchCriteria() : backup_type(BackupType::MANUAL), priority(BackupPriority::NORMAL),
                            min_file_size(0), max_file_size(std::numeric_limits<size_t>::max()),
                            encrypted_only(false), compressed_only(false),
                            corrupted_only(false), uncorrupted_only(false) {}
};

/**
 * @brief Backup statistics
 */
struct BackupStats {
    size_t total_backups;
    size_t successful_backups;
    size_t failed_backups;
    size_t corrupted_backups;
    size_t expired_backups;
    size_t total_storage_size_mb;
    std::chrono::system_clock::time_point last_backup_time;
    std::chrono::system_clock::time_point first_backup_time;
    double average_backup_time_ms;
    double compression_ratio;
    std::unordered_map<BackupType, size_t> backup_type_counts;
    std::unordered_map<BackupPriority, size_t> priority_counts;
    std::unordered_map<std::string, size_t> file_backup_counts;

    BackupStats() : total_backups(0), successful_backups(0), failed_backups(0),
                   corrupted_backups(0), expired_backups(0), total_storage_size_mb(0),
                   average_backup_time_ms(0.0), compression_ratio(0.0) {}
};

/**
 * @brief Backup and recovery system for comprehensive settings protection
 */
class BackupRecoverySystem {
public:
    BackupRecoverySystem();
    ~BackupRecoverySystem();

    // System configuration
    void configure(const BackupConfig& config);
    BackupConfig get_configuration() const;
    void enable(bool enable);
    bool is_enabled() const;

    // Backup operations
    BackupResult create_backup(const std::filesystem::path& file_path,
                              BackupType type = BackupType::MANUAL,
                              const std::string& description = "");

    BackupResult create_backup_with_settings(const std::unordered_map<std::string, ConfigValue>& settings,
                                           const std::filesystem::path& original_path,
                                           BackupType type = BackupType::MANUAL,
                                           const std::string& description = "");

    BackupResult create_system_backup(const std::string& description = "");
    BackupResult create_user_backup(const std::string& description = "");

    // Recovery operations
    RecoveryResult restore_backup(const std::string& backup_id,
                                const std::filesystem::path& target_path = "");

    RecoveryResult restore_to_original_location(const std::string& backup_id);
    RecoveryResult restore_latest_backup(const std::filesystem::path& file_path);
    RecoveryResult restore_from_timestamp(const std::filesystem::path& file_path,
                                         std::chrono::system_clock::time_point timestamp);

    // Backup discovery and management
    std::vector<BackupInfo> find_backups(const BackupSearchCriteria& criteria) const;
    std::vector<BackupInfo> get_backups_for_file(const std::filesystem::path& file_path) const;
    std::vector<BackupInfo> get_all_backups() const;
    std::optional<BackupInfo> get_backup_info(const std::string& backup_id) const;

    // Backup lifecycle management
    bool delete_backup(const std::string& backup_id);
    bool delete_expired_backups();
    bool delete_corrupted_backups();
    bool cleanup_old_backups(size_t keep_count = 0);

    // Backup integrity and verification
    bool verify_backup_integrity(const std::string& backup_id) const;
    bool verify_all_backups() const;
    std::vector<std::string> find_corrupted_backups() const;
    bool repair_backup(const std::string& backup_id);

    // Backup scheduling and automation
    void enable_scheduled_backups(bool enable);
    void set_backup_interval(std::chrono::seconds interval);
    void add_automatic_trigger(BackupType trigger);
    void remove_automatic_trigger(BackupType trigger);

    // Backup compression and encryption
    void set_compression_level(BackupCompression level);
    void set_encryption_level(BackupEncryption level);
    void set_encryption_key(const std::string& key);
    bool encrypt_existing_backup(const std::string& backup_id);
    bool compress_existing_backup(const std::string& backup_id);

    // Backup export and import
    bool export_backup(const std::string& backup_id, const std::filesystem::path& export_path);
    bool import_backup(const std::filesystem::path& import_path);
    bool export_backup_metadata(const std::filesystem::path& export_path) const;

    // Backup analysis and reporting
    BackupStats get_statistics() const;
    std::string generate_backup_report() const;
    std::string generate_storage_analysis() const;
    std::vector<std::string> get_backup_recommendations() const;

    // Recovery scenarios
    RecoveryResult recover_from_crash();
    RecoveryResult recover_from_corruption(const std::filesystem::path& file_path);
    RecoveryResult recover_from_bad_migration(const std::filesystem::path& file_path);
    RecoveryResult recover_from_user_error(const std::filesystem::path& file_path);

    // Advanced backup strategies
    BackupResult create_incremental_backup(const std::filesystem::path& file_path);
    BackupResult create_differential_backup(const std::filesystem::path& file_path);
    BackupResult create_snapshot_backup(const std::filesystem::path& directory);

    // Multi-location backup support
    bool add_backup_location(const std::filesystem::path& location);
    bool remove_backup_location(const std::filesystem::path& location);
    std::vector<std::filesystem::path> get_backup_locations() const;
    bool sync_backup_locations();

    // Backup retention policies
    void set_retention_policy(std::chrono::seconds retention_period);
    void set_retention_count(size_t max_count);
    void set_retention_size(size_t max_size_mb);
    bool apply_retention_policy();

    // Backup versioning
    bool create_versioned_backup(const std::filesystem::path& file_path, const std::string& version);
    std::vector<BackupInfo> get_version_backups(const std::filesystem::path& file_path) const;
    bool restore_to_version(const std::filesystem::path& file_path, const std::string& version);

    // Backup monitoring and alerts
    void enable_monitoring(bool enable);
    bool has_backup_issues() const;
    std::vector<std::string> get_backup_alerts() const;
    void on_backup_created(const BackupResult& result);
    void on_backup_failed(const BackupResult& result);

    // Performance optimization
    void optimize_backup_storage();
    void enable_compression_caching(bool enable);
    void set_parallel_backup_count(size_t count);
    void cleanup_temporary_files();

    // Testing and debugging
    BackupResult test_backup_creation();
    RecoveryResult test_backup_recovery();
    std::string get_diagnostic_info() const;
    bool simulate_backup_corruption(const std::string& backup_id);
    bool simulate_disk_full();

private:
    // Core configuration
    BackupConfig config_;
    mutable std::mutex config_mutex_;

    // Backup storage
    std::unordered_map<std::string, BackupInfo> backups_;
    std::unordered_map<std::filesystem::path, std::vector<std::string>> file_backups_;
    mutable std::mutex backups_mutex_;

    // Backup locations
    std::vector<std::filesystem::path> backup_locations_;
    std::filesystem::path primary_backup_directory_;

    // File management
    std::unique_ptr<SettingsFileManager> file_manager_;

    // Statistics
    BackupStats statistics_;
    mutable std::mutex stats_mutex_;

    // Scheduling
    bool scheduled_backups_enabled_;
    std::chrono::seconds scheduled_interval_;
    std::chrono::system_clock::time_point next_scheduled_backup_;

    // Internal methods
    void initialize_directories();
    void scan_existing_backups();
    void load_backup_metadata();
    void save_backup_metadata();

    // Backup creation helpers
    BackupResult perform_backup_creation(const std::filesystem::path& source_path,
                                       const std::filesystem::path& backup_path,
                                       BackupType type,
                                       const std::string& description);

    BackupResult create_backup_from_settings(const std::unordered_map<std::string, ConfigValue>& settings,
                                           const std::filesystem::path& backup_path,
                                           const BackupInfo& info);

    // Backup file management
    std::filesystem::path generate_backup_path(const std::filesystem::path& original_path) const;
    std::string generate_backup_id() const;
    std::filesystem::path get_backup_directory() const;
    std::filesystem::path get_metadata_file_path() const;

    // Backup processing
    bool compress_backup_file(const std::filesystem::path& file_path) const;
    bool encrypt_backup_file(const std::filesystem::path& file_path) const;
    bool decompress_backup_file(const std::filesystem::path& file_path) const;
    bool decrypt_backup_file(const std::filesystem::path& file_path) const;

    // Backup verification
    bool verify_file_integrity(const std::filesystem::path& file_path) const;
    bool verify_backup_checksum(const BackupInfo& info) const;
    bool verify_backup_structure(const BackupInfo& info) const;

    // Backup metadata
    nlohmann::json backup_info_to_json(const BackupInfo& info) const;
    std::optional<BackupInfo> json_to_backup_info(const nlohmann::json& json) const;

    // Cleanup and maintenance
    void perform_cleanup();
    void remove_expired_backups();
    void remove_oversized_backups();
    void optimize_backup_directory();
    void create_backup_index();

    // Search and filtering
    std::vector<BackupInfo> filter_backups(const std::vector<BackupInfo>& backups,
                                         const BackupSearchCriteria& criteria) const;
    bool matches_backup_criteria(const BackupInfo& info, const BackupSearchCriteria& criteria) const;

    // Recovery helpers
    RecoveryResult perform_recovery(const BackupInfo& backup_info,
                                  const std::filesystem::path& target_path);
    std::filesystem::path prepare_recovery_location(const std::filesystem::path& target_path) const;

    // Statistics helpers
    void update_statistics(const BackupResult& result);
    void update_statistics(const RecoveryResult& result);
    void recalculate_statistics();
    void save_statistics();

    // Utility methods
    std::string backup_type_to_string(BackupType type) const;
    BackupType string_to_backup_type(const std::string& type_str) const;
    std::string priority_to_string(BackupPriority priority) const;
    BackupPriority string_to_priority(const std::string& priority_str) const;
    std::string compression_to_string(BackupCompression compression) const;
    BackupCompression string_to_compression(const std::string& compression_str) const;
    std::string encryption_to_string(BackupEncryption encryption) const;
    BackupEncryption string_to_encryption(const std::string& encryption_str) const;

    // Error handling
    BackupResult create_backup_error_result(const std::string& error_message) const;
    RecoveryResult create_recovery_error_result(const std::string& error_message) const;

    // Thread safety
    mutable std::mutex operation_mutex_;
    mutable std::mutex metadata_mutex_;
};

/**
 * @brief Backup and recovery utility functions
 */
namespace backup_recovery_utils {
    // Path utilities
    std::filesystem::path get_default_backup_directory();
    std::filesystem::path get_system_backup_directory();
    std::filesystem::path get_user_backup_directory();
    std::filesystem::path get_portable_backup_directory();

    // File utilities
    std::string calculate_file_checksum(const std::filesystem::path& file_path);
    std::string calculate_directory_checksum(const std::filesystem::path& directory);
    bool is_file_compressed(const std::filesystem::path& file_path);
    bool is_file_encrypted(const std::filesystem::path& file_path);
    size_t get_compression_ratio(const std::filesystem::path& original_path,
                                const std::filesystem::path& compressed_path);

    // Time utilities
    std::chrono::system_clock::time_point parse_backup_timestamp(const std::string& timestamp);
    std::string format_backup_timestamp(std::chrono::system_clock::time_point timestamp);
    bool is_backup_expired(const BackupInfo& info, std::chrono::seconds retention_period);
    std::chrono::system_clock::time_point calculate_expiry_time(std::chrono::system_clock::time_point created_time,
                                                              std::chrono::seconds retention_period);

    // Compression utilities
    std::string compress_data(const std::string& data, BackupCompression level);
    std::string decompress_data(const std::string& data);
    size_t estimate_compressed_size(const std::string& data, BackupCompression level);

    // Encryption utilities
    std::string encrypt_data(const std::string& data, BackupEncryption level, const std::string& key);
    std::string decrypt_data(const std::string& data, BackupEncryption level, const std::string& key);
    std::string generate_encryption_key();
    bool validate_encryption_key(const std::string& key);

    // Backup strategy utilities
    BackupConfig create_backup_config_for_home_use();
    BackupConfig create_backup_config_for_enterprise();
    BackupConfig create_backup_config_for_development();
    BackupConfig create_backup_config_for_critical_systems();

    // Recovery scenario utilities
    bool attempt_crash_recovery();
    bool attempt_corruption_recovery(const std::filesystem::path& file_path);
    bool attempt_migration_recovery(const std::filesystem::path& file_path);
    bool create_recovery_report(const std::filesystem::path& report_path);

    // Performance utilities
    void optimize_backup_performance();
    void enable_backup_caching(bool enable);
    void set_backup_thread_pool_size(size_t size);
    std::string generate_performance_report();

    // Monitoring utilities
    void enable_backup_monitoring(bool enable);
    std::vector<std::string> get_backup_health_alerts();
    std::string get_backup_system_status();
    bool is_backup_system_healthy();
}

/**
 * @brief Backup events and notifications
 */
class BackupRecoveryEventNotifier {
public:
    using BackupEventCallback = std::function<void(const BackupResult& result)>;
    using RecoveryEventCallback = std::function<void(const RecoveryResult& result)>;

    void register_backup_callback(BackupEventCallback callback);
    void unregister_backup_callback(BackupEventCallback callback);
    void register_recovery_callback(RecoveryEventCallback callback);
    void unregister_recovery_callback(RecoveryEventCallback callback);

    void notify_backup_event(const BackupResult& result);
    void notify_recovery_event(const RecoveryResult& result);

private:
    std::vector<BackupEventCallback> backup_callbacks_;
    std::vector<RecoveryEventCallback> recovery_callbacks_;
    mutable std::mutex callbacks_mutex_;
};

} // namespace config
} // namespace turbo_snail

#endif // BACKUP_RECOVERY_SYSTEM_HPP