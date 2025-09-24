#include "file_format_example.hpp"
#include <fstream>
#include <sstream>
#include <chrono>
#include <algorithm>
#include <cmath>

namespace TurboSnail {
namespace Plugin {

ExampleFileFormatPlugin::ExampleFileFormatPlugin()
    : initialized_(false), enabled_(true), performance_score_(1.0), status_("Not initialized"),
      auto_validate_(true), compression_level_(6), preserve_metadata_(true),
      files_loaded_(0), files_saved_(0), total_load_time_(0.0), total_save_time_(0.0) {

    // Initialize supported formats
    supported_extensions_ = {".tsm", ".turbosnail", ".custom3d"};
    supported_mime_types_ = {"application/x-turbosnail-mesh", "model/custom3d"};

    // Set default configuration
    config_["auto_validate"] = "true";
    config_["compression_level"] = "6";
    config_["preserve_metadata"] = "true";
    config_["max_file_size_mb"] = "100";
    config_["enable_logging"] = "true";
}

ExampleFileFormatPlugin::~ExampleFileFormatPlugin() {
    if (initialized_) {
        shutdown();
    }
}

// IPlugin interface implementation
bool ExampleFileFormatPlugin::initialize() {
    std::cout << "ExampleFileFormatPlugin: Initializing..." << std::endl;

    try {
        // Load configuration from settings
        if (config_.find("auto_validate") != config_.end()) {
            auto_validate_ = (config_["auto_validate"] == "true");
        }

        if (config_.find("compression_level") != config_.end()) {
            compression_level_ = std::stoi(config_["compression_level"]);
        }

        if (config_.find("preserve_metadata") != config_.end()) {
            preserve_metadata_ = (config_["preserve_metadata"] == "true");
        }

        initialized_ = true;
        status_ = "Initialized";
        std::cout << "ExampleFileFormatPlugin: Successfully initialized" << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        status_ = "Initialization failed: " + std::string(e.what());
        std::cerr << "ExampleFileFormatPlugin: Initialization failed: " << e.what() << std::endl;
        return false;
    }
}

void ExampleFileFormatPlugin::shutdown() {
    std::cout << "ExampleFileFormatPlugin: Shutting down..." << std::endl;

    // Save statistics
    std::cout << "ExampleFileFormatPlugin: Statistics - Files loaded: " << files_loaded_
              << ", Files saved: " << files_saved_ << std::endl;

    initialized_ = false;
    status_ = "Shutdown";
}

bool ExampleFileFormatPlugin::is_initialized() const {
    return initialized_;
}

PluginMetadata ExampleFileFormatPlugin::get_metadata() const {
    PluginMetadata metadata;
    metadata.name = "Example File Format Plugin";
    metadata.description = "A plugin that demonstrates custom 3D file format support for TurboSnail";
    metadata.author = "TurboSnail Development Team";
    metadata.version = "1.0.0";
    metadata.min_turbosnail_version = "1.0.0";
    metadata.website = "https://turbosnail.com";
    metadata.email = "plugins@turbosnail.com";
    metadata.categories = {"File Format", "3D Model"};
    metadata.tags = {"custom", "mesh", "3d", "format"};
    metadata.enabled = true;
    metadata.auto_load = true;
    metadata.installed_at = std::chrono::system_clock::now();
    metadata.last_updated = metadata.installed_at;

    return metadata;
}

PluginType ExampleFileFormatPlugin::get_type() const {
    return PluginType::FILE_FORMAT;
}

std::vector<PluginCapability> ExampleFileFormatPlugin::get_capabilities() const {
    return {
        PluginCapability::CAN_LOAD_MESHES,
        PluginCapability::CAN_SAVE_MESHES,
        PluginCapability::CAN_PROCESS_BATCH,
        PluginCapability::SUPPORTS_ASYNC
    };
}

bool ExampleFileFormatPlugin::configure(const std::map<std::string, std::string>& config) {
    std::cout << "ExampleFileFormatPlugin: Configuring with " << config.size() << " settings" << std::endl;

    try {
        for (const auto& [key, value] : config) {
            config_[key] = value;

            if (key == "auto_validate") {
                auto_validate_ = (value == "true");
            }
            else if (key == "compression_level") {
                compression_level_ = std::stoi(value);
            }
            else if (key == "preserve_metadata") {
                preserve_metadata_ = (value == "true");
            }
        }

        if (validate_configuration()) {
            status_ = "Configured";
            return true;
        }
        else {
            status_ = "Configuration validation failed";
            return false;
        }
    }
    catch (const std::exception& e) {
        status_ = "Configuration error: " + std::string(e.what());
        std::cerr << "ExampleFileFormatPlugin: Configuration error: " << e.what() << std::endl;
        return false;
    }
}

std::map<std::string, std::string> ExampleFileFormatPlugin::get_configuration() const {
    return config_;
}

bool ExampleFileFormatPlugin::validate_configuration() const {
    // Validate compression level
    if (compression_level_ < 0 || compression_level_ > 9) {
        std::cerr << "ExampleFileFormatPlugin: Invalid compression level: " << compression_level_ << std::endl;
        return false;
    }

    // Validate file size limit
    auto it = config_.find("max_file_size_mb");
    if (it != config_.end()) {
        size_t max_size = std::stoul(it->second);
        if (max_size > 1000) { // 1GB max
            std::cerr << "ExampleFileFormatPlugin: Max file size too large: " << max_size << "MB" << std::endl;
            return false;
        }
    }

    return true;
}

bool ExampleFileFormatPlugin::is_enabled() const {
    return enabled_;
}

void ExampleFileFormatPlugin::set_enabled(bool enabled) {
    enabled_ = enabled;
    status_ = enabled ? "Enabled" : "Disabled";
}

double ExampleFileFormatPlugin::get_performance_score() const {
    return performance_score_;
}

std::string ExampleFileFormatPlugin::get_status() const {
    return status_;
}

bool ExampleFileFormatPlugin::send_message(const std::string& message, std::string& response) {
    std::cout << "ExampleFileFormatPlugin: Received message: " << message << std::endl;

    try {
        if (message == "get_statistics") {
            std::ostringstream oss;
            oss << "{\"files_loaded\":" << files_loaded_
                << ",\"files_saved\":" << files_saved_
                << ",\"avg_load_time\":" << (files_loaded_ > 0 ? total_load_time_ / files_loaded_ : 0.0)
                << ",\"avg_save_time\":" << (files_saved_ > 0 ? total_save_time_ / files_saved_ : 0.0)
                << "}";
            response = oss.str();
            return true;
        }
        else if (message == "reset_statistics") {
            files_loaded_ = 0;
            files_saved_ = 0;
            total_load_time_ = 0.0;
            total_save_time_ = 0.0;
            response = "Statistics reset";
            return true;
        }
        else if (message == "get_supported_formats") {
            std::ostringstream oss;
            oss << "Supported formats: ";
            for (const auto& ext : supported_extensions_) {
                oss << ext << " ";
            }
            response = oss.str();
            return true;
        }
        else {
            response = "Unknown command: " + message;
            return false;
        }
    }
    catch (const std::exception& e) {
        response = "Error processing message: " + std::string(e.what());
        return false;
    }
}

bool ExampleFileFormatPlugin::register_callback(const std::string& event, std::function<void(const std::string&)> callback) {
    callbacks_[event] = callback;
    std::cout << "ExampleFileFormatPlugin: Registered callback for event: " << event << std::endl;
    return true;
}

// IFileFormatPlugin interface implementation
std::vector<std::string> ExampleFileFormatPlugin::get_supported_extensions() const {
    return supported_extensions_;
}

std::vector<std::string> ExampleFileFormatPlugin::get_supported_mime_types() const {
    return supported_mime_types_;
}

bool ExampleFileFormatPlugin::can_read(const std::string& extension) const {
    return std::find(supported_extensions_.begin(), supported_extensions_.end(), extension) != supported_extensions_.end();
}

bool ExampleFileFormatPlugin::can_write(const std::string& extension) const {
    return std::find(supported_extensions_.begin(), supported_extensions_.end(), extension) != supported_extensions_.end();
}

bool ExampleFileFormatPlugin::read_file(const std::string& filepath, std::vector<uint8_t>& data) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::cout << "ExampleFileFormatPlugin: Reading file: " << filepath << std::endl;

    try {
        std::ifstream file(filepath, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            status_ = "Failed to open file: " + filepath;
            std::cerr << "ExampleFileFormatPlugin: Failed to open file: " << filepath << std::endl;
            return false;
        }

        auto file_size = file.tellg();
        file.seekg(0, std::ios::beg);

        // Check file size limit
        auto max_size_it = config_.find("max_file_size_mb");
        if (max_size_it != config_.end()) {
            size_t max_size_bytes = std::stoul(max_size_it->second) * 1024 * 1024;
            if (file_size > max_size_bytes) {
                status_ = "File too large: " + std::to_string(file_size) + " bytes";
                std::cerr << "ExampleFileFormatPlugin: File too large: " << file_size << " bytes" << std::endl;
                return false;
            }
        }

        data.resize(file_size);
        if (!file.read(reinterpret_cast<char*>(data.data()), file_size)) {
            status_ = "Failed to read file data: " + filepath;
            std::cerr << "ExampleFileFormatPlugin: Failed to read file data: " << filepath << std::endl;
            return false;
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double>(end_time - start_time).count();

        files_loaded_++;
        total_load_time_ += duration;
        update_performance_metrics();
        log_operation("read_file", true, duration);

        std::cout << "ExampleFileFormatPlugin: Successfully read " << data.size() << " bytes from " << filepath << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        status_ = "Error reading file: " + std::string(e.what());
        std::cerr << "ExampleFileFormatPlugin: Error reading file: " << e.what() << std::endl;
        return false;
    }
}

bool ExampleFileFormatPlugin::parse_mesh(const std::vector<uint8_t>& data, std::vector<float>& vertices, std::vector<uint32_t>& indices) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::cout << "ExampleFileFormatPlugin: Parsing mesh from " << data.size() << " bytes" << std::endl;

    try {
        bool success = parse_custom_format(data, vertices, indices);

        if (success && auto_validate_) {
            success = validate_mesh_data(vertices, indices);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double>(end_time - start_time).count();

        log_operation("parse_mesh", success, duration);

        if (success) {
            std::cout << "ExampleFileFormatPlugin: Successfully parsed mesh with " << vertices.size() / 3
                      << " vertices and " << indices.size() / 3 << " triangles" << std::endl;
        } else {
            status_ = "Failed to parse mesh data";
            std::cerr << "ExampleFileFormatPlugin: Failed to parse mesh data" << std::endl;
        }

        return success;
    }
    catch (const std::exception& e) {
        status_ = "Error parsing mesh: " + std::string(e.what());
        std::cerr << "ExampleFileFormatPlugin: Error parsing mesh: " << e.what() << std::endl;
        return false;
    }
}

bool ExampleFileFormatPlugin::get_mesh_info(const std::string& filepath, size_t& triangle_count, double& volume) {
    std::cout << "ExampleFileFormatPlugin: Getting mesh info for: " << filepath << std::endl;

    try {
        std::vector<uint8_t> data;
        if (!read_file(filepath, data)) {
            return false;
        }

        std::vector<float> vertices;
        std::vector<uint32_t> indices;

        if (!parse_mesh(data, vertices, indices)) {
            return false;
        }

        triangle_count = indices.size() / 3;
        volume = calculate_mesh_volume(vertices, indices);

        std::cout << "ExampleFileFormatPlugin: Mesh info - Triangles: " << triangle_count
                  << ", Volume: " << volume << std::endl;

        return true;
    }
    catch (const std::exception& e) {
        status_ = "Error getting mesh info: " + std::string(e.what());
        std::cerr << "ExampleFileFormatPlugin: Error getting mesh info: " << e.what() << std::endl;
        return false;
    }
}

bool ExampleFileFormatPlugin::write_file(const std::string& filepath, const std::vector<uint8_t>& data) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::cout << "ExampleFileFormatPlugin: Writing file: " << filepath << " (" << data.size() << " bytes)" << std::endl;

    try {
        std::ofstream file(filepath, std::ios::binary);
        if (!file.is_open()) {
            status_ = "Failed to create file: " + filepath;
            std::cerr << "ExampleFileFormatPlugin: Failed to create file: " << filepath << std::endl;
            return false;
        }

        if (!file.write(reinterpret_cast<const char*>(data.data()), data.size())) {
            status_ = "Failed to write file data: " + filepath;
            std::cerr << "ExampleFileFormatPlugin: Failed to write file data: " << filepath << std::endl;
            return false;
        }

        file.close();

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double>(end_time - start_time).count();

        files_saved_++;
        total_save_time_ += duration;
        update_performance_metrics();
        log_operation("write_file", true, duration);

        std::cout << "ExampleFileFormatPlugin: Successfully wrote " << data.size() << " bytes to " << filepath << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        status_ = "Error writing file: " + std::string(e.what());
        std::cerr << "ExampleFileFormatPlugin: Error writing file: " << e.what() << std::endl;
        return false;
    }
}

bool ExampleFileFormatPlugin::export_mesh(const std::vector<float>& vertices, const std::vector<uint32_t>& indices,
                                         const std::string& extension, std::vector<uint8_t>& data) {
    auto start_time = std::chrono::high_resolution_clock::now();

    std::cout << "ExampleFileFormatPlugin: Exporting mesh to format: " << extension << std::endl;

    try {
        if (!can_write(extension)) {
            status_ = "Unsupported export format: " + extension;
            std::cerr << "ExampleFileFormatPlugin: Unsupported export format: " << extension << std::endl;
            return false;
        }

        if (auto_validate_ && !validate_mesh_data(vertices, indices)) {
            status_ = "Invalid mesh data for export";
            std::cerr << "ExampleFileFormatPlugin: Invalid mesh data for export" << std::endl;
            return false;
        }

        bool success = serialize_custom_format(vertices, indices, data);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration<double>(end_time - start_time).count();

        log_operation("export_mesh", success, duration);

        if (success) {
            std::cout << "ExampleFileFormatPlugin: Successfully exported mesh (" << data.size() << " bytes)" << std::endl;
        } else {
            status_ = "Failed to export mesh data";
            std::cerr << "ExampleFileFormatPlugin: Failed to export mesh data" << std::endl;
        }

        return success;
    }
    catch (const std::exception& e) {
        status_ = "Error exporting mesh: " + std::string(e.what());
        std::cerr << "ExampleFileFormatPlugin: Error exporting mesh: " << e.what() << std::endl;
        return false;
    }
}

bool ExampleFileFormatPlugin::supports_batch_operations() const {
    return true;
}

bool ExampleFileFormatPlugin::batch_convert(const std::vector<std::string>& input_files,
                                           const std::string& output_format, const std::string& output_dir) {
    std::cout << "ExampleFileFormatPlugin: Batch converting " << input_files.size() << " files to "
              << output_format << " in " << output_dir << std::endl;

    if (!can_write(output_format)) {
        status_ = "Unsupported output format for batch conversion: " + output_format;
        std::cerr << "ExampleFileFormatPlugin: Unsupported output format: " << output_format << std::endl;
        return false;
    }

    if (!std::filesystem::exists(output_dir)) {
        if (!std::filesystem::create_directories(output_dir)) {
            status_ = "Failed to create output directory: " + output_dir;
            std::cerr << "ExampleFileFormatPlugin: Failed to create output directory: " << output_dir << std::endl;
            return false;
        }
    }

    size_t success_count = 0;
    size_t total_files = input_files.size();

    for (const auto& input_file : input_files) {
        try {
            // Read input file
            std::vector<uint8_t> input_data;
            if (!read_file(input_file, input_data)) {
                std::cerr << "ExampleFileFormatPlugin: Failed to read input file: " << input_file << std::endl;
                continue;
            }

            // Parse mesh
            std::vector<float> vertices;
            std::vector<uint32_t> indices;
            if (!parse_mesh(input_data, vertices, indices)) {
                std::cerr << "ExampleFileFormatPlugin: Failed to parse mesh from: " << input_file << std::endl;
                continue;
            }

            // Generate output filename
            std::filesystem::path input_path(input_file);
            std::string output_filename = input_path.stem().string() + output_format;
            std::filesystem::path output_path = std::filesystem::path(output_dir) / output_filename;

            // Export mesh
            std::vector<uint8_t> output_data;
            if (export_mesh(vertices, indices, output_format, output_data)) {
                if (write_file(output_path.string(), output_data)) {
                    success_count++;
                } else {
                    std::cerr << "ExampleFileFormatPlugin: Failed to write output file: " << output_path << std::endl;
                }
            } else {
                std::cerr << "ExampleFileFormatPlugin: Failed to export mesh for: " << input_file << std::endl;
            }
        }
        catch (const std::exception& e) {
            std::cerr << "ExampleFileFormatPlugin: Error processing file " << input_file << ": " << e.what() << std::endl;
        }
    }

    std::cout << "ExampleFileFormatPlugin: Batch conversion completed: " << success_count << "/" << total_files
              << " files converted successfully" << std::endl;

    return success_count == total_files;
}

// Private helper functions
bool ExampleFileFormatPlugin::parse_custom_format(const std::vector<uint8_t>& data, std::vector<float>& vertices, std::vector<uint32_t>& indices) {
    if (data.size() < 12) { // Minimum header size
        return false;
    }

    // Simple custom format parsing (this is just an example)
    // In a real plugin, you would implement proper parsing for your format

    // Check header (simplified for this example)
    if (data[0] != 'T' || data[1] != 'S' || data[2] != 'M') {
        return false;
    }

    // Read vertex and index counts
    uint32_t vertex_count = *reinterpret_cast<const uint32_t*>(&data[4]);
    uint32_t index_count = *reinterpret_cast<const uint32_t*>(&data[8]);

    if (vertex_count == 0 || index_count == 0) {
        return false;
    }

    // Check data size
    size_t expected_size = 12 + vertex_count * 3 * sizeof(float) + index_count * sizeof(uint32_t);
    if (data.size() < expected_size) {
        return false;
    }

    // Extract vertices
    vertices.resize(vertex_count * 3);
    std::memcpy(vertices.data(), &data[12], vertex_count * 3 * sizeof(float));

    // Extract indices
    indices.resize(index_count);
    std::memcpy(indices.data(), &data[12 + vertex_count * 3 * sizeof(float)], index_count * sizeof(uint32_t));

    return true;
}

bool ExampleFileFormatPlugin::serialize_custom_format(const std::vector<float>& vertices, const std::vector<uint32_t>& indices,
                                                      std::vector<uint8_t>& data) {
    if (vertices.empty() || indices.empty()) {
        return false;
    }

    uint32_t vertex_count = vertices.size() / 3;
    uint32_t index_count = indices.size();

    // Calculate data size
    size_t data_size = 12 + vertex_count * 3 * sizeof(float) + index_count * sizeof(uint32_t);
    data.resize(data_size);

    // Write header
    data[0] = 'T';
    data[1] = 'S';
    data[2] = 'M';
    data[3] = 1; // Version

    // Write counts
    *reinterpret_cast<uint32_t*>(&data[4]) = vertex_count;
    *reinterpret_cast<uint32_t*>(&data[8]) = index_count;

    // Write vertices
    std::memcpy(&data[12], vertices.data(), vertex_count * 3 * sizeof(float));

    // Write indices
    std::memcpy(&data[12 + vertex_count * 3 * sizeof(float)], indices.data(), index_count * sizeof(uint32_t));

    return true;
}

bool ExampleFileFormatPlugin::validate_mesh_data(const std::vector<float>& vertices, const std::vector<uint32_t>& indices) {
    // Check basic mesh validity
    if (vertices.empty() || indices.empty()) {
        return false;
    }

    if (vertices.size() % 3 != 0) {
        return false;
    }

    if (indices.size() % 3 != 0) {
        return false;
    }

    // Check index bounds
    uint32_t vertex_count = vertices.size() / 3;
    for (uint32_t index : indices) {
        if (index >= vertex_count) {
            return false;
        }
    }

    // Check for NaN or infinite values
    for (float coord : vertices) {
        if (!std::isfinite(coord)) {
            return false;
        }
    }

    return true;
}

double ExampleFileFormatPlugin::calculate_mesh_volume(const std::vector<float>& vertices, const std::vector<uint32_t>& indices) {
    if (vertices.empty() || indices.empty()) {
        return 0.0;
    }

    // Simple volume calculation using signed tetrahedron method
    double volume = 0.0;

    for (size_t i = 0; i < indices.size(); i += 3) {
        uint32_t i0 = indices[i] * 3;
        uint32_t i1 = indices[i + 1] * 3;
        uint32_t i2 = indices[i + 2] * 3;

        // Get triangle vertices
        double x0 = vertices[i0], y0 = vertices[i0 + 1], z0 = vertices[i0 + 2];
        double x1 = vertices[i1], y1 = vertices[i1 + 1], z1 = vertices[i1 + 2];
        double x2 = vertices[i2], y2 = vertices[i2 + 1], z2 = vertices[i2 + 2];

        // Calculate signed volume of tetrahedron formed by triangle and origin
        double v = x0 * (y1 * z2 - y2 * z1) +
                   x1 * (y2 * z0 - y0 * z2) +
                   x2 * (y0 * z1 - y1 * z0);

        volume += v;
    }

    return std::abs(volume) / 6.0;
}

void ExampleFileFormatPlugin::update_performance_metrics() {
    // Calculate performance score based on operation times and success rates
    double avg_load_time = files_loaded_ > 0 ? total_load_time_ / files_loaded_ : 0.0;
    double avg_save_time = files_saved_ > 0 ? total_save_time_ / files_saved_ : 0.0;

    // Performance score (higher is better)
    double score = 1.0;

    // Penalty for slow operations
    if (avg_load_time > 1.0) score -= 0.2;
    if (avg_save_time > 1.0) score -= 0.2;

    // Bonus for many successful operations
    if (files_loaded_ + files_saved_ > 100) score += 0.1;
    if (files_loaded_ + files_saved_ > 1000) score += 0.1;

    performance_score_ = std::max(0.0, std::min(2.0, score));
}

void ExampleFileFormatPlugin::log_operation(const std::string& operation, bool success, double duration) {
    if (config_["enable_logging"] != "true") {
        return;
    }

    std::cout << "ExampleFileFormatPlugin: " << operation << " - "
              << (success ? "SUCCESS" : "FAILED") << " - "
              << duration << "s" << std::endl;

    // Call registered callbacks if any
    auto it = callbacks_.find(operation);
    if (it != callbacks_.end()) {
        try {
            it->second(success ? "success" : "failed");
        }
        catch (const std::exception& e) {
            std::cerr << "ExampleFileFormatPlugin: Error in callback: " << e.what() << std::endl;
        }
    }
}

// Factory functions
extern "C" {
    __declspec(dllexport) IPlugin* create_plugin() {
        return new ExampleFileFormatPlugin();
    }

    __declspec(dllexport) void destroy_plugin(IPlugin* plugin) {
        delete plugin;
    }
}

} // namespace Plugin
} // namespace TurboSnail