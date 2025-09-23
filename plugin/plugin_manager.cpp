/**
 * @file plugin_manager.cpp
 * @brief Implementation of the plugin manager
 */

#include "plugin_manager.hpp"
#include <windows.h>
#include <fstream>
#include <sstream>
#include <chrono>
#include <thread>
#include <algorithm>
#include <iostream>

namespace turbo_snail {
namespace plugin {

namespace {
    // Helper function to convert Windows error to string
    std::string GetLastErrorString() {
        DWORD error = GetLastError();
        if (error == 0) {
            return "";
        }

        LPSTR messageBuffer = nullptr;
        size_t size = FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr,
            error,
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (LPSTR)&messageBuffer,
            0,
            nullptr);

        std::string message(messageBuffer, size);
        LocalFree(messageBuffer);
        return message;
    }

    // Helper function to log messages
    void LogMessage(const std::function<void(const std::string&)>& callback, const std::string& message) {
        if (callback) {
            callback(message);
        } else {
            std::cout << "[PluginManager] " << message << std::endl;
        }
    }
}

PluginManager& PluginManager::getInstance() {
    static PluginManager instance;
    return instance;
}

PluginManager::PluginManager() = default;
PluginManager::~PluginManager() {
    shutdown();
}

bool PluginManager::initialize(const PluginContext& context) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_initialized) {
        m_last_error = "Plugin manager already initialized";
        return false;
    }

    m_context = context;
    m_initialized = true;

    LogMessage(m_log_callback, "Plugin manager initialized successfully");
    return true;
}

void PluginManager::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_initialized) {
        return;
    }

    // Unload all plugins
    for (auto& [name, info] : m_plugins) {
        try {
            shutdownPlugin(info);
            unloadPluginLibrary(info);
        } catch (const std::exception& e) {
            LogMessage(m_log_callback, "Error unloading plugin " + name + ": " + e.what());
        }
    }

    m_plugins.clear();
    m_services.clear();
    m_event_handlers.clear();
    m_initialized = false;

    LogMessage(m_log_callback, "Plugin manager shutdown complete");
}

bool PluginManager::isInitialized() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_initialized;
}

bool PluginManager::loadPlugin(const std::string& plugin_path) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_initialized) {
        m_last_error = "Plugin manager not initialized";
        return false;
    }

    std::filesystem::path path(plugin_path);
    if (!std::filesystem::exists(path)) {
        m_last_error = "Plugin file does not exist: " + plugin_path;
        return false;
    }

    // Check if plugin is already loaded
    std::string plugin_name = path.stem().string();
    if (m_plugins.find(plugin_name) != m_plugins.end()) {
        m_last_error = "Plugin already loaded: " + plugin_name;
        return false;
    }

    // Check plugin count limit
    if (m_plugins.size() >= MAX_PLUGIN_COUNT) {
        m_last_error = "Maximum plugin count reached";
        return false;
    }

    PluginInfo info;
    info.plugin_path = path;

    // Load plugin library
    if (!loadPluginLibrary(path, info)) {
        return false;
    }

    // Check compatibility
    if (!checkPluginCompatibility(info.metadata)) {
        unloadPluginLibrary(info);
        return false;
    }

    // Check dependencies
    if (!checkDependencies(info.metadata)) {
        unloadPluginLibrary(info);
        return false;
    }

    // Initialize plugin
    if (!initializePlugin(info)) {
        unloadPluginLibrary(info);
        return false;
    }

    // Store plugin info
    m_plugins[plugin_name] = std::move(info);
    info.load_time = std::chrono::steady_clock::now();

    LogMessage(m_log_callback, "Plugin loaded successfully: " + plugin_name);
    return true;
}

bool PluginManager::unloadPlugin(const std::string& plugin_name) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it == m_plugins.end()) {
        m_last_error = "Plugin not found: " + plugin_name;
        return false;
    }

    PluginInfo& info = it->second;

    // Shutdown plugin
    if (!shutdownPlugin(info)) {
        return false;
    }

    // Unload library
    if (!unloadPluginLibrary(info)) {
        return false;
    }

    // Remove from storage
    m_plugins.erase(it);

    LogMessage(m_log_callback, "Plugin unloaded successfully: " + plugin_name);
    return true;
}

bool PluginManager::reloadPlugin(const std::string& plugin_name) {
    std::string plugin_path;

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_plugins.find(plugin_name);
        if (it == m_plugins.end()) {
            m_last_error = "Plugin not found: " + plugin_name;
            return false;
        }
        plugin_path = it->second.plugin_path.string();
    }

    // Unload plugin
    if (!unloadPlugin(plugin_name)) {
        return false;
    }

    // Load plugin again
    return loadPlugin(plugin_path);
}

std::vector<std::string> PluginManager::loadPluginsFromDirectory(const std::string& directory) {
    std::vector<std::string> loaded_plugins;

    if (!std::filesystem::exists(directory)) {
        m_last_error = "Directory does not exist: " + directory;
        return loaded_plugins;
    }

    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        if (entry.is_regular_file() && entry.path().extension() == PLUGIN_EXTENSION) {
            if (loadPlugin(entry.path().string())) {
                loaded_plugins.push_back(entry.path().stem().string());
            }
        }
    }

    return loaded_plugins;
}

std::vector<std::string> PluginManager::getLoadedPlugins() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<std::string> plugin_names;
    for (const auto& [name, info] : m_plugins) {
        plugin_names.push_back(name);
    }
    return plugin_names;
}

std::vector<std::string> PluginManager::getAvailablePlugins(const std::string& directory) const {
    std::vector<std::string> available_plugins;

    if (!std::filesystem::exists(directory)) {
        return available_plugins;
    }

    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        if (entry.is_regular_file() && entry.path().extension() == PLUGIN_EXTENSION) {
            if (validatePluginLibrary(entry.path())) {
                available_plugins.push_back(entry.path().stem().string());
            }
        }
    }

    return available_plugins;
}

bool PluginManager::isPluginLoaded(const std::string& plugin_name) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_plugins.find(plugin_name) != m_plugins.end();
}

IPlugin* PluginManager::getPlugin(const std::string& plugin_name) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it != m_plugins.end()) {
        return it->second.plugin.get();
    }
    return nullptr;
}

PluginMetadata PluginManager::getPluginMetadata(const std::string& plugin_name) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it != m_plugins.end()) {
        return it->second.metadata;
    }

    m_last_error = "Plugin not found: " + plugin_name;
    return PluginMetadata();
}

std::vector<PluginMetadata> PluginManager::getAllPluginMetadata() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<PluginMetadata> metadata_list;
    for (const auto& [name, info] : m_plugins) {
        metadata_list.push_back(info.metadata);
    }
    return metadata_list;
}

std::vector<std::string> PluginManager::getPluginsByType(const std::string& capability) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<std::string> matching_plugins;
    for (const auto& [name, info] : m_plugins) {
        if (info.plugin->hasCapability(capability)) {
            matching_plugins.push_back(name);
        }
    }
    return matching_plugins;
}

bool PluginManager::enablePlugin(const std::string& plugin_name) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it == m_plugins.end()) {
        m_last_error = "Plugin not found: " + plugin_name;
        return false;
    }

    it->second.plugin->setEnabled(true);
    it->second.enabled = true;

    LogMessage(m_log_callback, "Plugin enabled: " + plugin_name);
    return true;
}

bool PluginManager::disablePlugin(const std::string& plugin_name) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it == m_plugins.end()) {
        m_last_error = "Plugin not found: " + plugin_name;
        return false;
    }

    it->second.plugin->setEnabled(false);
    it->second.enabled = false;

    LogMessage(m_log_callback, "Plugin disabled: " + plugin_name);
    return true;
}

bool PluginManager::isPluginEnabled(const std::string& plugin_name) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it != m_plugins.end()) {
        return it->second.enabled;
    }
    return false;
}

bool PluginManager::setPluginPriority(const std::string& plugin_name, int priority) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it == m_plugins.end()) {
        m_last_error = "Plugin not found: " + plugin_name;
        return false;
    }

    it->second.priority = priority;
    return true;
}

int PluginManager::getPluginPriority(const std::string& plugin_name) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it != m_plugins.end()) {
        return it->second.priority;
    }
    return 0;
}

bool PluginManager::configurePlugin(const std::string& plugin_name, const std::unordered_map<std::string, std::any>& config) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it == m_plugins.end()) {
        m_last_error = "Plugin not found: " + plugin_name;
        return false;
    }

    return it->second.plugin->configure(config);
}

std::unordered_map<std::string, std::any> PluginManager::getPluginConfiguration(const std::string& plugin_name) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it != m_plugins.end()) {
        return it->second.plugin->getConfiguration();
    }
    return {};
}

bool PluginManager::savePluginConfiguration(const std::string& plugin_name) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it == m_plugins.end()) {
        m_last_error = "Plugin not found: " + plugin_name;
        return false;
    }

    return savePluginConfig(it->second);
}

bool PluginManager::loadPluginConfiguration(const std::string& plugin_name) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_plugins.find(plugin_name);
    if (it == m_plugins.end()) {
        m_last_error = "Plugin not found: " + plugin_name;
        return false;
    }

    return loadPluginConfig(it->second);
}

bool PluginManager::registerService(const std::string& service_name, std::function<void*()> service_factory) {
    std::lock_guard<std::mutex> lock(m_services_mutex);

    if (m_services.find(service_name) != m_services.end()) {
        m_last_error = "Service already registered: " + service_name;
        return false;
    }

    m_services[service_name] = service_factory;
    LogMessage(m_log_callback, "Service registered: " + service_name);
    return true;
}

void* PluginManager::getService(const std::string& service_name) {
    std::lock_guard<std::mutex> lock(m_services_mutex);

    auto it = m_services.find(service_name);
    if (it != m_services.end()) {
        return it->second();
    }
    return nullptr;
}

std::vector<std::string> PluginManager::getAvailableServices() const {
    std::lock_guard<std::mutex> lock(m_services_mutex);

    std::vector<std::string> service_names;
    for (const auto& [name, factory] : m_services) {
        service_names.push_back(name);
    }
    return service_names;
}

bool PluginManager::registerEventHandler(const std::string& event_name, std::function<void(const std::any&)> handler) {
    std::lock_guard<std::mutex> lock(m_events_mutex);

    m_event_handlers[event_name].push_back(handler);
    return true;
}

void PluginManager::emitEvent(const std::string& event_name, const std::any& event_data) {
    std::lock_guard<std::mutex> lock(m_events_mutex);

    auto it = m_event_handlers.find(event_name);
    if (it != m_event_handlers.end()) {
        for (auto& handler : it->second) {
            try {
                handler(event_data);
            } catch (const std::exception& e) {
                LogMessage(m_log_callback, "Error in event handler for " + event_name + ": " + e.what());
            }
        }
    }
}

void PluginManager::unregisterEventHandler(const std::string& event_name) {
    std::lock_guard<std::mutex> lock(m_events_mutex);

    m_event_handlers.erase(event_name);
}

std::string PluginManager::getLastError() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_last_error;
}

void PluginManager::setLogCallback(std::function<void(const std::string&)> callback) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_log_callback = callback;
}

bool PluginManager::loadPluginLibrary(const std::filesystem::path& plugin_path, PluginInfo& info) {
    // Load the DLL
    HMODULE module = LoadLibraryA(plugin_path.string().c_str());
    if (!module) {
        m_last_error = "Failed to load plugin library: " + GetLastErrorString();
        return false;
    }

    // Get plugin factory function
    auto createFactory = (PluginRegistrationFunc)GetProcAddress(module, "createPluginFactory");
    if (!createFactory) {
        FreeLibrary(module);
        m_last_error = "Plugin does not export createPluginFactory function";
        return false;
    }

    // Create plugin factory
    info.factory.reset(createFactory());
    if (!info.factory) {
        FreeLibrary(module);
        m_last_error = "Failed to create plugin factory";
        return false;
    }

    // Create plugin instance
    info.plugin.reset(info.factory->createPlugin());
    if (!info.plugin) {
        FreeLibrary(module);
        m_last_error = "Failed to create plugin instance";
        return false;
    }

    // Get plugin metadata
    info.metadata = info.plugin->getMetadata();

    // Store library handle
    info.library_handle = module;

    return true;
}

bool PluginManager::unloadPluginLibrary(PluginInfo& info) {
    if (info.library_handle) {
        // Shutdown plugin first
        if (info.plugin) {
            info.plugin->shutdown();
        }

        // Get destroy function
        auto destroyFactory = (PluginUnregistrationFunc)GetProcAddress((HMODULE)info.library_handle, "destroyPluginFactory");
        if (destroyFactory) {
            destroyFactory(info.factory.get());
        }

        // Free library
        FreeLibrary((HMODULE)info.library_handle);
        info.library_handle = nullptr;
    }

    return true;
}

bool PluginManager::initializePlugin(PluginInfo& info) {
    if (!info.plugin) {
        m_last_error = "Plugin instance is null";
        return false;
    }

    // Initialize plugin
    if (!info.plugin->initialize(m_context)) {
        m_last_error = "Failed to initialize plugin";
        return false;
    }

    // Load configuration
    loadPluginConfig(info);

    // Enable plugin by default
    info.plugin->setEnabled(true);
    info.enabled = true;

    return true;
}

bool PluginManager::shutdownPlugin(PluginInfo& info) {
    if (info.plugin && info.plugin->isInitialized()) {
        // Save configuration
        savePluginConfig(info);

        // Shutdown plugin
        info.plugin->shutdown();
    }

    return true;
}

bool PluginManager::validatePluginLibrary(const std::filesystem::path& plugin_path) const {
    // Check file extension
    if (plugin_path.extension() != PLUGIN_EXTENSION) {
        return false;
    }

    // Check if file exists
    if (!std::filesystem::exists(plugin_path)) {
        return false;
    }

    // Try to load library briefly to validate
    HMODULE module = LoadLibraryA(plugin_path.string().c_str());
    if (!module) {
        return false;
    }

    // Check for required functions
    bool valid = GetProcAddress(module, "createPluginFactory") != nullptr;

    FreeLibrary(module);
    return valid;
}

bool PluginManager::checkPluginCompatibility(const PluginMetadata& metadata) const {
    // Check minimum TurboSnail version
    if (!metadata.minimum_turbosnail_version.empty()) {
        // Simple version check - in production, implement proper version comparison
        if (metadata.minimum_turbosnail_version > "1.0.0") {
            m_last_error = "Plugin requires TurboSnail version " + metadata.minimum_turbosnail_version;
            return false;
        }
    }

    // Check required capabilities
    if (metadata.requires_gpu && !m_context.config_path.empty()) {
        // Check if GPU is available
        // For now, assume GPU is available if config path is set
    }

    return true;
}

bool PluginManager::checkDependencies(const PluginMetadata& metadata) const {
    for (const auto& dependency : metadata.dependencies) {
        if (m_plugins.find(dependency) == m_plugins.end()) {
            m_last_error = "Plugin dependency not found: " + dependency;
            return false;
        }
    }
    return true;
}

std::string PluginManager::getPluginConfigPath(const std::string& plugin_name) const {
    return m_context.config_path + "/plugins/" + plugin_name + CONFIG_EXTENSION;
}

bool PluginManager::savePluginConfig(const PluginInfo& info) {
    try {
        std::string config_path = getPluginConfigPath(info.metadata.name);
        std::filesystem::create_directories(std::filesystem::path(config_path).parent_path());

        // For now, create a simple config file
        std::ofstream config_file(config_path);
        if (config_file.is_open()) {
            config_file << "{\n";
            config_file << "  \"enabled\": " << (info.enabled ? "true" : "false") << ",\n";
            config_file << "  \"priority\": " << info.priority << "\n";
            config_file << "}";
            config_file.close();
            return true;
        }
    } catch (const std::exception& e) {
        LogMessage(m_log_callback, "Error saving plugin config: " + std::string(e.what()));
    }
    return false;
}

bool PluginManager::loadPluginConfig(PluginInfo& info) {
    try {
        std::string config_path = getPluginConfigPath(info.metadata.name);
        if (std::filesystem::exists(config_path)) {
            // Load configuration from file
            // For now, just check if config exists
            return true;
        }
    } catch (const std::exception& e) {
        LogMessage(m_log_callback, "Error loading plugin config: " + std::string(e.what()));
    }
    return false;
}

} // namespace plugin
} // namespace turbo_snail