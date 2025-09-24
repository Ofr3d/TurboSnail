/**
 * @file file_format_plugin.cpp
 * @brief Implementation of the file format plugin system
 */

#include "file_format_plugin.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <chrono>
#include <memory>

namespace turbo_snail {
namespace plugin {
namespace formats {

// FileFormatPlugin implementation
FileFormatPlugin::FileFormatPlugin(const std::string& name, const std::string& description)
    : BasePlugin(name, description) {
    addCapability("file_format", "File format support plugin");
}

bool FileFormatPlugin::hasCapability(const std::string& capability) const {
    if (capability == "file_format") {
        return true;
    }
    return BasePlugin::hasCapability(capability);
}

std::vector<std::string> FileFormatPlugin::getCapabilities() const {
    auto caps = BasePlugin::getCapabilities();
    caps.push_back("file_format");
    return caps;
}

bool FileFormatPlugin::canLoad(const std::string& extension) const {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    auto it = m_registered_formats.find(normalized_ext);
    return it != m_registered_formats.end() && it->second.can_load;
}

bool FileFormatPlugin::canSave(const std::string& extension) const {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    auto it = m_registered_formats.find(normalized_ext);
    return it != m_registered_formats.end() && it->second.can_save;
}

std::vector<std::string> FileFormatPlugin::getSupportedExtensions() const {
    std::vector<std::string> extensions;
    for (const auto& [ext, info] : m_registered_formats) {
        extensions.push_back(ext);
    }
    return extensions;
}

std::string FileFormatPlugin::getFileDescription(const std::string& extension) const {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    auto it = m_registered_formats.find(normalized_ext);
    if (it != m_registered_formats.end()) {
        return it->second.description;
    }
    return "";
}

bool FileFormatPlugin::loadFile(const std::string& filename, std::any& result) {
    TURBOSNAIL_PROFILE_SCOPE("FileFormatPlugin::loadFile");

    FileLoadResult load_result = loadFileEx(filename);
    if (load_result.success) {
        result = load_result.data;
        return true;
    } else {
        logError("Failed to load file: " + filename + " - " + load_result.error_message);
        return false;
    }
}

bool FileFormatPlugin::loadFromMemory(const void* data, size_t size, const std::string& format, std::any& result) {
    TURBOSNAIL_PROFILE_SCOPE("FileFormatPlugin::loadFromMemory");

    if (!data || size == 0) {
        logError("Invalid data for memory loading");
        return false;
    }

    std::unordered_map<std::string, std::any> metadata;
    bool success = onLoadFromMemory(data, size, format, result, metadata);

    if (success) {
        logInfo("Successfully loaded " + format + " from memory (" + std::to_string(size) + " bytes)");
    } else {
        logError("Failed to load " + format + " from memory");
    }

    return success;
}

bool FileFormatPlugin::saveFile(const std::string& filename, const std::any& data) {
    TURBOSNAIL_PROFILE_SCOPE("FileFormatPlugin::saveFile");

    FileSaveResult save_result = saveFileEx(filename, data);
    if (save_result.success) {
        logInfo("Successfully saved file: " + filename);
        return true;
    } else {
        logError("Failed to save file: " + filename + " - " + save_result.error_message);
        return false;
    }
}

bool FileFormatPlugin::saveToMemory(std::vector<uint8_t>& data, const std::string& format, const std::any& input) {
    TURBOSNAIL_PROFILE_SCOPE("FileFormatPlugin::saveToMemory");

    std::unordered_map<std::string, std::any> metadata;
    bool success = onSaveToMemory(data, format, input, metadata);

    if (success) {
        logInfo("Successfully saved " + format + " to memory (" + std::to_string(data.size()) + " bytes)");
    } else {
        logError("Failed to save " + format + " to memory");
    }

    return success;
}

bool FileFormatPlugin::validateFile(const std::string& filename, std::string& error_message) {
    TURBOSNAIL_PROFILE_SCOPE("FileFormatPlugin::validateFile");

    FileValidationResult validation_result = validateFileEx(filename);
    error_message = validation_result.error_message;

    if (!validation_result.warnings.empty()) {
        logWarning("File validation warnings for " + filename + ":");
        for (const auto& warning : validation_result.warnings) {
            logWarning("  - " + warning);
        }
    }

    return validation_result.is_valid;
}

bool FileFormatPlugin::validateData(const void* data, size_t size, const std::string& format, std::string& error_message) {
    TURBOSNAIL_PROFILE_SCOPE("FileFormatPlugin::validateData");

    if (!data || size == 0) {
        error_message = "Invalid data for validation";
        return false;
    }

    FileValidationResult validation_result;
    bool success = onValidateData(data, size, format, validation_result);
    error_message = validation_result.error_message;

    if (!validation_result.warnings.empty()) {
        logWarning("Data validation warnings for " + format + ":");
        for (const auto& warning : validation_result.warnings) {
            logWarning("  - " + warning);
        }
    }

    return success && validation_result.is_valid;
}

FileFormatInfo FileFormatPlugin::getFormatInfo(const std::string& extension) const {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    auto it = m_registered_formats.find(normalized_ext);
    if (it != m_registered_formats.end()) {
        return it->second;
    }
    return FileFormatInfo();
}

std::vector<FileFormatInfo> FileFormatPlugin::getSupportedFormats() const {
    std::vector<FileFormatInfo> formats;
    for (const auto& [ext, info] : m_registered_formats) {
        formats.push_back(info);
    }
    return formats;
}

FileLoadResult FileFormatPlugin::loadFileEx(const std::string& filename, const std::unordered_map<std::string, std::any>& options) {
    TURBOSNAIL_PROFILE_SCOPE("FileFormatPlugin::loadFileEx");

    FileLoadResult result;
    result.load_time = std::chrono::steady_clock::now();

    // Check if file exists
    if (!sdk::FileHelper::fileExists(filename)) {
        result.success = false;
        result.error_message = "File does not exist: " + filename;
        return result;
    }

    // Get file size
    try {
        result.file_size = std::filesystem::file_size(filename);
    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = "Failed to get file size: " + std::string(e.what());
        return result;
    }

    // Determine format from filename
    std::string extension = sdk::FileHelper::getFileExtension(filename);
    if (!isFormatRegistered(extension)) {
        result.success = false;
        result.error_message = "Unsupported file format: " + extension;
        return result;
    }

    // Load the file
    bool success = onLoadFile(filename, result.data, result.metadata);
    result.success = success;

    if (!success) {
        result.error_message = "Failed to load file: " + filename;
    } else {
        logInfo("Successfully loaded file: " + filename + " (" + std::to_string(result.file_size) + " bytes)");
    }

    result.load_time = std::chrono::steady_clock::now();
    return result;
}

FileSaveResult FileFormatPlugin::saveFileEx(const std::string& filename, const std::any& data, const std::unordered_map<std::string, std::any>& options) {
    TURBOSNAIL_PROFILE_SCOPE("FileFormatPlugin::saveFileEx");

    FileSaveResult result;
    result.save_time = std::chrono::steady_clock::now();

    // Create directory if it doesn't exist
    std::string directory = sdk::FileHelper::getDirectory(filename);
    if (!directory.empty() && !sdk::FileHelper::createDirectory(directory)) {
        result.success = false;
        result.error_message = "Failed to create directory: " + directory;
        return result;
    }

    // Determine format from filename
    std::string extension = sdk::FileHelper::getFileExtension(filename);
    if (!isFormatRegistered(extension)) {
        result.success = false;
        result.error_message = "Unsupported file format: " + extension;
        return result;
    }

    // Save the file
    bool success = onSaveFile(filename, data, result.metadata);
    result.success = success;

    if (success) {
        try {
            result.file_size = std::filesystem::file_size(filename);
        } catch (const std::exception&) {
            result.file_size = 0;
        }
        logInfo("Successfully saved file: " + filename + " (" + std::to_string(result.file_size) + " bytes)");
    } else {
        result.error_message = "Failed to save file: " + filename;
    }

    result.save_time = std::chrono::steady_clock::now();
    return result;
}

FileValidationResult FileFormatPlugin::validateFileEx(const std::string& filename, const std::unordered_map<std::string, std::any>& options) {
    TURBOSNAIL_PROFILE_SCOPE("FileFormatPlugin::validateFileEx");

    FileValidationResult result;
    result.validation_time = std::chrono::steady_clock::now();

    // Check if file exists
    if (!sdk::FileHelper::fileExists(filename)) {
        result.is_valid = false;
        result.error_message = "File does not exist: " + filename;
        return result;
    }

    // Check file size
    if (!FormatValidator::validateFileSize(filename)) {
        result.is_valid = false;
        result.error_message = "File is too large or invalid";
        return result;
    }

    // Validate format-specific structure
    std::string extension = sdk::FileHelper::getFileExtension(filename);
    if (!isFormatRegistered(extension)) {
        result.is_valid = false;
        result.error_message = "Unsupported file format: " + extension;
        return result;
    }

    // Perform format-specific validation
    bool success = onValidateFile(filename, result);

    if (success && result.is_valid) {
        logInfo("File validation passed: " + filename);
    } else {
        logError("File validation failed: " + filename + " - " + result.error_message);
    }

    result.validation_time = std::chrono::steady_clock::now();
    return result;
}

bool FileFormatPlugin::supportsFeature(const std::string& extension, const std::string& feature) const {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    auto it = m_format_features.find(normalized_ext);
    if (it != m_format_features.end()) {
        return std::find(it->second.begin(), it->second.end(), feature) != it->second.end();
    }
    return false;
}

std::vector<std::string> FileFormatPlugin::getFeatures(const std::string& extension) const {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    auto it = m_format_features.find(normalized_ext);
    if (it != m_format_features.end()) {
        return it->second;
    }
    return {};
}

std::unordered_map<std::string, std::any> FileFormatPlugin::getFormatParameters(const std::string& extension) const {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    auto it = m_format_parameters.find(normalized_ext);
    if (it != m_format_parameters.end()) {
        return it->second;
    }
    return {};
}

std::vector<FileLoadResult> FileFormatPlugin::loadMultipleFiles(const std::vector<std::string>& filenames) {
    std::vector<FileLoadResult> results;
    results.reserve(filenames.size());

    for (const auto& filename : filenames) {
        results.push_back(loadFileEx(filename));
    }

    return results;
}

std::vector<FileSaveResult> FileFormatPlugin::saveMultipleFiles(const std::vector<std::pair<std::string, std::any>>& file_data) {
    std::vector<FileSaveResult> results;
    results.reserve(file_data.size());

    for (const auto& [filename, data] : file_data) {
        results.push_back(saveFileEx(filename, data));
    }

    return results;
}

void FileFormatPlugin::registerFormat(const FileFormatInfo& format_info) {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(format_info.extension);
    m_registered_formats[normalized_ext] = format_info;
    addSupportedExtension(normalized_ext);
    logInfo("Registered format: " + normalized_ext + " (" + format_info.name + ")");
}

void FileFormatPlugin::unregisterFormat(const std::string& extension) {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    m_registered_formats.erase(normalized_ext);
    m_format_features.erase(normalized_ext);
    m_format_parameters.erase(normalized_ext);
    logInfo("Unregistered format: " + normalized_ext);
}

bool FileFormatPlugin::isFormatRegistered(const std::string& extension) const {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    return m_registered_formats.find(normalized_ext) != m_registered_formats.end();
}

void FileFormatPlugin::addFeature(const std::string& extension, const std::string& feature) {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    m_format_features[normalized_ext].push_back(feature);
}

void FileFormatPlugin::addParameter(const std::string& extension, const std::string& name, const std::string& description, const std::any& default_value) {
    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    m_format_parameters[normalized_ext][name] = default_value;
}

// FileFormatManager implementation
FileFormatManager& FileFormatManager::getInstance() {
    static FileFormatManager instance;
    return instance;
}

bool FileFormatManager::registerPlugin(FileFormatPlugin* plugin) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!plugin) {
        return false;
    }

    std::string plugin_name = plugin->getName();
    if (m_plugins.find(plugin_name) != m_plugins.end()) {
        return false;
    }

    m_plugins[plugin_name] = plugin;
    m_plugin_priorities[plugin_name] = 0; // Default priority

    // Register formats with registry
    for (const auto& format_info : plugin->getSupportedFormats()) {
        FileFormatRegistry::getInstance().registerFormat(plugin_name, format_info);
    }

    return true;
}

bool FileFormatManager::unregisterPlugin(const std::string& plugin_name) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it == m_plugins.end()) {
        return false;
    }

    // Unregister formats from registry
    auto plugin = it->second;
    for (const auto& format_info : plugin->getSupportedFormats()) {
        FileFormatRegistry::getInstance().unregisterFormat(plugin_name, format_info.extension);
    }

    m_plugins.erase(it);
    m_plugin_priorities.erase(plugin_name);

    return true;
}

std::vector<std::string> FileFormatManager::getRegisteredPlugins() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<std::string> plugin_names;
    for (const auto& [name, plugin] : m_plugins) {
        plugin_names.push_back(name);
    }
    return plugin_names;
}

FileFormatPlugin* FileFormatManager::getPlugin(const std::string& plugin_name) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it != m_plugins.end()) {
        return it->second;
    }
    return nullptr;
}

FileFormatPlugin* FileFormatManager::getPluginForExtension(const std::string& extension) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);

    // Find plugins that support this extension
    std::vector<std::pair<int, FileFormatPlugin*>> candidates;
    for (const auto& [name, plugin] : m_plugins) {
        if (plugin->canLoad(normalized_ext)) {
            int priority = m_plugin_priorities[name];
            candidates.emplace_back(priority, plugin);
        }
    }

    if (candidates.empty()) {
        return nullptr;
    }

    // Sort by priority (highest first)
    std::sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
    });

    return candidates[0].second;
}

std::vector<FileFormatInfo> FileFormatManager::getAvailableFormats() const {
    return FileFormatRegistry::getInstance().getAllFormats();
}

std::vector<std::string> FileFormatManager::getSupportedExtensions() const {
    auto formats = FileFormatRegistry::getInstance().getAllFormats();
    std::vector<std::string> extensions;
    for (const auto& format : formats) {
        extensions.push_back(format.extension);
    }
    return extensions;
}

bool FileFormatManager::isExtensionSupported(const std::string& extension) const {
    return FileFormatRegistry::getInstance().isFormatRegistered(extension);
}

FileFormatInfo FileFormatManager::getFormatInfo(const std::string& extension) const {
    return FileFormatRegistry::getInstance().getFormat(extension);
}

FileLoadResult FileFormatManager::loadFile(const std::string& filename, const std::unordered_map<std::string, std::any>& options) {
    std::string extension = sdk::FileHelper::getFileExtension(filename);
    FileFormatPlugin* plugin = getPluginForExtension(extension);

    if (!plugin) {
        FileLoadResult result;
        result.success = false;
        result.error_message = "No plugin found for format: " + extension;
        return result;
    }

    return plugin->loadFileEx(filename, options);
}

FileSaveResult FileFormatManager::saveFile(const std::string& filename, const std::any& data, const std::unordered_map<std::string, std::any>& options) {
    std::string extension = sdk::FileHelper::getFileExtension(filename);
    FileFormatPlugin* plugin = getPluginForExtension(extension);

    if (!plugin) {
        FileSaveResult result;
        result.success = false;
        result.error_message = "No plugin found for format: " + extension;
        return result;
    }

    return plugin->saveFileEx(filename, data, options);
}

FileValidationResult FileFormatManager::validateFile(const std::string& filename, const std::unordered_map<std::string, std::any>& options) {
    std::string extension = sdk::FileHelper::getFileExtension(filename);
    FileFormatPlugin* plugin = getPluginForExtension(extension);

    if (!plugin) {
        FileValidationResult result;
        result.is_valid = false;
        result.error_message = "No plugin found for format: " + extension;
        return result;
    }

    return plugin->validateFileEx(filename, options);
}

bool FileFormatManager::canConvert(const std::string& from_format, const std::string& to_format) const {
    return FormatConverter::canConvertDirectly(from_format, to_format) ||
           FormatConverter::canConvertViaIntermediate(from_format, to_format);
}

FileLoadResult FileFormatManager::convertFormat(const std::string& input_file, const std::string& output_file, const std::string& output_format, const std::unordered_map<std::string, std::any>& options) {
    std::string input_extension = sdk::FileHelper::getFileExtension(input_file);

    if (canConvert(input_extension, output_format)) {
        if (FormatConverter::canConvertDirectly(input_extension, output_format)) {
            // Direct conversion
            auto input_data = loadFile(input_file);
            if (input_data.success) {
                return saveFile(output_file, input_data.data, options);
            }
        } else {
            // Conversion via intermediate format
            std::string intermediate_format;
            if (FormatConverter::canConvertViaIntermediate(input_extension, output_format, intermediate_format)) {
                return FormatConverter::convertViaIntermediate(input_file, output_file, output_format, intermediate_format, options);
            }
        }
    }

    FileLoadResult result;
    result.success = false;
    result.error_message = "Cannot convert from " + input_extension + " to " + output_format;
    return result;
}

std::vector<FileLoadResult> FileFormatManager::loadMultipleFiles(const std::vector<std::string>& filenames) {
    std::vector<FileLoadResult> results;
    results.reserve(filenames.size());

    for (const auto& filename : filenames) {
        results.push_back(loadFile(filename));
    }

    return results;
}

std::vector<FileSaveResult> FileFormatManager::saveMultipleFiles(const std::vector<std::pair<std::string, std::any>>& file_data) {
    std::vector<FileSaveResult> results;
    results.reserve(file_data.size());

    for (const auto& [filename, data] : file_data) {
        results.push_back(saveFile(filename, data));
    }

    return results;
}

bool FileFormatManager::setPluginPriority(const std::string& plugin_name, int priority) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_plugins.find(plugin_name) == m_plugins.end()) {
        return false;
    }

    m_plugin_priorities[plugin_name] = priority;
    return true;
}

int FileFormatManager::getPluginPriority(const std::string& plugin_name) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugin_priorities.find(plugin_name);
    if (it != m_plugin_priorities.end()) {
        return it->second;
    }
    return 0;
}

std::vector<FileFormatPlugin*> FileFormatManager::getPluginsByPriority() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<std::pair<int, FileFormatPlugin*>> sorted_plugins;
    for (const auto& [name, plugin] : m_plugins) {
        int priority = m_plugin_priorities.at(name);
        sorted_plugins.emplace_back(priority, plugin);
    }

    std::sort(sorted_plugins.begin(), sorted_plugins.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
    });

    std::vector<FileFormatPlugin*> result;
    for (const auto& [priority, plugin] : sorted_plugins) {
        result.push_back(plugin);
    }

    return result;
}

// FileFormatRegistry implementation
FileFormatRegistry& FileFormatRegistry::getInstance() {
    static FileFormatRegistry instance;
    return instance;
}

void FileFormatRegistry::registerFormat(const std::string& plugin_name, const FileFormatInfo& format_info) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::string normalized_ext = FileFormatUtils::normalizeExtension(format_info.extension);

    // Add to plugin formats
    m_plugin_formats[plugin_name].push_back(format_info);

    // Add to extension mapping
    m_extension_to_format[normalized_ext] = format_info;
}

void FileFormatRegistry::unregisterFormat(const std::string& plugin_name, const std::string& extension) {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);

    // Remove from plugin formats
    auto it = m_plugin_formats.find(plugin_name);
    if (it != m_plugin_formats.end()) {
        auto& formats = it->second;
        formats.erase(std::remove_if(formats.begin(), formats.end(),
            [&normalized_ext](const FileFormatInfo& info) {
                return FileFormatUtils::normalizeExtension(info.extension) == normalized_ext;
            }), formats.end());
    }

    // Remove from extension mapping if no other plugin supports it
    bool still_supported = false;
    for (const auto& [pname, formats] : m_plugin_formats) {
        if (pname != plugin_name) {
            for (const auto& format : formats) {
                if (FileFormatUtils::normalizeExtension(format.extension) == normalized_ext) {
                    still_supported = true;
                    break;
                }
            }
            if (still_supported) break;
        }
    }

    if (!still_supported) {
        m_extension_to_format.erase(normalized_ext);
    }
}

std::vector<FileFormatInfo> FileFormatRegistry::getFormatsByPlugin(const std::string& plugin_name) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugin_formats.find(plugin_name);
    if (it != m_plugin_formats.end()) {
        return it->second;
    }
    return {};
}

std::vector<FileFormatInfo> FileFormatRegistry::getAllFormats() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<FileFormatInfo> all_formats;
    for (const auto& [plugin_name, formats] : m_plugin_formats) {
        all_formats.insert(all_formats.end(), formats.begin(), formats.end());
    }
    return all_formats;
}

FileFormatInfo FileFormatRegistry::getFormat(const std::string& extension) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    auto it = m_extension_to_format.find(normalized_ext);
    if (it != m_extension_to_format.end()) {
        return it->second;
    }
    return FileFormatInfo();
}

bool FileFormatRegistry::isFormatRegistered(const std::string& extension) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::string normalized_ext = FileFormatUtils::normalizeExtension(extension);
    return m_extension_to_format.find(normalized_ext) != m_extension_to_format.end();
}

// FileFormatUtils implementation
std::string FileFormatUtils::normalizeExtension(const std::string& extension) {
    std::string normalized = sdk::StringHelper::toLower(extension);

    // Remove leading dot if present
    if (!normalized.empty() && normalized[0] == '.') {
        normalized = normalized.substr(1);
    }

    return normalized;
}

std::string FileFormatUtils::guessFormatFromFilename(const std::string& filename) {
    return normalizeExtension(sdk::FileHelper::getFileExtension(filename));
}

std::string FileFormatUtils::getMIMEType(const std::string& extension) {
    std::string normalized_ext = normalizeExtension(extension);

    static const std::unordered_map<std::string, std::string> mime_types = {
        {"stl", "model/sla"},
        {"obj", "model/obj"},
        {"3mf", "model/3mf"},
        {"ply", "model/ply"},
        {"step", "model/step"},
        {"stp", "model/step"},
        {"iges", "model/iges"},
        {"igs", "model/iges"}
    };

    auto it = mime_types.find(normalized_ext);
    if (it != mime_types.end()) {
        return it->second;
    }

    return "application/octet-stream";
}

bool FileFormatUtils::isBinaryFormat(const std::string& extension) {
    std::string normalized_ext = normalizeExtension(extension);

    static const std::vector<std::string> binary_formats = {
        "stl", "3mf", "ply"
    };

    return std::find(binary_formats.begin(), binary_formats.end(), normalized_ext) != binary_formats.end();
}

bool FileFormatUtils::isTextFormat(const std::string& extension) {
    std::string normalized_ext = normalizeExtension(extension);

    static const std::vector<std::string> text_formats = {
        "obj", "step", "stp", "iges", "igs"
    };

    return std::find(text_formats.begin(), text_formats.end(), normalized_ext) != text_formats.end();
}

std::vector<std::string> FileFormatUtils::getAlternativeExtensions(const std::string& extension) {
    std::string normalized_ext = normalizeExtension(extension);

    static const std::unordered_map<std::string, std::vector<std::string>> alternatives = {
        {"step", {"stp"}},
        {"stp", {"step"}},
        {"iges", {"igs"}},
        {"igs", {"iges"}}
    };

    auto it = alternatives.find(normalized_ext);
    if (it != alternatives.end()) {
        return it->second;
    }

    return {};
}

bool FileFormatUtils::areFormatsCompatible(const std::string& format1, const std::string& format2) {
    // Simple compatibility check - can be enhanced
    return format1 == format2 ||
           getAlternativeExtensions(format1) == std::vector<std::string>{format2};
}

std::unordered_map<std::string, std::any> FileFormatUtils::mergeMetadata(
    const std::unordered_map<std::string, std::any>& metadata1,
    const std::unordered_map<std::string, std::any>& metadata2) {

    std::unordered_map<std::string, std::any> merged = metadata1;

    for (const auto& [key, value] : metadata2) {
        merged[key] = value;
    }

    return merged;
}

// FormatValidator implementation
bool FormatValidator::validateFileSize(const std::string& filename, size_t max_size) {
    try {
        auto file_size = std::filesystem::file_size(filename);
        return file_size <= max_size;
    } catch (const std::exception&) {
        return false;
    }
}

bool FormatValidator::validateFileSignature(const std::string& filename, const std::vector<uint8_t>& expected_signature) {
    std::vector<uint8_t> actual_signature = getFileSignature(filename);
    if (actual_signature.size() < expected_signature.size()) {
        return false;
    }

    return std::equal(expected_signature.begin(), expected_signature.end(), actual_signature.begin());
}

bool FormatValidator::validateFileStructure(const std::string& filename, const std::string& format) {
    // This would be format-specific validation
    // For now, just check if file can be opened
    std::ifstream file(filename, std::ios::binary);
    return file.is_open();
}

bool FormatValidator::validateMemorySignature(const void* data, size_t size, const std::vector<uint8_t>& expected_signature) {
    if (!data || size < expected_signature.size()) {
        return false;
    }

    const uint8_t* byte_data = static_cast<const uint8_t*>(data);
    return std::equal(expected_signature.begin(), expected_signature.end(), byte_data);
}

std::vector<uint8_t> FormatValidator::getFileSignature(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return {};
    }

    std::vector<uint8_t> signature(16);
    file.read(reinterpret_cast<char*>(signature.data()), signature.size());
    signature.resize(file.gcount());

    return signature;
}

std::vector<uint8_t> FormatValidator::getMemorySignature(const void* data, size_t size, size_t signature_size) {
    std::vector<uint8_t> signature;

    if (data && size > 0) {
        size_t actual_size = std::min(size, signature_size);
        const uint8_t* byte_data = static_cast<const uint8_t*>(data);
        signature.assign(byte_data, byte_data + actual_size);
    }

    return signature;
}

// FormatConverter implementation
bool FormatConverter::canConvertDirectly(const std::string& from_format, const std::string& to_format) {
    // For now, assume direct conversion is possible between formats with the same basic structure
    // In a real implementation, this would be based on actual conversion capabilities
    return from_format != to_format;
}

bool FormatConverter::canConvertViaIntermediate(const std::string& from_format, const std::string& to_format, std::string& intermediate_format) {
    // Check if conversion is possible via a common intermediate format
    static const std::vector<std::string> intermediate_formats = {"obj", "ply"};

    for (const auto& intermediate : intermediate_formats) {
        if (canConvertDirectly(from_format, intermediate) && canConvertDirectly(intermediate, to_format)) {
            intermediate_format = intermediate;
            return true;
        }
    }

    return false;
}

std::vector<std::string> FormatConverter::findConversionPath(const std::string& from_format, const std::string& to_format) {
    std::vector<std::string> path;

    if (canConvertDirectly(from_format, to_format)) {
        path.push_back(to_format);
    } else {
        std::string intermediate_format;
        if (canConvertViaIntermediate(from_format, to_format, intermediate_format)) {
            path.push_back(intermediate_format);
            path.push_back(to_format);
        }
    }

    return path;
}

FileLoadResult FormatConverter::convertViaIntermediate(const std::string& input_file, const std::string& output_file, const std::string& output_format, const std::string& intermediate_format, const std::unordered_map<std::string, std::any>& options) {
    FileFormatManager& manager = FileFormatManager::getInstance();

    // Load input file
    auto input_result = manager.loadFile(input_file);
    if (!input_result.success) {
        return input_result;
    }

    // Create temporary intermediate file
    std::string temp_intermediate = sdk::FileHelper::getTempFilePath("convert_") + "." + intermediate_format;

    // Save to intermediate format
    auto intermediate_result = manager.saveFile(temp_intermediate, input_result.data);
    if (!intermediate_result.success) {
        // Clean up temp file
        std::filesystem::remove(temp_intermediate);
        FileLoadResult result;
        result.success = false;
        result.error_message = "Failed to save intermediate file: " + intermediate_result.error_message;
        return result;
    }

    // Load from intermediate format
    auto reload_result = manager.loadFile(temp_intermediate);

    // Clean up temp file
    std::filesystem::remove(temp_intermediate);

    if (!reload_result.success) {
        FileLoadResult result;
        result.success = false;
        result.error_message = "Failed to load intermediate file: " + reload_result.error_message;
        return result;
    }

    // Save to final format
    auto final_result = manager.saveFile(output_file, reload_result.data, options);

    FileLoadResult result;
    result.success = final_result.success;
    result.error_message = final_result.error_message;
    result.data = reload_result.data;

    return result;
}

} // namespace formats
} // namespace plugin
} // namespace turbo_snail