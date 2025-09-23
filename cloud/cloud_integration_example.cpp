/**
 * @file cloud_integration_example.cpp
 * @brief Example of how to integrate cloud sync into the main TurboSnail application
 *
 * This example demonstrates how to:
 * - Initialize the cloud sync manager
 * - Set up cloud management UI
 * - Handle authentication and data synchronization
 * - Collect and upload analytics data
 * - Manage print history and file storage
 *
 * @author TurboSnail Integration Team
 */

#include "cloud/cloud_sync_manager.hpp"
#include "ui/imgui/cloud_management_panel.hpp"
#include "../config/gcode/print_config.hpp"
#include "../output/data_collection/data_collector.hpp"
#include "../engine/config/quality_preset.hpp"
#include "../input/mesh.hpp"

#include <iostream>
#include <memory>
#include <chrono>
#include <thread>

namespace TurboSnail {
namespace Examples {

/**
 * @brief Cloud Integration Example Class
 *
 * Demonstrates complete integration of cloud functionality into TurboSnail
 */
class CloudIntegrationExample {
public:
    CloudIntegrationExample() {
        initialize_cloud_system();
    }

    ~CloudIntegrationExample() {
        shutdown_cloud_system();
    }

    /**
     * @brief Main application loop with cloud integration
     */
    void run() {
        std::cout << "TurboSnail Cloud Integration Example" << std::endl;
        std::cout << "====================================" << std::endl;

        // Show initial cloud status
        show_cloud_status();

        // Main loop simulation
        for (int i = 0; i < 10; ++i) {
            std::cout << "\n--- Simulation Step " << (i + 1) << " ---" << std::endl;

            // Simulate various operations
            if (i == 0) {
                simulate_user_sign_in();
            }
            else if (i == 2) {
                simulate_print_job_with_data_collection();
            }
            else if (i == 4) {
                simulate_file_upload_and_sync();
            }
            else if (i == 6) {
                simulate_settings_synchronization();
            }
            else if (i == 8) {
                simulate_analytics_upload();
            }

            // Update cloud UI
            if (cloud_panel_) {
                cloud_panel_->refresh_data();
            }

            // Small delay to simulate real application timing
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        std::cout << "\n--- Cloud Integration Complete ---" << std::endl;
        show_final_statistics();
    }

private:
    std::shared_ptr<Cloud::CloudSyncManager> sync_manager_;
    std::shared_ptr<UI::CloudManagementPanel> cloud_panel_;

    /**
     * @brief Initialize the cloud synchronization system
     */
    void initialize_cloud_system() {
        std::cout << "Initializing Cloud Sync System..." << std::endl;

        // Configure cloud sync settings
        Cloud::CloudSyncConfig config;
        config.auto_sync = true;
        config.sync_interval = std::chrono::minutes(5);
        config.enable_offline_mode = true;
        config.encrypt_data = true;
        config.max_concurrent_uploads = 2;
        config.max_concurrent_downloads = 3;

        // Create cloud sync manager
        sync_manager_ = std::make_shared<Cloud::CloudSyncManager>(config);

        // Initialize the system
        if (!sync_manager_->initialize()) {
            std::cerr << "Failed to initialize cloud sync system" << std::endl;
            return;
        }

        // Create cloud management UI
        UI::CloudUIConfig ui_config;
        ui_config.show_account_info = true;
        ui_config.show_sync_status = true;
        ui_config.show_file_browser = true;
        ui_config.show_print_history = true;
        ui_config.show_analytics = true;
        ui_config.show_privacy_controls = true;

        cloud_panel_ = std::make_shared<UI::CloudManagementPanel>(sync_manager_, ui_config);

        // Set up event callbacks
        setup_event_callbacks();

        std::cout << "Cloud sync system initialized successfully" << std::endl;
    }

    /**
     * @brief Set up event callbacks for cloud operations
     */
    void setup_event_callbacks() {
        // Sign in callback
        cloud_panel_->set_sign_in_callback([this](const std::string& email, const std::string& password) {
            std::cout << "Sign in requested for: " << email << std::endl;
            return sync_manager_->sign_in(email, password);
        });

        // Sign out callback
        cloud_panel_->set_sign_out_callback([this]() {
            std::cout << "Sign out requested" << std::endl;
            return sync_manager_->sign_out();
        });

        // Sync callback
        cloud_panel_->set_sync_callback([this]() {
            std::cout << "Manual sync requested" << std::endl;
            auto result = sync_manager_->sync_all();
            std::cout << "Sync completed: " << (result.success ? "SUCCESS" : "FAILED") << std::endl;
        });

        // File action callback
        cloud_panel_->set_file_action_callback([this](const std::string& action, const std::string& file_id) {
            std::cout << "File action: " << action << " on file " << file_id << std::endl;
            // Handle file actions (download, delete, share, etc.)
        });
    }

    /**
     * @brief Shutdown the cloud system
     */
    void shutdown_cloud_system() {
        if (sync_manager_) {
            sync_manager_->shutdown();
        }
        std::cout << "Cloud sync system shutdown complete" << std::endl;
    }

    /**
     * @brief Show current cloud status
     */
    void show_cloud_status() {
        auto status = sync_manager_->get_sync_status();

        std::cout << "Cloud Status:" << std::endl;
        std::cout << "  State: " << static_cast<int>(status.state) << std::endl;
        std::cout << "  Connected: " << (sync_manager_->is_connected() ? "Yes" : "No") << std::endl;
        std::cout << "  Pending uploads: " << status.pending_uploads << std::endl;
        std::cout << "  Pending downloads: " << status.pending_downloads << std::endl;
        std::cout << "  Conflicts: " << status.conflicts_count << std::endl;
    }

    /**
     * @brief Simulate user sign in
     */
    void simulate_user_sign_in() {
        std::cout << "Simulating user sign in..." << std::endl;

        // Attempt to sign in with test credentials
        bool success = sync_manager_->sign_in("test@example.com", "password123");

        if (success) {
            std::cout << "User signed in successfully" << std::endl;

            // Show account info
            auto account = sync_manager_->get_account_info();
            std::cout << "Account: " << account.display_name << std::endl;
            std::cout << "Email: " << account.email << std::endl;
            std::cout << "Storage: " << account.storage_used_mb << "/" << account.storage_limit_mb << " MB" << std::endl;
        } else {
            std::cout << "Sign in failed (expected in demo)" << std::endl;
        }

        // Show updated status
        show_cloud_status();
    }

    /**
     * @brief Simulate a print job with data collection
     */
    void simulate_print_job_with_data_collection() {
        std::cout << "Simulating print job with data collection..." << std::endl;

        if (!sync_manager_->is_connected()) {
            std::cout << "Skipping print job simulation - not connected to cloud" << std::endl;
            return;
        }

        // Collect machine profile data
        DataCollection::MachineProfile machine_profile;
        machine_profile.printer_model = "Test Printer Pro";
        machine_profile.build_volume_x_mm = 220.0;
        machine_profile.build_volume_y_mm = 220.0;
        machine_profile.build_volume_z_mm = 250.0;
        machine_profile.nozzle_diameter_mm = 0.4;
        machine_profile.max_extruder_temp_celsius = 280.0;
        machine_profile.has_auto_bed_leveling = true;
        machine_profile.kinematics_type = "Cartesian";
        machine_profile.collected_at = std::chrono::system_clock::now();

        // Collect filament profile data
        DataCollection::FilamentProfile filament_profile;
        filament_profile.material_type = "PLA";
        filament_profile.brand = "TestFilament";
        filament_profile.diameter_mm = 1.75;
        filament_profile.density_g_cm3 = 1.24;
        filament_profile.min_temp_celsius = 180;
        filament_profile.max_temp_celsius = 220;
        filament_profile.moisture_sensitivity = 0.3;
        filament_profile.collected_at = std::chrono::system_clock::now();

        // Collect print settings data
        DataCollection::PrintSettingsProfile print_settings;
        print_settings.layer_height_mm = 0.2;
        print_settings.line_width_mm = 0.4;
        print_settings.infill_density_percent = 20.0;
        print_settings.print_speed_mm_s = 50.0;
        print_settings.nozzle_temp_celsius = 210.0;
        print_settings.bed_temp_celsius = 60.0;
        print_settings.generate_support = false;
        print_settings.enable_retraction = true;
        print_settings.collected_at = std::chrono::system_clock::now();

        // Submit data to collector
        auto collector = sync_manager_->get_data_collector();
        collector->collect_machine_profile(machine_profile);
        collector->collect_filament_profile(filament_profile);
        collector->collect_print_settings(print_settings);

        std::cout << "Print data collected and stored locally" << std::endl;

        // Create and upload print job record
        Cloud::PrintJobRecord job_record;
        job_record.job_id = "job_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
        job_record.model_name = "Test_Cube.stl";
        job_record.printer_profile_name = "Test Printer Pro";
        job_record.material_profile_name = "Test PLA";
        job_record.start_time = std::chrono::system_clock::now() - std::chrono::hours(2);
        job_record.end_time = std::chrono::system_clock::now() - std::chrono::hours(1);
        job_record.completed_successfully = true;
        job_record.print_time_hours = 1.5;
        job_record.filament_used_grams = 12.5;
        job_record.quality_rating = "excellent";
        job_record.user_rating = 5;
        job_record.device_id = "test_device_001";
        job_record.is_public = false;

        // Configure print job
        job_record.config.layer_height = 0.2;
        job_record.config.nozzle_temperature = 210.0;
        job_record.config.bed_temperature = 60.0;

        // Upload print job
        bool uploaded = sync_manager_->upload_print_job(job_record);
        std::cout << "Print job " << (uploaded ? "uploaded successfully" : "upload failed") << std::endl;
    }

    /**
     * @brief Simulate file upload and synchronization
     */
    void simulate_file_upload_and_sync() {
        std::cout << "Simulating file upload and synchronization..." << std::endl;

        if (!sync_manager_->is_connected()) {
            std::cout << "Skipping file upload simulation - not connected to cloud" << std::endl;
            return;
        }

        // Simulate uploading a model file
        std::string test_file_path = "test_model.stl";
        std::cout << "Uploading file: " << test_file_path << std::endl;

        // Set up progress callback
        auto progress_callback = [](double progress, const std::string& status) {
            std::cout << "  Upload progress: " << (progress * 100.0) << "% - " << status << std::endl;
        };

        // Upload file (this would normally upload a real file)
        std::string file_id = sync_manager_->upload_file(test_file_path, Cloud::StorageType::MODELS, progress_callback);

        if (!file_id.empty()) {
            std::cout << "File uploaded successfully with ID: " << file_id << std::endl;
        } else {
            std::cout << "File upload failed" << std::endl;
        }

        // Perform settings synchronization
        std::cout << "Performing settings synchronization..." << std::endl;
        auto sync_result = sync_manager_->sync_settings();
        std::cout << "Settings sync: " << (sync_result.success ? "SUCCESS" : "FAILED") << std::endl;
        std::cout << "  Items uploaded: " << sync_result.items_uploaded << std::endl;
        std::cout << "  Items downloaded: " << sync_result.items_downloaded << std::endl;
        std::cout << "  Conflicts resolved: " << sync_result.conflicts_resolved << std::endl;
    }

    /**
     * @brief Simulate settings synchronization
     */
    void simulate_settings_synchronization() {
        std::cout << "Simulating settings synchronization..." << std::endl;

        if (!sync_manager_->is_connected()) {
            std::cout << "Skipping settings sync simulation - not connected to cloud" << std::endl;
            return;
        }

        // Create sample printer profile
        config::PrinterProfile printer_profile;
        printer_profile.name = "My Custom Printer";
        printer_profile.manufacturer = "Test Manufacturing";
        printer_profile.model = "Custom Pro X1";
        printer_profile.nozzle_diameter = 0.4;
        printer_profile.bed_size_x = 300.0;
        printer_profile.bed_size_y = 300.0;
        printer_profile.bed_size_z = 400.0;
        printer_profile.max_nozzle_temp = 300.0;
        printer_profile.max_bed_temp = 120.0;

        // Upload printer profile
        bool profile_uploaded = sync_manager_->upload_printer_profile("custom_printer", printer_profile);
        std::cout << "Printer profile " << (profile_uploaded ? "uploaded successfully" : "upload failed") << std::endl;

        // Create sample material profile
        config::MaterialProfile material_profile;
        material_profile.name = "Custom PETG";
        material_profile.type = "PETG";
        material_profile.diameter = 1.75;
        material_profile.density = 1.27;
        material_profile.nozzle_temp_min = 230;
        material_profile.nozzle_temp_max = 250;
        material_profile.bed_temp_min = 70;
        material_profile.bed_temp_max = 90;

        // Upload material profile
        bool material_uploaded = sync_manager_->upload_material_profile("custom_petg", material_profile);
        std::cout << "Material profile " << (material_uploaded ? "uploaded successfully" : "upload failed") << std::endl;

        // Sync profiles
        auto sync_result = sync_manager_->sync_profiles();
        std::cout << "Profiles sync: " << (sync_result.success ? "SUCCESS" : "FAILED") << std::endl;
    }

    /**
     * @brief Simulate analytics data upload
     */
    void simulate_analytics_upload() {
        std::cout << "Simulating analytics data upload..." << std::endl;

        if (!sync_manager_->is_connected()) {
            std::cout << "Skipping analytics upload simulation - not connected to cloud" << std::endl;
            return;
        }

        // Check if analytics is enabled
        if (!sync_manager_->is_analytics_enabled()) {
            std::cout << "Analytics is disabled, enabling it..." << std::endl;
            sync_manager_->enable_analytics(true);
        }

        // Get anonymized data from collector
        auto collector = sync_manager_->get_data_collector();
        auto machine_data = collector->get_anonymized_data(DataCollection::DataProfile::MACHINE_PROFILE);
        auto filament_data = collector->get_anonymized_data(DataCollection::DataProfile::FILAMENT_PROFILE);
        auto settings_data = collector->get_anonymized_data(DataCollection::DataProfile::PRINT_SETTINGS);

        // Combine all data
        std::vector<DataCollection::AnonymizedDataRecord> all_data;
        all_data.insert(all_data.end(), machine_data.begin(), machine_data.end());
        all_data.insert(all_data.end(), filament_data.begin(), filament_data.end());
        all_data.insert(all_data.end(), settings_data.begin(), settings_data.end());

        // Upload analytics data
        if (!all_data.empty()) {
            bool uploaded = sync_manager_->upload_analytics_data(all_data);
            std::cout << "Analytics data " << (uploaded ? "uploaded successfully" : "upload failed") << std::endl;
            std::cout << "  Records uploaded: " << all_data.size() << std::endl;
        } else {
            std::cout << "No analytics data available to upload" << std::endl;
        }

        // Show privacy report
        auto privacy_report = collector->generate_privacy_report();
        std::cout << "\nPrivacy Report:" << std::endl;
        std::cout << privacy_report << std::endl;
    }

    /**
     * @brief Show final statistics
     */
    void show_final_statistics() {
        std::cout << "\nFinal Cloud Statistics:" << std::endl;

        auto status = sync_manager_->get_sync_status();
        auto account = sync_manager_->get_account_info();

        std::cout << "Connection Status: " << (sync_manager_->is_connected() ? "Connected" : "Disconnected") << std::endl;
        std::cout << "Account: " << account.display_name << " (" << account.account_type << ")" << std::endl;
        std::cout << "Storage Used: " << account.storage_used_mb << "/" << account.storage_limit_mb << " MB" << std::endl;
        std::cout << "Last Sync: " <<
            (status.last_sync != std::chrono::system_clock::time_point{} ? "Recently" : "Never") << std::endl;

        // Show recent sync activity
        auto recent_syncs = sync_manager_->get_recent_syncs(5);
        std::cout << "Recent Sync Operations: " << recent_syncs.size() << std::endl;
        for (const auto& sync : recent_syncs) {
            std::cout << "  - " <<
                std::chrono::system_clock::to_time_t(sync.timestamp) << ": " <<
                sync.items_uploaded << " up, " << sync.items_downloaded << " down" <<
                (sync.success ? " (Success)" : " (Failed)") << std::endl;
        }

        // Show data collection statistics
        auto collector = sync_manager_->get_data_collector();
        auto stats = collector->get_statistics();
        std::cout << "Data Collection Statistics:" << std::endl;
        std::cout << "  Total Records Collected: " << stats.total_records_collected << std::endl;
        std::cout << "  Total Records Shared: " << stats.total_records_shared << std::endl;
        std::cout << "  Machine Profiles: " << stats.profile_counts[DataCollection::DataProfile::MACHINE_PROFILE] << std::endl;
        std::cout << "  Filament Profiles: " << stats.profile_counts[DataCollection::DataProfile::FILAMENT_PROFILE] << std::endl;
        std::cout << "  Print Settings: " << stats.profile_counts[DataCollection::DataProfile::PRINT_SETTINGS] << std::endl;

        // Show compliance status
        std::cout << "Compliance Status:" << std::endl;
        std::cout << "  GDPR Compliant: " << (collector->is_gdpr_compliant() ? "Yes" : "No") << std::endl;
        std::cout << "  CCPA Compliant: " << (collector->is_ccpa_compliant() ? "Yes" : "No") << std::endl;
    }
};

/**
 * @brief Main function for the cloud integration example
 */
void run_cloud_integration_example() {
    std::cout << "Starting TurboSnail Cloud Integration Example..." << std::endl;

    try {
        CloudIntegrationExample example;
        example.run();
    } catch (const std::exception& e) {
        std::cerr << "Error in cloud integration example: " << e.what() << std::endl;
    }

    std::cout << "\nCloud integration example completed." << std::endl;
}

} // namespace Examples
} // namespace TurboSnail

// Main entry point for standalone example
#ifdef CLOUD_EXAMPLE_MAIN
int main() {
    TurboSnail::Examples::run_cloud_integration_example();
    return 0;
}
#endif