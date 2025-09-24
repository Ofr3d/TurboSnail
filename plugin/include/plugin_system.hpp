#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <map>
#include <mutex>
#include <atomic>
#include <chrono>
#include <filesystem>

namespace TurboSnail {
namespace Plugin {

/**
 * @brief Plugin Version Information
 */
struct PluginVersion {
    int major = 1;
    int minor = 0;
    int patch = 0;
    std::string build = "";

    std::string to_string() const;
    bool is_compatible(const PluginVersion& required) const;
};

/**
 * @brief Plugin Metadata
 */
struct PluginMetadata {
    std::string name;
    std::string description;
    std::string author;
    std::string version;
    std::string min_turbosnail_version = "1.0.0";
    std::string website = "";
    std::string email = "";
    std::vector<std::string> categories;
    std::vector<std::string> tags;
    std::map<std::string, std::string> dependencies;
    std::map<std::string, std::string> configuration;
    bool enabled = true;
    bool auto_load = true;
    std::chrono::system_clock::time_point installed_at;
    std::chrono::system_clock::time_point last_updated;
};

/**
 * @brief Plugin Interface Types
 */
enum class PluginType {
    FILE_FORMAT,       // File format loaders/savers
    POST_PROCESSOR,    // G-code post-processors
    MACHINE_LEARNING,  // ML/AI algorithms
    CALIBRATION,       // Calibration tools
    OPTIMIZATION,      // Optimization algorithms
    VISUALIZATION,     // Custom visualization
    CONNECTIVITY,      // Printer connectivity
    UTILITY,           // Utility plugins
    UNKNOWN
};

/**
 * @brief Plugin Capability Flags
 */
enum class PluginCapability {
    CAN_LOAD_MESHES = 1 << 0,
    CAN_SAVE_MESHES = 1 << 1,
    CAN_LOAD_GCODE = 1 << 2,
    CAN_SAVE_GCODE = 1 << 3,
    CAN_MODIFY_GCODE = 1 << 4,
    CAN_OPTIMIZE_SLICING = 1 << 5,
    CAN_ANALYZE_QUALITY = 1 << 6,
    CAN_PREDICT_FAILURES = 1 << 7,
    CAN_CALIBRATE = 1 << 8,
    CAN_VISUALIZE = 1 << 9,
    CAN_CONNECT_PRINTERS = 1 << 10,
    CAN_PROCESS_BATCH = 1 << 11,
    SUPPORTS_ASYNC = 1 << 12,
    SUPPORTS_PARALLEL = 1 << 13,
    REQUIRES_GPU = 1 << 14,
    REQUIRES_NETWORK = 1 << 15
};

/**
 * @brief Base Plugin Interface
 */
class IPlugin {
public:
    virtual ~IPlugin() = default;

    // Plugin Lifecycle
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual bool is_initialized() const = 0;

    // Plugin Information
    virtual PluginMetadata get_metadata() const = 0;
    virtual PluginType get_type() const = 0;
    virtual std::vector<PluginCapability> get_capabilities() const = 0;

    // Plugin Configuration
    virtual bool configure(const std::map<std::string, std::string>& config) = 0;
    virtual std::map<std::string, std::string> get_configuration() const = 0;
    virtual bool validate_configuration() const = 0;

    // Plugin State
    virtual bool is_enabled() const = 0;
    virtual void set_enabled(bool enabled) = 0;
    virtual double get_performance_score() const = 0;
    virtual std::string get_status() const = 0;

    // Plugin Communication
    virtual bool send_message(const std::string& message, std::string& response) = 0;
    virtual bool register_callback(const std::string& event, std::function<void(const std::string&)> callback) = 0;
};

/**
 * @brief File Format Plugin Interface
 */
class IFileFormatPlugin : public IPlugin {
public:
    virtual ~IFileFormatPlugin() = default;

    // File format information
    virtual std::vector<std::string> get_supported_extensions() const = 0;
    virtual std::vector<std::string> get_supported_mime_types() const = 0;
    virtual bool can_read(const std::string& extension) const = 0;
    virtual bool can_write(const std::string& extension) const = 0;

    // File reading
    virtual bool read_file(const std::string& filepath, std::vector<uint8_t>& data) = 0;
    virtual bool parse_mesh(const std::vector<uint8_t>& data, std::vector<float>& vertices, std::vector<uint32_t>& indices) = 0;
    virtual bool get_mesh_info(const std::string& filepath, size_t& triangle_count, double& volume) = 0;

    // File writing
    virtual bool write_file(const std::string& filepath, const std::vector<uint8_t>& data) = 0;
    virtual bool export_mesh(const std::vector<float>& vertices, const std::vector<uint32_t>& indices,
                           const std::string& extension, std::vector<uint8_t>& data) = 0;

    // Batch operations
    virtual bool supports_batch_operations() const = 0;
    virtual bool batch_convert(const std::vector<std::string>& input_files,
                             const std::string& output_format, const std::string& output_dir) = 0;
};

/**
 * @brief Post-Processing Plugin Interface
 */
class IPostProcessorPlugin : public IPlugin {
public:
    virtual ~IPostProcessorPlugin() = default;

    // G-code processing
    virtual bool process_gcode(const std::string& input_gcode, std::string& output_gcode) = 0;
    virtual bool process_gcode_lines(const std::vector<std::string>& input_lines,
                                   std::vector<std::string>& output_lines) = 0;

    // Processing options
    virtual std::vector<std::string> get_processing_options() const = 0;
    virtual bool set_processing_option(const std::string& option, const std::string& value) = 0;

    // Analysis capabilities
    virtual bool can_analyze_gcode() const = 0;
    virtual bool analyze_gcode(const std::string& gcode, std::map<std::string, double>& metrics) = 0;

    // Optimization
    virtual bool can_optimize_gcode() const = 0;
    virtual bool optimize_gcode(const std::string& input_gcode, std::string& output_gcode,
                              const std::map<std::string, double>& optimization_params) = 0;
};

/**
 * @brief Machine Learning Plugin Interface
 */
class IMachineLearningPlugin : public IPlugin {
public:
    virtual ~IMachineLearningPlugin() = default;

    // Model management
    virtual bool load_model(const std::string& model_path) = 0;
    virtual bool unload_model() = 0;
    virtual bool is_model_loaded() const = 0;
    virtual std::string get_model_info() const = 0;

    // Prediction capabilities
    virtual bool can_predict_print_quality() const = 0;
    virtual bool predict_print_quality(const std::string& gcode, double& quality_score) = 0;

    virtual bool can_predict_print_time() const = 0;
    virtual bool predict_print_time(const std::string& gcode, double& predicted_time) = 0;

    virtual bool can_predict_failures() const = 0;
    virtual bool predict_failures(const std::string& gcode, std::vector<std::string>& warnings) = 0;

    // Training capabilities
    virtual bool can_train_models() const = 0;
    virtual bool train_model(const std::vector<std::string>& training_data,
                           const std::map<std::string, std::string>& training_params) = 0;

    // Optimization
    virtual bool can_optimize_parameters() const = 0;
    virtual bool optimize_parameters(const std::map<std::string, double>& current_params,
                                  std::map<std::string, double>& optimized_params) = 0;
};

/**
 * @brief Plugin Event Types
 */
enum class PluginEvent {
    PLUGIN_LOADED,
    PLUGIN_UNLOADED,
    PLUGIN_ENABLED,
    PLUGIN_DISABLED,
    PLUGIN_ERROR,
    FILE_LOADED,
    FILE_SAVED,
    SLICING_STARTED,
    SLICING_COMPLETED,
    PRINT_STARTED,
    PRINT_COMPLETED,
    PRINT_FAILED,
    CONFIGURATION_CHANGED
};

/**
 * @brief Plugin Manager - Central plugin system coordinator
 */
class PluginManager {
public:
    struct PluginInfo {
        std::string id;
        std::string filepath;
        PluginMetadata metadata;
        std::shared_ptr<IPlugin> instance;
        std::chrono::system_clock::time_point loaded_at;
        std::chrono::system_clock::time_point last_used;
        bool is_loaded = false;
        bool is_enabled = true;
        double performance_score = 0.0;
        std::string status = "Not loaded";
        std::vector<std::string> dependencies;
    };

    struct PluginLoadResult {
        bool success = false;
        std::string message;
        std::string plugin_id;
        std::vector<std::string> warnings;
    };

    PluginManager();
    ~PluginManager();

    // Plugin Lifecycle Management
    bool initialize(const std::string& plugin_directory);
    void shutdown();
    bool is_initialized() const;

    // Plugin Discovery and Loading
    PluginLoadResult load_plugin(const std::string& plugin_path);
    bool unload_plugin(const std::string& plugin_id);
    bool reload_plugin(const std::string& plugin_id);

    // Plugin Discovery
    std::vector<PluginInfo> discover_plugins(const std::string& search_directory);
    bool auto_discover_and_load();

    // Plugin Query and Management
    std::vector<PluginInfo> get_loaded_plugins() const;
    std::vector<PluginInfo> get_plugins_by_type(PluginType type) const;
    std::vector<PluginInfo> get_plugins_by_capability(PluginCapability capability) const;

    PluginInfo* get_plugin_info(const std::string& plugin_id);
    std::shared_ptr<IPlugin> get_plugin_instance(const std::string& plugin_id);

    // Plugin Configuration
    bool configure_plugin(const std::string& plugin_id, const std::map<std::string, std::string>& config);
    bool enable_plugin(const std::string& plugin_id);
    bool disable_plugin(const std::string& plugin_id);

    // Plugin Communication
    bool send_plugin_message(const std::string& plugin_id, const std::string& message, std::string& response);
    bool broadcast_message(const std::string& message, std::map<std::string, std::string>& responses);

    // Event System
    bool register_event_callback(PluginEvent event, std::function<void(const std::string&, const std::string&)> callback);
    bool unregister_event_callback(PluginEvent event);
    void trigger_event(PluginEvent event, const std::string& plugin_id, const std::string& data);

    // Plugin Validation and Security
    bool validate_plugin(const std::string& plugin_path);
    bool check_plugin_compatibility(const PluginMetadata& metadata);
    bool verify_plugin_signature(const std::string& plugin_path);

    // Performance Monitoring
    void update_plugin_performance(const std::string& plugin_id, double performance_score);
    std::map<std::string, double> get_plugin_performance_scores() const;

    // Dependency Management
    bool resolve_dependencies(const std::string& plugin_id);
    std::vector<std::string> get_plugin_dependencies(const std::string& plugin_id) const;
    bool check_dependency_conflicts(const std::string& plugin_id) const;

    // Plugin Marketplace Integration
    bool connect_to_marketplace(const std::string& marketplace_url);
    std::vector<PluginMetadata> get_available_plugins();
    bool install_plugin_from_marketplace(const std::string& plugin_id);
    bool update_plugin(const std::string& plugin_id);

    // Plugin Settings Persistence
    bool save_plugin_settings(const std::string& filepath);
    bool load_plugin_settings(const std::string& filepath);

    // Plugin UI Integration
    bool has_plugin_ui(const std::string& plugin_id) const;
    std::string get_plugin_ui_html(const std::string& plugin_id) const;

    // Utility Functions
    std::string generate_plugin_id(const PluginMetadata& metadata) const;
    PluginType string_to_plugin_type(const std::string& type) const;
    std::string plugin_type_to_string(PluginType type) const;

private:
    // Implementation details
    struct Impl;
    std::unique_ptr<Impl> pimpl_;

    // Core state
    std::atomic<bool> initialized_;
    std::string plugin_directory_;

    // Plugin storage
    std::map<std::string, PluginInfo> plugins_;
    mutable std::mutex plugins_mutex_;

    // Event callbacks
    std::map<PluginEvent, std::vector<std::function<void(const std::string&, const std::string&)>>> event_callbacks_;
    mutable std::mutex events_mutex_;

    // Marketplace connection
    std::string marketplace_url_;
    bool marketplace_connected_ = false;

    // Private helper functions
    bool load_plugin_library(const std::string& plugin_path, PluginInfo& info);
    bool unload_plugin_library(const std::string& plugin_id);
    void cleanup_plugin_resources(const std::string& plugin_id);

    bool validate_plugin_dependencies(const PluginMetadata& metadata);
    bool check_plugin_safety(const std::string& plugin_path);

    void log_plugin_activity(const std::string& plugin_id, const std::string& activity);
    void handle_plugin_error(const std::string& plugin_id, const std::string& error);

    // Security and sandboxing
    bool create_plugin_sandbox(const std::string& plugin_id);
    bool destroy_plugin_sandbox(const std::string& plugin_id);
    bool check_plugin_permissions(const std::string& plugin_id);
};

// Global plugin manager instance
extern std::unique_ptr<PluginManager> g_plugin_manager;

// Utility functions
std::string plugin_event_to_string(PluginEvent event);
PluginEvent string_to_plugin_event(const std::string& event_str);
std::vector<PluginCapability> parse_capabilities(const std::string& capabilities_str);
std::string capabilities_to_string(const std::vector<PluginCapability>& capabilities);

// Plugin SDK helper functions
bool create_plugin_manifest(const std::string& plugin_name, const std::string& output_path);
bool validate_plugin_manifest(const std::string& manifest_path);
std::map<std::string, std::string> get_default_plugin_config();

} // namespace Plugin
} // namespace TurboSnail