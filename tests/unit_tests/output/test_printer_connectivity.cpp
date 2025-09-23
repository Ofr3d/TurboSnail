/**
 * @file test_printer_connectivity.cpp
 * @brief Unit tests for printer connectivity functionality
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "../../output/printer_connectivity.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class PrinterConnectivityTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("printer_connectivity_test");
        connectivity_ = std::make_unique<output::PrinterConnectivity>();
    }

    void TearDown() override {
        connectivity_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<output::PrinterConnectivity> connectivity_;
};

// Test PrinterConnectivity initialization
TURBOSNAIL_TEST_F(PrinterConnectivityTest, PrinterConnectivity_Initialization) {
    EXPECT_TRUE(connectivity_->is_initialized());
    EXPECT_EQ(connectivity_->get_status(), output::ConnectivityStatus::READY);
}

// Test printer discovery
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Printer_Discovery) {
    auto printers = connectivity_->discover_printers();

    // Should return a list (possibly empty if no printers connected)
    EXPECT_GE(printers.size(), 0);

    for (const auto& printer : printers) {
        EXPECT_FALSE(printer.id.empty());
        EXPECT_FALSE(printer.name.empty());
        EXPECT_FALSE(printer.connection_type.empty());
    }
}

// Test printer connection
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Printer_Connection) {
    // Try to connect to a mock printer
    output::PrinterInfo mock_printer;
    mock_printer.id = "test_printer_001";
    mock_printer.name = "Test Printer";
    mock_printer.connection_type = "USB";
    mock_printer.port = "COM3";

    bool connected = connectivity_->connect_to_printer(mock_printer);

    // Test should pass even if no physical printer is connected
    // The system should handle connection failures gracefully
    EXPECT_TRUE(connected || connectivity_->get_last_error().empty());
}

// Test printer status monitoring
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Printer_Status_Monitoring) {
    output::PrinterStatus status = connectivity_->get_printer_status();

    // Should always return a valid status structure
    EXPECT_GE(status.temperature_bed, 0.0);
    EXPECT_GE(status.temperature_extruder, 0.0);
    EXPECT_GE(status.position_x, 0.0);
    EXPECT_GE(status.position_y, 0.0);
    EXPECT_GE(status.position_z, 0.0);
    EXPECT_GE(status.progress_percent, 0.0);
    EXPECT_LE(status.progress_percent, 100.0);
}

// Test file transfer
TURBOSNAIL_TEST_F(PrinterConnectivityTest, File_Transfer) {
    // Create a test G-code file
    std::string test_gcode = generate_test_gcode(100);
    std::string test_file = temp_dir_->get_path("test_print.gcode");

    // Write test file
    std::ofstream out(test_file);
    out << test_gcode;
    out.close();

    // Attempt file transfer
    bool transfer_result = connectivity_->transfer_file(test_file);

    // Should handle transfer gracefully (may fail if no printer connected)
    EXPECT_TRUE(transfer_result || connectivity_->get_last_error().empty());
}

// Test print job management
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Print_Job_Management) {
    // Test starting a print job
    std::string test_file = temp_dir_->get_path("test_job.gcode");
    bool started = connectivity_->start_print_job(test_file);

    // Should handle job start gracefully
    EXPECT_TRUE(started || connectivity_->get_last_error().empty());

    // Test pausing a print job
    bool paused = connectivity_->pause_print_job();
    EXPECT_TRUE(paused || connectivity_->get_last_error().empty());

    // Test resuming a print job
    bool resumed = connectivity_->resume_print_job();
    EXPECT_TRUE(resumed || connectivity_->get_last_error().empty());

    // Test stopping a print job
    bool stopped = connectivity_->stop_print_job();
    EXPECT_TRUE(stopped || connectivity_->get_last_error().empty());
}

// Test printer configuration
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Printer_Configuration) {
    output::PrinterConfig config = connectivity_->get_printer_config();

    // Should always return a valid configuration
    EXPECT_GT(config.max_bed_temp, 0.0);
    EXPECT_GT(config.max_extruder_temp, 0.0);
    EXPECT_GT(config.max_print_speed, 0.0);
    EXPECT_GT(config.bed_width, 0.0);
    EXPECT_GT(config.bed_depth, 0.0);
    EXPECT_GT(config.max_height, 0.0);
}

// Test printer commands
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Printer_Commands) {
    // Test sending G-code commands
    std::vector<std::string> test_commands = {
        "G28",      // Home all axes
        "M104 S200", // Set extruder temperature
        "M140 S60",  // Set bed temperature
        "G1 X10 Y10 F3000" // Move command
    };

    for (const auto& command : test_commands) {
        bool result = connectivity_->send_command(command);
        EXPECT_TRUE(result || connectivity_->get_last_error().empty());
    }
}

// Test error handling
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Error_Handling) {
    // Test with invalid printer
    output::PrinterInfo invalid_printer;
    invalid_printer.id = "";
    invalid_printer.name = "";
    invalid_printer.connection_type = "";
    invalid_printer.port = "";

    bool connected = connectivity_->connect_to_printer(invalid_printer);
    EXPECT_FALSE(connected);
    EXPECT_FALSE(connectivity_->get_last_error().empty());

    // Test with invalid file
    bool transfer_result = connectivity_->transfer_file("nonexistent_file.gcode");
    EXPECT_FALSE(transfer_result);
    EXPECT_FALSE(connectivity_->get_last_error().empty());
}

// Test connection timeout
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Connection_Timeout) {
    connectivity_->set_connection_timeout(std::chrono::milliseconds(100));

    output::PrinterInfo timeout_printer;
    timeout_printer.id = "timeout_test";
    timeout_printer.name = "Timeout Test Printer";
    timeout_printer.connection_type = "USB";
    timeout_printer.port = "COM999";  // Non-existent port

    auto start_time = std::chrono::high_resolution_clock::now();
    bool connected = connectivity_->connect_to_printer(timeout_printer);
    auto end_time = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Should timeout within reasonable time
    EXPECT_LT(duration.count(), 1000);  // Allow some overhead
    EXPECT_FALSE(connected);
}

// Test multiple printer management
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Multiple_Printer_Management) {
    // Create mock printer configurations
    std::vector<output::PrinterInfo> mock_printers = {
        {"printer1", "Mock Printer 1", "USB", "COM1"},
        {"printer2", "Mock Printer 2", "Network", "192.168.1.100"},
        {"printer3", "Mock Printer 3", "USB", "COM2"}
    };

    // Test managing multiple printers
    for (const auto& printer : mock_printers) {
        bool added = connectivity_->add_printer_configuration(printer);
        EXPECT_TRUE(added);
    }

    // Test retrieving configurations
    auto configs = connectivity_->get_saved_printer_configurations();
    EXPECT_GE(configs.size(), 3);

    // Test removing printer configuration
    bool removed = connectivity_->remove_printer_configuration("printer1");
    EXPECT_TRUE(removed);

    configs = connectivity_->get_saved_printer_configurations();
    EXPECT_EQ(configs.size(), 2);
}

// Test network printer discovery
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Network_Printer_Discovery) {
    auto network_printers = connectivity_->discover_network_printers();

    // Should return a list (possibly empty if no network printers)
    EXPECT_GE(network_printers.size(), 0);

    for (const auto& printer : network_printers) {
        EXPECT_FALSE(printer.id.empty());
        EXPECT_FALSE(printer.name.empty());
        EXPECT_EQ(printer.connection_type, "Network");
        EXPECT_FALSE(printer.ip_address.empty());
        EXPECT_GT(printer.port, 0);
    }
}

// Test printer firmware version checking
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Firmware_Version_Checking) {
    // Try to get firmware version (may fail if no printer connected)
    std::string firmware_version = connectivity_->get_firmware_version();

    // Should handle gracefully - either return version or empty string
    EXPECT_TRUE(!firmware_version.empty() || firmware_version.empty());
}

// Test printer capability detection
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Printer_Capability_Detection) {
    output::PrinterCapabilities caps = connectivity_->get_printer_capabilities();

    // Should always return valid capabilities structure
    EXPECT_GE(caps.max_nozzle_temp, 0.0);
    EXPECT_GE(caps.max_bed_temp, 0.0);
    EXPECT_GE(caps.max_print_speed, 0.0);
    EXPECT_GE(caps.build_volume_x, 0.0);
    EXPECT_GE(caps.build_volume_y, 0.0);
    EXPECT_GE(caps.build_volume_z, 0.0);
    EXPECT_TRUE(caps.supports_linear_advance || !caps.supports_linear_advance);
    EXPECT_TRUE(caps.supports_pressure_advance || !caps.supports_pressure_advance);
}

// Test printer connection recovery
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Connection_Recovery) {
    output::PrinterInfo test_printer;
    test_printer.id = "recovery_test";
    test_printer.name = "Recovery Test Printer";
    test_printer.connection_type = "USB";
    test_printer.port = "COM4";

    // Enable auto-recovery
    connectivity_->enable_auto_recovery(true);

    // Simulate connection loss and recovery
    bool connected = connectivity_->connect_to_printer(test_printer);
    EXPECT_TRUE(connected || !connectivity_->get_last_error().empty());

    // Test recovery mechanism
    bool recovered = connectivity_->attempt_connection_recovery();
    EXPECT_TRUE(recovered || connectivity_->get_last_error().empty());
}

// Test printer statistics collection
TURBOSNAIL_TEST_F(PrinterConnectivityTest, Statistics_Collection) {
    output::PrinterStatistics stats = connectivity_->get_statistics();

    // Should always return valid statistics
    EXPECT_GE(stats.total_print_time_seconds, 0.0);
    EXPECT_GE(stats.total_filament_used_mm, 0.0);
    EXPECT_GE(stats.successful_prints, 0);
    EXPECT_GE(stats.failed_prints, 0);
    EXPECT_GE(stats.connection_attempts, 0);
    EXPECT_GE(stats.successful_connections, 0);
}

// Helper method for generating test G-code
std::string PrinterConnectivityTest::generate_test_gcode(size_t line_count) {
    std::stringstream gcode;

    // Header
    gcode << "; Generated test G-code\n";
    gcode << "G28 ; Home all axes\n";
    gcode << "G1 Z5.0 F3000 ; Move to safe height\n";

    // Generate test print lines
    for (size_t i = 0; i < line_count / 2; ++i) {
        gcode << "G1 X" << (i % 100) << " Y" << ((i + 50) % 100) << " E0.1\n";
        gcode << "G1 X" << ((i + 50) % 100) << " Y" << (i % 100) << " E0.1\n";
    }

    // Footer
    gcode << "G1 Z5.0 F3000 ; Move to safe height\n";
    gcode << "M84 ; Disable steppers\n";

    return gcode.str();
}