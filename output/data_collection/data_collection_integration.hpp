#pragma once

#include "data_collector.hpp"
#include "privacy_controls.hpp"
#include <memory>
#include <functional>

namespace TurboSnail {

// Integration points for data collection in the main TurboSnail application
class DataCollectionIntegration {
public:
    DataCollectionIntegration();
    ~DataCollectionIntegration();

    // Initialize the data collection system
    bool initialize();

    // Get access to the data collector (for internal use)
    std::shared_ptr<DataCollector> get_data_collector();
    std::shared_ptr<PrivacyControls> get_privacy_controls();

    // High-level data collection methods (called by other systems)
    bool collect_printer_data(const std::string& printer_model, const std::string& firmware_version,
                              double build_volume_x, double build_volume_y, double build_volume_z,
                              double nozzle_diameter, double max_temp, bool has_heated_bed);

    bool collect_filament_data(const std::string& material_type, const std::string& brand,
                              double diameter, double density, double min_temp, double max_temp,
                              const std::string& color, double moisture_sensitivity);

    bool collect_print_settings_data(double layer_height, double line_width, double infill_density,
                                     double print_speed, double nozzle_temp, double bed_temp,
                                     bool generate_support, bool enable_retraction);

    // Printer integration hooks
    void on_printer_connected(const std::string& printer_id);
    void on_printer_disconnected(const std::string& printer_id);
    void on_print_started(const std::string& print_id);
    void on_print_completed(const std::string& print_id, bool success);
    void on_print_failed(const std::string& print_id, const std::string& error);

    // Data collection scheduling
    void schedule_automatic_collection();
    void enable_automatic_collection(bool enabled);
    void set_collection_interval(std::chrono::seconds interval);

    // Privacy and compliance checks
    bool is_data_collection_allowed() const;
    bool should_collect_for_profile(DataProfile profile) const;
    void check_consent_status();

    // Reporting and analytics
    std::string generate_comprehensive_report() const;
    void log_data_collection_event(const std::string& event, const std::string& details);

private:
    std::shared_ptr<DataCollector> collector_;
    std::shared_ptr<PrivacyControls> privacy_controls_;

    // Integration state
    bool is_initialized_;
    bool automatic_collection_enabled_;
    std::chrono::seconds collection_interval_;
    std::thread collection_thread_;
    std::atomic<bool> collection_running_;

    // Printer state tracking
    std::map<std::string, std::chrono::system_clock::time_point> printer_connections_;
    std::map<std::string, std::chrono::system_clock::time_point> print_sessions_;

    // Data collection helpers
    void extract_machine_profile_from_printer(const std::string& printer_id);
    void extract_filament_profile_from_active_print(const std::string& print_id);
    void extract_print_settings_from_active_print(const std::string& print_id);

    // Background collection
    void collection_worker();
    void stop_collection_worker();

    // Validation and filtering
    bool should_collect_printer_data(const std::string& printer_id) const;
    bool should_collect_print_data(const std::string& print_id) const;

    // Event logging
    void log_integration_event(const std::string& event, const std::string& details);

    // Configuration persistence
    void save_integration_config();
    void load_integration_config();
};

// Factory function for easy integration
std::unique_ptr<DataCollectionIntegration> create_data_collection_integration();

// Convenience functions for common data collection scenarios
void collect_machine_data_on_first_connection(DataCollectionIntegration& integration);
void collect_filament_data_on_material_change(DataCollectionIntegration& integration);
void collect_print_settings_on_successful_print(DataCollectionIntegration& integration);

// Data quality validation
bool validate_data_quality(const MachineProfile& profile);
bool validate_data_quality(const FilamentProfile& profile);
bool validate_data_quality(const PrintSettingsProfile& settings);

// Utility functions
std::string generate_data_summary(const DataCollectionStats& stats);
std::string format_privacy_level(PrivacyLevel level);
std::string format_consent_status(ConsentStatus status);

}