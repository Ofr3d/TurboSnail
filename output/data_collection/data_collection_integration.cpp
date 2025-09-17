#include "data_collection_integration.hpp"
#include <algorithm>
#include <sstream>
#include <fstream>
#include <chrono>

namespace TurboSnail {

DataCollectionIntegration::DataCollectionIntegration()
    : is_initialized_(false),
      automatic_collection_enabled_(false),
      collection_interval_(std::chrono::hours(24)),
      collection_running_(false) {

    collector_ = std::make_shared<DataCollector>();
    privacy_controls_ = std::make_shared<PrivacyControls>(collector_);
}

DataCollectionIntegration::~DataCollectionIntegration() {
    stop_collection_worker();
}

bool DataCollectionIntegration::initialize() {
    if (is_initialized_) {
        return true;
    }

    // Initialize the data collector
    if (!collector_->initialize()) {
        return false;
    }

    // Initialize privacy controls with default configuration
    PrivacyUIConfig ui_config;
    ui_config.show_detailed_explanations = true;
    ui_config.show_data_previews = true;
    ui_config.show_compliance_info = true;
    ui_config.show_usage_statistics = true;

    if (!privacy_controls_->initialize(ui_config)) {
        return false;
    }

    // Set up callbacks for privacy controls
    privacy_controls_->set_profile_callback([this](DataProfile profile, bool enabled) {
        collector_->enable_profile(profile, enabled);
        log_integration_event("PROFILE_TOGGLED", "Profile " + std::to_string(static_cast<int>(profile)) + " " + (enabled ? "enabled" : "disabled"));
    });

    privacy_controls_->set_consent_callback([this](DataProfile profile, ConsentStatus consent) {
        collector_->set_consent(profile, consent);
        log_integration_event("CONSENT_CHANGED", "Profile " + std::to_string(static_cast<int>(profile)) + " consent: " + std::to_string(static_cast<int>(consent)));
    });

    privacy_controls_->set_privacy_level_callback([this](DataProfile profile, PrivacyLevel level) {
        collector_->set_privacy_level(profile, level);
        log_integration_event("PRIVACY_LEVEL_CHANGED", "Profile " + std::to_string(static_cast<int>(profile)) + " level: " + std::to_string(static_cast<int>(level)));
    });

    // Load integration configuration
    load_integration_config();

    is_initialized_ = true;
    log_integration_event("INITIALIZATION_COMPLETED", "Data collection integration initialized successfully");

    return true;
}

std::shared_ptr<DataCollector> DataCollectionIntegration::get_data_collector() {
    return collector_;
}

std::shared_ptr<PrivacyControls> DataCollectionIntegration::get_privacy_controls() {
    return privacy_controls_;
}

// High-level data collection methods
bool DataCollectionIntegration::collect_printer_data(const std::string& printer_model, const std::string& firmware_version,
                                                      double build_volume_x, double build_volume_y, double build_volume_z,
                                                      double nozzle_diameter, double max_temp, bool has_heated_bed) {
    if (!should_collect_for_profile(DataProfile::MACHINE_PROFILE)) {
        return false;
    }

    MachineProfile profile;
    profile.printer_model = printer_model;
    profile.firmware_version = firmware_version;
    profile.manufacturer = "Unknown"; // Could be detected or user-provided
    profile.build_volume_x_mm = build_volume_x;
    profile.build_volume_y_mm = build_volume_y;
    profile.build_volume_z_mm = build_volume_z;
    profile.nozzle_diameter_mm = nozzle_diameter;
    profile.max_extruder_temp_celsius = max_temp;
    profile.has_heated_bed = has_heated_bed;
    profile.collected_at = std::chrono::system_clock::now();

    // Fill in reasonable defaults for other fields
    profile.num_extruders = 1;
    profile.hotend_type = "Standard";
    profile.bed_type = has_heated_bed ? "Heated" : "Standard";
    profile.max_bed_temp_celsius = has_heated_bed ? 120.0 : 60.0;
    profile.has_auto_bed_leveling = false;
    profile.has_bed_mesh = false;
    profile.kinematics_type = "Cartesian";
    profile.max_feedrate_mm_s = 100.0;
    profile.max_acceleration_mm_s2 = 1000.0;
    profile.max_jerk_mm_s = 10.0;
    profile.has_part_cooling_fan = true;
    profile.has_heatsink_fan = true;
    profile.has_chamber_fan = false;

    bool success = collector_->collect_machine_profile(profile);
    if (success) {
        log_integration_event("PRINTER_DATA_COLLECTED", "Collected data for printer: " + printer_model);
    }

    return success;
}

bool DataCollectionIntegration::collect_filament_data(const std::string& material_type, const std::string& brand,
                                                      double diameter, double density, double min_temp, double max_temp,
                                                      const std::string& color, double moisture_sensitivity) {
    if (!should_collect_for_profile(DataProfile::FILAMENT_PROFILE)) {
        return false;
    }

    FilamentProfile profile;
    profile.material_type = material_type;
    profile.brand = brand;
    profile.color_name = color;
    profile.diameter_mm = diameter;
    profile.density_g_cm3 = density;
    profile.min_temp_celsius = min_temp;
    profile.max_temp_celsius = max_temp;
    profile.recommended_temp_celsius = (min_temp + max_temp) / 2.0;
    profile.min_bed_temp_celsius = material_type == "ABS" ? 90.0 : 50.0;
    profile.max_bed_temp_celsius = material_type == "ABS" ? 120.0 : 70.0;
    profile.recommended_bed_temp_celsius = material_type == "ABS" ? 100.0 : 60.0;
    profile.min_fan_speed_percent = material_type == "PLA" ? 50.0 : 0.0;
    profile.max_fan_speed_percent = 100.0;
    profile.requires_enclosure = material_type == "ABS" || material_type == "NYLON";
    profile.shrinkage_percentage = material_type == "ABS" ? 0.8 : 0.3;
    profile.retraction_distance_mm = material_type == "PLA" ? 1.0 : 2.0;
    profile.retraction_speed_mm_s = 25.0;
    profile.is_flexible = material_type == "TPU" || material_type == "TPE";
    profile.is_conductive = false;
    profile.is_food_safe = material_type == "PLA" || material_type == "PETG";
    profile.moisture_sensitivity = moisture_sensitivity;
    profile.requires_drying = moisture_sensitivity > 0.5;
    profile.drying_temp_celsius = material_type == "NYLON" ? 80.0 : 50.0;
    profile.drying_time_hours = moisture_sensitivity > 0.7 ? 8.0 : 4.0;
    profile.collected_at = std::chrono::system_clock::now();

    bool success = collector_->collect_filament_profile(profile);
    if (success) {
        log_integration_event("FILAMENT_DATA_COLLECTED", "Collected data for material: " + material_type + " (" + brand + ")");
    }

    return success;
}

bool DataCollectionIntegration::collect_print_settings_data(double layer_height, double line_width, double infill_density,
                                                           double print_speed, double nozzle_temp, double bed_temp,
                                                           bool generate_support, bool enable_retraction) {
    if (!should_collect_for_profile(DataProfile::PRINT_SETTINGS)) {
        return false;
    }

    PrintSettingsProfile settings;
    settings.layer_height_mm = layer_height;
    settings.line_width_mm = line_width;
    settings.wall_thickness_mm = line_width * 3.0; // Default 3 walls
    settings.wall_line_count = 3;
    settings.bottom_thickness_mm = layer_height * 3.0;
    settings.top_thickness_mm = layer_height * 3.0;
    settings.infill_density_percent = infill_density;
    settings.infill_pattern = "Grid";
    settings.print_speed_mm_s = print_speed;
    settings.travel_speed_mm_s = print_speed * 1.5;
    settings.initial_layer_speed_mm_s = print_speed * 0.3;
    settings.outer_wall_speed_mm_s = print_speed * 0.5;
    settings.inner_wall_speed_mm_s = print_speed * 0.7;
    settings.infill_speed_mm_s = print_speed;
    settings.nozzle_temp_celsius = nozzle_temp;
    settings.bed_temp_celsius = bed_temp;
    settings.fan_speed_percent = 100.0;
    settings.initial_layer_fan_speed_percent = 0.0;
    settings.regular_fan_speed_percent = 100.0;
    settings.max_fan_speed_percent = 100.0;
    settings.min_fan_speed_percent = 0.0;
    settings.build_plate_adhesion_type = "Skirt";
    settings.skirt_line_count = 3;
    settings.skirt_distance_mm = 3.0;
    settings.generate_support = generate_support;
    settings.support_pattern = "Lines";
    settings.support_density_percent = 15.0;
    settings.support_z_distance_mm = 0.2;
    settings.enable_retraction = enable_retraction;
    settings.retraction_distance_mm = enable_retraction ? 1.0 : 0.0;
    settings.retraction_speed_mm_s = enable_retraction ? 25.0 : 0.0;
    settings.retraction_prime_speed_mm_s = enable_retraction ? 15.0 : 0.0;
    settings.retraction_min_travel_mm = 3.0;
    settings.xy_compensation_mm = 0.0;
    settings.z_seam_alignment = "Random";
    settings.enable_ironing = false;
    settings.ironing_spacing_mm = 0.1;
    settings.ironing_flow_percent = 10.0;
    settings.enable_coasting = false;
    settings.coasting_volume_mm3 = 0.0;
    settings.collected_at = std::chrono::system_clock::now();

    bool success = collector_->collect_print_settings(settings);
    if (success) {
        log_integration_event("PRINT_SETTINGS_COLLECTED", "Collected print settings with layer height: " + std::to_string(layer_height) + "mm, infill: " + std::to_string(infill_density) + "%");
    }

    return success;
}

// Printer integration hooks
void DataCollectionIntegration::on_printer_connected(const std::string& printer_id) {
    printer_connections_[printer_id] = std::chrono::system_clock::now();
    log_integration_event("PRINTER_CONNECTED", "Printer connected: " + printer_id);

    // Automatically collect machine data on first connection
    extract_machine_profile_from_printer(printer_id);
}

void DataCollectionIntegration::on_printer_disconnected(const std::string& printer_id) {
    printer_connections_.erase(printer_id);
    log_integration_event("PRINTER_DISCONNECTED", "Printer disconnected: " + printer_id);
}

void DataCollectionIntegration::on_print_started(const std::string& print_id) {
    print_sessions_[print_id] = std::chrono::system_clock::now();
    log_integration_event("PRINT_STARTED", "Print started: " + print_id);

    // Extract print settings when print starts
    extract_print_settings_from_active_print(print_id);
}

void DataCollectionIntegration::on_print_completed(const std::string& print_id, bool success) {
    auto duration = std::chrono::system_clock::now() - print_sessions_[print_id];
    print_sessions_.erase(print_id);

    log_integration_event("PRINT_COMPLETED", "Print " + print_id + " completed in " + std::to_string(std::chrono::duration_cast<std::chrono::minutes>(duration).count()) + " minutes, success: " + (success ? "true" : "false"));

    // Collect filament data after successful print
    if (success) {
        extract_filament_profile_from_active_print(print_id);
    }
}

void DataCollectionIntegration::on_print_failed(const std::string& print_id, const std::string& error) {
    print_sessions_.erase(print_id);
    log_integration_event("PRINT_FAILED", "Print " + print_id + " failed: " + error);
}

// Data collection scheduling
void DataCollectionIntegration::schedule_automatic_collection() {
    if (automatic_collection_enabled_ && !collection_running_) {
        collection_running_ = true;
        collection_thread_ = std::thread(&DataCollectionIntegration::collection_worker, this);
    }
}

void DataCollectionIntegration::enable_automatic_collection(bool enabled) {
    automatic_collection_enabled_ = enabled;
    if (enabled) {
        schedule_automatic_collection();
    } else {
        stop_collection_worker();
    }
    log_integration_event("AUTOMATIC_COLLECTION_CHANGED", "Automatic collection " + (enabled ? "enabled" : "disabled"));
}

void DataCollectionIntegration::set_collection_interval(std::chrono::seconds interval) {
    collection_interval_ = interval;
    log_integration_event("COLLECTION_INTERVAL_CHANGED", "Collection interval set to " + std::to_string(interval.count()) + " seconds");
}

// Privacy and compliance checks
bool DataCollectionIntegration::is_data_collection_allowed() const {
    auto preferences = collector_->get_privacy_preferences();
    return preferences.data_collection_enabled && preferences.general_consent == ConsentStatus::GRANTED;
}

bool DataCollectionIntegration::should_collect_for_profile(DataProfile profile) const {
    if (!is_data_collection_allowed()) {
        return false;
    }

    if (!collector_->is_profile_enabled(profile)) {
        return false;
    }

    ConsentStatus consent = collector_->get_consent(profile);
    return consent == ConsentStatus::GRANTED || (consent == ConsentStatus::NOT_ASKED && collector_->get_general_consent() == ConsentStatus::GRANTED);
}

void DataCollectionIntegration::check_consent_status() {
    auto preferences = collector_->get_privacy_preferences();

    // Check if we need to ask for consent
    if (preferences.data_collection_enabled && preferences.general_consent == ConsentStatus::NOT_ASKED) {
        // Show general consent dialog
        ConsentDialogOptions options;
        options.title = "Enable Data Collection";
        options.message = "Help improve TurboSnail by sharing anonymous usage data";
        options.data_summary = "Printer specifications, material properties, and print settings";
        options.benefits = {"Better printer compatibility", "Improved print quality", "Community insights"};
        options.risks = {"Anonymous data sharing", "No personal information collected"};
        options.allow_partial_consent = true;

        privacy_controls_->show_general_consent_dialog(options);
    }

    // Check profile-specific consents
    for (const auto& [profile, enabled] : preferences.profile_enabled) {
        if (enabled && collector_->get_consent(profile) == ConsentStatus::NOT_ASKED) {
            // Show profile-specific consent dialog
            ConsentDialogOptions options;
            options.title = "Enable " + std::to_string(static_cast<int>(profile)) + " Data Collection";
            options.message = "Share your " + std::to_string(static_cast<int>(profile)) + " data to help improve TurboSnail";
            options.allow_partial_consent = true;

            privacy_controls_->show_consent_dialog(profile, options);
        }
    }
}

// Reporting and analytics
std::string DataCollectionIntegration::generate_comprehensive_report() const {
    std::stringstream report;

    report << "TurboSnail Data Collection Integration Report\n";
    report << "==============================================\n\n";

    // Integration status
    report << "Integration Status:\n";
    report << "  Initialized: " << (is_initialized_ ? "YES" : "NO") << "\n";
    report << "  Automatic Collection: " << (automatic_collection_enabled_ ? "YES" : "NO") << "\n";
    report << "  Collection Interval: " << collection_interval_.count() << " seconds\n\n";

    // Connection status
    report << "Connection Status:\n";
    report << "  Active Printers: " << printer_connections_.size() << "\n";
    report << "  Active Prints: " << print_sessions_.size() << "\n\n";

    // Privacy report
    report << "Privacy Report:\n";
    report << collector_->generate_privacy_report() << "\n";

    // Data collector statistics
    auto stats = collector_->get_statistics();
    report << "Collection Statistics:\n";
    report << "  Total Records Collected: " << stats.total_records_collected << "\n";
    report << "  Total Records Shared: " << stats.total_records_shared << "\n";
    report << "  Last Collection: " << std::chrono::system_clock::to_time_t(stats.last_collection) << "\n";
    report << "  Last Sharing: " << std::chrono::system_clock::to_time_t(stats.last_sharing) << "\n\n";

    // Profile breakdown
    report << "Profile Breakdown:\n";
    for (const auto& [profile, count] : stats.profile_counts) {
        report << "  " << static_cast<int>(profile) << ": " << count << " records\n";
    }

    return report.str();
}

void DataCollectionIntegration::log_data_collection_event(const std::string& event, const std::string& details) {
    log_integration_event("DATA_COLLECTION", event + ": " + details);
}

// Private implementation methods
void DataCollectionIntegration::extract_machine_profile_from_printer(const std::string& printer_id) {
    // In a real implementation, this would query the printer for its capabilities
    // For now, we'll simulate with reasonable defaults

    if (!should_collect_for_profile(DataProfile::MACHINE_PROFILE)) {
        return;
    }

    // Simulate printer capabilities detection
    collect_printer_data("Generic FDM Printer", "Marlin 2.0", 220.0, 220.0, 250.0, 0.4, 250.0, true);
}

void DataCollectionIntegration::extract_filament_profile_from_active_print(const std::string& print_id) {
    // In a real implementation, this would get the filament information from the active print
    // For now, we'll simulate with common materials

    if (!should_collect_for_profile(DataProfile::FILAMENT_PROFILE)) {
        return;
    }

    // Simulate common filament types
    collect_filament_data("PLA", "Generic", 1.75, 1.24, 180.0, 220.0, "White", 0.2);
}

void DataCollectionIntegration::extract_print_settings_from_active_print(const std::string& print_id) {
    // In a real implementation, this would extract the actual print settings
    // For now, we'll simulate with typical settings

    if (!should_collect_for_profile(DataProfile::PRINT_SETTINGS)) {
        return;
    }

    // Simulate common print settings
    collect_print_settings_data(0.2, 0.4, 20.0, 50.0, 200.0, 60.0, false, true);
}

// Background collection
void DataCollectionIntegration::collection_worker() {
    while (collection_running_) {
        // Perform periodic collection tasks
        check_consent_status();

        // Clean up old data if configured
        collector_->clear_expired_data();

        // Wait for next collection cycle
        std::this_thread::sleep_for(collection_interval_);
    }
}

void DataCollectionIntegration::stop_collection_worker() {
    collection_running_ = false;
    if (collection_thread_.joinable()) {
        collection_thread_.join();
    }
}

// Validation and filtering
bool DataCollectionIntegration::should_collect_printer_data(const std::string& printer_id) const {
    // Check if we've collected data for this printer recently
    auto it = printer_connections_.find(printer_id);
    if (it == printer_connections_.end()) {
        return false;
    }

    // Only collect if we haven't collected in the last 24 hours
    auto time_since_connection = std::chrono::system_clock::now() - it->second;
    return time_since_connection > std::chrono::hours(24);
}

bool DataCollectionIntegration::should_collect_print_data(const std::string& print_id) const {
    // Check if we've collected data for this print recently
    auto it = print_sessions_.find(print_id);
    if (it == print_sessions_.end()) {
        return false;
    }

    // Only collect if we haven't collected for this print yet
    return true;
}

// Event logging
void DataCollectionIntegration::log_integration_event(const std::string& event, const std::string& details) {
    // In a real implementation, this would log to a secure audit trail
    // For now, we'll just store it in memory or write to a file
    auto timestamp = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(timestamp);

    std::stringstream log_entry;
    log_entry << "[" << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S") << "] "
              << event << ": " << details;

    // For now, write to a log file (in production, use proper logging)
    try {
        std::ofstream log_file("turbosnail_data_collection.log", std::ios::app);
        log_file << log_entry.str() << std::endl;
        log_file.close();
    } catch (...) {
        // Log file writing failed, continue silently
    }
}

// Configuration persistence
void DataCollectionIntegration::save_integration_config() {
    // In a real implementation, this would save to encrypted storage
    // For now, it's a placeholder
}

void DataCollectionIntegration::load_integration_config() {
    // In a real implementation, this would load from encrypted storage
    // For now, it's a placeholder
}

// Factory function
std::unique_ptr<DataCollectionIntegration> create_data_collection_integration() {
    auto integration = std::make_unique<DataCollectionIntegration>();
    if (!integration->initialize()) {
        return nullptr;
    }
    return integration;
}

// Convenience functions
void collect_machine_data_on_first_connection(DataCollectionIntegration& integration) {
    // This function is called automatically when a printer connects
    // The actual collection happens in on_printer_connected()
}

void collect_filament_data_on_material_change(DataCollectionIntegration& integration) {
    // This would be called when the user changes the filament material
    // For now, it's handled automatically in on_print_completed()
}

void collect_print_settings_on_successful_print(DataCollectionIntegration& integration) {
    // This would be called when a print completes successfully
    // For now, it's handled automatically in on_print_completed()
}

// Data quality validation
bool validate_data_quality(const MachineProfile& profile) {
    // Basic validation for machine profile data
    if (profile.build_volume_x_mm <= 0 || profile.build_volume_x_mm > 2000) return false;
    if (profile.build_volume_y_mm <= 0 || profile.build_volume_y_mm > 2000) return false;
    if (profile.build_volume_z_mm <= 0 || profile.build_volume_z_mm > 2000) return false;
    if (profile.nozzle_diameter_mm <= 0 || profile.nozzle_diameter_mm > 2.0) return false;
    if (profile.max_extruder_temp_celsius <= 0 || profile.max_extruder_temp_celsius > 500) return false;

    return true;
}

bool validate_data_quality(const FilamentProfile& profile) {
    // Basic validation for filament profile data
    if (profile.material_type.empty()) return false;
    if (profile.diameter_mm <= 0 || profile.diameter_mm > 5.0) return false;
    if (profile.density_g_cm3 <= 0 || profile.density_g_cm3 > 10.0) return false;
    if (profile.min_temp_celsius <= 0 || profile.min_temp_celsius > 400) return false;
    if (profile.max_temp_celsius <= profile.min_temp_celsius || profile.max_temp_celsius > 500) return false;

    return true;
}

bool validate_data_quality(const PrintSettingsProfile& settings) {
    // Basic validation for print settings data
    if (settings.layer_height_mm <= 0 || settings.layer_height_mm > 5.0) return false;
    if (settings.line_width_mm <= 0 || settings.line_width_mm > 5.0) return false;
    if (settings.infill_density_percent < 0 || settings.infill_density_percent > 100) return false;
    if (settings.print_speed_mm_s <= 0 || settings.print_speed_mm_s > 500) return false;
    if (settings.nozzle_temp_celsius <= 0 || settings.nozzle_temp_celsius > 500) return false;

    return true;
}

// Utility functions
std::string generate_data_summary(const DataCollectionStats& stats) {
    std::stringstream summary;
    summary << "Total: " << stats.total_records_collected << " records";
    if (stats.total_records_shared > 0) {
        summary << " (" << stats.total_records_shared << " shared)";
    }
    return summary.str();
}

std::string format_privacy_level(PrivacyLevel level) {
    switch (level) {
        case PrivacyLevel::NONE: return "None";
        case PrivacyLevel::MINIMAL: return "Minimal";
        case PrivacyLevel::STANDARD: return "Standard";
        case PrivacyLevel::DETAILED: return "Detailed";
        default: return "Unknown";
    }
}

std::string format_consent_status(ConsentStatus status) {
    switch (status) {
        case ConsentStatus::NOT_ASKED: return "Not Asked";
        case ConsentStatus::GRANTED: return "Granted";
        case ConsentStatus::DENIED: return "Denied";
        case ConsentStatus::REVOKED: return "Revoked";
        default: return "Unknown";
    }
}

}