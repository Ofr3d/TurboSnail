/**
 * @file example_file_format_plugin.cpp
 * @brief Implementation of the example file format plugin
 */

#include "example_file_format_plugin.hpp"
#include <sstream>
#include <algorithm>
#include <cmath>

namespace turbo_snail {
namespace plugin {
namespace examples {

ExampleFileFormatPlugin::ExampleFileFormatPlugin()
    : FileFormatPlugin("Example File Format", "A simple custom file format plugin for TurboSnail") {

    // Register the TSF format
    formats::FileFormatInfo tsf_info;
    tsf_info.name = "TurboSnail Format";
    tsf_info.description = "A simple text-based 3D model format";
    tsf_info.extension = FILE_EXTENSION;
    tsf_info.mime_type = "model/tsf";
    tsf_info.can_load = true;
    tsf_info.can_save = true;
    tsf_info.supports_binary = false;
    tsf_info.supports_text = true;
    tsf_info.version_major = TSF_VERSION;
    tsf_info.version_minor = 0;

    // Add supported features
    tsf_info.features = {"vertices", "faces", "normals", "metadata"};

    // Add format parameters
    tsf_info.parameters["precision"] = "Number of decimal places for coordinates";
    tsf_info.parameters["include_normals"] = "Whether to include vertex normals";
    tsf_info.parameters["compression"] = "Whether to compress the output";

    registerFormat(tsf_info);

    // Add additional metadata
    setAuthor("TurboSnail Development Team");
    setVersion("1.0.0");
    addCapability("custom_format", "Support for custom TSF format");
    addDependency("TurboSnail Core");
}

bool ExampleFileFormatPlugin::onLoadFile(const std::string& filename, std::any& result, std::unordered_map<std::string, std::any>& metadata) {
    TURBOSNAIL_PROFILE_SCOPE("ExampleFileFormatPlugin::onLoadFile");

    std::ifstream file(filename);
    if (!file.is_open()) {
        logError("Cannot open file: " + filename);
        return false;
    }

    formats::ModelData model_data;
    if (!parseTSFFile(file, model_data)) {
        logError("Failed to parse TSF file: " + filename);
        return false;
    }

    // Add file metadata
    metadata["source_file"] = filename;
    metadata["file_size"] = static_cast<int64_t>(std::filesystem::file_size(filename));
    metadata["load_time"] = std::chrono::system_clock::now();
    metadata["format_version"] = TSF_VERSION;
    metadata["plugin_name"] = getName();

    result = model_data;
    logInfo("Successfully loaded TSF file: " + filename);
    return true;
}

bool ExampleFileFormatPlugin::onLoadFromMemory(const void* data, size_t size, const std::string& format, std::any& result, std::unordered_map<std::string, std::any>& metadata) {
    TURBOSNAIL_PROFILE_SCOPE("ExampleFileFormatPlugin::onLoadFromMemory");

    if (!data || size == 0) {
        logError("Invalid data for memory loading");
        return false;
    }

    // Convert data to string for parsing
    std::string content(reinterpret_cast<const char*>(data), size);
    std::istringstream stream(content);

    formats::ModelData model_data;
    if (!parseTSFFile(stream, model_data)) {
        logError("Failed to parse TSF data from memory");
        return false;
    }

    // Add memory metadata
    metadata["source_type"] = "memory";
    metadata["data_size"] = static_cast<int64_t>(size);
    metadata["load_time"] = std::chrono::system_clock::now();
    metadata["format_version"] = TSF_VERSION;
    metadata["plugin_name"] = getName();

    result = model_data;
    logInfo("Successfully loaded TSF data from memory (" + std::to_string(size) + " bytes)");
    return true;
}

bool ExampleFileFormatPlugin::onSaveFile(const std::string& filename, const std::any& data, std::unordered_map<std::string, std::any>& metadata) {
    TURBOSNAIL_PROFILE_SCOPE("ExampleFileFormatPlugin::onSaveFile");

    try {
        const formats::ModelData& model_data = std::any_cast<formats::ModelData>(data);
    } catch (const std::bad_any_cast&) {
        logError("Invalid data type for saving - expected ModelData");
        return false;
    }

    const formats::ModelData& model_data = std::any_cast<formats::ModelData>(data);

    std::ofstream file(filename);
    if (!file.is_open()) {
        logError("Cannot create file: " + filename);
        return false;
    }

    if (!writeTSFFile(file, model_data)) {
        logError("Failed to write TSF file: " + filename);
        return false;
    }

    // Add save metadata
    metadata["target_file"] = filename;
    metadata["save_time"] = std::chrono::system_clock::now();
    metadata["format_version"] = TSF_VERSION;
    metadata["plugin_name"] = getName();
    metadata["mesh_count"] = static_cast<int64_t>(model_data.meshes.size());

    logInfo("Successfully saved TSF file: " + filename);
    return true;
}

bool ExampleFileFormatPlugin::onSaveToMemory(std::vector<uint8_t>& data, const std::string& format, const std::any& input, std::unordered_map<std::string, std::any>& metadata) {
    TURBOSNAIL_PROFILE_SCOPE("ExampleFileFormatPlugin::onSaveToMemory");

    try {
        const formats::ModelData& model_data = std::any_cast<formats::ModelData>(input);
    } catch (const std::bad_any_cast&) {
        logError("Invalid data type for memory saving - expected ModelData");
        return false;
    }

    const formats::ModelData& model_data = std::any_cast<formats::ModelData>(input);

    std::ostringstream stream;
    if (!writeTSFFile(stream, model_data)) {
        logError("Failed to write TSF data to memory");
        return false;
    }

    std::string content = stream.str();
    data.assign(content.begin(), content.end());

    // Add save metadata
    metadata["target_type"] = "memory";
    metadata["save_time"] = std::chrono::system_clock::now();
    metadata["format_version"] = TSF_VERSION;
    metadata["plugin_name"] = getName();
    metadata["mesh_count"] = static_cast<int64_t>(model_data.meshes.size());
    metadata["data_size"] = static_cast<int64_t>(data.size());

    logInfo("Successfully saved TSF data to memory (" + std::to_string(data.size()) + " bytes)");
    return true;
}

bool ExampleFileFormatPlugin::onValidateFile(const std::string& filename, formats::FileValidationResult& result) {
    TURBOSNAIL_PROFILE_SCOPE("ExampleFileFormatPlugin::onValidateFile");

    std::ifstream file(filename);
    if (!file.is_open()) {
        result.is_valid = false;
        result.error_message = "Cannot open file for validation";
        return false;
    }

    // Check file size
    try {
        auto file_size = std::filesystem::file_size(filename);
        if (file_size == 0) {
            result.is_valid = false;
            result.error_message = "File is empty";
            return false;
        }
        if (file_size > 100 * 1024 * 1024) { // 100MB limit
            result.warnings.push_back("File is very large (" + std::to_string(file_size / 1024 / 1024) + " MB)");
        }
    } catch (const std::exception& e) {
        result.is_valid = false;
        result.error_message = "Cannot determine file size: " + std::string(e.what());
        return false;
    }

    // Validate file structure
    if (!validateTSFStructure(file)) {
        result.is_valid = false;
        result.error_message = "File does not match TSF format structure";
        return false;
    }

    // Additional validation can be added here
    result.is_valid = true;
    result.error_message = "";
    result.validation_time = std::chrono::steady_clock::now();

    logInfo("File validation passed: " + filename);
    return true;
}

bool ExampleFileFormatPlugin::onValidateData(const void* data, size_t size, const std::string& format, formats::FileValidationResult& result) {
    TURBOSNAIL_PROFILE_SCOPE("ExampleFileFormatPlugin::onValidateData");

    if (!data || size == 0) {
        result.is_valid = false;
        result.error_message = "Invalid data for validation";
        return false;
    }

    // Convert to string for validation
    std::string content(reinterpret_cast<const char*>(data), size);
    std::istringstream stream(content);

    // Validate structure
    if (!validateTSFStructure(stream)) {
        result.is_valid = false;
        result.error_message = "Data does not match TSF format structure";
        return false;
    }

    result.is_valid = true;
    result.error_message = "";
    result.validation_time = std::chrono::steady_clock::now();

    logInfo("Data validation passed for TSF format");
    return true;
}

bool ExampleFileFormatPlugin::parseTSFFile(std::istream& stream, formats::ModelData& model_data) {
    std::string line;
    int line_number = 0;
    formats::MeshData* current_mesh = nullptr;

    while (std::getline(stream, line)) {
        line_number++;
        line = sdk::StringHelper::trim(line);

        // Skip empty lines and comments
        if (line.empty() || line[0] == '#') {
            continue;
        }

        // Parse header
        if (line_number == 1) {
            if (line.find(TSF_MAGIC) == std::string::npos) {
                logError("Invalid TSF file header");
                return false;
            }
            continue;
        }

        // Parse version
        if (line_number == 2) {
            if (line.find("version") == std::string::npos) {
                logError("Missing version information");
                return false;
            }
            continue;
        }

        // Parse mesh section
        if (line == "mesh") {
            model_data.meshes.emplace_back();
            current_mesh = &model_data.meshes.back();
            continue;
        }

        // Parse vertices
        if (line.find("vertex ") == 0) {
            if (!current_mesh) {
                logError("Vertex found outside mesh section");
                return false;
            }
            if (!parseVertices(line, *current_mesh)) {
                logError("Failed to parse vertex at line " + std::to_string(line_number));
                return false;
            }
            continue;
        }

        // Parse faces
        if (line.find("face ") == 0) {
            if (!current_mesh) {
                logError("Face found outside mesh section");
                return false;
            }
            if (!parseFaces(line, *current_mesh)) {
                logError("Failed to parse face at line " + std::to_string(line_number));
                return false;
            }
            continue;
        }

        // Parse metadata
        if (line.find("meta ") == 0) {
            if (!parseMetadata(line, model_data)) {
                logError("Failed to parse metadata at line " + std::to_string(line_number));
                return false;
            }
            continue;
        }

        // Unknown line
        logWarning("Unknown line " + std::to_string(line_number) + ": " + line);
    }

    // Validate loaded data
    for (const auto& mesh : model_data.meshes) {
        if (!validateVertexCount(mesh.vertices)) {
            logError("Invalid vertex count in mesh");
            return false;
        }
        if (!validateFaceIndices(mesh.indices, mesh.vertices.size() / 3)) {
            logError("Invalid face indices in mesh");
            return false;
        }
    }

    return true;
}

bool ExampleFileFormatPlugin::writeTSFFile(std::ostream& stream, const formats::ModelData& model_data) {
    // Write header
    stream << TSF_MAGIC << "\n";
    stream << "version " << TSF_VERSION << "\n\n";

    // Write model metadata
    if (!model_data.name.empty()) {
        stream << "meta name " << model_data.name << "\n";
    }
    if (!model_data.author.empty()) {
        stream << "meta author " << model_data.author << "\n";
    }
    if (!model_data.description.empty()) {
        stream << "meta description " << model_data.description << "\n";
    }

    stream << "\n";

    // Write meshes
    for (size_t mesh_idx = 0; mesh_idx < model_data.meshes.size(); ++mesh_idx) {
        const auto& mesh = model_data.meshes[mesh_idx];
        stream << "mesh\n";

        // Write mesh name if available
        auto name_it = mesh.metadata.find("name");
        if (name_it != mesh.metadata.end()) {
            try {
                stream << "meta name " << std::any_cast<std::string>(name_it->second) << "\n";
            } catch (const std::bad_any_cast&) {
                // Ignore invalid metadata
            }
        }

        // Write vertices
        for (size_t i = 0; i < mesh.vertices.size(); i += 3) {
            stream << "vertex " << mesh.vertices[i] << " " << mesh.vertices[i + 1] << " " << mesh.vertices[i + 2] << "\n";
        }

        // Write faces
        for (size_t i = 0; i < mesh.indices.size(); i += 3) {
            stream << "face " << mesh.indices[i] << " " << mesh.indices[i + 1] << " " << mesh.indices[i + 2] << "\n";
        }

        stream << "\n";
    }

    return stream.good();
}

bool ExampleFileFormatPlugin::parseVertices(const std::string& line, formats::MeshData& mesh) {
    auto tokens = tokenizeLine(line);
    if (tokens.size() != 4) {
        return false;
    }

    float x, y, z;
    if (!parseFloat3(tokens, x, y, z)) {
        return false;
    }

    mesh.vertices.push_back(x);
    mesh.vertices.push_back(y);
    mesh.vertices.push_back(z);

    return true;
}

bool ExampleFileFormatPlugin::parseFaces(const std::string& line, formats::MeshData& mesh) {
    auto tokens = tokenizeLine(line);
    if (tokens.size() != 4) {
        return false;
    }

    uint32_t a, b, c;
    if (!parseInt3(tokens, a, b, c)) {
        return false;
    }

    mesh.indices.push_back(a);
    mesh.indices.push_back(b);
    mesh.indices.push_back(c);

    return true;
}

bool ExampleFileFormatPlugin::parseMetadata(const std::string& line, formats::ModelData& model_data) {
    auto tokens = tokenizeLine(line);
    if (tokens.size() < 3) {
        return false;
    }

    std::string key = tokens[1];
    std::string value;

    // Join remaining tokens for the value
    for (size_t i = 2; i < tokens.size(); ++i) {
        if (i > 2) value += " ";
        value += tokens[i];
    }

    // Store metadata based on key
    if (key == "name") {
        model_data.name = value;
    } else if (key == "author") {
        model_data.author = value;
    } else if (key == "description") {
        model_data.description = value;
    } else {
        // Store as generic metadata
        model_data.metadata[key] = value;
    }

    return true;
}

bool ExampleFileFormatPlugin::validateTSFStructure(std::istream& stream) {
    std::string line;
    int line_number = 0;
    bool has_mesh_section = false;

    while (std::getline(stream, line)) {
        line_number++;
        line = sdk::StringHelper::trim(line);

        if (line.empty() || line[0] == '#') {
            continue;
        }

        if (line_number == 1) {
            if (line.find(TSF_MAGIC) == std::string::npos) {
                return false;
            }
            continue;
        }

        if (line_number == 2) {
            if (line.find("version") == std::string::npos) {
                return false;
            }
            continue;
        }

        if (line == "mesh") {
            has_mesh_section = true;
        }
    }

    return has_mesh_section; // At least one mesh section should exist
}

bool ExampleFileFormatPlugin::validateVertexCount(const std::vector<float>& vertices) {
    return vertices.size() % 3 == 0 && !vertices.empty();
}

bool ExampleFileFormatPlugin::validateFaceIndices(const std::vector<uint32_t>& indices, size_t vertex_count) {
    if (indices.size() % 3 != 0 || indices.empty()) {
        return false;
    }

    // Check if indices are within bounds
    for (uint32_t index : indices) {
        if (index >= vertex_count) {
            return false;
        }
    }

    return true;
}

std::vector<std::string> ExampleFileFormatPlugin::tokenizeLine(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream stream(line);
    std::string token;

    while (stream >> token) {
        tokens.push_back(token);
    }

    return tokens;
}

bool ExampleFileFormatPlugin::parseFloat3(const std::vector<std::string>& tokens, float& x, float& y, float& z) {
    try {
        x = std::stof(tokens[1]);
        y = std::stof(tokens[2]);
        z = std::stof(tokens[3]);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool ExampleFileFormatPlugin::parseInt3(const std::vector<std::string>& tokens, uint32_t& a, uint32_t& b, uint32_t& c) {
    try {
        a = static_cast<uint32_t>(std::stoul(tokens[1]));
        b = static_cast<uint32_t>(std::stoul(tokens[2]));
        c = static_cast<uint32_t>(std::stoul(tokens[3]));
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

} // namespace examples
} // namespace plugin
} // namespace turbo_snail