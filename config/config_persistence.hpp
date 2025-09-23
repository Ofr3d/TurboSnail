/**
 * @file config_persistence.hpp
 * @brief Configuration persistence and file I/O
 */

#ifndef CONFIG_PERSISTENCE_HPP
#define CONFIG_PERSISTENCE_HPP

#include "config_types.hpp"
#include "gcode/print_config.hpp"
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <optional>

namespace turbo_snail {
namespace config {

/**
 * @brief File format types
 */
enum class FileFormat {
    JSON,       // JSON format (default)
    INI,        // INI file format
    XML,        // XML format
    TOML,       // TOML format
    YAML,       // YAML format
    CUSTOM      // Custom binary format
};

/**
 * @brief Persistence options
 */
struct PersistenceOptions {
    FileFormat format;
    bool include_metadata;
    bool include_comments;
    bool pretty_print;
    bool compress;
    std::string encryption_key;
    int version;
    std::vector<std::string> exclude_keys;
    std::vector<std::string> include_only_keys;

    PersistenceOptions() : format(FileFormat::JSON), include_metadata(true),
                          include_comments(false), pretty_print(true),
                          compress(false), version(1) {}
};

/**
 * @brief File I/O result
 */
struct FileIOResult {
    bool success;
    std::string error_message;
    std::filesystem::path file_path;
    size_t bytes_written;
    size_t bytes_read;
    std::chrono::system_clock::time_point timestamp;

    FileIOResult() : success(false), bytes_written(0), bytes_read(0) {}
};

/**
 * @brief Configuration persistence manager
 */
class ConfigPersistence {
public:
    ConfigPersistence();
    ~ConfigPersistence();

    // File I/O operations
    FileIOResult save_config(const std::unordered_map<std::string, ConfigValue>& config,
                           const std::filesystem::path& file_path,
                           const PersistenceOptions& options = PersistenceOptions{});

    FileIOResult load_config(std::unordered_map<std::string, ConfigValue>& config,
                           const std::filesystem::path& file_path,
                           const PersistenceOptions& options = PersistenceOptions{});

    // Auto-save functionality
    void enable_auto_save(bool enable);
    void set_auto_save_interval(std::chrono::seconds interval);
    void set_auto_save_path(const std::filesystem::path& path);
    bool is_auto_save_enabled() const;
    void trigger_auto_save();

    // Backup management
    FileIOResult create_backup(const std::unordered_map<std::string, ConfigValue>& config,
                              const std::string& backup_id = "");
    FileIOResult restore_backup(const std::string& backup_id);
    std::vector<std::string> get_available_backups() const;
    bool delete_backup(const std::string& backup_id);
    void set_backup_count_limit(size_t limit);
    void cleanup_old_backups();

    // Configuration migration
    bool migrate_config(const std::filesystem::path& old_file,
                       const std::filesystem::path& new_file,
                       const std::string& from_version,
                       const std::string& to_version);

    bool migrate_from_legacy_config(const std::filesystem::path& legacy_file,
                                   const std::filesystem::path& new_file);

    // Import/Export operations
    FileIOResult import_orcaslicer_config(const std::filesystem::path& orca_file,
                                         std::unordered_map<std::string, ConfigValue>& config);

    FileIOResult export_orcaslicer_config(const std::unordered_map<std::string, ConfigValue>& config,
                                         const std::filesystem::path& orca_file);

    FileIOResult import_prusa_config(const std::filesystem::path& prusa_file,
                                     std::unordered_map<std::string, ConfigValue>& config);

    FileIOResult export_prusa_config(const std::unordered_map<std::string, ConfigValue>& config,
                                    const std::filesystem::path& prusa_file);

    // Configuration validation and repair
    bool validate_config_file(const std::filesystem::path& file_path,
                             std::vector<std::string>& errors) const;

    bool repair_config_file(const std::filesystem::path& file_path,
                           std::vector<std::string>& repairs_made);

    // Configuration comparison
    std::vector<std::string> compare_configs(const std::filesystem::path& file1,
                                            const std::filesystem::path& file2) const;

    std::vector<std::string> compare_with_current(const std::filesystem::path& file_path,
                                                 const std::unordered_map<std::string, ConfigValue>& current_config) const;

    // Configuration templates
    FileIOResult save_as_template(const std::unordered_map<std::string, ConfigValue>& config,
                                 const std::string& template_name,
                                 const std::string& description);

    FileIOResult load_from_template(const std::string& template_name,
                                   std::unordered_map<std::string, ConfigValue>& config);

    std::vector<std::string> get_available_templates() const;
    bool delete_template(const std::string& template_name);

    // File monitoring
    void enable_file_monitoring(bool enable);
    void set_monitored_file(const std::filesystem::path& file_path);
    bool has_file_changed() const;
    std::chrono::system_clock::time_point get_last_file_modification() const;

    // Performance optimization
    void enable_compression(bool enable);
    void set_cache_size(size_t size);
    void clear_cache();
    void optimize_storage();

    // Configuration statistics
    size_t get_config_file_size(const std::filesystem::path& file_path) const;
    std::chrono::system_clock::time_point get_last_save_time() const;
    std::chrono::system_clock::time_point get_last_load_time() const;
    size_t get_total_saves() const;
    size_t get_total_loads() const;

private:
    // Auto-save state
    bool auto_save_enabled_;
    std::chrono::seconds auto_save_interval_;
    std::filesystem::path auto_save_path_;
    std::chrono::system_clock::time_point last_auto_save_;
    std::thread auto_save_thread_;
    std::atomic<bool> auto_save_running_;

    // Backup management
    std::filesystem::path backup_directory_;
    size_t backup_count_limit_;
    std::unordered_map<std::string, std::filesystem::path> backup_files_;

    // File monitoring
    bool file_monitoring_enabled_;
    std::filesystem::path monitored_file_;
    std::chrono::system_clock::time_point last_file_modification_;
    std::optional<std::filesystem::file_time_type> last_known_file_time_;

    // Performance settings
    bool compression_enabled_;
    size_t cache_size_;
    std::unordered_map<std::string, std::string> file_cache_;

    // Statistics
    mutable size_t total_saves_;
    mutable size_t total_loads_;
    mutable std::chrono::system_clock::time_point last_save_time_;
    mutable std::chrono::system_clock::time_point last_load_time_;

    // Format-specific handlers
    FileIOResult save_json(const std::unordered_map<std::string, ConfigValue>& config,
                          const std::filesystem::path& file_path,
                          const PersistenceOptions& options);

    FileIOResult load_json(std::unordered_map<std::string, ConfigValue>& config,
                          const std::filesystem::path& file_path,
                          const PersistenceOptions& options);

    FileIOResult save_ini(const std::unordered_map<std::string, ConfigValue>& config,
                         const std::filesystem::path& file_path,
                         const PersistenceOptions& options);

    FileIOResult load_ini(std::unordered_map<std::string, ConfigValue>& config,
                         const std::filesystem::path& file_path,
                         const PersistenceOptions& options);

    // Helper methods
    std::filesystem::path get_backup_path(const std::string& backup_id) const;
    std::filesystem::path get_template_path(const std::string& template_name) const;
    std::string generate_backup_id() const;
    bool is_valid_config_file(const std::filesystem::path& file_path) const;

    // Auto-save management
    void auto_save_worker();
    void start_auto_save_thread();
    void stop_auto_save_thread();

    // File monitoring
    void check_file_modification();
    void update_file_modification_time();

    // Configuration value serialization
    nlohmann::json config_value_to_json(const ConfigValue& value) const;
    std::optional<ConfigValue> json_to_config_value(const nlohmann::json& json) const;

    // Encryption and compression
    std::string encrypt_data(const std::string& data, const std::string& key) const;
    std::string decrypt_data(const std::string& data, const std::string& key) const;
    std::string compress_data(const std::string& data) const;
    std::string decompress_data(const std::string& data) const;

    // Configuration validation
    bool validate_json_structure(const nlohmann::json& json) const;
    std::vector<std::string> find_config_issues(const nlohmann::json& json) const;
};

/**
 * @brief Configuration file utilities
 */
namespace persistence_utils {
    // File path utilities
    std::filesystem::path get_default_config_path();
    std::filesystem::path get_default_backup_path();
    std::filesystem::path get_default_template_path();
    std::filesystem::path get_user_config_path();

    // File format detection
    FileFormat detect_file_format(const std::filesystem::path& file_path);
    bool is_supported_format(FileFormat format);
    std::string get_file_extension(FileFormat format);

    // Configuration file validation
    bool is_valid_config_file(const std::filesystem::path& file_path, FileFormat format);
    std::vector<std::string> validate_config_structure(const std::filesystem::path& file_path);

    // Migration utilities
    std::string get_config_version(const std::filesystem::path& file_path);
    bool needs_migration(const std::filesystem::path& file_path, const std::string& target_version);
    std::vector<std::string> get_migration_path(const std::string& from_version, const std::string& to_version);

    // Configuration backup utilities
    std::string create_timestamped_backup_name(const std::string& base_name);
    std::vector<std::string> find_config_backups(const std::filesystem::path& directory);
    void cleanup_old_backups(const std::filesystem::path& directory, size_t keep_count);

    // Configuration template utilities
    std::vector<std::string> get_builtin_templates();
    bool create_builtin_templates();
    std::string get_template_description(const std::string& template_name);
}

} // namespace config
} // namespace turbo_snail

#endif // CONFIG_PERSISTENCE_HPP