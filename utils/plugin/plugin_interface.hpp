/**
 * @file plugin_interface.hpp
 * @brief Core plugin interface definitions for TurboSnail
 *
 * This file defines the fundamental interfaces that all plugins must implement
 * to be compatible with the TurboSnail plugin system.
 */

#ifndef TURBOSNAIL_PLUGIN_INTERFACE_HPP
#define TURBOSNAIL_PLUGIN_INTERFACE_HPP

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <any>

namespace turbo_snail {
namespace plugin {

/**
 * @brief Plugin version information
 */
struct PluginVersion {
    int major;
    int minor;
    int patch;
    std::string build;

    std::string toString() const;
    bool isCompatible(const PluginVersion& required) const;
};

/**
 * @brief Plugin metadata and capabilities
 */
struct PluginMetadata {
    std::string name;
    std::string description;
    std::string author;
    std::string version;
    std::string minimum_turbosnail_version;
    std::vector<std::string> dependencies;
    std::vector<std::string> supported_file_extensions;
    std::unordered_map<std::string, std::string> capabilities;
    bool requires_gpu = false;
    bool requires_network = false;
    bool requires_admin = false;
};

/**
 * @brief Plugin initialization context
 */
struct PluginContext {
    void* application_instance;
    std::string config_path;
    std::string data_path;
    std::string temp_path;
    PluginVersion host_version;
    std::function<void(const std::string&)> log_callback;
    std::function<void*(const std::string&)> get_service;
};

/**
 * @brief Plugin interface base class
 *
 * All plugins must inherit from this interface and implement its methods.
 */
class IPlugin {
public:
    virtual ~IPlugin() = default;

    // Plugin lifecycle
    virtual bool initialize(const PluginContext& context) = 0;
    virtual void shutdown() = 0;
    virtual bool isInitialized() const = 0;

    // Plugin information
    virtual const PluginMetadata& getMetadata() const = 0;
    virtual PluginVersion getVersion() const = 0;
    virtual std::string getName() const = 0;
    virtual std::string getDescription() const = 0;

    // Plugin capabilities
    virtual bool hasCapability(const std::string& capability) const = 0;
    virtual std::vector<std::string> getCapabilities() const = 0;

    // Plugin configuration
    virtual bool configure(const std::unordered_map<std::string, std::any>& config) = 0;
    virtual std::unordered_map<std::string, std::any> getConfiguration() const = 0;

    // Plugin state
    virtual bool isEnabled() const = 0;
    virtual void setEnabled(bool enabled) = 0;
    virtual bool isActive() const = 0;
};

/**
 * @brief Plugin factory interface
 */
class IPluginFactory {
public:
    virtual ~IPluginFactory() = default;
    virtual std::unique_ptr<IPlugin> createPlugin() = 0;
    virtual void destroyPlugin(IPlugin* plugin) = 0;
    virtual const PluginMetadata& getMetadata() const = 0;
};

/**
 * @brief Plugin registration function type
 */
using PluginRegistrationFunc = IPluginFactory*(*)();

/**
 * @brief Plugin unregistration function type
 */
using PluginUnregistrationFunc = void(*)(IPluginFactory*);

/**
 * @brief File format plugin interface
 */
class IFileFormatPlugin : public IPlugin {
public:
    virtual ~IFileFormatPlugin() = default;

    // File operations
    virtual bool canLoad(const std::string& extension) const = 0;
    virtual bool canSave(const std::string& extension) const = 0;
    virtual std::vector<std::string> getSupportedExtensions() const = 0;
    virtual std::string getFileDescription(const std::string& extension) const = 0;

    // Loading
    virtual bool loadFile(const std::string& filename, std::any& result) = 0;
    virtual bool loadFromMemory(const void* data, size_t size, const std::string& format, std::any& result) = 0;

    // Saving
    virtual bool saveFile(const std::string& filename, const std::any& data) = 0;
    virtual bool saveToMemory(std::vector<uint8_t>& data, const std::string& format, const std::any& input) = 0;

    // Validation
    virtual bool validateFile(const std::string& filename, std::string& error_message) = 0;
    virtual bool validateData(const void* data, size_t size, const std::string& format, std::string& error_message) = 0;
};

/**
 * @brief Tool plugin interface
 */
class IToolPlugin : public IPlugin {
public:
    virtual ~IToolPlugin() = default;

    // Tool information
    virtual std::string getToolName() const = 0;
    virtual std::string getToolCategory() const = 0;
    virtual std::string getToolDescription() const = 0;
    virtual bool hasGUI() const = 0;

    // Tool execution
    virtual bool execute(const std::unordered_map<std::string, std::any>& parameters, std::any& result) = 0;
    virtual bool validateParameters(const std::unordered_map<std::string, std::any>& parameters, std::string& error) = 0;
    virtual std::vector<std::string> getRequiredParameters() const = 0;
    virtual std::vector<std::string> getOptionalParameters() const = 0;

    // Tool state
    virtual void cancel() = 0;
    virtual float getProgress() const = 0;
    virtual bool isRunning() const = 0;
};

/**
 * @brief Settings plugin interface
 */
class ISettingsPlugin : public IPlugin {
public:
    virtual ~ISettingsPlugin() = default;

    // Settings management
    virtual std::vector<std::string> getSettingNames() const = 0;
    virtual std::string getSettingDescription(const std::string& name) const = 0;
    virtual std::any getSetting(const std::string& name) const = 0;
    virtual bool setSetting(const std::string& name, const std::any& value) = 0;
    virtual bool hasSetting(const std::string& name) const = 0;

    // Settings validation
    virtual bool validateSetting(const std::string& name, const std::any& value, std::string& error) const = 0;
    virtual std::vector<std::string> getSettingDependencies(const std::string& name) const = 0;

    // Settings groups
    virtual std::vector<std::string> getSettingGroups() const = 0;
    virtual std::string getSettingGroup(const std::string& name) const = 0;
};

/**
 * @brief Post-processing plugin interface
 */
class IPostProcessPlugin : public IPlugin {
public:
    virtual ~IPostProcessPlugin() = default;

    // Processing capabilities
    virtual bool canProcessGCode() const = 0;
    virtual bool canProcessModel() const = 0;
    virtual std::vector<std::string> getProcessingTypes() const = 0;

    // Processing execution
    virtual bool processGCode(const std::string& input_gcode, std::string& output_gcode,
                            const std::unordered_map<std::string, std::any>& parameters) = 0;
    virtual bool processModel(const std::any& input_model, std::any& output_model,
                            const std::unordered_map<std::string, std::any>& parameters) = 0;

    // Processing parameters
    virtual std::vector<std::string> getParameterNames() const = 0;
    virtual std::string getParameterDescription(const std::string& name) const = 0;
    virtual std::any getParameterValue(const std::string& name) const = 0;
    virtual bool setParameterValue(const std::string& name, const std::any& value) = 0;
};

/**
 * @brief UI plugin interface
 */
class IUIPlugin : public IPlugin {
public:
    virtual ~IUIPlugin() = default;

    // UI component information
    virtual std::string getUIComponentName() const = 0;
    virtual std::string getUIComponentType() const = 0; // "panel", "dialog", "toolbar", "menu"
    virtual bool isDockable() const = 0;
    virtual bool isVisible() const = 0;

    // UI rendering
    virtual void render() = 0;
    virtual void setVisible(bool visible) = 0;
    virtual void setDockLocation(const std::string& location) = 0;

    // UI events
    virtual void onActivate() = 0;
    virtual void onDeactivate() = 0;
    virtual void onResize(int width, int height) = 0;
    virtual bool handleEvent(const std::string& event_type, const std::any& event_data) = 0;
};

/**
 * @brief Printer plugin interface
 */
class IPrinterPlugin : public IPlugin {
public:
    virtual ~IPrinterPlugin() = default;

    // Printer information
    virtual std::string getPrinterName() const = 0;
    virtual std::string getPrinterManufacturer() const = 0;
    virtual std::string getPrinterModel() const = 0;
    virtual std::vector<std::string> getSupportedMaterials() const = 0;

    // Printer capabilities
    virtual bool supportsMultiMaterial() const = 0;
    virtual bool supportsAutoBedLeveling() const = 0;
    virtual bool supportsFlowRateCalibration() const = 0;
    virtual bool supportsPressureAdvance() const = 0;

    // Printer communication
    virtual bool connect(const std::string& connection_string) = 0;
    virtual void disconnect() = 0;
    virtual bool isConnected() const = 0;
    virtual bool sendGCode(const std::string& gcode) = 0;
    virtual bool receiveResponse(std::string& response) = 0;

    // Printer status
    virtual bool getPrinterStatus(std::unordered_map<std::string, std::any>& status) = 0;
    virtual bool getTemperatureData(std::unordered_map<std::string, float>& temperatures) = 0;
    virtual bool getProgressData(float& progress, std::string& current_operation) = 0;
};

} // namespace plugin
} // namespace turbo_snail

// Plugin export macros
#define TURBOSNAIL_PLUGIN_EXPORT extern "C" __declspec(dllexport)

// Plugin registration macros
#define TURBOSNAIL_REGISTER_PLUGIN(PluginClass, FactoryClass) \
    TURBOSNAIL_PLUGIN_EXPORT turbo_snail::plugin::IPluginFactory* createPluginFactory() { \
        return new FactoryClass(); \
    } \
    TURBOSNAIL_PLUGIN_EXPORT void destroyPluginFactory(turbo_snail::plugin::IPluginFactory* factory) { \
        delete factory; \
    } \
    TURBOSNAIL_PLUGIN_EXPORT const char* getPluginName() { \
        return #PluginClass; \
    }

#endif // TURBOSNAIL_PLUGIN_INTERFACE_HPP