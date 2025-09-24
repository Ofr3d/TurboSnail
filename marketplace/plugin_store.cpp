/**
 * @file plugin_store.cpp
 * @brief Implementation of plugin storage system
 */

#include "plugin_store.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <zlib.h>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace marketplace {

PluginStore& PluginStore::getInstance() {
    static PluginStore instance;
    return instance;
}

PluginStore::PluginStore() {
    // Initialize with default configuration
    m_config.base_path = "marketplace/storage";
    m_config.max_storage_size = DEFAULT_MAX_STORAGE_SIZE;
    m_config.max_versions_per_plugin = DEFAULT_MAX_VERSIONS;
    m_config.enable_compression = true;
    m_config.enable_encryption = false;
    m_config.enable_versioning = true;
    m_config.enable_backup = true;
    m_config.backup_location = "marketplace/backups";
    m_config.backup_retention_days = 30;
    m_config.compression_level = "normal";
    m_config.encryption_algorithm = "none";
    m_config.storage_backend = "filesystem";
}

PluginStore::~PluginStore() {
    shutdown();
}

bool PluginStore::initialize(const StorageConfig& config) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_initialized) {
        return true;
    }

    // Validate configuration
    if (!validateConfig(config)) {
        return false;
    }

    m_config = config;
    m_base_path = config.base_path;
    m_index_path = m_base_path / "index.json";

    // Create storage structure
    if (!createStorageStructure()) {
        return false;
    }

    // Load storage index
    if (!loadStorageIndex()) {
        return false;
    }

    // Start maintenance thread
    m_maintenance_running = true;
    m_maintenance_thread = std::make_unique<std::thread>([this]() {
        maintenanceLoop();
    });

    m_initialized = true;
    return true;
}

void PluginStore::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_initialized) {
        return;
    }

    // Stop maintenance thread
    m_shutdown_requested = true;
    m_maintenance_cv.notify_all();
    if (m_maintenance_thread && m_maintenance_thread->joinable()) {
        m_maintenance_thread->join();
    }

    // Save storage index
    saveStorageIndex();

    m_initialized = false;
}

bool PluginStore::isInitialized() const {
    return m_initialized;
}

bool PluginStore::createStorageStructure() {
    try {
        std::filesystem::create_directories(m_base_path);
        std::filesystem::create_directories(m_base_path / "plugins");
        std::filesystem::create_directories(m_base_path / "temp");
        std::filesystem::create_directories(m_base_path / "backups");
        std::filesystem::create_directories(m_config.backup_location);
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool PluginStore::loadStorageIndex() {
    std::lock_guard<std::mutex> lock(m_index_mutex);

    try {
        if (!std::filesystem::exists(m_index_path)) {
            return true; // No index file yet, create on first save
        }

        std::ifstream file(m_index_path);
        if (!file.is_open()) {
            return false;
        }

        json index_json;
        file >> index_json;

        // Load storage index
        if (index_json.contains("storage_index")) {
            for (const auto& item : index_json["storage_index"]) {
                PluginStorage storage;
                storage.plugin_id = item["plugin_id"];
                storage.storage_path = item["storage_path"];
                storage.current_version = item["current_version"];
                storage.total_size = item["total_size"];
                storage.storage_type = item["storage_type"];
                storage.access_level = item["access_level"];
                storage.last_modified = item["last_modified"];
                storage.created_at = item["created_at"];

                if (item.contains("backup_locations")) {
                    for (const auto& backup : item["backup_locations"]) {
                        storage.backup_locations.push_back(backup);
                    }
                }

                m_storage_index[storage.plugin_id] = storage;
            }
        }

        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool PluginStore::saveStorageIndex() {
    std::lock_guard<std::mutex> lock(m_index_mutex);

    try {
        json index_json;

        // Save storage index
        json storage_array = json::array();
        for (const auto& pair : m_storage_index) {
            const auto& storage = pair.second;
            json storage_obj;
            storage_obj["plugin_id"] = storage.plugin_id;
            storage_obj["storage_path"] = storage.storage_path;
            storage_obj["current_version"] = storage.current_version;
            storage_obj["total_size"] = storage.total_size;
            storage_obj["storage_type"] = storage.storage_type;
            storage_obj["access_level"] = storage.access_level;
            storage_obj["last_modified"] = storage.last_modified;
            storage_obj["created_at"] = storage.created_at;

            json backup_array = json::array();
            for (const auto& backup : storage.backup_locations) {
                backup_array.push_back(backup);
            }
            storage_obj["backup_locations"] = backup_array;

            storage_array.push_back(storage_obj);
        }
        index_json["storage_index"] = storage_array;

        // Write to file
        std::ofstream file(m_index_path);
        file << std::setw(4) << index_json << std::endl;

        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool PluginStore::storePlugin(const std::string& plugin_id, const std::string& version,
                             const std::vector<uint8_t>& plugin_data,
                             const std::string& release_notes) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_initialized) {
        return false;
    }

    // Validate version
    if (!validateVersion(version)) {
        return false;
    }

    // Check storage space
    if (!checkDiskSpace()) {
        if (m_storage_full_callback) {
            m_storage_full_callback();
        }
        return false;
    }

    // Create plugin directory structure
    std::filesystem::path plugin_dir = m_base_path / "plugins" / plugin_id;
    std::filesystem::create_directories(plugin_dir);

    // Get file paths
    std::filesystem::path plugin_path = getPluginPath(plugin_id, version);
    std::filesystem::path meta_path = getPluginMetaPath(plugin_id, version);

    // Prepare plugin data
    std::vector<uint8_t> final_data = plugin_data;

    // Apply compression if enabled
    if (m_config.enable_compression) {
        final_data = compressData(final_data);
    }

    // Apply encryption if enabled
    if (m_config.enable_encryption) {
        final_data = encryptData(final_data, "default_key"); // In production, use proper key management
    }

    // Calculate checksum
    std::string checksum = calculateChecksum(final_data);

    // Write plugin file
    if (!writeFile(plugin_path, final_data)) {
        return false;
    }

    // Create version info
    PluginVersionInfo version_info;
    version_info.version = version;
    version_info.download_url = "/api/plugins/" + plugin_id + "/download?version=" + version;
    version_info.checksum = checksum;
    version_info.file_size = final_data.size();
    version_info.release_notes = release_notes;
    version_info.published_at = getCurrentTimestamp();
    version_info.is_stable = true;
    version_info.is_prerelease = false;
    version_info.download_count = 0;
    version_info.compatible_versions = {"1.0.0"}; // In production, get from plugin metadata

    // Update storage index
    if (m_storage_index.find(plugin_id) == m_storage_index.end()) {
        // New plugin
        PluginStorage storage;
        storage.plugin_id = plugin_id;
        storage.storage_path = plugin_dir.string();
        storage.current_version = version;
        storage.total_size = final_data.size();
        storage.storage_type = m_config.storage_backend;
        storage.access_level = "public";
        storage.created_at = getCurrentTimestamp();
        storage.last_modified = getCurrentTimestamp();

        m_storage_index[plugin_id] = storage;
    } else {
        // Update existing plugin
        auto& storage = m_storage_index[plugin_id];
        storage.current_version = version;
        storage.total_size += final_data.size();
        storage.last_modified = getCurrentTimestamp();
    }

    // Update version index
    m_version_index[plugin_id][version] = version_info;

    // Save updated index
    saveStorageIndex();

    // Create backup if enabled
    if (m_config.enable_backup) {
        createVersionBackup(plugin_id, version);
    }

    // Trigger callback
    if (m_plugin_stored_callback) {
        m_plugin_stored_callback(plugin_id, version);
    }

    return true;
}

bool PluginStore::retrievePlugin(const std::string& plugin_id, const std::string& version,
                                 std::vector<uint8_t>& plugin_data) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_initialized) {
        return false;
    }

    // Get file path
    std::filesystem::path plugin_path = getPluginPath(plugin_id, version);

    // Check if file exists
    if (!fileExists(plugin_path)) {
        return false;
    }

    // Read file
    std::vector<uint8_t> file_data;
    if (!readFile(plugin_path, file_data)) {
        return false;
    }

    // Decrypt if enabled
    if (m_config.enable_encryption) {
        file_data = decryptData(file_data, "default_key"); // In production, use proper key management
    }

    // Decompress if enabled
    if (m_config.enable_compression) {
        file_data = decompressData(file_data);
    }

    plugin_data = file_data;

    // Trigger callback
    if (m_plugin_retrieved_callback) {
        m_plugin_retrieved_callback(plugin_id, version);
    }

    return true;
}

bool PluginStore::pluginExists(const std::string& plugin_id, const std::string& version) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (version.empty()) {
        return m_storage_index.find(plugin_id) != m_storage_index.end();
    }

    auto plugin_it = m_version_index.find(plugin_id);
    if (plugin_it == m_version_index.end()) {
        return false;
    }

    return plugin_it->second.find(version) != plugin_it->second.end();
}

std::vector<std::string> PluginStore::getPluginVersions(const std::string& plugin_id) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<std::string> versions;

    auto plugin_it = m_version_index.find(plugin_id);
    if (plugin_it != m_version_index.end()) {
        for (const auto& version_pair : plugin_it->second) {
            versions.push_back(version_pair.first);
        }
    }

    std::sort(versions.begin(), versions.end(), [this](const std::string& a, const std::string& b) {
        return isVersionNewer(a, b);
    });

    return versions;
}

std::string PluginStore::getLatestVersion(const std::string& plugin_id) const {
    std::vector<std::string> versions = getPluginVersions(plugin_id);
    if (versions.empty()) {
        return "";
    }

    return versions.front();
}

PluginVersionInfo PluginStore::getVersionInfo(const std::string& plugin_id, const std::string& version) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto plugin_it = m_version_index.find(plugin_id);
    if (plugin_it == m_version_index.end()) {
        return PluginVersionInfo();
    }

    auto version_it = plugin_it->second.find(version);
    if (version_it == plugin_it->second.end()) {
        return PluginVersionInfo();
    }

    return version_it->second;
}

std::string PluginStore::getPluginDownloadUrl(const std::string& plugin_id, const std::string& version) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (version.empty()) {
        std::string latest = getLatestVersion(plugin_id);
        if (latest.empty()) {
            return "";
        }
        return "/api/plugins/" + plugin_id + "/download?version=" + latest;
    }

    if (!pluginExists(plugin_id, version)) {
        return "";
    }

    return "/api/plugins/" + plugin_id + "/download?version=" + version;
}

bool PluginStore::incrementDownloadCount(const std::string& plugin_id, const std::string& version) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto plugin_it = m_version_index.find(plugin_id);
    if (plugin_it == m_version_index.end()) {
        return false;
    }

    auto version_it = plugin_it->second.find(version);
    if (version_it == plugin_it->second.end()) {
        return false;
    }

    version_it->second.download_count++;
    saveStorageIndex();

    return true;
}

int PluginStore::getDownloadCount(const std::string& plugin_id, const std::string& version) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (version.empty()) {
        // Get total downloads for all versions
        int total = 0;
        auto plugin_it = m_version_index.find(plugin_id);
        if (plugin_it != m_version_index.end()) {
            for (const auto& version_pair : plugin_it->second) {
                total += version_pair.second.download_count;
            }
        }
        return total;
    }

    auto plugin_it = m_version_index.find(plugin_id);
    if (plugin_it == m_version_index.end()) {
        return 0;
    }

    auto version_it = plugin_it->second.find(version);
    if (version_it == plugin_it->second.end()) {
        return 0;
    }

    return version_it->second.download_count;
}

StorageStats PluginStore::getStorageStats() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    StorageStats stats;
    stats.total_size = m_config.max_storage_size;

    // Calculate used size
    size_t used_size = 0;
    for (const auto& pair : m_storage_index) {
        used_size += pair.second.total_size;
    }
    stats.used_size = used_size;
    stats.available_size = stats.total_size - stats.used_size;

    // Count plugins and versions
    stats.total_plugins = m_storage_index.size();
    stats.total_versions = 0;
    stats.total_downloads = 0;

    std::unordered_map<std::string, size_t> category_sizes;
    std::unordered_map<std::string, size_t> developer_sizes;
    std::vector<std::pair<std::string, size_t>> plugin_sizes;

    for (const auto& pair : m_storage_index) {
        const auto& storage = pair.second;
        stats.total_versions += m_version_index.at(pair.first).size();

        // Get category and developer info (simplified)
        std::string category = "Unknown";
        std::string developer = "Unknown";

        category_sizes[category] += storage.total_size;
        developer_sizes[developer] += storage.total_size;
        plugin_sizes.emplace_back(pair.first, storage.total_size);

        // Count downloads
        for (const auto& version_pair : m_version_index.at(pair.first)) {
            stats.total_downloads += version_pair.second.download_count;
        }
    }

    stats.size_by_category = category_sizes;
    stats.size_by_developer = developer_sizes;

    // Sort plugins by size
    std::sort(plugin_sizes.begin(), plugin_sizes.end(),
             [](const auto& a, const auto& b) { return a.second > b.second; });

    stats.largest_plugins = plugin_sizes;

    // Calculate compression ratio (simplified)
    stats.compression_ratio = 0.7; // Placeholder

    return stats;
}

bool PluginStore::cleanupOldVersions(int max_versions_to_keep) {
    std::lock_guard<std::mutex> lock(m_mutex);

    bool cleaned = false;

    for (auto& pair : m_version_index) {
        auto& versions = pair.second;

        if (versions.size() > (size_t)max_versions_to_keep) {
            // Sort versions by creation date
            std::vector<std::pair<std::string, PluginVersionInfo>> version_list;
            for (auto& version_pair : versions) {
                version_list.emplace_back(version_pair.first, version_pair.second);
            }

            std::sort(version_list.begin(), version_list.end(),
                     [](const auto& a, const auto& b) {
                         return a.second.published_at > b.second.published_at;
                     });

            // Remove old versions
            for (size_t i = max_versions_to_keep; i < version_list.size(); ++i) {
                std::string version = version_list[i].first;

                // Delete files
                std::filesystem::path plugin_path = getPluginPath(pair.first, version);
                std::filesystem::path meta_path = getPluginMetaPath(pair.first, version);

                deleteFile(plugin_path);
                deleteFile(meta_path);

                // Remove from index
                versions.erase(version);
                cleaned = true;
            }
        }
    }

    if (cleaned) {
        saveStorageIndex();
    }

    return cleaned;
}

bool PluginStore::optimizeStorage() {
    // Run cleanup first
    cleanupOldVersions(m_config.max_versions_per_plugin);

    // Additional optimization can be added here
    return true;
}

bool PluginStore::validateStorageIntegrity() {
    std::lock_guard<std::mutex> lock(m_mutex);

    for (const auto& pair : m_storage_index) {
        const auto& storage = pair.second;

        // Check if plugin directory exists
        if (!std::filesystem::exists(storage.storage_path)) {
            return false;
        }

        // Check versions
        auto version_it = m_version_index.find(pair.first);
        if (version_it == m_version_index.end()) {
            return false;
        }

        for (const auto& version_pair : version_it->second) {
            std::filesystem::path plugin_path = getPluginPath(pair.first, version_pair.first);
            std::filesystem::path meta_path = getPluginMetaPath(pair.first, version_pair.first);

            if (!fileExists(plugin_path) || !fileExists(meta_path)) {
                return false;
            }

            // Verify checksum
            std::vector<uint8_t> file_data;
            if (!readFile(plugin_path, file_data)) {
                return false;
            }

            std::string actual_checksum = calculateChecksum(file_data);
            if (actual_checksum != version_pair.second.checksum) {
                return false;
            }
        }
    }

    return true;
}

bool PluginStore::repairStorage() {
    // Basic repair implementation
    return optimizeStorage();
}

// File operations
std::filesystem::path PluginStore::getPluginPath(const std::string& plugin_id, const std::string& version) const {
    return m_base_path / "plugins" / plugin_id / (version + ".plugin");
}

std::filesystem::path PluginStore::getPluginMetaPath(const std::string& plugin_id, const std::string& version) const {
    return m_base_path / "plugins" / plugin_id / (version + ".json");
}

std::filesystem::path PluginStore::getPluginIndexPath(const std::string& plugin_id) const {
    return m_base_path / "plugins" / plugin_id / "index.json";
}

bool PluginStore::writeFile(const std::filesystem::path& path, const std::vector<uint8_t>& data) {
    try {
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(data.data()), data.size());
        return file.good();
    } catch (const std::exception& e) {
        return false;
    }
}

bool PluginStore::readFile(const std::filesystem::path& path, std::vector<uint8_t>& data) const {
    try {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            return false;
        }

        size_t size = file.tellg();
        file.seekg(0, std::ios::beg);

        data.resize(size);
        file.read(reinterpret_cast<char*>(data.data()), size);

        return file.good();
    } catch (const std::exception& e) {
        return false;
    }
}

bool PluginStore::deleteFile(const std::filesystem::path& path) {
    try {
        return std::filesystem::remove(path);
    } catch (const std::exception& e) {
        return false;
    }
}

bool PluginStore::fileExists(const std::filesystem::path& path) const {
    return std::filesystem::exists(path);
}

size_t PluginStore::getFileSize(const std::filesystem::path& path) const {
    try {
        return std::filesystem::file_size(path);
    } catch (const std::exception& e) {
        return 0;
    }
}

// Compression operations
std::vector<uint8_t> PluginStore::compressData(const std::vector<uint8_t>& data) {
    if (data.empty()) {
        return data;
    }

    uLongf compressed_size = compressBound(data.size());
    std::vector<uint8_t> compressed_data(compressed_size);

    int result = compress(compressed_data.data(), &compressed_size,
                        data.data(), data.size());

    if (result != Z_OK) {
        return data; // Return original data if compression fails
    }

    compressed_data.resize(compressed_size);
    return compressed_data;
}

std::vector<uint8_t> PluginStore::decompressData(const std::vector<uint8_t>& data) {
    if (data.empty()) {
        return data;
    }

    // Estimate decompressed size (conservative estimate)
    uLongf decompressed_size = data.size() * 4;
    std::vector<uint8_t> decompressed_data(decompressed_size);

    int result = uncompress(decompressed_data.data(), &decompressed_size,
                          data.data(), data.size());

    if (result != Z_OK) {
        return data; // Return original data if decompression fails
    }

    decompressed_data.resize(decompressed_size);
    return decompressed_data;
}

// Encryption operations (placeholder implementation)
std::vector<uint8_t> PluginStore::encryptData(const std::vector<uint8_t>& data, const std::string& key) {
    // In production, implement proper encryption using OpenSSL
    // For now, return data as-is
    return data;
}

std::vector<uint8_t> PluginStore::decryptData(const std::vector<uint8_t>& data, const std::string& key) {
    // In production, implement proper decryption using OpenSSL
    // For now, return data as-is
    return data;
}

// Checksum operations
std::string PluginStore::calculateChecksum(const std::vector<uint8_t>& data) const {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(data.data(), data.size(), hash);

    std::stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
    }

    return "sha256:" + ss.str();
}

std::string PluginStore::calculateFileChecksum(const std::filesystem::path& path) const {
    std::vector<uint8_t> data;
    if (!readFile(path, data)) {
        return "";
    }

    return calculateChecksum(data);
}

bool PluginStore::verifyChecksum(const std::vector<uint8_t>& data, const std::string& checksum) const {
    std::string actual_checksum = calculateChecksum(data);
    return actual_checksum == checksum;
}

// Version management
bool PluginStore::isVersionNewer(const std::string& version1, const std::string& version2) const {
    // Simple version comparison (semver-like)
    std::vector<int> v1_parts = parseVersion(version1);
    std::vector<int> v2_parts = parseVersion(version2);

    for (size_t i = 0; i < std::max(v1_parts.size(), v2_parts.size()); ++i) {
        int v1 = i < v1_parts.size() ? v1_parts[i] : 0;
        int v2 = i < v2_parts.size() ? v2_parts[i] : 0;

        if (v1 > v2) return true;
        if (v1 < v2) return false;
    }

    return false;
}

bool PluginStore::validateVersion(const std::string& version) const {
    // Basic version validation
    return !version.empty() && version.find_first_not_of("0123456789.") == std::string::npos;
}

std::string PluginStore::normalizeVersion(const std::string& version) const {
    // Normalize version string
    return version;
}

std::vector<int> PluginStore::parseVersion(const std::string& version) const {
    std::vector<int> parts;
    std::stringstream ss(version);
    std::string part;

    while (std::getline(ss, part, '.')) {
        try {
            parts.push_back(std::stoi(part));
        } catch (const std::exception& e) {
            parts.push_back(0);
        }
    }

    return parts;
}

std::string PluginStore::getCurrentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%dT%H:%M:%SZ");
    return ss.str();
}

bool PluginStore::checkDiskSpace() {
    try {
        auto space_info = std::filesystem::space(m_base_path);
        return space_info.available >= (1024 * 1024 * 1024); // At least 1GB available
    } catch (const std::exception& e) {
        return false;
    }
}

bool PluginStore::validateConfig(const StorageConfig& config) const {
    if (config.base_path.empty()) {
        return false;
    }

    if (config.max_storage_size == 0) {
        return false;
    }

    if (config.max_versions_per_plugin <= 0) {
        return false;
    }

    return true;
}

// Backup operations
bool PluginStore::createVersionBackup(const std::string& plugin_id, const std::string& version) {
    // Implementation for version backup
    return true;
}

void PluginStore::maintenanceLoop() {
    while (m_maintenance_running && !m_shutdown_requested) {
        // Wait for maintenance interval
        std::unique_lock<std::mutex> lock(m_mutex);
        m_maintenance_cv.wait_for(lock, std::chrono::minutes(MAINTENANCE_INTERVAL_MINUTES),
                                 [this] { return m_shutdown_requested; });

        if (m_shutdown_requested) {
            break;
        }

        // Perform maintenance
        performMaintenance();
    }
}

bool PluginStore::performMaintenance() {
    // Perform various maintenance tasks
    cleanupOldVersions(m_config.max_versions_per_plugin);
    cleanupTempFiles();
    saveStorageIndex();

    return true;
}

bool PluginStore::cleanupTempFiles() {
    try {
        std::filesystem::path temp_path = m_base_path / "temp";
        if (std::filesystem::exists(temp_path)) {
            for (const auto& entry : std::filesystem::directory_iterator(temp_path)) {
                if (entry.is_regular_file()) {
                    auto last_write = entry.last_write_time();
                    auto now = std::filesystem::file_time_type::clock::now();
                    auto age = now - last_write;

                    if (age > std::chrono::hours(24)) {
                        std::filesystem::remove(entry.path());
                    }
                }
            }
        }
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

} // namespace marketplace
} // namespace turbo_snail