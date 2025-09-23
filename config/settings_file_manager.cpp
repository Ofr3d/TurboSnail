/**
 * @file settings_file_manager.cpp
 * @brief Implementation of settings file manager
 */

#include "settings_file_manager.hpp"
#include "../utils/logging.hpp"
#include "../utils/error_handling.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>
#include <zlib.h>
#include <openssl/sha.h>
#include <openssl/evp.h>

namespace turbo_snail {
namespace config {

SettingsFileManager::SettingsFileManager()
    : file_monitoring_enabled_(false),
      compression_enabled_(false),
      cache_size_(1024 * 1024), // 1MB default cache
      total_saves_(0),
      total_loads_(0) {
}

SettingsFileManager::~SettingsFileManager() {
    stop_auto_save_thread();
}

FileOperationResult SettingsFileManager::save_settings(
    const std::unordered_map<std::string, ConfigValue>& settings,
    const std::filesystem::path& file_path,
    const SettingsFileFormat& format) {

    std::lock_guard<std::mutex> lock(file_mutex_);

    try {
        // Validate input
        if (settings.empty()) {
            return create_error_result("No settings to save", file_path);
        }

        if (file_path.empty()) {
            return create_error_result("Invalid file path", file_path);
        }

        // Ensure directory exists
        if (!ensure_directory_exists(file_path.parent_path())) {
            return create_error_result("Failed to create directory: " + file_path.parent_path().string(), file_path);
        }

        // Create backup if file exists
        if (std::filesystem::exists(file_path)) {
            if (!create_backup(file_path)) {
                utils::Logger::instance().warning("Failed to create backup before saving settings");
            }
        }

        // Create temporary file for atomic write
        std::filesystem::path temp_path;
        if (!create_temp_file(file_path, temp_path)) {
            return create_error_result("Failed to create temporary file", file_path);
        }

        // Save to temporary file
        FileOperationResult result = save_json(settings, temp_path, format);
        if (!result.success) {
            std::filesystem::remove(temp_path);
            return result;
        }

        // Atomic replace
        if (!atomic_replace(temp_path, file_path)) {
            std::filesystem::remove(temp_path);
            return create_error_result("Failed to replace settings file", file_path);
        }

        // Update monitoring state
        update_file_modification_time(file_path);

        // Update statistics
        total_saves_++;
        last_save_time_ = std::chrono::system_clock::now();

        // Update cache
        update_file_cache(file_path, settings_to_json(settings, format).dump());

        result.success = true;
        result.file_path = file_path;
        result.bytes_processed = std::filesystem::file_size(file_path);
        result.timestamp = std::chrono::system_clock::now();

        utils::Logger::instance().info("Settings saved successfully: " + file_path.string());
        return result;

    } catch (const std::exception& e) {
        return create_error_result("Exception during save: " + std::string(e.what()), file_path);
    }
}

FileOperationResult SettingsFileManager::load_settings(
    std::unordered_map<std::string, ConfigValue>& settings,
    const std::filesystem::path& file_path) {

    std::lock_guard<std::mutex> lock(file_mutex_);

    try {
        // Check if file exists
        if (!std::filesystem::exists(file_path)) {
            return create_error_result("Settings file does not exist: " + file_path.string(), file_path);
        }

        // Check if file is valid
        std::vector<std::string> validation_errors;
        if (!validate_settings_file(file_path, validation_errors)) {
            std::string error_msg = "Invalid settings file: ";
            for (const auto& err : validation_errors) {
                error_msg += err + "; ";
            }
            return create_error_result(error_msg, file_path);
        }

        // Try to load from cache first
        if (auto cached_content = get_from_cache(file_path)) {
            try {
                nlohmann::json json = nlohmann::json::parse(*cached_content);
                if (json_to_settings(json, settings)) {
                    total_loads_++;
                    last_load_time_ = std::chrono::system_clock::now();

                    FileOperationResult result;
                    result.success = true;
                    result.file_path = file_path;
                    result.bytes_processed = cached_content->size();
                    result.timestamp = std::chrono::system_clock::now();

                    utils::Logger::instance().info("Settings loaded from cache: " + file_path.string());
                    return result;
                }
            } catch (const std::exception&) {
                // Cache load failed, continue with file load
            }
        }

        // Load from file
        FileOperationResult result = load_json(settings, file_path);
        if (result.success) {
            total_loads_++;
            last_load_time_ = std::chrono::system_clock::now();

            // Update cache
            std::ifstream file(file_path, std::ios::binary);
            if (file) {
                std::string content((std::istreambuf_iterator<char>(file)),
                                  std::istreambuf_iterator<char>());
                update_file_cache(file_path, content);
            }

            utils::Logger::instance().info("Settings loaded successfully: " + file_path.string());
        }

        return result;

    } catch (const std::exception& e) {
        return create_error_result("Exception during load: " + std::string(e.what()), file_path);
    }
}

bool SettingsFileManager::validate_settings_file(
    const std::filesystem::path& file_path,
    std::vector<std::string>& errors) const {

    std::lock_guard<std::mutex> lock(file_mutex_);

    try {
        // Check file existence and accessibility
        if (!std::filesystem::exists(file_path)) {
            errors.push_back("File does not exist");
            return false;
        }

        if (!std::filesystem::is_regular_file(file_path)) {
            errors.push_back("Path is not a regular file");
            return false;
        }

        // Check file size
        auto file_size = std::filesystem::file_size(file_path);
        if (file_size == 0) {
            errors.push_back("File is empty");
            return false;
        }

        if (file_size > 100 * 1024 * 1024) { // 100MB limit
            errors.push_back("File is too large");
            return false;
        }

        // Try to parse as JSON
        std::ifstream file(file_path);
        if (!file.is_open()) {
            errors.push_back("Cannot open file for reading");
            return false;
        }

        nlohmann::json json;
        try {
            file >> json;
        } catch (const nlohmann::json::parse_error& e) {
            errors.push_back("JSON parse error: " + std::string(e.what()));
            return false;
        }

        // Validate JSON structure
        if (!validate_json_structure(json)) {
            auto issues = find_json_issues(json);
            errors.insert(errors.end(), issues.begin(), issues.end());
            return false;
        }

        return true;

    } catch (const std::exception& e) {
        errors.push_back("Validation exception: " + std::string(e.what()));
        return false;
    }
}

SettingsFileInfo SettingsFileManager::get_file_info(const std::filesystem::path& file_path) const {
    SettingsFileInfo info;

    std::lock_guard<std::mutex> lock(file_mutex_);

    try {
        if (!std::filesystem::exists(file_path)) {
            return info;
        }

        info.file_path = file_path;
        info.file_size = std::filesystem::file_size(file_path);
        info.last_modified = std::filesystem::last_write_time(file_path);

        // Get format version
        std::ifstream file(file_path);
        if (file.is_open()) {
            nlohmann::json json;
            try {
                file >> json;
                if (json.contains("version")) {
                    info.format_version = json["version"].get<std::string>();
                }
            } catch (...) {
                // Ignore parse errors for info gathering
            }
        }

        // Calculate checksum
        info.checksum = calculate_file_checksum_internal(file_path);
        info.is_valid = validate_settings_file(file_path, std::vector<std::string>());

    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Error getting file info: " + std::string(e.what()));
    }

    return info;
}

std::vector<std::string> SettingsFileManager::compare_files(
    const std::filesystem::path& file1,
    const std::filesystem::path& file2) const {

    std::vector<std::string> differences;

    try {
        std::unordered_map<std::string, ConfigValue> settings1, settings2;

        FileOperationResult result1 = load_json(settings1, file1);
        FileOperationResult result2 = load_json(settings2, file2);

        if (!result1.success) {
            differences.push_back("Cannot load file 1: " + result1.error_message);
            return differences;
        }

        if (!result2.success) {
            differences.push_back("Cannot load file 2: " + result2.error_message);
            return differences;
        }

        // Compare settings
        for (const auto& [key, value] : settings1) {
            auto it = settings2.find(key);
            if (it == settings2.end()) {
                differences.push_back("Key '" + key + "' exists only in file 1");
            } else if (value != it->second) {
                differences.push_back("Key '" + key + "' has different values");
            }
        }

        for (const auto& [key, value] : settings2) {
            if (settings1.find(key) == settings1.end()) {
                differences.push_back("Key '" + key + "' exists only in file 2");
            }
        }

    } catch (const std::exception& e) {
        differences.push_back("Comparison error: " + std::string(e.what()));
    }

    return differences;
}

void SettingsFileManager::enable_file_monitoring(bool enable) {
    std::lock_guard<std::mutex> lock(file_mutex_);
    file_monitoring_enabled_ = enable;

    if (enable) {
        // Initialize modification times for all tracked files
        for (const auto& [path, _] : file_modification_times_) {
            update_file_modification_time(path);
        }
    }
}

bool SettingsFileManager::has_file_changed(const std::filesystem::path& file_path) const {
    std::lock_guard<std::mutex> lock(file_mutex_);
    return check_file_modification(file_path);
}

bool SettingsFileManager::create_backup(const std::filesystem::path& file_path) {
    try {
        if (!std::filesystem::exists(file_path)) {
            return false;
        }

        auto backup_path = get_backup_path(file_path);
        std::filesystem::copy_file(file_path, backup_path,
                                   std::filesystem::copy_options::overwrite_existing);

        // Clean up old backups
        cleanup_old_backups(file_path);

        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to create backup: " + std::string(e.what()));
        return false;
    }
}

bool SettingsFileManager::restore_from_backup(const std::filesystem::path& file_path) {
    try {
        auto backups = get_available_backups(file_path);
        if (backups.empty()) {
            return false;
        }

        // Use the most recent backup
        auto backup_path = backups.back();

        // Create backup of current file before restore
        if (std::filesystem::exists(file_path)) {
            create_backup(file_path);
        }

        std::filesystem::copy_file(backup_path, file_path,
                                   std::filesystem::copy_options::overwrite_existing);

        update_file_modification_time(file_path);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to restore from backup: " + std::string(e.what()));
        return false;
    }
}

std::vector<std::filesystem::path> SettingsFileManager::get_available_backups(
    const std::filesystem::path& file_path) const {

    std::vector<std::filesystem::path> backups;

    try {
        auto backup_dir = file_path.parent_path() / "backups";
        if (!std::filesystem::exists(backup_dir)) {
            return backups;
        }

        std::string base_name = file_path.stem().string();

        for (const auto& entry : std::filesystem::directory_iterator(backup_dir)) {
            if (entry.path().filename().string().starts_with(base_name + "_backup_")) {
                backups.push_back(entry.path());
            }
        }

        // Sort by modification time (newest first)
        std::sort(backups.begin(), backups.end(),
                  [](const auto& a, const auto& b) {
                      return std::filesystem::last_write_time(a) > std::filesystem::last_write_time(b);
                  });

    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to get available backups: " + std::string(e.what()));
    }

    return backups;
}

FileOperationResult SettingsFileManager::save_json(
    const std::unordered_map<std::string, ConfigValue>& settings,
    const std::filesystem::path& file_path,
    const SettingsFileFormat& format) {

    try {
        nlohmann::json json = settings_to_json(settings, format);
        std::string json_str = json.dump(format.pretty_print ? 4 : 0);

        // Apply compression if enabled
        if (format.compress || compression_enabled_) {
            json_str = compress_data(json_str);
        }

        // Apply encryption if key provided
        if (!format.encryption_key.empty()) {
            json_str = encrypt_data(json_str, format.encryption_key);
        }

        std::ofstream file(file_path, std::ios::binary);
        if (!file.is_open()) {
            return create_error_result("Cannot open file for writing", file_path);
        }

        file << json_str;
        file.close();

        FileOperationResult result;
        result.success = true;
        result.file_path = file_path;
        result.bytes_processed = json_str.size();
        result.timestamp = std::chrono::system_clock::now();

        return result;

    } catch (const std::exception& e) {
        return create_error_result("JSON save error: " + std::string(e.what()), file_path);
    }
}

FileOperationResult SettingsFileManager::load_json(
    std::unordered_map<std::string, ConfigValue>& settings,
    const std::filesystem::path& file_path) {

    try {
        std::ifstream file(file_path, std::ios::binary);
        if (!file.is_open()) {
            return create_error_result("Cannot open file for reading", file_path);
        }

        std::string content((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
        file.close();

        // Try to detect and decrypt if encrypted
        if (content.size() > 8 && content.substr(0, 8) == "ENC:") {
            std::string encrypted_data = content.substr(8);
            // Note: In a real implementation, you'd need to securely get the encryption key
            // content = decrypt_data(encrypted_data, encryption_key);
        }

        // Try to detect and decompress if compressed
        if (content.size() > 8 && content.substr(0, 8) == "COMP:") {
            std::string compressed_data = content.substr(8);
            content = decompress_data(compressed_data);
        }

        nlohmann::json json = nlohmann::json::parse(content);

        if (!json_to_settings(json, settings)) {
            return create_error_result("Failed to parse JSON settings", file_path);
        }

        FileOperationResult result;
        result.success = true;
        result.file_path = file_path;
        result.bytes_processed = content.size();
        result.timestamp = std::chrono::system_clock::now();

        return result;

    } catch (const nlohmann::json::parse_error& e) {
        return create_error_result("JSON parse error: " + std::string(e.what()), file_path);
    } catch (const std::exception& e) {
        return create_error_result("JSON load error: " + std::string(e.what()), file_path);
    }
}

nlohmann::json SettingsFileManager::settings_to_json(
    const std::unordered_map<std::string, ConfigValue>& settings,
    const SettingsFileFormat& format) const {

    nlohmann::json json;

    // Add metadata
    if (format.include_metadata) {
        json["metadata"] = {
            {"version", format.schema_version},
            {"created", std::chrono::system_clock::now().time_since_epoch().count()},
            {"format", "turbo_snail_settings"},
            {"compression", compression_enabled_},
            {"count", settings.size()}
        };
    }

    // Add settings
    nlohmann::json settings_json;
    for (const auto& [key, value] : settings) {
        settings_json[key] = config_value_to_json(value);
    }

    json["settings"] = settings_json;

    return json;
}

bool SettingsFileManager::json_to_settings(
    const nlohmann::json& json,
    std::unordered_map<std::string, ConfigValue>& settings) const {

    try {
        if (!json.contains("settings")) {
            return false;
        }

        const auto& settings_json = json["settings"];
        if (!settings_json.is_object()) {
            return false;
        }

        for (const auto& [key, value] : settings_json.items()) {
            auto config_value = json_to_config_value(value);
            if (config_value) {
                settings[key] = *config_value;
            }
        }

        return true;

    } catch (const std::exception& e) {
        utils::Logger::instance().warning("JSON to settings conversion error: " + std::string(e.what()));
        return false;
    }
}

nlohmann::json SettingsFileManager::config_value_to_json(const ConfigValue& value) const {
    return std::visit([](auto&& arg) -> nlohmann::json {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, bool>) {
            return arg;
        } else if constexpr (std::is_same_v<T, int>) {
            return arg;
        } else if constexpr (std::is_same_v<T, double>) {
            return arg;
        } else if constexpr (std::is_same_v<T, std::string>) {
            return arg;
        } else if constexpr (std::is_same_v<T, std::vector<bool>>) {
            return arg;
        } else if constexpr (std::is_same_v<T, std::vector<int>>) {
            return arg;
        } else if constexpr (std::is_same_v<T, std::vector<double>>) {
            return arg;
        } else if constexpr (std::is_same_v<T, std::vector<std::string>>) {
            return arg;
        }
        return nullptr;
    }, value);
}

std::optional<ConfigValue> SettingsFileManager::json_to_config_value(const nlohmann::json& json) const {
    try {
        if (json.is_boolean()) {
            return json.get<bool>();
        } else if (json.is_number_integer()) {
            return json.get<int>();
        } else if (json.is_number_float()) {
            return json.get<double>();
        } else if (json.is_string()) {
            return json.get<std::string>();
        } else if (json.is_array()) {
            // Try to determine array type from first element
            if (json.empty()) {
                return std::vector<int>{};
            }

            const auto& first = json[0];
            if (first.is_boolean()) {
                return json.get<std::vector<bool>>();
            } else if (first.is_number_integer()) {
                return json.get<std::vector<int>>();
            } else if (first.is_number_float()) {
                return json.get<std::vector<double>>();
            } else if (first.is_string()) {
                return json.get<std::vector<std::string>>();
            }
        }

        return std::nullopt;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("JSON to config value conversion error: " + std::string(e.what()));
        return std::nullopt;
    }
}

bool SettingsFileManager::validate_json_structure(const nlohmann::json& json) const {
    try {
        if (!json.is_object()) {
            return false;
        }

        if (!json.contains("settings")) {
            return false;
        }

        const auto& settings = json["settings"];
        if (!settings.is_object()) {
            return false;
        }

        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("JSON structure validation error: " + std::string(e.what()));
        return false;
    }
}

std::vector<std::string> SettingsFileManager::find_json_issues(const nlohmann::json& json) const {
    std::vector<std::string> issues;

    try {
        if (!json.contains("settings")) {
            issues.push_back("Missing 'settings' section");
        }

        if (json.contains("metadata")) {
            const auto& metadata = json["metadata"];
            if (!metadata.contains("version")) {
                issues.push_back("Missing version in metadata");
            }
        }

        const auto& settings = json["settings"];
        for (const auto& [key, value] : settings.items()) {
            if (key.empty()) {
                issues.push_back("Empty key name found");
            }

            if (value.is_null()) {
                issues.push_back("Null value for key: " + key);
            }
        }

    } catch (const std::exception& e) {
        issues.push_back("JSON analysis error: " + std::string(e.what()));
    }

    return issues;
}

bool SettingsFileManager::ensure_directory_exists(const std::filesystem::path& directory) const {
    try {
        if (!std::filesystem::exists(directory)) {
            return std::filesystem::create_directories(directory);
        }
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to create directory: " + std::string(e.what()));
        return false;
    }
}

bool SettingsFileManager::create_temp_file(const std::filesystem::path& original_path,
                                          std::filesystem::path& temp_path) const {
    try {
        temp_path = original_path;
        temp_path += ".tmp";

        // Ensure temp file doesn't exist
        int counter = 0;
        while (std::filesystem::exists(temp_path) && counter < 1000) {
            temp_path = original_path;
            temp_path += ".tmp" + std::to_string(counter++);
        }

        if (counter >= 1000) {
            return false;
        }

        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to create temp file: " + std::string(e.what()));
        return false;
    }
}

bool SettingsFileManager::atomic_replace(const std::filesystem::path& temp_path,
                                         const std::filesystem::path& target_path) const {
    try {
        // On Windows, we need to remove the target first
        if (std::filesystem::exists(target_path)) {
            std::filesystem::remove(target_path);
        }

        std::filesystem::rename(temp_path, target_path);
        return true;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed atomic replace: " + std::string(e.what()));
        return false;
    }
}

std::string SettingsFileManager::compress_data(const std::string& data) const {
    try {
        z_stream stream;
        stream.zalloc = Z_NULL;
        stream.zfree = Z_NULL;
        stream.opaque = Z_NULL;

        if (deflateInit(&stream, Z_BEST_COMPRESSION) != Z_OK) {
            return data;
        }

        stream.avail_in = data.size();
        stream.next_in = (Bytef*)data.data();

        std::string compressed;
        compressed.resize(deflateBound(&stream, data.size()));

        stream.avail_out = compressed.size();
        stream.next_out = (Bytef*)compressed.data();

        if (deflate(&stream, Z_FINISH) != Z_STREAM_END) {
            deflateEnd(&stream);
            return data;
        }

        deflateEnd(&stream);
        compressed.resize(stream.total_out);

        return "COMP:" + compressed;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Compression error: " + std::string(e.what()));
        return data;
    }
}

std::string SettingsFileManager::decompress_data(const std::string& data) const {
    try {
        if (data.size() < 8 || data.substr(0, 5) != "COMP:") {
            return data;
        }

        std::string compressed_data = data.substr(5);

        z_stream stream;
        stream.zalloc = Z_NULL;
        stream.zfree = Z_NULL;
        stream.opaque = Z_NULL;

        if (inflateInit(&stream) != Z_OK) {
            return data;
        }

        stream.avail_in = compressed_data.size();
        stream.next_in = (Bytef*)compressed_data.data();

        std::string decompressed;
        decompressed.resize(data.size() * 10); // Estimate decompressed size

        stream.avail_out = decompressed.size();
        stream.next_out = (Bytef*)decompressed.data();

        int result = inflate(&stream, Z_FINISH);
        inflateEnd(&stream);

        if (result != Z_STREAM_END) {
            return data;
        }

        decompressed.resize(stream.total_out);
        return decompressed;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Decompression error: " + std::string(e.what()));
        return data;
    }
}

std::string SettingsFileManager::encrypt_data(const std::string& data, const std::string& key) const {
    // Note: This is a simplified implementation. In production, use proper encryption
    try {
        // Simple XOR encryption for demonstration
        std::string encrypted = data;
        for (size_t i = 0; i < encrypted.size(); ++i) {
            encrypted[i] ^= key[i % key.size()];
        }
        return "ENC:" + encrypted;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Encryption error: " + std::string(e.what()));
        return data;
    }
}

std::string SettingsFileManager::decrypt_data(const std::string& data, const std::string& key) const {
    try {
        if (data.size() < 8 || data.substr(0, 4) != "ENC:") {
            return data;
        }

        std::string encrypted_data = data.substr(4);

        // Simple XOR decryption
        std::string decrypted = encrypted_data;
        for (size_t i = 0; i < decrypted.size(); ++i) {
            decrypted[i] ^= key[i % key.size()];
        }

        return decrypted;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Decryption error: " + std::string(e.what()));
        return data;
    }
}

std::string SettingsFileManager::calculate_file_checksum_internal(const std::filesystem::path& file_path) const {
    try {
        std::ifstream file(file_path, std::ios::binary);
        if (!file.is_open()) {
            return "";
        }

        SHA256_CTX sha256;
        SHA256_Init(&sha256);

        char buffer[4096];
        while (file.read(buffer, sizeof(buffer))) {
            SHA256_Update(&sha256, buffer, file.gcount());
        }

        if (file.gcount() > 0) {
            SHA256_Update(&sha256, buffer, file.gcount());
        }

        unsigned char hash[SHA256_DIGEST_LENGTH];
        SHA256_Final(hash, &sha256);

        std::stringstream ss;
        for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
            ss << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
        }

        return ss.str();
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Checksum calculation error: " + std::string(e.what()));
        return "";
    }
}

std::filesystem::path SettingsFileManager::get_backup_path(const std::filesystem::path& original_path) const {
    auto backup_dir = original_path.parent_path() / "backups";
    ensure_directory_exists(backup_dir);

    std::string timestamp = generate_backup_timestamp();
    return backup_dir / (original_path.stem().string() + "_backup_" + timestamp + original_path.extension().string());
}

std::string SettingsFileManager::generate_backup_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y%m%d_%H%M%S");
    return ss.str();
}

void SettingsFileManager::cleanup_old_backups(const std::filesystem::path& file_path, size_t max_backups) {
    try {
        auto backups = get_available_backups(file_path);
        if (backups.size() > max_backups) {
            for (size_t i = max_backups; i < backups.size(); ++i) {
                std::filesystem::remove(backups[i]);
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Backup cleanup error: " + std::string(e.what()));
    }
}

void SettingsFileManager::update_file_cache(const std::filesystem::path& file_path, const std::string& content) {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    // Check if we need to evict items
    size_t current_size = 0;
    for (const auto& [path, cached_content] : file_cache_) {
        current_size += cached_content.size();
    }

    if (current_size + content.size() > cache_size_) {
        evict_from_cache(file_path);
    }

    file_cache_[file_path] = content;
}

std::optional<std::string> SettingsFileManager::get_from_cache(const std::filesystem::path& file_path) const {
    std::lock_guard<std::mutex> lock(cache_mutex_);

    auto it = file_cache_.find(file_path);
    if (it != file_cache_.end()) {
        return it->second;
    }

    return std::nullopt;
}

void SettingsFileManager::evict_from_cache(const std::filesystem::path& file_path) {
    std::lock_guard<std::mutex> lock(cache_mutex_);
    file_cache_.erase(file_path);
}

void SettingsFileManager::update_file_modification_time(const std::filesystem::path& file_path) {
    try {
        auto mod_time = std::filesystem::last_write_time(file_path);
        file_modification_times_[file_path] = mod_time;

        // Update checksum
        std::string checksum = calculate_file_checksum_internal(file_path);
        if (!checksum.empty()) {
            file_checksums_[file_path] = checksum;
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to update file modification time: " + std::string(e.what()));
    }
}

bool SettingsFileManager::check_file_modification(const std::filesystem::path& file_path) const {
    if (!file_monitoring_enabled_) {
        return false;
    }

    try {
        auto current_mod_time = std::filesystem::last_write_time(file_path);
        auto it = file_modification_times_.find(file_path);

        if (it == file_modification_times_.end()) {
            return true; // No previous record, consider it changed
        }

        return current_mod_time != it->second;
    } catch (const std::exception& e) {
        utils::Logger::instance().warning("Failed to check file modification: " + std::string(e.what()));
        return false;
    }
}

FileOperationResult SettingsFileManager::create_error_result(const std::string& error_message,
                                                           const std::filesystem::path& file_path) const {
    FileOperationResult result;
    result.success = false;
    result.error_message = error_message;
    result.file_path = file_path;
    result.timestamp = std::chrono::system_clock::now();
    return result;
}

} // namespace config
} // namespace turbo_snail