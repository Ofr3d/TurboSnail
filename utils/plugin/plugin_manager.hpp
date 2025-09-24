/**
 * @file plugin_manager.hpp
 * @brief Plugin manager for loading and managing TurboSnail plugins
 *
 * This file implements the core plugin management system including
 * plugin loading, lifecycle management, and inter-plugin communication.
 */

#ifndef TURBOSNAIL_PLUGIN_MANAGER_HPP
#define TURBOSNAIL_PLUGIN_MANAGER_HPP

#include "plugin_interface.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <string>
#include <mutex>
#include <filesystem>
#include <functional>

namespace turbo_snail {
namespace plugin {

/**
 * @brief Plugin manager class
 *
 * Handles plugin loading, unloading, and management.
 * Provides a centralized interface for plugin operations.
 */
class PluginManager {
public:
    static PluginManager& getInstance();

    // Plugin lifecycle
    bool initialize(const PluginContext& context);
    void shutdown();
    bool isInitialized() const;

    // Plugin loading
    bool loadPlugin(const std::string& plugin_path);
    bool unloadPlugin(const std::string& plugin_name);
    bool reloadPlugin(const std::string& plugin_name);
    std::vector<std::string> loadPluginsFromDirectory(const std::string& directory);

    // Plugin discovery
    std::vector<std::string> getLoadedPlugins() const;
    std::vector<std::string> getAvailablePlugins(const std::string& directory) const;
    bool isPluginLoaded(const std::string& plugin_name) const;

    // Plugin access
    IPlugin* getPlugin(const std::string& plugin_name);
    template<typename T>
    T* getPluginAs(const std::string& plugin_name);

    // Plugin information
    PluginMetadata getPluginMetadata(const std::string& plugin_name) const;
    std::vector<PluginMetadata> getAllPluginMetadata() const;
    std::vector<std::string> getPluginsByType(const std::string& capability) const;

    // Plugin state management
    bool enablePlugin(const std::string& plugin_name);
    bool disablePlugin(const std::string& plugin_name);
    bool isPluginEnabled(const std::string& plugin_name) const;
    bool setPluginPriority(const std::string& plugin_name, int priority);
    int getPluginPriority(const std::string& plugin_name) const;

    // Plugin configuration
    bool configurePlugin(const std::string& plugin_name, const std::unordered_map<std::string, std::any>& config);
    std::unordered_map<std::string, std::any> getPluginConfiguration(const std::string& plugin_name) const;
    bool savePluginConfiguration(const std::string& plugin_name);
    bool loadPluginConfiguration(const std::string& plugin_name);

    // Inter-plugin communication
    bool registerService(const std::string& service_name, std::function<void*()> service_factory);
    void* getService(const std::string& service_name);
    std::vector<std::string> getAvailableServices() const;

    // Plugin events
    bool registerEventHandler(const std::string& event_name, std::function<void(const std::any&)> handler);
    void emitEvent(const std::string& event_name, const std::any& event_data);
    void unregisterEventHandler(const std::string& event_name);

    // Plugin security
    bool validatePluginSignature(const std::string& plugin_path) const;
    bool checkPluginCompatibility(const PluginMetadata& metadata) const;
    bool setPluginPermissions(const std::string& plugin_name, const std::vector<std::string>& permissions);
    std::vector<std::string> getPluginPermissions(const std::string& plugin_name) const;

    // Plugin performance monitoring
    void startPluginPerformanceMonitoring(const std::string& plugin_name);
    void stopPluginPerformanceMonitoring(const std::string& plugin_name);
    std::unordered_map<std::string, double> getPluginPerformanceMetrics(const std::string& plugin_name) const;

    // Error handling
    std::string getLastError() const;
    void setLogCallback(std::function<void(const std::string&)> callback);

private:
    PluginManager();
    ~PluginManager();
    PluginManager(const PluginManager&) = delete;
    PluginManager& operator=(const PluginManager&) = delete;

    // Internal structures
    struct PluginInfo {
        std::unique_ptr<IPlugin> plugin;
        std::unique_ptr<IPluginFactory> factory;
        void* library_handle = nullptr;
        PluginMetadata metadata;
        bool enabled = false;
        int priority = 0;
        std::filesystem::path plugin_path;
        std::chrono::steady_clock::time_point load_time;
        std::unordered_map<std::string, double> performance_metrics;
    };

    // Plugin management
    bool loadPluginLibrary(const std::filesystem::path& plugin_path, PluginInfo& info);
    bool unloadPluginLibrary(PluginInfo& info);
    bool initializePlugin(PluginInfo& info);
    bool shutdownPlugin(PluginInfo& info);

    // Validation and compatibility
    bool validatePluginLibrary(const std::filesystem::path& plugin_path) const;
    bool extractPluginMetadata(void* library_handle, PluginMetadata& metadata) const;
    bool checkDependencies(const PluginMetadata& metadata) const;

    // Configuration management
    std::string getPluginConfigPath(const std::string& plugin_name) const;
    bool savePluginConfig(const PluginInfo& info);
    bool loadPluginConfig(PluginInfo& info);

    // Thread safety
    mutable std::mutex m_mutex;
    mutable std::mutex m_services_mutex;
    mutable std::mutex m_events_mutex;

    // Plugin storage
    std::unordered_map<std::string, PluginInfo> m_plugins;
    std::unordered_map<std::string, std::function<void*()>> m_services;
    std::unordered_map<std::string, std::vector<std::function<void(const std::any&)>>> m_event_handlers;

    // Manager state
    bool m_initialized = false;
    PluginContext m_context;
    std::string m_last_error;
    std::function<void(const std::string&)> m_log_callback;

    // Constants
    static constexpr const char* PLUGIN_EXTENSION = ".dll";
    static constexpr const char* CONFIG_EXTENSION = ".json";
    static constexpr int MAX_PLUGIN_LOAD_TIME_MS = 5000;
    static constexpr int MAX_PLUGIN_COUNT = 100;
};

// Template implementation
template<typename T>
T* PluginManager::getPluginAs(const std::string& plugin_name) {
    IPlugin* plugin = getPlugin(plugin_name);
    return dynamic_cast<T*>(plugin);
}

/**
 * @brief Plugin loader utility class
 */
class PluginLoader {
public:
    static bool canLoadPlugin(const std::filesystem::path& plugin_path);
    static std::vector<std::string> getPluginDependencies(const std::filesystem::path& plugin_path);
    static bool extractPluginInfo(const std::filesystem::path& plugin_path, PluginMetadata& metadata);
    static bool validatePluginStructure(const std::filesystem::path& plugin_path);
};

/**
 * @brief Plugin configuration manager
 */
class PluginConfigManager {
public:
    static bool saveConfiguration(const std::string& plugin_name, const std::unordered_map<std::string, std::any>& config);
    static bool loadConfiguration(const std::string& plugin_name, std::unordered_map<std::string, std::any>& config);
    static bool deleteConfiguration(const std::string& plugin_name);
    static std::vector<std::string> getSavedConfigurations();
};

/**
 * @brief Plugin event system
 */
class PluginEventSystem {
public:
    static void subscribe(const std::string& event_name, std::function<void(const std::any&)> handler);
    static void unsubscribe(const std::string& event_name, std::function<void(const std::any&)> handler);
    static void publish(const std::string& event_name, const std::any& event_data);
    static std::vector<std::string> getEventTypes();
};

} // namespace plugin
} // namespace turbo_snail

#endif // TURBOSNAIL_PLUGIN_MANAGER_HPP