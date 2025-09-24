/**
 * @file plugin_store.hpp
 * @brief Plugin storage and retrieval system for marketplace
 *
 * This file implements the plugin store which handles plugin storage,
 * metadata management, version control, and distribution.
 */

#ifndef TURBOSNAIL_PLUGIN_STORE_HPP
#define TURBOSNAIL_PLUGIN_STORE_HPP

#include "marketplace_web_interface.hpp"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include <condition_variable>

namespace turbo_snail {
namespace marketplace {

/**
 * @brief Plugin version information
 */
struct PluginVersionInfo {
    std::string version;
    std::string download_url;
    std::string checksum;
    size_t file_size;
    std::string release_notes;
    std::string published_at;
    bool is_stable;
    bool is_prerelease;
    int download_count;
    std::vector<std::string> compatible_versions;
};

/**
 * @brief Plugin storage metadata
 */
struct PluginStorage {
    std::string plugin_id;
    std::string storage_path;
    std::unordered_map<std::string, PluginVersionInfo> versions;
    std::string current_version;
    size_t total_size;
    std::string storage_type; // "local", "cloud", "hybrid"
    std::string access_level; // "public", "private", "restricted"
    std::vector<std::string> backup_locations;
    std::string last_modified;
    std::string created_at;
};

/**
 * @brief Storage statistics
 */
struct StorageStats {
    size_t total_size;
    size_t used_size;
    size_t available_size;
    int total_plugins;
    int total_versions;
    int total_downloads;
    double compression_ratio;
    std::unordered_map<std::string, size_t> size_by_category;
    std::unordered_map<std::string, size_t> size_by_developer;
    std::vector<std::pair<std::string, size_t>> largest_plugins;
};

/**
 * @brief Storage configuration
 */
struct StorageConfig {
    std::string base_path;
    size_t max_storage_size;
    int max_versions_per_plugin;
    bool enable_compression;
    bool enable_encryption;
    bool enable_versioning;
    bool enable_backup;
    std::string backup_location;
    int backup_retention_days;
    std::string compression_level; // "none", "fast", "normal", "best"
    std::string encryption_algorithm; // "aes-256", "none"
    std::string storage_backend; // "filesystem", "s3", "database"
};

/**
 * @brief Plugin store class for managing plugin storage
 */
class PluginStore {
public:
    static PluginStore& getInstance();

    // Store lifecycle
    bool initialize(const StorageConfig& config);
    void shutdown();
    bool isInitialized() const;

    // Plugin storage operations
    bool storePlugin(const std::string& plugin_id, const std::string& version,
                    const std::vector<uint8_t>& plugin_data,
                    const std::string& release_notes = "");
    bool updatePlugin(const std::string& plugin_id, const std::string& version,
                      const std::vector<uint8_t>& plugin_data,
                      const std::string& release_notes = "");
    bool deletePlugin(const std::string& plugin_id, const std::string& version = "");
    bool retrievePlugin(const std::string& plugin_id, const std::string& version,
                       std::vector<uint8_t>& plugin_data);
    bool pluginExists(const std::string& plugin_id, const std::string& version = "") const;

    // Plugin version management
    std::vector<std::string> getPluginVersions(const std::string& plugin_id) const;
    std::string getLatestVersion(const std::string& plugin_id) const;
    PluginVersionInfo getVersionInfo(const std::string& plugin_id, const std::string& version) const;
    bool setVersionStable(const std::string& plugin_id, const std::string& version, bool stable);
    bool setVersionPrerelease(const std::string& plugin_id, const std::string& version, bool prerelease);

    // Plugin retrieval
    std::string getPluginDownloadUrl(const std::string& plugin_id, const std::string& version = "");
    bool incrementDownloadCount(const std::string& plugin_id, const std::string& version);
    int getDownloadCount(const std::string& plugin_id, const std::string& version = "") const;

    // Storage management
    StorageStats getStorageStats() const;
    bool cleanupOldVersions(int max_versions_to_keep = 10);
    bool optimizeStorage();
    bool verifyStorageIntegrity();
    bool repairStorage();

    // Plugin metadata
    PluginStorage getPluginStorage(const std::string& plugin_id) const;
    std::vector<PluginStorage> getAllPluginStorage() const;
    bool updatePluginMetadata(const std::string& plugin_id, const PluginStorage& metadata);

    // Backup and restore
    bool createBackup(const std::string& backup_path);
    bool restoreBackup(const std::string& backup_path);
    bool scheduleBackup();
    bool restoreVersion(const std::string& plugin_id, const std::string& version);

    // Storage operations
    bool compressPlugin(const std::string& plugin_id, const std::string& version);
    bool decompressPlugin(const std::string& plugin_id, const std::string& version);
    bool encryptPlugin(const std::string& plugin_id, const std::string& version);
    bool decryptPlugin(const std::string& plugin_id, const std::string& version);

    // Configuration
    void setStorageConfig(const StorageConfig& config);
    StorageConfig getStorageConfig() const;
    bool validateConfig(const StorageConfig& config) const;

    // Maintenance
    bool performMaintenance();
    bool checkDiskSpace();
    bool cleanupTempFiles();
    bool updateIndexes();

    // Event callbacks
    void setPluginStoredCallback(std::function<void(const std::string&, const std::string&)> callback);
    void setPluginRetrievedCallback(std::function<void(const std::string&, const std::string&)> callback);
    void setStorageFullCallback(std::function<void()> callback);
    void setBackupCompleteCallback(std::function<void(const std::string&)> callback);

private:
    PluginStore();
    ~PluginStore();
    PluginStore(const PluginStore&) = delete;
    PluginStore& operator=(const PluginStore&) = delete;

    // Storage operations
    bool createStorageStructure();
    bool loadStorageIndex();
    bool saveStorageIndex();
    bool validateStoragePath(const std::string& path) const;

    // File operations
    std::filesystem::path getPluginPath(const std::string& plugin_id, const std::string& version) const;
    std::filesystem::path getPluginMetaPath(const std::string& plugin_id, const std::string& version) const;
    std::filesystem::path getPluginIndexPath(const std::string& plugin_id) const;
    bool writeFile(const std::filesystem::path& path, const std::vector<uint8_t>& data);
    bool readFile(const std::filesystem::path& path, std::vector<uint8_t>& data) const;
    bool deleteFile(const std::filesystem::path& path);
    bool fileExists(const std::filesystem::path& path) const;
    size_t getFileSize(const std::filesystem::path& path) const;

    // Compression operations
    bool compressFile(const std::filesystem::path& input_path, const std::filesystem::path& output_path);
    bool decompressFile(const std::filesystem::path& input_path, const std::filesystem::path& output_path);
    std::vector<uint8_t> compressData(const std::vector<uint8_t>& data);
    std::vector<uint8_t> decompressData(const std::vector<uint8_t>& data);

    // Encryption operations
    bool encryptFile(const std::filesystem::path& input_path, const std::filesystem::path& output_path);
    bool decryptFile(const std::filesystem::path& input_path, const std::filesystem::path& output_path);
    std::vector<uint8_t> encryptData(const std::vector<uint8_t>& data, const std::string& key);
    std::vector<uint8_t> decryptData(const std::vector<uint8_t>& data, const std::string& key);

    // Checksum operations
    std::string calculateChecksum(const std::vector<uint8_t>& data) const;
    std::string calculateFileChecksum(const std::filesystem::path& path) const;
    bool verifyChecksum(const std::vector<uint8_t>& data, const std::string& checksum) const;

    // Version management
    bool isVersionNewer(const std::string& version1, const std::string& version2) const;
    bool validateVersion(const std::string& version) const;
    std::string normalizeVersion(const std::string& version) const;

    // Storage validation
    bool validatePluginStructure(const std::filesystem::path& plugin_path) const;
    bool validatePluginMetadata(const std::filesystem::path& meta_path) const;
    bool repairPluginStructure(const std::string& plugin_id);

    // Backup operations
    bool createVersionBackup(const std::string& plugin_id, const std::string& version);
    bool restoreVersionBackup(const std::string& plugin_id, const std::string& version);
    bool cleanupOldBackups();

    // Index management
    bool rebuildIndex();
    bool updatePluginIndex(const std::string& plugin_id);
    bool removePluginIndex(const std::string& plugin_id);

    // Threading
    std::unique_ptr<std::thread> m_maintenance_thread;
    std::condition_variable m_maintenance_cv;
    mutable std::mutex m_mutex;
    mutable std::mutex m_index_mutex;

    // Store state
    bool m_initialized = false;
    StorageConfig m_config;
    std::filesystem::path m_base_path;
    std::filesystem::path m_index_path;

    // Data storage
    std::unordered_map<std::string, PluginStorage> m_storage_index;
    std::unordered_map<std::string, std::unordered_map<std::string, PluginVersionInfo>> m_version_index;

    // Callbacks
    std::function<void(const std::string&, const std::string&)> m_plugin_stored_callback;
    std::function<void(const std::string&, const std::string&)> m_plugin_retrieved_callback;
    std::function<void()> m_storage_full_callback;
    std::function<void(const std::string&)> m_backup_complete_callback;

    // Maintenance
    bool m_maintenance_running = false;
    bool m_shutdown_requested = false;

    // Constants
    static constexpr size_t DEFAULT_MAX_STORAGE_SIZE = 10ULL * 1024 * 1024 * 1024; // 10GB
    static constexpr int DEFAULT_MAX_VERSIONS = 10;
    static constexpr int MAINTENANCE_INTERVAL_MINUTES = 60;
    static constexpr int BACKUP_INTERVAL_HOURS = 24;
    static constexpr int CLEANUP_INTERVAL_DAYS = 7;
};

} // namespace marketplace
} // namespace turbo_snail

#endif // TURBOSNAIL_PLUGIN_STORE_HPP