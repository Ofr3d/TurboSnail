# TurboSnail Plugin System

## Overview

The TurboSnail Plugin System provides a comprehensive framework for extending the functionality of the TurboSnail 3D slicer through plugins. This system enables developers and users to add new file formats, tools, settings, UI components, and printer support.

## Architecture

### Core Components

1. **Plugin Interface** (`plugin_interface.hpp`)
   - Base interfaces for all plugin types
   - Plugin lifecycle management
   - Inter-plugin communication

2. **Plugin Manager** (`plugin_manager.hpp/.cpp`)
   - Plugin loading and unloading
   - Plugin lifecycle management
   - Service registration and discovery

3. **Plugin SDK** (`sdk/plugin_sdk.hpp/.cpp`)
   - Development utilities and helpers
   - Base classes for plugin development
   - Common functionality implementation

4. **File Format System** (`formats/file_format_plugin.hpp/.cpp`)
   - Specialized system for file format plugins
   - Format validation and conversion
   - File format registry

5. **Plugin UI** (`ui/plugin_management_ui.hpp/.cpp`)
   - Comprehensive management interface
   - Plugin browser and installer
   - Configuration and monitoring tools

## Plugin Types

### 1. File Format Plugins
- Add support for new 3D file formats
- Handle loading, saving, and validation
- Example: `example_file_format_plugin.hpp/.cpp`

### 2. Tool Plugins
- Add custom tools and utilities
- Integrate with the slicing pipeline
- Provide GUI interfaces for tools

### 3. Settings Plugins
- Add new settings and parameters
- Extend configuration options
- Provide validation and presets

### 4. Post-Processing Plugins
- Modify G-code after generation
- Apply optimizations and modifications
- Support custom post-processing workflows

### 5. UI Plugins
- Add custom UI components
- Extend the interface
- Provide new panels and dialogs

### 6. Printer Plugins
- Add support for new printer types
- Handle printer communication
- Provide printer-specific features

## Getting Started

### Creating a Simple Plugin

1. **Include the SDK:**
```cpp
#include "plugin/sdk/plugin_sdk.hpp"
```

2. **Create your plugin class:**
```cpp
class MyPlugin : public turbo_snail::plugin::sdk::BasePlugin {
public:
    MyPlugin() : BasePlugin("MyPlugin", "A simple example plugin") {
        // Register capabilities
        addCapability("example", "Example capability");
    }

protected:
    bool onInitialize() override {
        // Initialize your plugin
        return true;
    }

    void onShutdown() override {
        // Cleanup resources
    }
};
```

3. **Register the plugin:**
```cpp
TURBOSNAIL_REGISTER_PLUGIN_SDK(MyPlugin);
```

### File Format Plugin Example

```cpp
class MyFormatPlugin : public turbo_snail::plugin::formats::FileFormatPlugin {
public:
    MyFormatPlugin() : FileFormatPlugin("MyFormat", "Custom file format") {
        // Register format
        formats::FileFormatInfo info;
        info.name = "My Format";
        info.extension = "myf";
        info.can_load = true;
        info.can_save = true;
        registerFormat(info);
    }

protected:
    bool onLoadFile(const std::string& filename, std::any& result,
                   std::unordered_map<std::string, std::any>& metadata) override {
        // Load file implementation
        return true;
    }

    bool onSaveFile(const std::string& filename, const std::any& data,
                   std::unordered_map<std::string, std::any>& metadata) override {
        // Save file implementation
        return true;
    }
};
```

## Plugin Development

### SDK Features

- **Base Classes:** Pre-built base classes with common functionality
- **Utilities:** File I/O, string manipulation, math functions
- **Logging:** Integrated logging system
- **Configuration:** Built-in configuration management
- **Performance:** Timing and profiling tools
- **Security:** Validation and sanitization helpers

### Plugin Lifecycle

1. **Loading:** Plugin DLL is loaded and validated
2. **Initialization:** Plugin is initialized with context
3. **Activation:** Plugin is enabled and becomes active
4. **Operation:** Plugin performs its functions
5. **Deactivation:** Plugin is disabled
6. **Shutdown:** Plugin is cleaned up
7. **Unloading:** Plugin DLL is unloaded

### Inter-Plugin Communication

Plugins can communicate through:

- **Service Registration:** Register and access services
- **Event System:** Subscribe to and publish events
- **Direct Access:** Access other plugins through the manager

### Security Features

- **Plugin Validation:** Signature verification and compatibility checking
- **Sandboxing:** Optional plugin isolation
- **Permission System:** Granular access control
- **Resource Monitoring:** Track resource usage

## Building Plugins

### Prerequisites

- Windows development environment
- C++17 compatible compiler
- CMake 3.27 or later
- TurboSnail development headers

### Build Process

1. Create your plugin project
2. Include the TurboSnail plugin SDK
3. Implement your plugin functionality
4. Build as a DLL
5. Install in the plugins directory

### Directory Structure

```
plugins/
├── my_plugin/
│   ├── CMakeLists.txt
│   ├── my_plugin.hpp
│   ├── my_plugin.cpp
│   └── resources/
└── README.md
```

### Example CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.27)
project(MyPlugin)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find TurboSnail
find_package(TurboSnail REQUIRED)

# Source files
set(SOURCES
    my_plugin.cpp
)

# Create plugin DLL
add_library(my_plugin SHARED ${SOURCES})

# Link with TurboSnail
target_link_libraries(my_plugin TurboSnail::PluginSDK)

# Install
install(TARGETS my_plugin DESTINATION plugins)
```

## Plugin Management UI

### Features

- **Plugin Browser:** Browse and install plugins
- **Configuration:** Configure plugin settings
- **Monitoring:** Monitor plugin performance
- **Security:** Manage plugin permissions
- **Updates:** Check for and install updates

### Access

The plugin management UI is accessible through:
- **Menu:** Plugins → Plugin Manager
- **Keyboard:** Ctrl+Shift+P (configurable)

## Best Practices

### Plugin Development

1. **Use the SDK:** Leverage provided base classes and utilities
2. **Error Handling:** Implement robust error handling
3. **Resource Management:** Clean up resources properly
4. **Performance:** Monitor and optimize performance
5. **Security:** Follow security guidelines

### Plugin Distribution

1. **Package:** Include all necessary files
2. **Document:** Provide clear documentation
3. **Test:** Test thoroughly before distribution
4. **Version:** Use semantic versioning
5. **Sign:** Digitally sign your plugins

### User Experience

1. **Intuitive:** Make plugins easy to use
2. **Responsive:** Provide feedback and progress
3. **Stable:** Ensure plugin stability
4. **Compatible:** Maintain compatibility
5. **Supported:** Provide user support

## Troubleshooting

### Common Issues

1. **Plugin Loading Failures:**
   - Check plugin compatibility
   - Verify dependencies
   - Review error logs

2. **Performance Issues:**
   - Monitor resource usage
   - Optimize algorithms
   - Use profiling tools

3. **Security Warnings:**
   - Verify plugin signatures
   - Review permissions
   - Check for malware

### Debugging

- Use the built-in logging system
- Enable debug output in the plugin manager
- Use performance profiling tools
- Check plugin compatibility

## API Reference

### Core Interfaces

- `IPlugin`: Base plugin interface
- `IPluginFactory`: Plugin factory interface
- `IFileFormatPlugin`: File format plugin interface
- `IToolPlugin`: Tool plugin interface
- `ISettingsPlugin`: Settings plugin interface
- `IPostProcessPlugin`: Post-processing plugin interface
- `IUIPlugin`: UI plugin interface
- `IPrinterPlugin`: Printer plugin interface

### SDK Classes

- `BasePlugin`: Base class for plugin development
- `PluginManager`: Plugin management system
- `FileFormatPlugin`: File format plugin base class
- `ConfigHelper`: Configuration management
- `FileHelper`: File operation utilities
- `Logger`: Logging system
- `Profiler`: Performance profiling

### UI Components

- `PluginManagementUI`: Main management interface
- `PluginBrowser`: Plugin browsing and installation
- `PluginInstaller`: Plugin installation tools
- `PluginConfigEditor`: Configuration editor
- `PluginStatusMonitor`: Status monitoring

## Contributing

### Development Guidelines

1. **Follow Standards:** Adhere to coding standards
2. **Document:** Provide comprehensive documentation
3. **Test:** Write thorough tests
4. **Review:** Submit for code review
5. **Maintain:** Keep plugins updated

### Community Support

- **Documentation:** Maintain current documentation
- **Support:** Provide user support
- **Feedback:** Collect and address feedback
- **Updates:** Release regular updates
- **Compatibility:** Maintain compatibility

## License

The TurboSnail Plugin System is released under the MIT License. See the LICENSE file for details.

## Support

For support and questions:
- **Documentation:** Check the documentation
- **Issues:** Report bugs on GitHub
- **Community:** Join the community forums
- **Contact:** Contact the development team

---

**Note:** This plugin system is designed to be extensible and secure. Always follow security best practices when developing and using plugins.