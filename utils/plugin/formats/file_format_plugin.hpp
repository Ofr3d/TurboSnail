/**
 * @file file_format_plugin.hpp
 * @brief File format plugin system for TurboSnail
 *
 * This file implements the file format plugin system that allows
 * adding support for new 3D model file formats through plugins.
 */

#ifndef TURBOSNAIL_FILE_FORMAT_PLUGIN_HPP
#define TURBOSNAIL_FILE_FORMAT_PLUGIN_HPP

#include "../plugin_interface.hpp"
#include "../sdk/plugin_sdk.hpp"
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <any>
#include <filesystem>

namespace turbo_snail {
namespace plugin {
namespace formats {

/**
 * @brief File format metadata
 */
struct FileFormatInfo {
    std::string name;
    std::string description;
    std::string extension;
    std::string mime_type;
    bool can_load = false;
    bool can_save = false;
    bool supports_binary = false;
    bool supports_text = false;
    int version_major = 1;
    int version_minor = 0;
    std::vector<std::string> features;
    std::unordered_map<std::string, std::string> parameters;
};

/**
 * @brief File loading result
 */
struct FileLoadResult {
    bool success = false;
    std::any data;
    std::string error_message;
    std::unordered_map<std::string, std::any> metadata;
    std::chrono::steady_clock::time_point load_time;
    size_t file_size = 0;
    size_t memory_usage = 0;
};

/**
 * @brief File saving result
 */
struct FileSaveResult {
    bool success = false;
    std::string error_message;
    std::unordered_map<std::string, std::any> metadata;
    std::chrono::steady_clock::time_point save_time;
    size_t file_size = 0;
};

/**
 * @brief File validation result
 */
struct FileValidationResult {
    bool is_valid = false;
    std::string error_message;
    std::vector<std::string> warnings;
    std::unordered_map<std::string, std::any> metrics;
    std::chrono::steady_clock::time_point validation_time;
};

/**
 * @brief Base file format plugin class
 */
class FileFormatPlugin : public sdk::BasePlugin, public IFileFormatPlugin {
public:
    FileFormatPlugin(const std::string& name, const std::string& description);
    virtual ~FileFormatPlugin() = default;

    // IPlugin interface
    bool hasCapability(const std::string& capability) const override;
    std::vector<std::string> getCapabilities() const override;

    // IFileFormatPlugin interface
    bool canLoad(const std::string& extension) const override;
    bool canSave(const std::string& extension) const override;
    std::vector<std::string> getSupportedExtensions() const override;
    std::string getFileDescription(const std::string& extension) const override;

    bool loadFile(const std::string& filename, std::any& result) override;
    bool loadFromMemory(const void* data, size_t size, const std::string& format, std::any& result) override;

    bool saveFile(const std::string& filename, const std::any& data) override;
    bool saveToMemory(std::vector<uint8_t>& data, const std::string& format, const std::any& input) override;

    bool validateFile(const std::string& filename, std::string& error_message) override;
    bool validateData(const void* data, size_t size, const std::string& format, std::string& error_message) override;

    // Extended file format interface
    virtual FileFormatInfo getFormatInfo(const std::string& extension) const;
    virtual std::vector<FileFormatInfo> getSupportedFormats() const;
    virtual FileLoadResult loadFileEx(const std::string& filename, const std::unordered_map<std::string, std::any>& options = {});
    virtual FileSaveResult saveFileEx(const std::string& filename, const std::any& data, const std::unordered_map<std::string, std::any>& options = {});
    virtual FileValidationResult validateFileEx(const std::string& filename, const std::unordered_map<std::string, std::any>& options = {});

    // Format-specific features
    virtual bool supportsFeature(const std::string& extension, const std::string& feature) const;
    virtual std::vector<std::string> getFeatures(const std::string& extension) const;
    virtual std::unordered_map<std::string, std::any> getFormatParameters(const std::string& extension) const;

    // Batch operations
    virtual std::vector<FileLoadResult> loadMultipleFiles(const std::vector<std::string>& filenames);
    virtual std::vector<FileSaveResult> saveMultipleFiles(const std::vector<std::pair<std::string, std::any>>& file_data);

protected:
    // Override these methods in your plugin
    virtual bool onLoadFile(const std::string& filename, std::any& result, std::unordered_map<std::string, std::any>& metadata) = 0;
    virtual bool onLoadFromMemory(const void* data, size_t size, const std::string& format, std::any& result, std::unordered_map<std::string, std::any>& metadata) = 0;
    virtual bool onSaveFile(const std::string& filename, const std::any& data, std::unordered_map<std::string, std::any>& metadata) = 0;
    virtual bool onSaveToMemory(std::vector<uint8_t>& data, const std::string& format, const std::any& input, std::unordered_map<std::string, std::any>& metadata) = 0;
    virtual bool onValidateFile(const std::string& filename, FileValidationResult& result) = 0;
    virtual bool onValidateData(const void* data, size_t size, const std::string& format, FileValidationResult& result) = 0;

    // Format registration helpers
    void registerFormat(const FileFormatInfo& format_info);
    void unregisterFormat(const std::string& extension);
    bool isFormatRegistered(const std::string& extension) const;

    // Feature registration
    void addFeature(const std::string& extension, const std::string& feature);
    void addParameter(const std::string& extension, const std::string& name, const std::string& description, const std::any& default_value);

private:
    std::unordered_map<std::string, FileFormatInfo> m_registered_formats;
    std::unordered_map<std::string, std::vector<std::string>> m_format_features;
    std::unordered_map<std::string, std::unordered_map<std::string, std::any>> m_format_parameters;
};

/**
 * @brief File format manager
 */
class FileFormatManager {
public:
    static FileFormatManager& getInstance();

    // Plugin management
    bool registerPlugin(FileFormatPlugin* plugin);
    bool unregisterPlugin(const std::string& plugin_name);
    std::vector<std::string> getRegisteredPlugins() const;
    FileFormatPlugin* getPlugin(const std::string& plugin_name);
    FileFormatPlugin* getPluginForExtension(const std::string& extension);

    // Format discovery
    std::vector<FileFormatInfo> getAvailableFormats() const;
    std::vector<std::string> getSupportedExtensions() const;
    bool isExtensionSupported(const std::string& extension) const;
    FileFormatInfo getFormatInfo(const std::string& extension) const;

    // File operations
    FileLoadResult loadFile(const std::string& filename, const std::unordered_map<std::string, std::any>& options = {});
    FileSaveResult saveFile(const std::string& filename, const std::any& data, const std::unordered_map<std::string, std::any>& options = {});
    FileValidationResult validateFile(const std::string& filename, const std::unordered_map<std::string, std::any>& options = {});

    // Format conversion
    bool canConvert(const std::string& from_format, const std::string& to_format) const;
    FileLoadResult convertFormat(const std::string& input_file, const std::string& output_file, const std::string& output_format, const std::unordered_map<std::string, std::any>& options = {});

    // Batch operations
    std::vector<FileLoadResult> loadMultipleFiles(const std::vector<std::string>& filenames);
    std::vector<FileSaveResult> saveMultipleFiles(const std::vector<std::pair<std::string, std::any>>& file_data);

    // Plugin priority
    bool setPluginPriority(const std::string& plugin_name, int priority);
    int getPluginPriority(const std::string& plugin_name) const;
    std::vector<FileFormatPlugin*> getPluginsByPriority() const;

private:
    FileFormatManager() = default;
    ~FileFormatManager() = default;
    FileFormatManager(const FileFormatManager&) = delete;
    FileFormatManager& operator=(const FileFormatManager&) = delete;

    std::unordered_map<std::string, FileFormatPlugin*> m_plugins;
    std::unordered_map<std::string, int> m_plugin_priorities;
    mutable std::mutex m_mutex;
};

/**
 * @brief File format registry
 */
class FileFormatRegistry {
public:
    static FileFormatRegistry& getInstance();

    void registerFormat(const std::string& plugin_name, const FileFormatInfo& format_info);
    void unregisterFormat(const std::string& plugin_name, const std::string& extension);
    std::vector<FileFormatInfo> getFormatsByPlugin(const std::string& plugin_name) const;
    std::vector<FileFormatInfo> getAllFormats() const;
    FileFormatInfo getFormat(const std::string& extension) const;
    bool isFormatRegistered(const std::string& extension) const;

private:
    FileFormatRegistry() = default;
    ~FileFormatRegistry() = default;
    FileFormatRegistry(const FileFormatRegistry&) = delete;
    FileFormatRegistry& operator=(const FileFormatRegistry&) = delete;

    std::unordered_map<std::string, std::vector<FileFormatInfo>> m_plugin_formats;
    std::unordered_map<std::string, FileFormatInfo> m_extension_to_format;
    mutable std::mutex m_mutex;
};

/**
 * @brief File format utilities
 */
class FileFormatUtils {
public:
    static std::string normalizeExtension(const std::string& extension);
    static std::string guessFormatFromFilename(const std::string& filename);
    static std::string getMIMEType(const std::string& extension);
    static bool isBinaryFormat(const std::string& extension);
    static bool isTextFormat(const std::string& extension);
    static std::vector<std::string> getAlternativeExtensions(const std::string& extension);
    static bool areFormatsCompatible(const std::string& format1, const std::string& format2);
    static std::unordered_map<std::string, std::any> mergeMetadata(const std::unordered_map<std::string, std::any>& metadata1, const std::unordered_map<std::string, std::any>& metadata2);
};

/**
 * @brief File format validation helper
 */
class FormatValidator {
public:
    static bool validateFileSize(const std::string& filename, size_t max_size = 1024 * 1024 * 1024); // 1GB default
    static bool validateFileSignature(const std::string& filename, const std::vector<uint8_t>& expected_signature);
    static bool validateFileStructure(const std::string& filename, const std::string& format);
    static bool validateMemorySignature(const void* data, size_t size, const std::vector<uint8_t>& expected_signature);
    static std::vector<uint8_t> getFileSignature(const std::string& filename);
    static std::vector<uint8_t> getMemorySignature(const void* data, size_t size, size_t signature_size = 16);
};

/**
 * @brief File format conversion helper
 */
class FormatConverter {
public:
    static bool canConvertDirectly(const std::string& from_format, const std::string& to_format);
    static bool canConvertViaIntermediate(const std::string& from_format, const std::string& to_format, std::string& intermediate_format);
    static std::vector<std::string> findConversionPath(const std::string& from_format, const std::string& to_format);
    static FileLoadResult convertViaIntermediate(const std::string& input_file, const std::string& output_file, const std::string& output_format, const std::string& intermediate_format, const std::unordered_map<std::string, std::any>& options = {});
};

/**
 * @brief Common data structures for 3D models
 */
struct MeshData {
    std::vector<float> vertices;
    std::vector<float> normals;
    std::vector<float> tex_coords;
    std::vector<uint32_t> indices;
    std::vector<uint32_t> triangles;
    std::string name;
    std::unordered_map<std::string, std::any> metadata;
};

struct ModelData {
    std::vector<MeshData> meshes;
    std::unordered_map<std::string, std::any> metadata;
    std::string name;
    std::string author;
    std::string description;
    std::string license;
    std::string creation_date;
};

/**
 * @brief Factory for creating file format plugins
 */
template<typename PluginType>
class FileFormatPluginFactory : public sdk::PluginFactory<PluginType> {
public:
    FileFormatPluginFactory() = default;
    virtual ~FileFormatPluginFactory() = default;

    const PluginMetadata& getMetadata() const override {
        static PluginType dummy_plugin;
        return dummy_plugin.getMetadata();
    }
};

} // namespace formats
} // namespace plugin
} // namespace turbo_snail

// Convenience macros for file format plugins
#define TURBOSNAIL_FILE_FORMAT_PLUGIN(PluginName) \
    class PluginName : public turbo_snail::plugin::formats::FileFormatPlugin

#define TURBOSNAIL_FILE_FORMAT_PLUGIN_FACTORY(PluginName) \
    class PluginName##Factory : public turbo_snail::plugin::formats::FileFormatPluginFactory<PluginName> {}

#define TURBOSNAIL_REGISTER_FILE_FORMAT_PLUGIN(PluginName) \
    TURBOSNAIL_PLUGIN_EXPORT turbo_snail::plugin::IPluginFactory* createPluginFactory() { \
        return new PluginName##Factory(); \
    } \
    TURBOSNAIL_PLUGIN_EXPORT void destroyPluginFactory(turbo_snail::plugin::IPluginFactory* factory) { \
        delete factory; \
    } \
    TURBOSNAIL_PLUGIN_EXPORT const char* getPluginName() { \
        return #PluginName; \
    }

#endif // TURBOSNAIL_FILE_FORMAT_PLUGIN_HPP