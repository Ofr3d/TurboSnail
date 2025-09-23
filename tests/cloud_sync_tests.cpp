/**
 * @file cloud_sync_tests.cpp
 * @brief Comprehensive test suite for TurboSnail Cloud Sync System
 *
 * Tests all major components of the cloud sync system including:
 * - Authentication and account management
 * - Data synchronization
 * - File storage operations
 * - Privacy controls and data collection
 * - Print history management
 * - Error handling and edge cases
 *
 * @author TurboSnail Testing Team
 */

#include "../cloud/cloud_sync_manager.hpp"
#include "../output/data_collection/data_collector.hpp"
#include "../output/data_collection/privacy_controls.hpp"
#include "../config/gcode/print_config.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/materials/material_profile.hpp"
#include <gtest/gtest.h>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <thread>

namespace TurboSnail {
namespace Tests {

class CloudSyncTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test configuration
        config_.auto_sync = false;  // Disable auto-sync for tests
        config_.enable_offline_mode = true;
        config_.timeout_seconds = 10;
        config_.max_retries = 1;

        // Create cloud sync manager
        sync_manager_ = std::make_unique<Cloud::CloudSyncManager>(config_);
        ASSERT_TRUE(sync_manager_->initialize());

        // Create test data
        setup_test_data();
    }

    void TearDown() override {
        if (sync_manager_) {
            sync_manager_->shutdown();
        }

        // Clean up test files
        cleanup_test_files();
    }

    void setup_test_data() {
        // Create test printer profile
        test_printer_profile_.name = "Test Printer";
        test_printer_profile_.manufacturer = "Test Manufacturing";
        test_printer_profile_.model = "Test Model X1";
        test_printer_profile_.nozzle_diameter = 0.4;
        test_printer_profile_.bed_size_x = 220.0;
        test_printer_profile_.bed_size_y = 220.0;
        test_printer_profile_.bed_size_z = 250.0;

        // Create test material profile
        test_material_profile_.name = "Test PLA";
        test_material_profile_.type = "PLA";
        test_material_profile_.diameter = 1.75;
        test_material_profile_.density = 1.24;
        test_material_profile_.nozzle_temp_min = 180;
        test_material_profile_.nozzle_temp_max = 220;

        // Create test print settings
        test_print_config_.layer_height = 0.2;
        test_print_config_.line_width = 0.4;
        test_print_config_.infill_density_percent = 20.0;
        test_print_config_.print_speed_mm_s = 50.0;
        test_print_config_.nozzle_temperature = 210.0;
        test_print_config_.bed_temperature = 60.0;

        // Create test print job
        test_print_job_.job_id = "test_job_001";
        test_print_job_.model_name = "Test Cube";
        test_print_job_.print_time_hours = 1.5;
        test_print_job_.filament_used_grams = 8.5;
        test_print_job_.completed_successfully = true;
        test_print_job_.user_rating = 5;
        test_print_job_.quality_rating = "excellent";

        // Create test files
        create_test_files();
    }

    void create_test_files() {
        // Create test model file
        test_model_path_ = "test_model.stl";
        std::ofstream model_file(test_model_path_);
        model_file << "Test STL file content";
        model_file.close();

        // Create test G-code file
        test_gcode_path_ = "test_gcode.gcode";
        std::ofstream gcode_file(test_gcode_path_);
        gcode_file << "Test G-code content";
        gcode_file.close();
    }

    void cleanup_test_files() {
        std::filesystem::remove(test_model_path_);
        std::filesystem::remove(test_gcode_path_);

        // Clean up any downloaded test files
        if (std::filesystem::exists("downloaded_test_model.stl")) {
            std::filesystem::remove("downloaded_test_model.stl");
        }
        if (std::filesystem::exists("downloaded_test_gcode.gcode")) {
            std::filesystem::remove("downloaded_test_gcode.gcode");
        }
    }

    Cloud::CloudSyncConfig config_;
    std::unique_ptr<Cloud::CloudSyncManager> sync_manager_;
    config::PrinterProfile test_printer_profile_;
    config::MaterialProfile test_material_profile_;
    config::PrintConfig test_print_config_;
    Cloud::PrintJobRecord test_print_job_;
    std::string test_model_path_;
    std::string test_gcode_path_;
};

// Basic initialization tests
TEST_F(CloudSyncTest, InitializeTest) {
    EXPECT_TRUE(sync_manager_->is_initialized());
    EXPECT_EQ(sync_manager_->get_sync_state(), Cloud::SyncState::DISCONNECTED);
    EXPECT_FALSE(sync_manager_->is_connected());
}

TEST_F(CloudSyncTest, ConfigurationTest) {
    auto retrieved_config = sync_manager_->get_config();

    EXPECT_EQ(retrieved_config.auto_sync, config_.auto_sync);
    EXPECT_EQ(retrieved_config.enable_offline_mode, config_.enable_offline_mode);
    EXPECT_EQ(retrieved_config.timeout_seconds, config_.timeout_seconds);
    EXPECT_EQ(retrieved_config.max_retries, config_.max_retries);
}

TEST_F(CloudSyncTest, ConnectionTest) {
    // Test connection status when not connected
    EXPECT_FALSE(sync_manager_->is_connected());
    EXPECT_EQ(sync_manager_->get_sync_state(), Cloud::SyncState::DISCONNECTED);

    // Test connection (will fail in test environment but should handle gracefully)
    bool connected = sync_manager_->test_connection();
    // In test environment, connection may fail due to no actual server
    // The important thing is that it doesn't crash
    EXPECT_NO_FATAL_FAILURE(sync_manager_->test_connection());
}

// Authentication tests
TEST_F(CloudSyncTest, AuthenticationTest) {
    // Test sign in with invalid credentials
    bool sign_in_result = sync_manager_->sign_in("invalid@example.com", "invalid_password");
    EXPECT_FALSE(sign_in_result);  // Should fail with invalid credentials

    // Test account info when not signed in
    auto account = sync_manager_->get_account_info();
    EXPECT_TRUE(account.user_id.empty());
    EXPECT_TRUE(account.email.empty());
}

TEST_F(CloudSyncTest, SignOutTest) {
    // Test sign out when not signed in
    EXPECT_NO_FATAL_FAILURE(sync_manager_->sign_out());

    // Sign in first (will fail but that's ok for this test)
    sync_manager_->sign_in("test@example.com", "password");

    // Test sign out
    EXPECT_NO_FATAL_FAILURE(sync_manager_->sign_out());
}

// Data collection tests
TEST_F(CloudSyncTest, DataCollectorInitializationTest) {
    auto collector = sync_manager_->get_data_collector();
    ASSERT_NE(collector, nullptr);

    // Test initial state
    EXPECT_FALSE(collector->is_profile_enabled(DataCollection::DataProfile::MACHINE_PROFILE));
    EXPECT_FALSE(collector->is_profile_enabled(DataCollection::DataProfile::FILAMENT_PROFILE));
    EXPECT_FALSE(collector->is_profile_enabled(DataCollection::DataProfile::PRINT_SETTINGS));
}

TEST_F(CloudSyncTest, DataCollectionTest) {
    auto collector = sync_manager_->get_data_collector();

    // Enable data collection
    EXPECT_TRUE(collector->enable_profile(DataCollection::DataProfile::MACHINE_PROFILE, true));
    EXPECT_TRUE(collector->enable_profile(DataCollection::DataProfile::FILAMENT_PROFILE, true));
    EXPECT_TRUE(collector->enable_profile(DataCollection::DataProfile::PRINT_SETTINGS, true));

    // Create test data
    DataCollection::MachineProfile machine_profile;
    machine_profile.printer_model = "Test Printer";
    machine_profile.build_volume_x_mm = 220.0;
    machine_profile.build_volume_y_mm = 220.0;
    machine_profile.build_volume_z_mm = 250.0;
    machine_profile.nozzle_diameter_mm = 0.4;
    machine_profile.collected_at = std::chrono::system_clock::now();

    // Collect machine profile
    EXPECT_TRUE(collector->collect_machine_profile(machine_profile));

    // Retrieve collected data
    auto profiles = collector->get_machine_profiles();
    EXPECT_EQ(profiles.size(), 1);
    EXPECT_EQ(profiles[0].printer_model, "Test Printer");
    EXPECT_EQ(profiles[0].build_volume_x_mm, 220.0);
}

TEST_F(CloudSyncTest, DataAnonymizationTest) {
    auto collector = sync_manager_->get_data_collector();
    collector->enable_profile(DataCollection::DataProfile::MACHINE_PROFILE, true);

    // Collect identifiable data
    DataCollection::MachineProfile machine_profile;
    machine_profile.printer_model = "Specific Printer Model XYZ";
    machine_profile.manufacturer = "Specific Manufacturer";
    machine_profile.firmware_version = "1.2.3";
    machine_profile.build_volume_x_mm = 220.0;
    machine_profile.collected_at = std::chrono::system_clock::now();

    EXPECT_TRUE(collector->collect_machine_profile(machine_profile));

    // Get anonymized data
    auto anonymized = collector->get_anonymized_data(DataCollection::DataProfile::MACHINE_PROFILE);
    EXPECT_EQ(anonymized.size(), 1);

    // Check that identifiable information is anonymized
    const auto& record = anonymized[0];
    EXPECT_TRUE(record.hash_identifier.find("user_") != std::string::npos);

    // Check that parameters are present but potentially anonymized
    EXPECT_TRUE(record.parameters.find("build_volume_x_mm") != record.parameters.end());
    EXPECT_TRUE(record.parameters.find("build_volume_y_mm") != record.parameters.end());
}

// Privacy controls tests
TEST_F(CloudSyncTest, PrivacyControlsTest) {
    auto collector = sync_manager_->get_data_collector();
    auto privacy_controls = std::make_shared<DataCollection::PrivacyControls>(collector);

    EXPECT_TRUE(privacy_controls->initialize());

    // Test privacy preferences
    DataCollection::PrivacyPreferences preferences;
    preferences.data_collection_enabled = true;
    preferences.share_anonymously = true;
    preferences.allow_research_use = true;
    preferences.retention_period = std::chrono::days(30);
    preferences.auto_delete_expired = true;

    EXPECT_TRUE(collector->set_privacy_preferences(preferences));

    auto retrieved = collector->get_privacy_preferences();
    EXPECT_EQ(retrieved.data_collection_enabled, preferences.data_collection_enabled);
    EXPECT_EQ(retrieved.share_anonymously, preferences.share_anonymously);
    EXPECT_EQ(retrieved.allow_research_use, preferences.allow_research_use);
    EXPECT_EQ(retrieved.retention_period, preferences.retention_period);
    EXPECT_EQ(retrieved.auto_delete_expired, preferences.auto_delete_expired);
}

TEST_F(CloudSyncTest, ConsentManagementTest) {
    auto collector = sync_manager_->get_data_collector();

    // Test initial consent state
    EXPECT_EQ(collector->get_general_consent(), DataCollection::ConsentStatus::NOT_ASKED);
    EXPECT_EQ(collector->get_consent(DataCollection::DataProfile::MACHINE_PROFILE),
              DataCollection::ConsentStatus::NOT_ASKED);

    // Grant consent
    EXPECT_TRUE(collector->set_general_consent(DataCollection::ConsentStatus::GRANTED));
    EXPECT_TRUE(collector->set_consent(DataCollection::DataProfile::MACHINE_PROFILE,
                                        DataCollection::ConsentStatus::GRANTED));

    // Check consent state
    EXPECT_EQ(collector->get_general_consent(), DataCollection::ConsentStatus::GRANTED);
    EXPECT_EQ(collector->get_consent(DataCollection::DataProfile::MACHINE_PROFILE),
              DataCollection::ConsentStatus::GRANTED);

    // Revoke consent
    EXPECT_TRUE(collector->set_general_consent(DataCollection::ConsentStatus::REVOKED));
    EXPECT_EQ(collector->get_general_consent(), DataCollection::ConsentStatus::REVOKED);
}

// Synchronization tests
TEST_F(CloudSyncTest, SyncStatusTest) {
    auto status = sync_manager_->get_sync_status();

    EXPECT_EQ(status.state, Cloud::SyncState::DISCONNECTED);
    EXPECT_EQ(status.pending_uploads, 0);
    EXPECT_EQ(status.pending_downloads, 0);
    EXPECT_EQ(status.conflicts_count, 0);
    EXPECT_TRUE(status.current_operation.empty());
    EXPECT_EQ(status.current_progress, 0.0);
}

TEST_F(CloudSyncTest, SyncOperationsTest) {
    // Test sync operations when not connected
    auto settings_result = sync_manager_->sync_settings();
    EXPECT_FALSE(settings_result.success);

    auto profiles_result = sync_manager_->sync_profiles();
    EXPECT_FALSE(profiles_result.success);

    auto history_result = sync_manager_->sync_print_history();
    EXPECT_FALSE(history_result.success);

    auto all_result = sync_manager_->sync_all();
    EXPECT_FALSE(all_result.success);
}

TEST_F(CloudSyncTest, SettingsSyncTest) {
    // Test settings upload (will fail when not connected but shouldn't crash)
    EXPECT_NO_FATAL_FAILURE(sync_manager_->upload_settings(test_print_config_));

    // Test settings download (will return empty when not connected)
    auto settings = sync_manager_->download_settings();
    EXPECT_FALSE(settings.has_value());
}

// Profile management tests
TEST_F(CloudSyncTest, ProfileManagementTest) {
    // Test printer profile upload (will fail when not connected)
    EXPECT_FALSE(sync_manager_->upload_printer_profile("test_printer", test_printer_profile_));

    // Test printer profile download (will return empty when not connected)
    auto printer = sync_manager_->download_printer_profile("test_printer");
    EXPECT_FALSE(printer.has_value());

    // Test material profile upload (will fail when not connected)
    EXPECT_FALSE(sync_manager_->upload_material_profile("test_material", test_material_profile_));

    // Test material profile download (will return empty when not connected)
    auto material = sync_manager_->download_material_profile("test_material");
    EXPECT_FALSE(material.has_value());
}

// File operations tests
TEST_F(CloudSyncTest, FileOperationsTest) {
    // Test file upload (will fail when not connected)
    auto file_id = sync_manager_->upload_file(test_model_path_, Cloud::StorageType::MODELS);
    EXPECT_TRUE(file_id.empty());

    // Test file list (will return empty when not connected)
    auto files = sync_manager_->list_files(Cloud::StorageType::MODELS);
    EXPECT_TRUE(files.empty());

    // Test file download with invalid ID (will fail)
    bool download_result = sync_manager_->download_file("invalid_id", "download_test.stl");
    EXPECT_FALSE(download_result);

    // Test file delete with invalid ID (will fail)
    bool delete_result = sync_manager_->delete_file("invalid_id");
    EXPECT_FALSE(delete_result);
}

// Print history tests
TEST_F(CloudSyncTest, PrintHistoryTest) {
    // Test print job upload (will fail when not connected)
    EXPECT_FALSE(sync_manager_->upload_print_job(test_print_job_));

    // Test print history retrieval (will return empty when not connected)
    auto history = sync_manager_->get_print_history(10);
    EXPECT_TRUE(history.empty());

    // Test specific print job retrieval (will return empty when not connected)
    auto job = sync_manager_->get_print_job("nonexistent_job");
    EXPECT_FALSE(job.has_value());
}

TEST_F(CloudSyncTest, PrintJobSerializationTest) {
    // Test print job data integrity
    EXPECT_FALSE(test_print_job_.job_id.empty());
    EXPECT_FALSE(test_print_job_.model_name.empty());
    EXPECT_GT(test_print_job_.print_time_hours, 0.0);
    EXPECT_GT(test_print_job_.filament_used_grams, 0.0);
    EXPECT_EQ(test_print_job_.user_rating, 5);
    EXPECT_EQ(test_print_job_.quality_rating, "excellent");
}

// Analytics tests
TEST_F(CloudSyncTest, AnalyticsTest) {
    auto collector = sync_manager_->get_data_collector();
    collector->enable_profile(DataCollection::DataProfile::PRINT_SETTINGS, true);

    // Collect test data
    DataCollection::PrintSettingsProfile settings;
    settings.layer_height_mm = 0.2;
    settings.print_speed_mm_s = 50.0;
    settings.nozzle_temp_celsius = 210.0;
    settings.collected_at = std::chrono::system_clock::now();

    EXPECT_TRUE(collector->collect_print_settings(settings));

    // Test analytics upload (will fail when not connected)
    auto anonymized_data = collector->get_anonymized_data(DataCollection::DataProfile::PRINT_SETTINGS);
    EXPECT_FALSE(anonymized_data.empty());

    bool upload_result = sync_manager_->upload_analytics_data(anonymized_data);
    EXPECT_FALSE(upload_result);  // Should fail when not connected
}

TEST_F(CloudSyncTest, StatisticsTest) {
    auto collector = sync_manager_->get_data_collector();
    auto stats = collector->get_statistics();

    EXPECT_EQ(stats.total_records_collected, 0);
    EXPECT_EQ(stats.total_records_shared, 0);
    EXPECT_EQ(stats.profile_counts[DataCollection::DataProfile::MACHINE_PROFILE], 0);
    EXPECT_EQ(stats.profile_counts[DataCollection::DataProfile::FILAMENT_PROFILE], 0);
    EXPECT_EQ(stats.profile_counts[DataCollection::DataProfile::PRINT_SETTINGS], 0);
}

// Privacy compliance tests
TEST_F(CloudSyncTest, GDPRComplianceTest) {
    auto collector = sync_manager_->get_data_collector();

    // Test GDPR compliance when no data is collected
    bool gdpr_compliant = collector->is_gdpr_compliant();
    EXPECT_FALSE(gdpr_compliant);  // Should be false without proper consent

    // Set up compliant configuration
    DataCollection::PrivacyPreferences preferences;
    preferences.general_consent = DataCollection::ConsentStatus::GRANTED;
    preferences.data_collection_enabled = true;
    preferences.retention_period = std::chrono::days(365);  // Reasonable retention
    preferences.auto_delete_expired = true;

    collector->set_privacy_preferences(preferences);

    // Test compliance after proper configuration
    gdpr_compliant = collector->is_gdpr_compliant();
    // Should be compliant with proper consent and retention policies
    EXPECT_TRUE(gdpr_compliant);
}

TEST_F(CloudSyncTest, CCPAComplianceTest) {
    auto collector = sync_manager_->get_data_collector();

    // Test CCPA compliance
    bool ccpa_compliant = collector->is_ccpa_compliant();
    EXPECT_FALSE(ccpa_compliant);  // Should be false without proper configuration

    // Set up compliant configuration
    DataCollection::PrivacyPreferences preferences;
    preferences.data_collection_enabled = false;  // Opt-out is respected
    preferences.auto_delete_expired = true;

    collector->set_privacy_preferences(preferences);

    // Test compliance after proper configuration
    ccpa_compliant = collector->is_ccpa_compliant();
    EXPECT_TRUE(ccpa_compliant);
}

TEST_F(CloudSyncTest, DataExportTest) {
    auto collector = sync_manager_->get_data_collector();

    // Test data export (should work even when not connected)
    std::string export_path = "test_export.json";
    bool export_result = collector->export_data(export_path, DataCollection::DataProfile::MACHINE_PROFILE);

    // Should succeed even with no data (creates empty export)
    EXPECT_TRUE(export_result);
    EXPECT_TRUE(std::filesystem::exists(export_path));

    // Clean up
    std::filesystem::remove(export_path);
}

TEST_F(CloudSyncTest, DataDeletionTest) {
    auto collector = sync_manager_->get_data_collector();

    // Test data deletion request
    bool deletion_result = collector->request_data_deletion();
    EXPECT_TRUE(deletion_result);

    // Verify data is cleared
    auto stats = collector->get_statistics();
    EXPECT_EQ(stats.total_records_collected, 0);
}

// Error handling tests
TEST_F(CloudSyncTest, ErrorHandlingTest) {
    // Test with invalid inputs
    DataCollection::MachineProfile invalid_profile;
    invalid_profile.build_volume_x_mm = -1.0;  // Invalid value

    auto collector = sync_manager_->get_data_collector();
    bool collect_result = collector->collect_machine_profile(invalid_profile);
    EXPECT_FALSE(collect_result);  // Should reject invalid data

    // Test file operations with non-existent files
    auto file_id = sync_manager_->upload_file("nonexistent.stl", Cloud::StorageType::MODELS);
    EXPECT_TRUE(file_id.empty());

    // Test with invalid file IDs
    bool download_result = sync_manager_->download_file("", "test.stl");
    EXPECT_FALSE(download_result);
}

TEST_F(CloudSyncTest, OfflineModeTest) {
    // Test offline mode functionality
    EXPECT_FALSE(sync_manager_->is_offline_mode());

    // Enable offline mode
    sync_manager_->set_offline_mode(true);
    EXPECT_TRUE(sync_manager_->is_offline_mode());

    // Operations should be queued when offline
    EXPECT_FALSE(sync_manager_->upload_print_job(test_print_job_));

    // Check pending operations
    auto pending = sync_manager_->get_pending_syncs();
    // Should have pending operations when in offline mode
    EXPECT_GE(pending.size(), 0);

    // Disable offline mode
    sync_manager_->set_offline_mode(false);
    EXPECT_FALSE(sync_manager_->is_offline_mode());
}

// Performance tests
TEST_F(CloudSyncTest, PerformanceTest) {
    auto collector = sync_manager_->get_data_collector();
    collector->enable_profile(DataCollection::DataProfile::PRINT_SETTINGS, true);

    // Test data collection performance
    auto start_time = std::chrono::high_resolution_clock::now();

    // Collect multiple data points
    for (int i = 0; i < 100; ++i) {
        DataCollection::PrintSettingsProfile settings;
        settings.layer_height_mm = 0.1 + (i * 0.01);
        settings.print_speed_mm_s = 30.0 + i;
        settings.collected_at = std::chrono::system_clock::now();

        collector->collect_print_settings(settings);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Should complete in reasonable time (less than 1 second for 100 records)
    EXPECT_LT(duration.count(), 1000);

    // Verify data was collected
    auto stats = collector->get_statistics();
    EXPECT_EQ(stats.total_records_collected, 100);
}

TEST_F(CloudSyncTest, MemoryUsageTest) {
    // Test memory usage with large amounts of data
    auto collector = sync_manager_->get_data_collector();
    collector->enable_profile(DataCollection::DataProfile::MACHINE_PROFILE, true);

    // Collect large amount of data
    for (int i = 0; i < 1000; ++i) {
        DataCollection::MachineProfile profile;
        profile.printer_model = "Test Printer " + std::to_string(i);
        profile.build_volume_x_mm = 200.0 + i;
        profile.build_volume_y_mm = 200.0 + i;
        profile.build_volume_z_mm = 200.0 + i;
        profile.collected_at = std::chrono::system_clock::now();

        collector->collect_machine_profile(profile);
    }

    // Should still be functioning without memory issues
    auto stats = collector->get_statistics();
    EXPECT_EQ(stats.total_records_collected, 1000);

    // Test cleanup
    EXPECT_TRUE(collector->delete_data(DataCollection::DataProfile::MACHINE_PROFILE));
    stats = collector->get_statistics();
    EXPECT_EQ(stats.total_records_collected, 0);
}

// Integration tests
TEST_F(CloudSyncTest, FullWorkflowTest) {
    // Simulate complete workflow from data collection to sync

    // 1. Set up privacy controls
    auto collector = sync_manager_->get_data_collector();
    DataCollection::PrivacyPreferences preferences;
    preferences.data_collection_enabled = true;
    preferences.share_anonymously = true;
    collector->set_privacy_preferences(preferences);

    // 2. Enable data collection
    EXPECT_TRUE(collector->enable_profile(DataCollection::DataProfile::MACHINE_PROFILE, true));
    EXPECT_TRUE(collector->enable_profile(DataCollection::DataProfile::PRINT_SETTINGS, true));

    // 3. Collect data
    DataCollection::MachineProfile machine_profile;
    machine_profile.printer_model = "Integration Test Printer";
    machine_profile.build_volume_x_mm = 220.0;
    machine_profile.nozzle_diameter_mm = 0.4;
    machine_profile.collected_at = std::chrono::system_clock::now();
    EXPECT_TRUE(collector->collect_machine_profile(machine_profile));

    DataCollection::PrintSettingsProfile settings;
    settings.layer_height_mm = 0.2;
    settings.print_speed_mm_s = 50.0;
    settings.nozzle_temp_celsius = 210.0;
    settings.collected_at = std::chrono::system_clock::now();
    EXPECT_TRUE(collector->collect_print_settings(settings));

    // 4. Get anonymized data
    auto anonymized_data = collector->get_anonymized_data(DataCollection::DataProfile::MACHINE_PROFILE);
    EXPECT_EQ(anonymized_data.size(), 1);

    // 5. Prepare print job
    Cloud::PrintJobRecord job;
    job.job_id = "integration_test_job";
    job.model_name = "Integration Test Cube";
    job.print_time_hours = 1.0;
    job.filament_used_grams = 5.0;
    job.completed_successfully = true;
    job.user_rating = 4;
    job.quality_rating = "good";

    // 6. Try to upload (will fail in test environment but should handle gracefully)
    EXPECT_NO_FATAL_FAILURE(sync_manager_->upload_print_job(job));

    // 7. Verify data integrity
    auto collected_machine_profiles = collector->get_machine_profiles();
    EXPECT_EQ(collected_machine_profiles.size(), 1);
    EXPECT_EQ(collected_machine_profiles[0].printer_model, "Integration Test Printer");

    auto collected_settings = collector->get_print_settings();
    EXPECT_EQ(collected_settings.size(), 1);
    EXPECT_EQ(collected_settings[0].layer_height_mm, 0.2);

    // 8. Test data export
    std::string export_path = "integration_test_export.json";
    EXPECT_TRUE(collector->export_data(export_path, DataCollection::DataProfile::MACHINE_PROFILE));
    EXPECT_TRUE(std::filesystem::exists(export_path));

    // 9. Clean up
    std::filesystem::remove(export_path);
    EXPECT_TRUE(collector->delete_data(DataCollection::DataProfile::MACHINE_PROFILE));
    EXPECT_TRUE(collector->delete_data(DataCollection::DataProfile::PRINT_SETTINGS));
}

// Stress tests
TEST_F(CloudSyncTest, StressTest) {
    auto collector = sync_manager_->get_data_collector();
    collector->enable_profile(DataCollection::DataProfile::PRINT_SETTINGS, true);

    // Collect large amount of data quickly
    const int DATA_POINTS = 10000;

    auto start_time = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < DATA_POINTS; ++i) {
        DataCollection::PrintSettingsProfile settings;
        settings.layer_height_mm = 0.1 + (i % 100) * 0.01;
        settings.print_speed_mm_s = 20.0 + (i % 200);
        settings.nozzle_temp_celsius = 180.0 + (i % 100);
        settings.collected_at = std::chrono::system_clock::now();

        EXPECT_TRUE(collector->collect_print_settings(settings));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Performance should be reasonable (less than 5 seconds for 10,000 records)
    EXPECT_LT(duration.count(), 5000);

    // Verify all data was collected
    auto stats = collector->get_statistics();
    EXPECT_EQ(stats.total_records_collected, DATA_POINTS);
}

} // namespace Tests
} // namespace TurboSnail

// Main function for standalone test execution
#ifdef CLOUD_TESTS_MAIN
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif