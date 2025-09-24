/**
 * @file example_file_format_plugin.hpp
 * @brief Example file format plugin implementation
 *
 * This is an example implementation of a file format plugin that
 * demonstrates how to create a custom file format handler.
 */

#ifndef EXAMPLE_FILE_FORMAT_PLUGIN_HPP
#define EXAMPLE_FILE_FORMAT_PLUGIN_HPP

#include "../formats/file_format_plugin.hpp"
#include <string>
#include <vector>
#include <fstream>
#include <sstream>

namespace turbo_snail {
namespace plugin {
namespace examples {

/**
 * @brief Example file format plugin for a simple custom format
 *
 * This plugin implements a simple text-based 3D model format called "TSF" (TurboSnail Format)
 * that stores vertices, faces, and basic metadata in a human-readable format.
 */
class ExampleFileFormatPlugin : public formats::FileFormatPlugin {
public:
    ExampleFileFormatPlugin();
    virtual ~ExampleFileFormatPlugin() = default;

protected:
    // FileFormatPlugin overrides
    bool onLoadFile(const std::string& filename, std::any& result, std::unordered_map<std::string, std::any>& metadata) override;
    bool onLoadFromMemory(const void* data, size_t size, const std::string& format, std::any& result, std::unordered_map<std::string, std::any>& metadata) override;
    bool onSaveFile(const std::string& filename, const std::any& data, std::unordered_map<std::string, std::any>& metadata) override;
    bool onSaveToMemory(std::vector<uint8_t>& data, const std::string& format, const std::any& input, std::unordered_map<std::string, std::any>& metadata) override;
    bool onValidateFile(const std::string& filename, formats::FileValidationResult& result) override;
    bool onValidateData(const void* data, size_t size, const std::string& format, formats::FileValidationResult& result) override;

private:
    // Format-specific parsing
    bool parseTSFFile(std::ifstream& file, formats::ModelData& model_data);
    bool writeTSFFile(std::ofstream& file, const formats::ModelData& model_data);
    bool parseVertices(const std::string& line, formats::MeshData& mesh);
    bool parseFaces(const std::string& line, formats::MeshData& mesh);
    bool parseMetadata(const std::string& line, formats::ModelData& model_data);

    // Validation helpers
    bool validateTSFStructure(std::ifstream& file);
    bool validateVertexCount(const std::vector<float>& vertices);
    bool validateFaceIndices(const std::vector<uint32_t>& indices, size_t vertex_count);

    // Utility functions
    std::vector<std::string> tokenizeLine(const std::string& line);
    bool parseFloat3(const std::vector<std::string>& tokens, float& x, float& y, float& z);
    bool parseInt3(const std::vector<std::string>& tokens, uint32_t& a, uint32_t& b, uint32_t& c);

    // Constants
    static constexpr const char* TSF_MAGIC = "TURBOSNAIL_FORMAT";
    static constexpr int TSF_VERSION = 1;
    static constexpr const char* FILE_EXTENSION = "tsf";
};

/**
 * @brief Factory for the example file format plugin
 */
class ExampleFileFormatPluginFactory : public formats::FileFormatPluginFactory<ExampleFileFormatPlugin> {
public:
    ExampleFileFormatPluginFactory() = default;
    virtual ~ExampleFileFormatPluginFactory() = default;
};

} // namespace examples
} // namespace plugin
} // namespace turbo_snail

// Plugin registration
#define TURBOSNAIL_REGISTER_EXAMPLE_PLUGIN() \
    TURBOSNAIL_PLUGIN_EXPORT turbo_snail::plugin::IPluginFactory* createPluginFactory() { \
        return new turbo_snail::plugin::examples::ExampleFileFormatPluginFactory(); \
    } \
    TURBOSNAIL_PLUGIN_EXPORT void destroyPluginFactory(turbo_snail::plugin::IPluginFactory* factory) { \
        delete factory; \
    } \
    TURBOSNAIL_PLUGIN_EXPORT const char* getPluginName() { \
        return "ExampleFileFormatPlugin"; \
    }

#endif // EXAMPLE_FILE_FORMAT_PLUGIN_HPP