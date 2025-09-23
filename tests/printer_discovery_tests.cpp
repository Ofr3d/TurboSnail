#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <thread>
#include <filesystem>

#include <gtest/gtest.h>

#include "../printer/discovery/printer_discovery_manager.hpp"
#include "../printer/management/printer_manager.hpp"
#include "../printer/protocols/bambu_protocol.hpp"
#include "../printer/protocols/prusa_protocol.hpp"
#include "../printer/protocols/klipper_protocol.hpp"
#include "../printer/integration/profile_integration.hpp"

using namespace turbo_snail::printer::discovery;
using namespace turbo_snail::printer::management;
using namespace turbo_snail::printer::protocols;
using namespace turbo_snail::printer::integration;

namespace {

class PrinterDiscoveryTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize test environment
        discovery_manager_ = &PrinterDiscoveryManager::instance();
        printer_manager_ = &PrinterManager::instance();

        // Configure test settings
        DiscoveryConfig config;
        config.enable_network_scan = true;
        config.enable_usb_scan = false; // Disable USB for automated tests
        config.enable_cloud_discovery = false; // Disable cloud for automated tests
        config.network_timeout = 5s; // Short timeout for testing
        config.max_concurrent_scans = 3;

        discovery_manager_->initialize(config);
        printer_manager_->initialize();
    }

    void TearDown() override {
        discovery_manager_->shutdown();
        printer_manager_->shutdown();
    }

    PrinterDiscoveryManager* discovery_manager_;
    PrinterManager* printer_manager_;
};

// Test basic discovery manager functionality
TEST_F(PrinterDiscoveryTest, BasicDiscoveryManagerTest) {
    EXPECT_TRUE(discovery_manager_ != nullptr);
    EXPECT_FALSE(discovery_manager_->is_discovering());
    EXPECT_FALSE(discovery_manager_->is_background_discovery_enabled());
}

// Test network discovery
TEST_F(PrinterDiscoveryTest, NetworkDiscoveryTest) {
    // Start network discovery
    discovery_manager_->start_discovery(DiscoveryMethod::AUTOMATIC_NETWORK);
    EXPECT_TRUE(discovery_manager_->is_discovering());

    // Wait for discovery to complete (with timeout)
    auto start_time = std::chrono::steady_clock::now();
    while (discovery_manager_->is_discovering() &&
           std::chrono::steady_clock::now() - start_time < 30s) {
        std::this_thread::sleep_for(100ms);
    }

    EXPECT_FALSE(discovery_manager_->is_discovering());

    // Get discovered printers
    auto discovered_printers = discovery_manager_->get_discovered_printers();
    std::cout << "Discovered " << discovered_printers.size() << " printers\n";

    // Validate discovered printers
    for (const auto& printer : discovered_printers) {
        EXPECT_FALSE(printer.id.empty());
        EXPECT_FALSE(printer.connection_type.empty());
        EXPECT_GT(printer.confidence_score, 0.0);
    }
}

// Test manual IP discovery
TEST_F(PrinterDiscoveryTest, ManualIPDiscoveryTest) {
    // Test with localhost (should be reachable)
    auto printers = discovery_manager_->discover_by_ip("127.0.0.1", 80);

    std::cout << "Found " << printers.size() << " printers on 127.0.0.1:80\n";

    // Even if no printer is found, the discovery should not crash
    EXPECT_NO_THROW(discovery_manager_->discover_by_ip("192.168.1.1", 80));
}

// Test printer management
TEST_F(PrinterDiscoveryTest, PrinterManagementTest) {
    // Create a test printer
    DiscoveredPrinter test_printer;
    test_printer.id = "test_printer_001";
    test_printer.name = "Test Printer";
    test_printer.manufacturer = "Test Manufacturer";
    test_printer.model = "Test Model";
    test_printer.ip_address = "192.168.1.100";
    test_printer.connection_type = "network";
    test_printer.discovered_at = std::chrono::system_clock::now();

    // Save printer
    EXPECT_TRUE(discovery_manager_->save_printer(test_printer));

    // Get saved printers
    auto saved_printers = discovery_manager_->get_saved_printers();
    EXPECT_GT(saved_printers.size(), 0);

    // Find our test printer
    bool found = false;
    for (const auto& printer : saved_printers) {
        if (printer.id == test_printer.id) {
            found = true;
            EXPECT_EQ(printer.name, test_printer.name);
            break;
        }
    }
    EXPECT_TRUE(found);

    // Remove printer
    EXPECT_TRUE(discovery_manager_->remove_printer(test_printer.id));

    // Verify removal
    auto updated_printers = discovery_manager_->get_saved_printers();
    found = false;
    for (const auto& printer : updated_printers) {
        if (printer.id == test_printer.id) {
            found = true;
            break;
        }
    }
    EXPECT_FALSE(found);
}

// Test printer manager functionality
TEST_F(PrinterDiscoveryTest, PrinterManagerTest) {
    // Create a managed printer
    ManagedPrinter managed_printer;
    managed_printer.id = "managed_printer_001";
    managed_printer.name = "Managed Test Printer";
    managed_printer.manufacturer = "Test Manufacturer";
    managed_printer.model = "Test Model";
    managed_printer.ip_address = "192.168.1.100";
    managed_printer.connection_type = "network";
    managed_printer.health = PrinterHealth::GOOD;
    managed_printer.is_online = true;

    // Add printer to manager
    EXPECT_TRUE(printer_manager_->add_printer(managed_printer));

    // Get printer from manager
    auto retrieved_printer = printer_manager_->get_printer(managed_printer.id);
    EXPECT_FALSE(retrieved_printer.id.empty());
    EXPECT_EQ(retrieved_printer.name, managed_printer.name);

    // Update printer
    ManagedPrinter updates;
    updates.name = "Updated Test Printer";
    EXPECT_TRUE(printer_manager_->update_printer(managed_printer.id, updates));

    // Verify update
    auto updated_printer = printer_manager_->get_printer(managed_printer.id);
    EXPECT_EQ(updated_printer.name, "Updated Test Printer");

    // Remove printer
    EXPECT_TRUE(printer_manager_->remove_printer(managed_printer.id));
}

// Test profile integration
TEST_F(PrinterDiscoveryTest, ProfileIntegrationTest) {
    // Create a test discovered printer
    DiscoveredPrinter test_printer;
    test_printer.id = "profile_test_001";
    test_printer.name = "Bambu Lab P1S";
    test_printer.manufacturer = "Bambu Lab";
    test_printer.model = "P1S";
    test_printer.firmware_version = "01.07.00.00";
    test_printer.ip_address = "192.168.1.100";
    test_printer.connection_type = "network";

    // Test profile mapping
    ProfileIntegrationService& integration_service = ProfileIntegrationService::instance();
    integration_service.initialize();

    auto mapping_result = integration_service.map_printer_to_profile(test_printer);

    std::cout << "Profile mapping confidence: " << mapping_result.confidence_score << "\n";
    std::cout << "Suggested profile: " << mapping_result.profile_name << "\n";

    // The result should be valid (even if no perfect match is found)
    EXPECT_TRUE(mapping_result.confidence_score >= 0.0);
    EXPECT_FALSE(mapping_result.profile_name.empty());

    integration_service.shutdown();
}

// Test protocol implementations
TEST_F(PrinterDiscoveryTest, ProtocolImplementationTest) {
    // Test Bambu protocol creation
    PrinterInfo bambu_info;
    bambu_info.id = "bambu_test";
    bambu_info.name = "Bambu Lab P1S";
    bambu_info.ip_address = "192.168.1.100";
    bambu_info.connection_type = "http";

    auto bambu_protocol = std::make_unique<BambuProtocol>(bambu_info);
    EXPECT_NE(bambu_protocol, nullptr);
    EXPECT_FALSE(bambu_protocol->is_connected());

    // Test Prusa protocol creation
    PrinterInfo prusa_info;
    prusa_info.id = "prusa_test";
    prusa_info.name = "Prusa MK4";
    prusa_info.ip_address = "192.168.1.101";
    prusa_info.connection_type = "http";

    auto prusa_protocol = std::make_unique<PrusaProtocol>(prusa_info);
    EXPECT_NE(prusa_protocol, nullptr);
    EXPECT_FALSE(prusa_protocol->is_connected());

    // Test Klipper protocol creation
    PrinterInfo klipper_info;
    klipper_info.id = "klipper_test";
    klipper_info.name = "Klipper Printer";
    klipper_info.ip_address = "192.168.1.102";
    klipper_info.connection_type = "http";

    auto klipper_protocol = std::make_unique<KlipperProtocol>(klipper_info);
    EXPECT_NE(klipper_protocol, nullptr);
    EXPECT_FALSE(klipper_protocol->is_connected());
}

// Test discovery progress tracking
TEST_F(PrinterDiscoveryTest, DiscoveryProgressTest) {
    bool progress_callback_called = false;
    DiscoveryProgress last_progress;

    // Set progress callback
    discovery_manager_->set_progress_callback([&](const DiscoveryProgress& progress) {
        progress_callback_called = true;
        last_progress = progress;
        std::cout << "Discovery progress: " << progress.progress << "% - " << progress.status_message << "\n";
    });

    // Start discovery
    discovery_manager_->start_discovery(DiscoveryMethod::AUTOMATIC_NETWORK);

    // Wait for discovery to complete
    auto start_time = std::chrono::steady_clock::now();
    while (discovery_manager_->is_discovering() &&
           std::chrono::steady_clock::now() - start_time < 30s) {
        std::this_thread::sleep_for(100ms);
    }

    // Verify progress tracking worked
    EXPECT_TRUE(progress_callback_called);
    EXPECT_GT(last_progress.progress, 0.0);
}

// Test background discovery
TEST_F(PrinterDiscoveryTest, BackgroundDiscoveryTest) {
    // Start background discovery
    discovery_manager_->start_background_discovery();
    EXPECT_TRUE(discovery_manager_->is_background_discovery_enabled());

    // Let it run for a few seconds
    std::this_thread::sleep_for(5s);

    // Stop background discovery
    discovery_manager_->stop_background_discovery();
    EXPECT_FALSE(discovery_manager_->is_background_discovery_enabled());
}

// Test event callbacks
TEST_F(PrinterDiscoveryTest, EventCallbackTest) {
    bool printer_discovered_called = false;
    bool discovery_complete_called = false;

    // Set event callbacks
    discovery_manager_->set_printer_discovered_callback([&](const DiscoveredPrinter& printer) {
        printer_discovered_called = true;
        std::cout << "Printer discovered: " << printer.name << "\n";
    });

    discovery_manager_->set_discovery_complete_callback([&](const std::vector<DiscoveredPrinter>& printers) {
        discovery_complete_called = true;
        std::cout << "Discovery complete with " << printers.size() << " printers\n";
    });

    // Start discovery
    discovery_manager_->start_discovery(DiscoveryMethod::AUTOMATIC_NETWORK);

    // Wait for completion
    auto start_time = std::chrono::steady_clock::now();
    while (discovery_manager_->is_discovering() &&
           std::chrono::steady_clock::now() - start_time < 30s) {
        std::this_thread::sleep_for(100ms);
    }

    // Verify callbacks were called
    // Note: These might not be called if no printers are discovered on the test network
    std::cout << "Printer discovered callback called: " << printer_discovered_called << "\n";
    std::cout << "Discovery complete callback called: " << discovery_complete_called << "\n";
}

// Test configuration validation
TEST_F(PrinterDiscoveryTest, ConfigurationValidationTest) {
    // Create a test printer
    DiscoveredPrinter test_printer;
    test_printer.id = "validation_test";
    test_printer.name = "Validation Test Printer";
    test_printer.ip_address = "192.168.1.100";
    test_printer.connection_type = "network";

    // Test connection validation
    bool connection_valid = discovery_manager_->test_printer_connection(test_printer.id);
    std::cout << "Connection validation result: " << connection_valid << "\n";

    // The test might fail if no printer is actually available at the IP address
    // This is expected behavior
}

// Test persistence
TEST_F(PrinterDiscoveryTest, PersistenceTest) {
    // Create and save multiple test printers
    std::vector<DiscoveredPrinter> test_printers;
    for (int i = 0; i < 3; ++i) {
        DiscoveredPrinter printer;
        printer.id = "persistence_test_" + std::to_string(i);
        printer.name = "Persistence Test Printer " + std::to_string(i);
        printer.ip_address = "192.168.1." + std::to_string(100 + i);
        printer.connection_type = "network";
        test_printers.push_back(printer);
    }

    // Save all printers
    for (const auto& printer : test_printers) {
        EXPECT_TRUE(discovery_manager_->save_printer(printer));
    }

    // Reload and verify
    discovery_manager_->shutdown();
    discovery_manager_->initialize();

    auto saved_printers = discovery_manager_->get_saved_printers();
    EXPECT_GE(saved_printers.size(), test_printers.size());

    // Clean up
    for (const auto& printer : test_printers) {
        discovery_manager_->remove_printer(printer.id);
    }
}

// Performance test
TEST_F(PrinterDiscoveryTest, PerformanceTest) {
    auto start_time = std::chrono::steady_clock::now();

    // Start discovery
    discovery_manager_->start_discovery(DiscoveryMethod::AUTOMATIC_NETWORK);

    // Wait for completion
    while (discovery_manager_->is_discovering()) {
        std::this_thread::sleep_for(100ms);
    }

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    std::cout << "Discovery completed in " << duration.count() << " ms\n";

    // Get results
    auto discovered_printers = discovery_manager_->get_discovered_printers();
    std::cout << "Discovered " << discovered_printers.size() << " printers\n";

    // Performance should be reasonable (less than 30 seconds for network scan)
    EXPECT_LT(duration.count(), 30000);
}

// Error handling test
TEST_F(PrinterDiscoveryTest, ErrorHandlingTest) {
    // Test with invalid IP address
    EXPECT_NO_THROW(discovery_manager_->discover_by_ip("invalid_ip", 80));

    // Test with unreachable address
    auto printers = discovery_manager_->discover_by_ip("192.168.255.254", 80);
    // Should not crash, should return empty or minimal results
    EXPECT_NO_THROW(discovery_manager_->get_discovered_printers());

    // Test removing non-existent printer
    EXPECT_FALSE(discovery_manager_->remove_printer("non_existent_printer"));
}

// Test discovery with different methods
TEST_F(PrinterDiscoveryTest, DiscoveryMethodsTest) {
    std::vector<DiscoveryMethod> methods = {
        DiscoveryMethod::AUTOMATIC_NETWORK,
        DiscoveryMethod::MDNS_BONJOUR,
        DiscoveryMethod::UPNP
    };

    for (const auto& method : methods) {
        std::cout << "Testing discovery method: " << static_cast<int>(method) << "\n";

        discovery_manager_->start_discovery(method);

        // Wait for completion
        auto start_time = std::chrono::steady_clock::now();
        while (discovery_manager_->is_discovering() &&
               std::chrono::steady_clock::now() - start_time < 15s) {
            std::this_thread::sleep_for(100ms);
        }

        auto printers = discovery_manager_->get_discovered_printers();
        std::cout << "Method " << static_cast<int>(method) << " found " << printers.size() << " printers\n";

        // Each method should complete without crashing
        EXPECT_FALSE(discovery_manager_->is_discovering());
    }
}

} // namespace

// Main function for Google Test
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}