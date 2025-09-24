#pragma once

#include "../include/plugin_system.hpp"
#include <string>
#include <vector>
#include <map>

namespace TurboSnail {
namespace Plugin {

/**
 * @brief Example File Format Plugin - Supports a custom 3D format
 *
 * This plugin demonstrates how to implement a file format plugin
 * that can load and save custom 3D model formats.
 */
class ExampleFileFormatPlugin : public IFileFormatPlugin {
public:
    ExampleFileFormatPlugin();
    ~ExampleFileFormatPlugin() override;

    // IPlugin interface implementation
    bool initialize() override;
    void shutdown() override;
    bool is_initialized() const override;

    PluginMetadata get_metadata() const override;
    PluginType get_type() const override;
    std::vector<PluginCapability> get_capabilities() const override;

    bool configure(const std::map<std::string, std::string>& config) override;
    std::map<std::string, std::string> get_configuration() const override;
    bool validate_configuration() const override;

    bool is_enabled() const override;
    void set_enabled(bool enabled) override;
    double get_performance_score() const override;
    std::string get_status() const override;

    bool send_message(const std::string& message, std::string& response) override;
    bool register_callback(const std::string& event, std::function<void(const std::string&)> callback) override;

    // IFileFormatPlugin interface implementation
    std::vector<std::string> get_supported_extensions() const override;
    std::vector<std::string> get_supported_mime_types() const override;
    bool can_read(const std::string& extension) const override;
    bool can_write(const std::string& extension) const override;

    bool read_file(const std::string& filepath, std::vector<uint8_t>& data) override;
    bool parse_mesh(const std::vector<uint8_t>& data, std::vector<float>& vertices, std::vector<uint32_t>& indices) override;
    bool get_mesh_info(const std::string& filepath, size_t& triangle_count, double& volume) override;

    bool write_file(const std::string& filepath, const std::vector<uint8_t>& data) override;
    bool export_mesh(const std::vector<float>& vertices, const std::vector<uint32_t>& indices,
                    const std::string& extension, std::vector<uint8_t>& data) override;

    bool supports_batch_operations() const override;
    bool batch_convert(const std::vector<std::string>& input_files,
                      const std::string& output_format, const std::string& output_dir) override;

private:
    // Plugin state
    bool initialized_;
    bool enabled_;
    double performance_score_;
    std::string status_;

    // Configuration
    std::map<std::string, std::string> config_;
    bool auto_validate_;
    int compression_level_;
    bool preserve_metadata_;

    // Statistics
    size_t files_loaded_;
    size_t files_saved_;
    double total_load_time_;
    double total_save_time_;

    // Supported formats
    std::vector<std::string> supported_extensions_;
    std::vector<std::string> supported_mime_types_;

    // Event callbacks
    std::map<std::string, std::function<void(const std::string&)>> callbacks_;

    // Helper functions
    bool parse_custom_format(const std::vector<uint8_t>& data, std::vector<float>& vertices, std::vector<uint32_t>& indices);
    bool serialize_custom_format(const std::vector<float>& vertices, const std::vector<uint32_t>& indices,
                                std::vector<uint8_t>& data);

    bool validate_mesh_data(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    double calculate_mesh_volume(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    void update_performance_metrics();
    void log_operation(const std::string& operation, bool success, double duration);
};

// Factory function for plugin creation
extern "C" {
    __declspec(dllexport) IPlugin* create_plugin();
    __declspec(dllexport) void destroy_plugin(IPlugin* plugin);
}

} // namespace Plugin
} // namespace TurboSnail