/**
 * @file settings_file_manager.hpp
 * @brief Settings file manager for JSON-based configuration persistence
 */

#ifndef SETTINGS_FILE_MANAGER_HPP
#define SETTINGS_FILE_MANAGER_HPP

#include "config_types.hpp"
#include "config_persistence.hpp"
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <optional>
#include <memory>
#include <mutex>
#include <fstream>
#include <chrono>

namespace turbo_snail {
namespace config {

/**
 * @brief File operation result with detailed information
 */
struct FileOperationResult {
    bool success;
    std::string error_message;
    std::filesystem::path file_path;
    size_t bytes_processed;
    std::chrono::system_clock::time_point timestamp;
    std::vector<std::string> warnings;

    FileOperationResult() : success(false), bytes_processed(0) {}
};

/**
 * @brief Settings file format options
 */
struct SettingsFileFormat {
    bool pretty_print;
    bool include_metadata;
    bool include_comments;
    bool include_version;
    bool compress;
    std::string encryption_key;
    int schema_version;

    SettingsFileFormat() : pretty_print(true), include_metadata(true),
                          include_comments(false), include_version(true),
                          compress(false), schema_version(1) {}
};

/**
 * @brief Settings file information
 */
struct SettingsFileInfo {
    std::filesystem::path file_path;
    size_t file_size;
    std::chrono::system_clock::time_point last_modified;
    std::string format_version;
    std::string checksum;
    bool is_valid;
    bool is_encrypted;
    bool is_compressed;

    SettingsFileInfo() : file_size(0), is_valid(false), is_encrypted(false), is_compressed(false) {}
};

/**
 * @brief Settings file manager for robust JSON I/O operations
 */
class SettingsFileManager {
public:
    SettingsFileManager();
    ~SettingsFileManager();

    // Core file operations
    FileOperationResult save_settings(const std::unordered_map<std::string, ConfigValue>& settings,
                                    const std::filesystem::path& file_path,
                                    const SettingsFileFormat& format = SettingsFileFormat{});

    FileOperationResult load_settings(std::unordered_map<std::string, ConfigValue>& settings,
                                    const std::filesystem::path& file_path);

    // File validation and information
    bool validate_settings_file(const std::filesystem::path& file_path,
                               std::vector<std::string>& errors) const;

    SettingsFileInfo get_file_info(const std::filesystem::path& file_path) const;

    // File comparison and diff
    std::vector<std::string> compare_files(const std::filesystem::path& file1,
                                          const std::filesystem::path& file2) const;

    std::vector<std::string> compare_with_memory(const std::filesystem::path& file_path,
                                                const std::unordered_map<std::string, ConfigValue>& memory_settings) const;

    // File monitoring
    void enable_file_monitoring(bool enable);
    bool has_file_changed(const std::filesystem::path& file_path) const;
    std::chrono::system_clock::time_point get_last_modification(const std::filesystem::path& file_path) const;

    // File operations
    bool create_backup(const std::filesystem::path& file_path);
    bool restore_from_backup(const std::filesystem::path& file_path);
    std::vector<std::filesystem::path> get_available_backups(const std::filesystem::path& file_path) const;

    // File format operations
    bool convert_format(const std::filesystem::path& input_path,
                       const std::filesystem::path& output_path,
                       const std::string& target_format);

    // Performance optimization
    void enable_compression(bool enable);
    void set_cache_size(size_t size);
    void clear_cache();
    bool is_file_cached(const std::filesystem::path& file_path) const;

    // File search and discovery
    std::vector<std::filesystem::path> find_settings_files(const std::filesystem::path& directory) const;
    std::vector<std::filesystem::path> find_corrupted_files(const std::filesystem::path& directory) const;

    // Settings file repair
    bool repair_settings_file(const std::filesystem::path& file_path,
                             std::vector<std::string>& repairs_made);

    // Batch operations
    std::vector<FileOperationResult> batch_save(const std::vector<std::pair<std::filesystem::path,
                                                                        std::unordered_map<std::string, ConfigValue>>>& batch_data);

    std::vector<FileOperationResult> batch_load(const std::vector<std::filesystem::path>& file_paths,
                                               std::vector<std::unordered_map<std::string, ConfigValue>>& output);

    // File statistics
    size_t get_total_file_size(const std::filesystem::path& directory) const;
    size_t get_file_count(const std::filesystem::path& directory) const;
    std::chrono::system_clock::time_point get_oldest_file_time(const std::filesystem::path& directory) const;
    std::chrono::system_clock::time_point get_newest_file_time(const std::filesystem::path& directory) const;

    // Security and integrity
    bool verify_file_integrity(const std::filesystem::path& file_path) const;
    std::string calculate_checksum(const std::filesystem::path& file_path) const;
    bool encrypt_file(const std::filesystem::path& file_path, const std::string& key);
    bool decrypt_file(const std::filesystem::path& file_path, const std::string& key);

private:
    // File monitoring state
    bool file_monitoring_enabled_;
    std::unordered_map<std::filesystem::path, std::chrono::system_clock::time_point> file_modification_times_;
    std::unordered_map<std::filesystem::path, std::string> file_checksums_;

    // Performance settings
    bool compression_enabled_;
    size_t cache_size_;
    std::unordered_map<std::filesystem::path, std::string> file_cache_;

    // Thread safety
    mutable std::mutex file_mutex_;
    mutable std::mutex cache_mutex_;

    // Internal methods
    FileOperationResult save_json(const std::unordered_map<std::string, ConfigValue>& settings,
                                 const std::filesystem::path& file_path,
                                 const SettingsFileFormat& format);

    FileOperationResult load_json(std::unordered_map<std::string, ConfigValue>& settings,
                                 const std::filesystem::path& file_path);

    // JSON serialization helpers
    nlohmann::json settings_to_json(const std::unordered_map<std::string, ConfigValue>& settings,
                                   const SettingsFileFormat& format) const;

    bool json_to_settings(const nlohmann::json& json,
                         std::unordered_map<std::string, ConfigValue>& settings) const;

    // Validation helpers
    bool validate_json_structure(const nlohmann::json& json) const;
    std::vector<std::string> find_json_issues(const nlohmann::json& json) const;

    // File operation helpers
    bool ensure_directory_exists(const std::filesystem::path& directory) const;
    bool create_temp_file(const std::filesystem::path& original_path,
                         std::filesystem::path& temp_path) const;
    bool atomic_replace(const std::filesystem::path& temp_path,
                       const std::filesystem::path& target_path) const;

    // Compression helpers
    std::string compress_data(const std::string& data) const;
    std::string decompress_data(const std::string& data) const;

    // Encryption helpers
    std::string encrypt_data(const std::string& data, const std::string& key) const;
    std::string decrypt_data(const std::string& data, const std::string& key) const;

    // Checksum helpers
    std::string calculate_data_checksum(const std::string& data) const;
    std::string calculate_file_checksum_internal(const std::filesystem::path& file_path) const;

    // Backup helpers
    std::filesystem::path get_backup_path(const std::filesystem::path& original_path) const;
    std::string generate_backup_timestamp() const;
    void cleanup_old_backups(const std::filesystem::path& file_path, size_t max_backups = 10);

    // Cache helpers
    void update_file_cache(const std::filesystem::path& file_path, const std::string& content);
    std::optional<std::string> get_from_cache(const std::filesystem::path& file_path) const;
    void evict_from_cache(const std::filesystem::path& file_path);

    // File monitoring helpers
    void update_file_modification_time(const std::filesystem::path& file_path);
    bool check_file_modification(const std::filesystem::path& file_path) const;

    // Error handling
    FileOperationResult create_error_result(const std::string& error_message,
                                          const std::filesystem::path& file_path) const;

    // Utility methods
    std::string get_file_extension(const std::filesystem::path& file_path) const;
    bool is_json_file(const std::filesystem::path& file_path) const;
    bool is_settings_file(const std::filesystem::path& file_path) const;
};

/**
 * @brief Settings file utility functions
 */
namespace settings_file_utils {
    // Path utilities
    std::filesystem::path get_default_settings_path();
    std::filesystem::path get_user_settings_path();
    std::filesystem::path get_portable_settings_path();
    std::filesystem::path get_temp_settings_path();

    // File format detection
    bool is_valid_settings_file(const std::filesystem::path& file_path);
    std::string detect_file_format(const std::filesystem::path& file_path);
    std::vector<std::string> get_supported_formats();

    // File operations
    bool create_settings_directory(const std::filesystem::path& directory);
    bool cleanup_temp_files(const std::filesystem::path& directory);
    std::vector<std::filesystem::path> find_orphaned_backups(const std::filesystem::path& directory);

    // Version management
    std::string get_file_version(const std::filesystem::path& file_path);
    bool is_version_compatible(const std::filesystem::path& file_path, const std::string& required_version);
    std::vector<std::string> get_migration_path(const std::string& from_version, const std::string& to_version);

    // File validation
    std::vector<std::string> validate_settings_file_structure(const std::filesystem::path& file_path);
    bool repair_settings_file_structure(const std::filesystem::path& file_path);
    std::vector<std::string> find_duplicate_settings(const std::filesystem::path& file_path);

    // Performance optimization
    void optimize_settings_file(const std::filesystem::path& file_path);
    void compact_settings_file(const std::filesystem::path& file_path);
    size_t estimate_memory_usage(const std::filesystem::path& file_path);
}

} // namespace config
} // namespace turbo_snail

#endif // SETTINGS_FILE_MANAGER_HPP