#include "plugin_system.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <random>
#include <chrono>
#include <thread>
#include <condition_variable>

#ifdef _WIN32
#include <windows.h>
#include <delayimp.h>
#else
#include <dlfcn.h>
#endif

namespace TurboSnail {
namespace Plugin {

// Utility functions
std::string PluginVersion::to_string() const {
    return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch) +
           (build.empty() ? "" : "-" + build);
}

bool PluginVersion::is_compatible(const PluginVersion& required) const {
    return major == required.major &&
           minor >= required.minor &&
           (minor > required.minor || patch >= required.patch);
}

// Plugin Manager Implementation
struct PluginManager::Impl {
    std::atomic<bool> should_stop_{false};
    std::thread monitoring_thread_;
    std::condition_variable monitor_cv_;
    std::mutex monitor_mutex_;

    // Plugin monitoring
    std::chrono::seconds monitor_interval_{30};
    bool enable_monitoring_{true};

    // Performance tracking
    std::map<std::string, std::chrono::system_clock::time_point> plugin_usage_times_;
    std::map<std::string, size_t> plugin_usage_counts_;

    // Error handling
    std::map<std::string, std::vector<std::string>> plugin_errors_;
    std::map<std::string, int> plugin_error_counts_;
};

PluginManager::PluginManager() : pimpl_(std::make_unique<Impl>()), initialized_(false) {
    std::cout << "PluginManager: Initializing plugin system" << std::endl;
}

PluginManager::~PluginManager() {
    shutdown();
}

bool PluginManager::initialize(const std::string& plugin_directory) {
    std::cout << "PluginManager: Initializing with directory: " << plugin_directory << std::endl;

    if (initialized_) {
        std::cout << "PluginManager: Already initialized" << std::endl;
        return true;
    }

    try {
        plugin_directory_ = plugin_directory;

        // Create plugin directory if it doesn't exist
        if (!std::filesystem::exists(plugin_directory)) {
            std::filesystem::create_directories(plugin_directory);
            std::cout << "PluginManager: Created plugin directory: " << plugin_directory << std::endl;
        }

        // Start monitoring thread
        if (pimpl_->enable_monitoring_) {
            pimpl_->monitoring_thread_ = std::thread([this]() {
                monitoring_loop();
            });
        }

        initialized_ = true;
        std::cout << "PluginManager: Successfully initialized" << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "PluginManager: Initialization failed: " << e.what() << std::endl;
        return false;
    }
}

void PluginManager::shutdown() {
    if (!initialized_) {
        return;
    }

    std::cout << "PluginManager: Shutting down plugin system" << std::endl;

    // Stop monitoring thread
    pimpl_->should_stop_ = true;
    pimpl_->monitor_cv_.notify_all();

    if (pimpl_->monitoring_thread_.joinable()) {
        pimpl_->monitoring_thread_.join();
    }

    // Unload all plugins
    std::lock_guard<std::mutex> lock(plugins_mutex_);
    for (auto& [plugin_id, plugin_info] : plugins_) {
        if (plugin_info.is_loaded) {
            try {
                plugin_info.instance->shutdown();
                plugin_info.is_loaded = false;
                plugin_info.status = "Unloaded";
            }
            catch (const std::exception& e) {
                std::cerr << "PluginManager: Error unloading plugin " << plugin_id << ": " << e.what() << std::endl;
            }
        }
    }

    plugins_.clear();
    initialized_ = false;
    std::cout << "PluginManager: Shutdown complete" << std::endl;
}

bool PluginManager::is_initialized() const {
    return initialized_;
}

PluginManager::PluginLoadResult PluginManager::load_plugin(const std::string& plugin_path) {
    PluginLoadResult result;

    if (!initialized_) {
        result.success = false;
        result.message = "Plugin manager not initialized";
        return result;
    }

    std::cout << "PluginManager: Loading plugin from: " << plugin_path << std::endl;

    try {
        // Validate plugin file
        if (!validate_plugin(plugin_path)) {
            result.success = false;
            result.message = "Plugin validation failed";
            return result;
        }

        // Load plugin library and get metadata
        PluginInfo plugin_info;
        if (!load_plugin_library(plugin_path, plugin_info)) {
            result.success = false;
            result.message = "Failed to load plugin library";
            return result;
        }

        // Check compatibility
        if (!check_plugin_compatibility(plugin_info.metadata)) {
            result.success = false;
            result.message = "Plugin compatibility check failed";
            return result;
        }

        // Check dependencies
        if (!validate_plugin_dependencies(plugin_info.metadata)) {
            result.success = false;
            result.message = "Plugin dependencies not satisfied";
            return result;
        }

        // Initialize plugin
        if (!plugin_info.instance->initialize()) {
            result.success = false;
            result.message = "Plugin initialization failed";
            return result;
        }

        // Add to plugins list
        {
            std::lock_guard<std::mutex> lock(plugins_mutex_);
            plugins_[plugin_info.id] = plugin_info;
        }

        // Trigger event
        trigger_event(PluginEvent::PLUGIN_LOADED, plugin_info.id, "Plugin loaded successfully");

        result.success = true;
        result.message = "Plugin loaded successfully";
        result.plugin_id = plugin_info.id;

        std::cout << "PluginManager: Successfully loaded plugin: " << plugin_info.id << std::endl;
        return result;
    }
    catch (const std::exception& e) {
        result.success = false;
        result.message = "Exception loading plugin: " + std::string(e.what());
        std::cerr << "PluginManager: Exception loading plugin: " << e.what() << std::endl;
        return result;
    }
}

bool PluginManager::unload_plugin(const std::string& plugin_id) {
    if (!initialized_) {
        return false;
    }

    std::cout << "PluginManager: Unloading plugin: " << plugin_id << std::endl;

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it == plugins_.end()) {
        std::cerr << "PluginManager: Plugin not found: " << plugin_id << std::endl;
        return false;
    }

    try {
        PluginInfo& plugin_info = it->second;

        // Shutdown plugin
        if (plugin_info.is_loaded) {
            plugin_info.instance->shutdown();
            plugin_info.is_loaded = false;
            plugin_info.status = "Unloaded";
        }

        // Unload library
        unload_plugin_library(plugin_id);

        // Remove from plugins list
        plugins_.erase(it);

        // Trigger event
        trigger_event(PluginEvent::PLUGIN_UNLOADED, plugin_id, "Plugin unloaded");

        std::cout << "PluginManager: Successfully unloaded plugin: " << plugin_id << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "PluginManager: Error unloading plugin " << plugin_id << ": " << e.what() << std::endl;
        return false;
    }
}

bool PluginManager::reload_plugin(const std::string& plugin_id) {
    if (!initialized_) {
        return false;
    }

    std::cout << "PluginManager: Reloading plugin: " << plugin_id << std::endl;

    // Get plugin path before unloading
    std::string plugin_path;
    {
        std::lock_guard<std::mutex> lock(plugins_mutex_);
        auto it = plugins_.find(plugin_id);
        if (it == plugins_.end()) {
            return false;
        }
        plugin_path = it->second.filepath;
    }

    // Unload plugin
    if (!unload_plugin(plugin_id)) {
        return false;
    }

    // Load plugin again
    PluginLoadResult result = load_plugin(plugin_path);
    return result.success;
}

std::vector<PluginManager::PluginInfo> PluginManager::discover_plugins(const std::string& search_directory) {
    std::vector<PluginInfo> discovered_plugins;

    if (!std::filesystem::exists(search_directory)) {
        std::cerr << "PluginManager: Search directory does not exist: " << search_directory << std::endl;
        return discovered_plugins;
    }

    std::cout << "PluginManager: Discovering plugins in: " << search_directory << std::endl;

    try {
        for (const auto& entry : std::filesystem::directory_iterator(search_directory)) {
            if (entry.is_regular_file()) {
                std::string extension = entry.path().extension().string();

#ifdef _WIN32
                if (extension == ".dll") {
#else
                if (extension == ".so" || extension == ".dylib") {
#endif
                    std::string plugin_path = entry.path().string();

                    // Validate plugin before adding
                    if (validate_plugin(plugin_path)) {
                        PluginInfo info;
                        info.filepath = plugin_path;
                        info.is_loaded = false;
                        info.status = "Discovered";

                        // Try to get metadata without loading
                        // For now, just use filename as name
                        info.metadata.name = entry.path().stem().string();
                        info.metadata.description = "Discovered plugin";

                        discovered_plugins.push_back(info);
                        std::cout << "PluginManager: Discovered plugin: " << info.metadata.name << std::endl;
                    }
                }
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "PluginManager: Error discovering plugins: " << e.what() << std::endl;
    }

    return discovered_plugins;
}

bool PluginManager::auto_discover_and_load() {
    if (!initialized_) {
        return false;
    }

    std::cout << "PluginManager: Auto-discovering and loading plugins" << std::endl;

    std::vector<PluginInfo> discovered = discover_plugins(plugin_directory_);
    bool success = true;

    for (const auto& plugin_info : discovered) {
        if (plugin_info.metadata.auto_load) {
            PluginLoadResult result = load_plugin(plugin_info.filepath);
            if (!result.success) {
                success = false;
                std::cerr << "PluginManager: Failed to auto-load plugin: " << plugin_info.filepath << std::endl;
            }
        }
    }

    return success;
}

std::vector<PluginManager::PluginInfo> PluginManager::get_loaded_plugins() const {
    std::vector<PluginInfo> loaded_plugins;

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    for (const auto& [plugin_id, plugin_info] : plugins_) {
        if (plugin_info.is_loaded) {
            loaded_plugins.push_back(plugin_info);
        }
    }

    return loaded_plugins;
}

std::vector<PluginManager::PluginInfo> PluginManager::get_plugins_by_type(PluginType type) const {
    std::vector<PluginInfo> typed_plugins;

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    for (const auto& [plugin_id, plugin_info] : plugins_) {
        if (plugin_info.is_loaded && plugin_info.instance->get_type() == type) {
            typed_plugins.push_back(plugin_info);
        }
    }

    return typed_plugins;
}

std::vector<PluginManager::PluginInfo> PluginManager::get_plugins_by_capability(PluginCapability capability) const {
    std::vector<PluginInfo> capable_plugins;

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    for (const auto& [plugin_id, plugin_info] : plugins_) {
        if (plugin_info.is_loaded) {
            auto caps = plugin_info.instance->get_capabilities();
            if (std::find(caps.begin(), caps.end(), capability) != caps.end()) {
                capable_plugins.push_back(plugin_info);
            }
        }
    }

    return capable_plugins;
}

PluginManager::PluginInfo* PluginManager::get_plugin_info(const std::string& plugin_id) {
    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    return it != plugins_.end() ? &it->second : nullptr;
}

std::shared_ptr<IPlugin> PluginManager::get_plugin_instance(const std::string& plugin_id) {
    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    return it != plugins_.end() ? it->second.instance : nullptr;
}

bool PluginManager::configure_plugin(const std::string& plugin_id, const std::map<std::string, std::string>& config) {
    if (!initialized_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it == plugins_.end() || !it->second.is_loaded) {
        return false;
    }

    try {
        return it->second.instance->configure(config);
    }
    catch (const std::exception& e) {
        std::cerr << "PluginManager: Error configuring plugin " << plugin_id << ": " << e.what() << std::endl;
        return false;
    }
}

bool PluginManager::enable_plugin(const std::string& plugin_id) {
    if (!initialized_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it == plugins_.end() || !it->second.is_loaded) {
        return false;
    }

    try {
        it->second.instance->set_enabled(true);
        it->second.is_enabled = true;
        trigger_event(PluginEvent::PLUGIN_ENABLED, plugin_id, "Plugin enabled");
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "PluginManager: Error enabling plugin " << plugin_id << ": " << e.what() << std::endl;
        return false;
    }
}

bool PluginManager::disable_plugin(const std::string& plugin_id) {
    if (!initialized_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it == plugins_.end() || !it->second.is_loaded) {
        return false;
    }

    try {
        it->second.instance->set_enabled(false);
        it->second.is_enabled = false;
        trigger_event(PluginEvent::PLUGIN_DISABLED, plugin_id, "Plugin disabled");
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "PluginManager: Error disabling plugin " << plugin_id << ": " << e.what() << std::endl;
        return false;
    }
}

bool PluginManager::send_plugin_message(const std::string& plugin_id, const std::string& message, std::string& response) {
    if (!initialized_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it == plugins_.end() || !it->second.is_loaded || !it->second.is_enabled) {
        return false;
    }

    try {
        return it->second.instance->send_message(message, response);
    }
    catch (const std::exception& e) {
        std::cerr << "PluginManager: Error sending message to plugin " << plugin_id << ": " << e.what() << std::endl;
        return false;
    }
}

bool PluginManager::broadcast_message(const std::string& message, std::map<std::string, std::string>& responses) {
    if (!initialized_) {
        return false;
    }

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    bool success = true;

    for (auto& [plugin_id, plugin_info] : plugins_) {
        if (plugin_info.is_loaded && plugin_info.is_enabled) {
            try {
                std::string response;
                if (plugin_info.instance->send_message(message, response)) {
                    responses[plugin_id] = response;
                } else {
                    success = false;
                }
            }
            catch (const std::exception& e) {
                std::cerr << "PluginManager: Error broadcasting to plugin " << plugin_id << ": " << e.what() << std::endl;
                success = false;
            }
        }
    }

    return success;
}

bool PluginManager::register_event_callback(PluginEvent event, std::function<void(const std::string&, const std::string&)> callback) {
    std::lock_guard<std::mutex> lock(events_mutex_);
    event_callbacks_[event].push_back(callback);
    return true;
}

bool PluginManager::unregister_event_callback(PluginEvent event) {
    std::lock_guard<std::mutex> lock(events_mutex_);
    event_callbacks_[event].clear();
    return true;
}

void PluginManager::trigger_event(PluginEvent event, const std::string& plugin_id, const std::string& data) {
    std::lock_guard<std::mutex> lock(events_mutex_);
    auto it = event_callbacks_.find(event);
    if (it != event_callbacks_.end()) {
        for (auto& callback : it->second) {
            try {
                callback(plugin_id, data);
            }
            catch (const std::exception& e) {
                std::cerr << "PluginManager: Error in event callback: " << e.what() << std::endl;
            }
        }
    }
}

bool PluginManager::validate_plugin(const std::string& plugin_path) {
    if (!std::filesystem::exists(plugin_path)) {
        std::cerr << "PluginManager: Plugin file does not exist: " << plugin_path << std::endl;
        return false;
    }

    // Check file extension
    std::string extension = std::filesystem::path(plugin_path).extension().string();
#ifdef _WIN32
    if (extension != ".dll") {
#else
    if (extension != ".so" && extension != ".dylib") {
#endif
        std::cerr << "PluginManager: Invalid plugin file extension: " << extension << std::endl;
        return false;
    }

    // Check file size (basic security check)
    auto file_size = std::filesystem::file_size(plugin_path);
    if (file_size == 0 || file_size > 100 * 1024 * 1024) { // 100MB max
        std::cerr << "PluginManager: Invalid plugin file size: " << file_size << " bytes" << std::endl;
        return false;
    }

    return true;
}

bool PluginManager::check_plugin_compatibility(const PluginMetadata& metadata) {
    // Check minimum TurboSnail version requirement
    // For now, just check if version is provided
    if (metadata.min_turbosnail_version.empty()) {
        std::cerr << "PluginManager: Plugin missing minimum TurboSnail version requirement" << std::endl;
        return false;
    }

    // TODO: Implement actual version compatibility checking
    std::cout << "PluginManager: Plugin compatibility check passed for version: " << metadata.min_turbosnail_version << std::endl;
    return true;
}

bool PluginManager::verify_plugin_signature(const std::string& plugin_path) {
    // TODO: Implement plugin signature verification
    // For now, just return true
    std::cout << "PluginManager: Signature verification not yet implemented for: " << plugin_path << std::endl;
    return true;
}

void PluginManager::update_plugin_performance(const std::string& plugin_id, double performance_score) {
    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it != plugins_.end()) {
        it->second.performance_score = performance_score;
        it->second.last_used = std::chrono::system_clock::now();
    }
}

std::map<std::string, double> PluginManager::get_plugin_performance_scores() const {
    std::map<std::string, double> scores;

    std::lock_guard<std::mutex> lock(plugins_mutex_);
    for (const auto& [plugin_id, plugin_info] : plugins_) {
        scores[plugin_id] = plugin_info.performance_score;
    }

    return scores;
}

bool PluginManager::resolve_dependencies(const std::string& plugin_id) {
    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it == plugins_.end()) {
        return false;
    }

    // TODO: Implement dependency resolution
    std::cout << "PluginManager: Dependency resolution not yet implemented for: " << plugin_id << std::endl;
    return true;
}

std::vector<std::string> PluginManager::get_plugin_dependencies(const std::string& plugin_id) const {
    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it != plugins_.end()) {
        std::vector<std::string> dependencies;
        for (const auto& [dep_name, dep_version] : it->second.metadata.dependencies) {
            dependencies.push_back(dep_name + ":" + dep_version);
        }
        return dependencies;
    }
    return {};
}

bool PluginManager::check_dependency_conflicts(const std::string& plugin_id) const {
    // TODO: Implement dependency conflict checking
    std::cout << "PluginManager: Dependency conflict checking not yet implemented for: " << plugin_id << std::endl;
    return true;
}

bool PluginManager::connect_to_marketplace(const std::string& marketplace_url) {
    marketplace_url_ = marketplace_url;
    marketplace_connected_ = true;
    std::cout << "PluginManager: Connected to marketplace: " << marketplace_url << std::endl;
    return true;
}

std::vector<PluginMetadata> PluginManager::get_available_plugins() {
    std::vector<PluginMetadata> available_plugins;

    if (!marketplace_connected_) {
        std::cerr << "PluginManager: Not connected to marketplace" << std::endl;
        return available_plugins;
    }

    // TODO: Implement marketplace API integration
    std::cout << "PluginManager: Marketplace integration not yet implemented" << std::endl;
    return available_plugins;
}

bool PluginManager::install_plugin_from_marketplace(const std::string& plugin_id) {
    if (!marketplace_connected_) {
        std::cerr << "PluginManager: Not connected to marketplace" << std::endl;
        return false;
    }

    // TODO: Implement plugin installation from marketplace
    std::cout << "PluginManager: Marketplace plugin installation not yet implemented for: " << plugin_id << std::endl;
    return false;
}

bool PluginManager::update_plugin(const std::string& plugin_id) {
    // TODO: Implement plugin update functionality
    std::cout << "PluginManager: Plugin update not yet implemented for: " << plugin_id << std::endl;
    return false;
}

bool PluginManager::save_plugin_settings(const std::string& filepath) {
    // TODO: Implement settings persistence
    std::cout << "PluginManager: Settings persistence not yet implemented to: " << filepath << std::endl;
    return false;
}

bool PluginManager::load_plugin_settings(const std::string& filepath) {
    // TODO: Implement settings loading
    std::cout << "PluginManager: Settings loading not yet implemented from: " << filepath << std::endl;
    return false;
}

bool PluginManager::has_plugin_ui(const std::string& plugin_id) const {
    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it != plugins_.end()) {
        // TODO: Check if plugin has UI components
        return false;
    }
    return false;
}

std::string PluginManager::get_plugin_ui_html(const std::string& plugin_id) const {
    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it != plugins_.end()) {
        // TODO: Return plugin UI HTML
        return "<!-- Plugin UI not yet implemented -->";
    }
    return "";
}

std::string PluginManager::generate_plugin_id(const PluginMetadata& metadata) const {
    // Generate a unique ID based on plugin name and version
    std::string base_id = metadata.name + "_" + metadata.version;

    // Replace spaces and special characters with underscores
    std::replace_if(base_id.begin(), base_id.end(), [](char c) {
        return !std::isalnum(c);
    }, '_');

    // Remove consecutive underscores
    auto new_end = std::unique(base_id.begin(), base_id.end(),
        [](char a, char b) { return a == '_' && b == '_'; });
    base_id.erase(new_end, base_id.end());

    // Remove leading/trailing underscores
    while (!base_id.empty() && base_id.front() == '_') base_id.erase(0, 1);
    while (!base_id.empty() && base_id.back() == '_') base_id.pop_back();

    return base_id;
}

PluginType PluginManager::string_to_plugin_type(const std::string& type) const {
    if (type == "file_format") return PluginType::FILE_FORMAT;
    if (type == "post_processor") return PluginType::POST_PROCESSOR;
    if (type == "machine_learning") return PluginType::MACHINE_LEARNING;
    if (type == "calibration") return PluginType::CALIBRATION;
    if (type == "optimization") return PluginType::OPTIMIZATION;
    if (type == "visualization") return PluginType::VISUALIZATION;
    if (type == "connectivity") return PluginType::CONNECTIVITY;
    if (type == "utility") return PluginType::UTILITY;
    return PluginType::UNKNOWN;
}

std::string PluginManager::plugin_type_to_string(PluginType type) const {
    switch (type) {
        case PluginType::FILE_FORMAT: return "file_format";
        case PluginType::POST_PROCESSOR: return "post_processor";
        case PluginType::MACHINE_LEARNING: return "machine_learning";
        case PluginType::CALIBRATION: return "calibration";
        case PluginType::OPTIMIZATION: return "optimization";
        case PluginType::VISUALIZATION: return "visualization";
        case PluginType::CONNECTIVITY: return "connectivity";
        case PluginType::UTILITY: return "utility";
        default: return "unknown";
    }
}

// Private helper functions
bool PluginManager::load_plugin_library(const std::string& plugin_path, PluginInfo& info) {
#ifdef _WIN32
    HMODULE handle = LoadLibraryA(plugin_path.c_str());
    if (!handle) {
        std::cerr << "PluginManager: Failed to load plugin library: " << GetLastError() << std::endl;
        return false;
    }

    // Get plugin creation function
    typedef IPlugin* (*CreatePluginFunc)();
    CreatePluginFunc create_plugin = (CreatePluginFunc)GetProcAddress(handle, "create_plugin");
    if (!create_plugin) {
        FreeLibrary(handle);
        std::cerr << "PluginManager: Plugin missing create_plugin function" << std::endl;
        return false;
    }

    // Create plugin instance
    info.instance = std::shared_ptr<IPlugin>(create_plugin());
    if (!info.instance) {
        FreeLibrary(handle);
        std::cerr << "PluginManager: Failed to create plugin instance" << std::endl;
        return false;
    }

    info.filepath = plugin_path;
    info.loaded_at = std::chrono::system_clock::now();
    info.last_used = info.loaded_at;
    info.is_loaded = true;
    info.status = "Loaded";

    // Get metadata
    info.metadata = info.instance->get_metadata();
    info.id = generate_plugin_id(info.metadata);

    std::cout << "PluginManager: Successfully loaded plugin library: " << info.id << std::endl;
    return true;
#else
    // TODO: Implement Unix/Linux plugin loading
    std::cerr << "PluginManager: Unix/Linux plugin loading not yet implemented" << std::endl;
    return false;
#endif
}

bool PluginManager::unload_plugin_library(const std::string& plugin_id) {
#ifdef _WIN32
    // TODO: Implement Windows plugin unloading
    std::cout << "PluginManager: Plugin library unloading not yet implemented for: " << plugin_id << std::endl;
    return true;
#else
    // TODO: Implement Unix/Linux plugin unloading
    std::cout << "PluginManager: Plugin library unloading not yet implemented for: " << plugin_id << std::endl;
    return true;
#endif
}

void PluginManager::cleanup_plugin_resources(const std::string& plugin_id) {
    std::cout << "PluginManager: Cleaning up resources for plugin: " << plugin_id << std::endl;
    // TODO: Implement resource cleanup
}

bool PluginManager::validate_plugin_dependencies(const PluginMetadata& metadata) {
    // TODO: Implement dependency validation
    std::cout << "PluginManager: Dependency validation not yet implemented" << std::endl;
    return true;
}

bool PluginManager::check_plugin_safety(const std::string& plugin_path) {
    // TODO: Implement plugin safety checks
    std::cout << "PluginManager: Plugin safety checking not yet implemented for: " << plugin_path << std::endl;
    return true;
}

void PluginManager::log_plugin_activity(const std::string& plugin_id, const std::string& activity) {
    std::cout << "PluginManager: [" << plugin_id << "] " << activity << std::endl;
    // TODO: Implement activity logging
}

void PluginManager::handle_plugin_error(const std::string& plugin_id, const std::string& error) {
    std::cerr << "PluginManager: Error in plugin " << plugin_id << ": " << error << std::endl;

    // Record error
    std::lock_guard<std::mutex> lock(plugins_mutex_);
    auto it = plugins_.find(plugin_id);
    if (it != plugins_.end()) {
        it->second.plugin_errors[plugin_id].push_back(error);
        it->second.plugin_error_counts[plugin_id]++;

        if (it->second.plugin_error_counts[plugin_id] > 10) {
            // Auto-disable problematic plugins
            it->second.is_enabled = false;
            it->second.status = "Disabled due to errors";
            trigger_event(PluginEvent::PLUGIN_ERROR, plugin_id, "Plugin auto-disabled due to errors");
        }
    }
}

void PluginManager::monitoring_loop() {
    while (!pimpl_->should_stop_) {
        std::unique_lock<std::mutex> lock(pimpl_->monitor_mutex_);

        if (pimpl_->monitor_cv_.wait_for(lock, pimpl_->monitor_interval_,
            [this]() { return pimpl_->should_stop_; })) {
            break;
        }

        // Monitor plugin health
        std::lock_guard<std::mutex> plugins_lock(plugins_mutex_);
        for (auto& [plugin_id, plugin_info] : plugins_) {
            if (plugin_info.is_loaded && plugin_info.is_enabled) {
                try {
                    // Check plugin status
                    std::string status = plugin_info.instance->get_status();
                    if (status != "OK" && status != "Running") {
                        std::cerr << "PluginManager: Plugin " << plugin_id << " status: " << status << std::endl;
                    }

                    // Update performance metrics
                    double performance_score = plugin_info.instance->get_performance_score();
                    plugin_info.performance_score = performance_score;
                }
                catch (const std::exception& e) {
                    std::cerr << "PluginManager: Error monitoring plugin " << plugin_id << ": " << e.what() << std::endl;
                    handle_plugin_error(plugin_id, e.what());
                }
            }
        }
    }
}

// Global plugin manager instance
std::unique_ptr<PluginManager> g_plugin_manager;

// Utility function implementations
std::string plugin_event_to_string(PluginEvent event) {
    switch (event) {
        case PluginEvent::PLUGIN_LOADED: return "plugin_loaded";
        case PluginEvent::PLUGIN_UNLOADED: return "plugin_unloaded";
        case PluginEvent::PLUGIN_ENABLED: return "plugin_enabled";
        case PluginEvent::PLUGIN_DISABLED: return "plugin_disabled";
        case PluginEvent::PLUGIN_ERROR: return "plugin_error";
        case PluginEvent::FILE_LOADED: return "file_loaded";
        case PluginEvent::FILE_SAVED: return "file_saved";
        case PluginEvent::SLICING_STARTED: return "slicing_started";
        case PluginEvent::SLICING_COMPLETED: return "slicing_completed";
        case PluginEvent::PRINT_STARTED: return "print_started";
        case PluginEvent::PRINT_COMPLETED: return "print_completed";
        case PluginEvent::PRINT_FAILED: return "print_failed";
        case PluginEvent::CONFIGURATION_CHANGED: return "configuration_changed";
        default: return "unknown";
    }
}

PluginEvent string_to_plugin_event(const std::string& event_str) {
    if (event_str == "plugin_loaded") return PluginEvent::PLUGIN_LOADED;
    if (event_str == "plugin_unloaded") return PluginEvent::PLUGIN_UNLOADED;
    if (event_str == "plugin_enabled") return PluginEvent::PLUGIN_ENABLED;
    if (event_str == "plugin_disabled") return PluginEvent::PLUGIN_DISABLED;
    if (event_str == "plugin_error") return PluginEvent::PLUGIN_ERROR;
    if (event_str == "file_loaded") return PluginEvent::FILE_LOADED;
    if (event_str == "file_saved") return PluginEvent::FILE_SAVED;
    if (event_str == "slicing_started") return PluginEvent::SLICING_STARTED;
    if (event_str == "slicing_completed") return PluginEvent::SLICING_COMPLETED;
    if (event_str == "print_started") return PluginEvent::PRINT_STARTED;
    if (event_str == "print_completed") return PluginEvent::PRINT_COMPLETED;
    if (event_str == "print_failed") return PluginEvent::PRINT_FAILED;
    if (event_str == "configuration_changed") return PluginEvent::CONFIGURATION_CHANGED;
    return PluginEvent::PLUGIN_ERROR;
}

std::vector<PluginCapability> parse_capabilities(const std::string& capabilities_str) {
    std::vector<PluginCapability> capabilities;
    // TODO: Parse capabilities from string
    return capabilities;
}

std::string capabilities_to_string(const std::vector<PluginCapability>& capabilities) {
    std::string result;
    // TODO: Convert capabilities to string
    return result;
}

bool create_plugin_manifest(const std::string& plugin_name, const std::string& output_path) {
    // TODO: Implement plugin manifest creation
    std::cout << "PluginManager: Plugin manifest creation not yet implemented" << std::endl;
    return false;
}

bool validate_plugin_manifest(const std::string& manifest_path) {
    // TODO: Implement plugin manifest validation
    std::cout << "PluginManager: Plugin manifest validation not yet implemented" << std::endl;
    return false;
}

std::map<std::string, std::string> get_default_plugin_config() {
    // TODO: Return default plugin configuration
    std::cout << "PluginManager: Default plugin configuration not yet implemented" << std::endl;
    return {};
}

} // namespace Plugin
} // namespace TurboSnail