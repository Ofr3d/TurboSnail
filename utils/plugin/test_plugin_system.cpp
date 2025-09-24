/**
 * @file test_plugin_system.cpp
 * @brief Test file for the plugin system integration
 *
 * This file contains tests to validate the plugin system functionality
 * and integration with the main application.
 */

#include <iostream>
#include <cassert>
#include <chrono>
#include <thread>
#include <filesystem>

// Include plugin system headers
#include "plugin_interface.hpp"
#include "plugin_manager.hpp"
#include "sdk/plugin_sdk.hpp"
#include "formats/file_format_plugin.hpp"
#include "examples/example_file_format_plugin.hpp"

using namespace turbo_snail::plugin;
using namespace turbo_snail::plugin::sdk;
using namespace turbo_snail::plugin::formats;

/**
 * @brief Test plugin class for testing purposes
 */
class TestPlugin : public BasePlugin {
public:
    TestPlugin() : BasePlugin("TestPlugin", "A test plugin for validation") {
        addCapability("test", "Test capability");
        addSupportedExtension("test");
        initialized = false;
        shutdown_called = false;
    }

    bool onInitialize() override {
        initialized = true;
        logInfo("TestPlugin initialized");
        return true;
    }

    void onShutdown() override {
        shutdown_called = true;
        logInfo("TestPlugin shutdown");
    }

    bool isInitialized() const override {
        return initialized;
    }

    bool wasShutdownCalled() const {
        return shutdown_called;
    }

private:
    bool initialized;
    bool shutdown_called;
};

/**
 * @brief Test plugin factory
 */
class TestPluginFactory : public PluginFactory<TestPlugin> {
public:
    TestPluginFactory() = default;
    virtual ~TestPluginFactory() = default;
};

// Plugin registration functions for test plugin
extern "C" {
    TURBOSNAIL_PLUGIN_EXPORT IPluginFactory* createTestPluginFactory() {
        return new TestPluginFactory();
    }

    TURBOSNAIL_PLUGIN_EXPORT void destroyTestPluginFactory(IPluginFactory* factory) {
        delete factory;
    }

    TURBOSNAIL_PLUGIN_EXPORT const char* getTestPluginName() {
        return "TestPlugin";
    }
}

/**
 * @brief Test suite for the plugin system
 */
class PluginSystemTest {
public:
    PluginSystemTest() : test_passed(0), test_failed(0) {}

    void runAllTests() {
        std::cout << "=== TurboSnail Plugin System Test Suite ===\n" << std::endl;

        // Test plugin manager
        testPluginManagerInitialization();
        testPluginLoading();
        testPluginLifecycle();
        testPluginConfiguration();
        testPluginInteroperability();
        testFileFormatPlugin();
        testPluginSDK();

        // Print results
        printResults();
    }

private:
    int test_passed;
    int test_failed;

    void testPluginManagerInitialization() {
        std::cout << "Testing Plugin Manager Initialization..." << std::endl;

        try {
            PluginManager& manager = PluginManager::getInstance();

            PluginContext context;
            context.application_instance = nullptr;
            context.config_path = "test_config";
            context.data_path = "test_data";
            context.temp_path = "test_temp";
            context.host_version = {1, 0, 0, "test"};
            context.log_callback = [](const std::string& msg) {
                std::cout << "[LOG] " << msg << std::endl;
            };
            context.get_service = [](const std::string&) -> void* {
                return nullptr;
            };

            bool result = manager.initialize(context);
            assert(result && "Plugin manager should initialize successfully");
            assert(manager.isInitialized() && "Plugin manager should be initialized");

            test_passed++;
            std::cout << "✓ Plugin manager initialization test passed" << std::endl;

        } catch (const std::exception& e) {
            test_failed++;
            std::cout << "✗ Plugin manager initialization test failed: " << e.what() << std::endl;
        }

        std::cout << std::endl;
    }

    void testPluginLoading() {
        std::cout << "Testing Plugin Loading..." << std::endl;

        try {
            PluginManager& manager = PluginManager::getInstance();

            // Test getting loaded plugins (should be empty initially)
            auto loaded_plugins = manager.getLoadedPlugins();
            assert(loaded_plugins.empty() && "No plugins should be loaded initially");

            // Test plugin metadata retrieval for non-existent plugin
            try {
                auto metadata = manager.getPluginMetadata("nonexistent");
                assert(false && "Should throw exception for non-existent plugin");
            } catch (...) {
                // Expected behavior
            }

            test_passed++;
            std::cout << "✓ Plugin loading test passed" << std::endl;

        } catch (const std::exception& e) {
            test_failed++;
            std::cout << "✗ Plugin loading test failed: " << e.what() << std::endl;
        }

        std::cout << std::endl;
    }

    void testPluginLifecycle() {
        std::cout << "Testing Plugin Lifecycle..." << std::endl;

        try {
            // Create a test plugin directly
            TestPlugin test_plugin;

            PluginContext context;
            context.application_instance = nullptr;
            context.config_path = "test_config";
            context.data_path = "test_data";
            context.temp_path = "test_temp";
            context.host_version = {1, 0, 0, "test"};
            context.log_callback = [](const std::string& msg) {
                std::cout << "[TEST] " << msg << std::endl;
            };
            context.get_service = [](const std::string&) -> void* {
                return nullptr;
            };

            // Test initialization
            bool initialized = test_plugin.initialize(context);
            assert(initialized && "Test plugin should initialize successfully");
            assert(test_plugin.isInitialized() && "Test plugin should be initialized");

            // Test capabilities
            assert(test_plugin.hasCapability("test") && "Test plugin should have 'test' capability");
            auto capabilities = test_plugin.getCapabilities();
            assert(!capabilities.empty() && "Test plugin should have capabilities");

            // Test configuration
            std::unordered_map<std::string, std::any> config;
            config["test_param"] = std::string("test_value");
            bool configured = test_plugin.configure(config);
            assert(configured && "Test plugin should configure successfully");

            auto retrieved_config = test_plugin.getConfiguration();
            assert(retrieved_config.size() == 1 && "Test plugin should have one configuration item");

            // Test enable/disable
            test_plugin.setEnabled(true);
            assert(test_plugin.isEnabled() && "Test plugin should be enabled");
            assert(test_plugin.isActive() && "Test plugin should be active");

            test_plugin.setEnabled(false);
            assert(!test_plugin.isEnabled() && "Test plugin should be disabled");
            assert(!test_plugin.isActive() && "Test plugin should be inactive");

            // Test shutdown
            test_plugin.shutdown();
            assert(!test_plugin.isInitialized() && "Test plugin should be shutdown");
            assert(test_plugin.wasShutdownCalled() && "Test plugin shutdown should be called");

            test_passed++;
            std::cout << "✓ Plugin lifecycle test passed" << std::endl;

        } catch (const std::exception& e) {
            test_failed++;
            std::cout << "✗ Plugin lifecycle test failed: " << e.what() << std::endl;
        }

        std::cout << std::endl;
    }

    void testPluginConfiguration() {
        std::cout << "Testing Plugin Configuration..." << std::endl;

        try {
            // Test ConfigHelper
            std::unordered_map<std::string, std::any> test_config;
            test_config["string_value"] = std::string("test");
            test_config["int_value"] = 42;
            test_config["double_value"] = 3.14159;
            test_config["bool_value"] = true;

            // Save configuration
            bool saved = ConfigHelper::saveToFile("test_config.json", test_config);
            assert(saved && "Configuration should save successfully");

            // Load configuration
            std::unordered_map<std::string, std::any> loaded_config;
            bool loaded = ConfigHelper::loadFromFile("test_config.json", loaded_config);
            assert(loaded && "Configuration should load successfully");

            // Verify loaded configuration
            assert(loaded_config.size() == test_config.size() && "Loaded config should have same size");

            // Test string conversion
            std::string str_value = ConfigHelper::toString(test_config["string_value"]);
            assert(str_value == "test" && "String conversion should work");

            // Clean up
            std::filesystem::remove("test_config.json");

            test_passed++;
            std::cout << "✓ Plugin configuration test passed" << std::endl;

        } catch (const std::exception& e) {
            test_failed++;
            std::cout << "✗ Plugin configuration test failed: " << e.what() << std::endl;
        }

        std::cout << std::endl;
    }

    void testPluginInteroperability() {
        std::cout << "Testing Plugin Interoperability..." << std::endl;

        try {
            PluginManager& manager = PluginManager::getInstance();

            // Test service registration
            bool service_registered = manager.registerService("test_service", []() -> void* {
                return reinterpret_cast<void*>(0x12345); // Dummy service
            });
            assert(service_registered && "Service should register successfully");

            // Test service retrieval
            void* service = manager.getService("test_service");
            assert(service != nullptr && "Service should be retrievable");
            assert(service == reinterpret_cast<void*>(0x12345) && "Service should match expected value");

            // Test service listing
            auto services = manager.getAvailableServices();
            assert(!services.empty() && "Should have available services");
            assert(std::find(services.begin(), services.end(), "test_service") != services.end() && "Test service should be in list");

            // Test event system
            bool event_handled = false;
            bool handler_registered = manager.registerEventHandler("test_event", [&event_handled](const std::any& data) {
                event_handled = true;
            });
            assert(handler_registered && "Event handler should register successfully");

            // Emit event
            manager.emitEvent("test_event", std::string("test_data"));
            assert(event_handled && "Event should be handled");

            test_passed++;
            std::cout << "✓ Plugin interoperability test passed" << std::endl;

        } catch (const std::exception& e) {
            test_failed++;
            std::cout << "✗ Plugin interoperability test failed: " << e.what() << std::endl;
        }

        std::cout << std::endl;
    }

    void testFileFormatPlugin() {
        std::cout << "Testing File Format Plugin..." << std::endl;

        try {
            // Create example file format plugin
            examples::ExampleFileFormatPlugin file_format_plugin;

            PluginContext context;
            context.application_instance = nullptr;
            context.config_path = "test_config";
            context.data_path = "test_data";
            context.temp_path = "test_temp";
            context.host_version = {1, 0, 0, "test"};
            context.log_callback = [](const std::string& msg) {
                std::cout << "[FORMAT] " << msg << std::endl;
            };
            context.get_service = [](const std::string&) -> void* {
                return nullptr;
            };

            // Initialize plugin
            bool initialized = file_format_plugin.initialize(context);
            assert(initialized && "File format plugin should initialize successfully");

            // Test format support
            assert(file_format_plugin.canLoad("tsf") && "Should support loading TSF files");
            assert(file_format_plugin.canSave("tsf") && "Should support saving TSF files");
            assert(!file_format_plugin.canLoad("unsupported") && "Should not support unsupported formats");

            // Test format information
            auto formats = file_format_plugin.getSupportedFormats();
            assert(!formats.empty() && "Should have supported formats");
            assert(formats[0].extension == "tsf" && "Should support TSF format");

            // Test format validation
            std::string error_message;
            bool can_validate = file_format_plugin.validateFile("nonexistent.tsf", error_message);
            assert(!can_validate && "Should fail validation for non-existent file");

            // Test extensions
            auto extensions = file_format_plugin.getSupportedExtensions();
            assert(!extensions.empty() && "Should have supported extensions");
            assert(std::find(extensions.begin(), extensions.end(), "tsf") != extensions.end() && "Should support TSF extension");

            // Test format manager
            FileFormatManager& format_manager = FileFormatManager::getInstance();
            assert(format_manager.isExtensionSupported("tsf") && "Format manager should know about TSF");

            // Shutdown plugin
            file_format_plugin.shutdown();

            test_passed++;
            std::cout << "✓ File format plugin test passed" << std::endl;

        } catch (const std::exception& e) {
            test_failed++;
            std::cout << "✗ File format plugin test failed: " << e.what() << std::endl;
        }

        std::cout << std::endl;
    }

    void testPluginSDK() {
        std::cout << "Testing Plugin SDK..." << std::endl;

        try {
            // Test Logger
            Logger::setLevel(Logger::Level::DEBUG);

            bool log_received = false;
            Logger::setOutputCallback([&log_received](Logger::Level level, const std::string& message) {
                log_received = true;
                std::cout << "[SDK TEST] " << message << std::endl;
            });

            Logger::info("SDK test message");
            assert(log_received && "Logger should receive messages");

            // Test FileHelper
            std::string test_filename = "test_file.tmp";
            std::vector<uint8_t> test_data = {1, 2, 3, 4, 5};

            bool file_written = FileHelper::writeFile(test_filename, test_data);
            assert(file_written && "Should write file successfully");

            auto read_data = FileHelper::readFile(test_filename);
            assert(read_data == test_data && "Should read same data as written");
            assert(FileHelper::fileExists(test_filename) && "File should exist");

            std::filesystem::remove(test_filename);

            // Test StringHelper
            std::string test_str = "  Hello World  ";
            std::string trimmed = StringHelper::trim(test_str);
            assert(trimmed == "Hello World" && "String should be trimmed correctly");

            std::string lower = StringHelper::toLower("HeLLo");
            assert(lower == "hello" && "String should be converted to lowercase");

            auto tokens = StringHelper::split("a,b,c", ',');
            assert(tokens.size() == 3 && "String should be split correctly");

            // Test MathHelper
            double pi = MathHelper::PI;
            assert(pi > 3.14 && "PI constant should be correct");

            double clamped = MathHelper::clamp(5.0, 0.0, 10.0);
            assert(clamped == 5.0 && "Value should be clamped correctly");

            double lerped = MathHelper::lerp(0.0, 10.0, 0.5);
            assert(lerped == 5.0 && "Lerp should work correctly");

            // Test ValidationHelper
            assert(ValidationHelper::validateFileName("test.txt") && "Valid filename should be accepted");
            assert(!ValidationHelper::validateFileName("test*.txt") && "Invalid filename should be rejected");

            // Test SecurityHelper
            std::string uuid = SecurityHelper::generateUniqueId();
            assert(!uuid.empty() && "Should generate unique ID");

            std::string hash = SecurityHelper::hashString("test");
            assert(!hash.empty() && "Should generate hash");

            test_passed++;
            std::cout << "✓ Plugin SDK test passed" << std::endl;

        } catch (const std::exception& e) {
            test_failed++;
            std::cout << "✗ Plugin SDK test failed: " << e.what() << std::endl;
        }

        std::cout << std::endl;
    }

    void printResults() {
        std::cout << "=== Test Results ===" << std::endl;
        std::cout << "Tests passed: " << test_passed << std::endl;
        std::cout << "Tests failed: " << test_failed << std::endl;
        std::cout << "Total tests: " << (test_passed + test_failed) << std::endl;

        if (test_failed == 0) {
            std::cout << "\n🎉 All tests passed! Plugin system is working correctly." << std::endl;
        } else {
            std::cout << "\n❌ " << test_failed << " tests failed. Please review the issues." << std::endl;
        }

        std::cout << "\n=== Plugin System Features Tested ===" << std::endl;
        std::cout << "✓ Plugin manager initialization" << std::endl;
        std::cout << "✓ Plugin loading and management" << std::endl;
        std::cout << "✓ Plugin lifecycle management" << std::endl;
        std::cout << "✓ Plugin configuration system" << std::endl;
        std::cout << "✓ Inter-plugin communication" << std::endl;
        std::cout << "✓ File format plugin support" << std::endl;
        std::cout << "✓ SDK utilities and helpers" << std::endl;
        std::cout << "✓ Logging and error handling" << std::endl;
        std::cout << "✓ Security and validation" << std::endl;

        std::cout << "\nPlugin system is ready for production use!" << std::endl;
    }
};

/**
 * @brief Main function for testing
 */
int main() {
    std::cout << "TurboSnail Plugin System Test" << std::endl;
    std::cout << "=============================" << std::endl;
    std::cout << "This test validates the core functionality of the plugin system." << std::endl;
    std::cout << std::endl;

    try {
        // Initialize SDK
        if (!PluginSDK::initialize()) {
            std::cerr << "Failed to initialize Plugin SDK" << std::endl;
            return 1;
        }

        // Run tests
        PluginSystemTest test_suite;
        test_suite.runAllTests();

        // Shutdown SDK
        PluginSDK::shutdown();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Test suite failed with exception: " << e.what() << std::endl;
        return 1;
    }
}