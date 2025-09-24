/**
 * @file plugin_sdk.hpp
 * @brief TurboSnail Plugin SDK - Development framework for creating plugins
 *
 * This SDK provides utilities, base classes, and helper functions
 * to simplify plugin development for TurboSnail.
 */

#ifndef TURBOSNAIL_PLUGIN_SDK_HPP
#define TURBOSNAIL_PLUGIN_SDK_HPP

#include "../plugin_interface.hpp"
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <any>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace plugin {
namespace sdk {

/**
 * @brief Base plugin class with common functionality
 *
 * Plugin developers can inherit from this class to get
 * basic plugin functionality for free.
 */
class BasePlugin : public IPlugin {
public:
    BasePlugin(const std::string& name, const std::string& description);
    virtual ~BasePlugin() = default;

    // IPlugin interface implementation
    bool initialize(const PluginContext& context) override;
    void shutdown() override;
    bool isInitialized() const override;
    const PluginMetadata& getMetadata() const override;
    PluginVersion getVersion() const override;
    std::string getName() const override;
    std::string getDescription() const override;
    bool hasCapability(const std::string& capability) const override;
    std::vector<std::string> getCapabilities() const override;
    bool configure(const std::unordered_map<std::string, std::any>& config) override;
    std::unordered_map<std::string, std::any> getConfiguration() const override;
    bool isEnabled() const override;
    void setEnabled(bool enabled) override;
    bool isActive() const override;

protected:
    // Plugin lifecycle hooks (override these in your plugin)
    virtual bool onInitialize() { return true; }
    virtual void onShutdown() {}
    virtual bool onConfigure(const std::unordered_map<std::string, std::any>& config) { return true; }
    virtual void onEnabled() {}
    virtual void onDisabled() {}

    // Utility methods
    void logInfo(const std::string& message);
    void logWarning(const std::string& message);
    void logError(const std::string& message);
    void* getService(const std::string& service_name);
    void emitEvent(const std::string& event_name, const std::any& event_data);
    void registerEventHandler(const std::string& event_name, std::function<void(const std::any&)> handler);

    // Configuration helpers
    template<typename T>
    T getConfigValue(const std::string& key, const T& default_value) const;
    template<typename T>
    void setConfigValue(const std::string& key, const T& value);
    bool hasConfigValue(const std::string& key) const;

    // Metadata management
    void setAuthor(const std::string& author);
    void setVersion(const std::string& version);
    void addDependency(const std::string& dependency);
    void addCapability(const std::string& capability, const std::string& description = "");
    void addSupportedExtension(const std::string& extension);

    // Performance monitoring
    void startTiming(const std::string& operation);
    void endTiming(const std::string& operation);
    double getTiming(const std::string& operation) const;

private:
    PluginMetadata m_metadata;
    bool m_initialized = false;
    bool m_enabled = false;
    PluginContext m_context;
    std::unordered_map<std::string, std::any> m_configuration;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> m_timings;
    std::unordered_map<std::string, double> m_timing_results;
};

/**
 * @brief Plugin factory template
 */
template<typename PluginType>
class PluginFactory : public IPluginFactory {
public:
    PluginFactory() = default;
    virtual ~PluginFactory() = default;

    std::unique_ptr<IPlugin> createPlugin() override {
        return std::make_unique<PluginType>();
    }

    void destroyPlugin(IPlugin* plugin) override {
        delete plugin;
    }

    const PluginMetadata& getMetadata() const override {
        static PluginType dummy_plugin;
        return dummy_plugin.getMetadata();
    }
};

/**
 * @brief Configuration helper class
 */
class ConfigHelper {
public:
    static bool loadFromFile(const std::string& filename, std::unordered_map<std::string, std::any>& config);
    static bool saveToFile(const std::string& filename, const std::unordered_map<std::string, std::any>& config);
    static std::string toString(const std::any& value);
    static std::any fromString(const std::string& str, const std::string& type);
    static bool validateType(const std::any& value, const std::string& expected_type);
};

/**
 * @brief File operations helper
 */
class FileHelper {
public:
    static bool fileExists(const std::string& filename);
    static bool createDirectory(const std::string& path);
    static std::string getTempFilePath(const std::string& prefix = "ts_plugin_");
    static std::string getAppDataPath(const std::string& subpath = "");
    static std::vector<uint8_t> readFile(const std::string& filename);
    static bool writeFile(const std::string& filename, const std::vector<uint8_t>& data);
    static std::string getFileExtension(const std::string& filename);
    static std::string getFileName(const std::string& filename);
    static std::string getDirectory(const std::string& filename);
};

/**
 * @brief String utilities
 */
class StringHelper {
public:
    static std::string toLower(const std::string& str);
    static std::string toUpper(const std::string& str);
    static std::string trim(const std::string& str);
    static std::vector<std::string> split(const std::string& str, char delimiter);
    static std::string join(const std::vector<std::string>& parts, const std::string& delimiter);
    static bool startsWith(const std::string& str, const std::string& prefix);
    static bool endsWith(const std::string& str, const std::string& suffix);
    static std::string replace(const std::string& str, const std::string& from, const std::string& to);
};

/**
 * @brief Math utilities
 */
class MathHelper {
public:
    static const double PI;
    static double degreesToRadians(double degrees);
    static double radiansToDegrees(double radians);
    static double clamp(double value, double min, double max);
    static double lerp(double a, double b, double t);
    static bool approximatelyEqual(double a, double b, double epsilon = 1e-6);
    static double roundToDecimal(double value, int decimal_places);
    static double mapRange(double value, double from_min, double from_max, double to_min, double to_max);
};

/**
 * @brief Thread-safe logging utility
 */
class Logger {
public:
    enum class Level {
        DEBUG,
        INFO,
        WARNING,
        ERROR
    };

    static void setLevel(Level level);
    static void setOutputCallback(std::function<void(Level, const std::string&)> callback);
    static void log(Level level, const std::string& message);
    static void debug(const std::string& message);
    static void info(const std::string& message);
    static void warning(const std::string& message);
    static void error(const std::string& message);

private:
    static Level s_level;
    static std::function<void(Level, const std::string&)> s_output_callback;
    static std::mutex s_mutex;
};

/**
 * @brief Performance profiler
 */
class Profiler {
public:
    Profiler(const std::string& name);
    ~Profiler();

    static void start(const std::string& name);
    static void stop(const std::string& name);
    static double getDuration(const std::string& name);
    static void reset(const std::string& name);
    static void resetAll();
    static std::vector<std::string> getProfileNames();
    static std::unordered_map<std::string, double> getAllDurations();

private:
    std::string m_name;
    std::chrono::steady_clock::time_point m_start_time;
};

/**
 * @brief Plugin event system helper
 */
class EventHelper {
public:
    static void subscribe(const std::string& event_type, std::function<void(const std::any&)> handler);
    static void unsubscribe(const std::string& event_type, std::function<void(const std::any&)> handler);
    static void publish(const std::string& event_type, const std::any& event_data);
    static std::vector<std::string> getEventTypes();
    static int getSubscriberCount(const std::string& event_type);
};

/**
 * @brief Plugin validation utilities
 */
class ValidationHelper {
public:
    static bool validateFileName(const std::string& filename);
    static bool validatePath(const std::string& path);
    static bool validateVersion(const std::string& version);
    static bool validateEmail(const std::string& email);
    static bool validateUrl(const std::string& url);
    static bool isSafeString(const std::string& str);
    static bool sanitizeFileName(std::string& filename);
    static bool sanitizePath(std::string& path);
};

/**
 * @brief Plugin resource manager
 */
class ResourceManager {
public:
    static bool loadResource(const std::string& resource_name, std::vector<uint8_t>& data);
    static bool saveResource(const std::string& resource_name, const std::vector<uint8_t>& data);
    static std::string getResourcePath(const std::string& resource_name);
    static bool resourceExists(const std::string& resource_name);
    static std::vector<std::string> listResources();
    static bool deleteResource(const std::string& resource_name);
};

/**
 * @brief Plugin security helper
 */
class SecurityHelper {
public:
    static std::string generateUniqueId();
    static std::string hashString(const std::string& str);
    static std::string encryptString(const std::string& str, const std::string& key);
    static std::string decryptString(const std::string& str, const std::string& key);
    static bool verifySignature(const std::string& data, const std::string& signature, const std::string& public_key);
    static std::string generateSignature(const std::string& data, const std::string& private_key);
    static bool isPathSafe(const std::string& path);
    static bool isCommandSafe(const std::string& command);
};

// Template implementations
template<typename T>
T BasePlugin::getConfigValue(const std::string& key, const T& default_value) const {
    auto it = m_configuration.find(key);
    if (it != m_configuration.end()) {
        try {
            return std::any_cast<T>(it->second);
        } catch (const std::bad_any_cast&) {
            return default_value;
        }
    }
    return default_value;
}

template<typename T>
void BasePlugin::setConfigValue(const std::string& key, const T& value) {
    m_configuration[key] = value;
}

/**
 * @brief Plugin SDK initialization
 */
class PluginSDK {
public:
    static bool initialize();
    static void shutdown();
    static bool isInitialized();
    static void setContext(const PluginContext& context);
    static const PluginContext& getContext();

private:
    static bool s_initialized;
    static PluginContext s_context;
};

/**
 * @ convenience macros for plugin development
 */
#define TURBOSNAIL_PLUGIN_CLASS(PluginName) \
    class PluginName : public turbo_snail::plugin::sdk::BasePlugin

#define TURBOSNAIL_PLUGIN_FACTORY(PluginName) \
    class PluginName##Factory : public turbo_snail::plugin::sdk::PluginFactory<PluginName> {}

#define TURBOSNAIL_REGISTER_PLUGIN_SDK(PluginName) \
    TURBOSNAIL_PLUGIN_EXPORT turbo_snail::plugin::IPluginFactory* createPluginFactory() { \
        return new PluginName##Factory(); \
    } \
    TURBOSNAIL_PLUGIN_EXPORT void destroyPluginFactory(turbo_snail::plugin::IPluginFactory* factory) { \
        delete factory; \
    } \
    TURBOSNAIL_PLUGIN_EXPORT const char* getPluginName() { \
        return #PluginName; \
    }

#define TURBOSNAIL_PROFILE_SCOPE(name) \
    turbo_snail::plugin::sdk::Profiler profiler(name)

#define TURBOSNAIL_LOG_INFO(msg) \
    turbo_snail::plugin::sdk::Logger::info(msg)

#define TURBOSNAIL_LOG_WARNING(msg) \
    turbo_snail::plugin::sdk::Logger::warning(msg)

#define TURBOSNAIL_LOG_ERROR(msg) \
    turbo_snail::plugin::sdk::Logger::error(msg)

#define TURBOSNAIL_LOG_DEBUG(msg) \
    turbo_snail::plugin::sdk::Logger::debug(msg)

} // namespace sdk
} // namespace plugin
} // namespace turbo_snail

#endif // TURBOSNAIL_PLUGIN_SDK_HPP