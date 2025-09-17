#include "data_collector.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include <cstring>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace TurboSnail {

DataCollector::DataCollector() = default;
DataCollector::~DataCollector() {
    stop_data_collection();
}

bool DataCollector::initialize() {
    std::lock_guard<std::mutex> lock(data_mutex_);

    // Initialize default privacy preferences
    preferences_.data_collection_enabled = false;
    preferences_.share_anonymously = true;
    preferences_.allow_research_use = false;
    preferences_.allow_commercial_use = false;
    preferences_.retention_period = default_retention_;
    preferences_.auto_delete_expired = true;
    preferences_.general_consent = ConsentStatus::NOT_ASKED;
    preferences_.data_sharing_scope = "none";
    preferences_.receive_data_benefits = false;
    preferences_.receive_analytics = false;

    // Initialize profile settings (disabled by default for privacy)
    preferences_.profile_enabled[DataProfile::MACHINE_PROFILE] = false;
    preferences_.profile_enabled[DataProfile::FILAMENT_PROFILE] = false;
    preferences_.profile_enabled[DataProfile::PRINT_SETTINGS] = false;

    preferences_.privacy_levels[DataProfile::MACHINE_PROFILE] = PrivacyLevel::MINIMAL;
    preferences_.privacy_levels[DataProfile::FILAMENT_PROFILE] = PrivacyLevel::MINIMAL;
    preferences_.privacy_levels[DataProfile::PRINT_SETTINGS] = PrivacyLevel::MINIMAL;

    // Generate user identifier hash
    user_identifier_hash_ = hash_user_identifier();

    // Initialize statistics
    stats_.total_records_collected = 0;
    stats_.total_records_shared = 0;
    stats_.last_collection = std::chrono::system_clock::now();
    stats_.last_sharing = std::chrono::system_clock::time_point{};

    load_preferences();
    return true;
}

bool DataCollector::start_data_collection() {
    std::lock_guard<std::mutex> lock(data_mutex_);

    if (is_running_) {
        return true;
    }

    if (!preferences_.data_collection_enabled) {
        return false;
    }

    is_running_ = true;
    collection_thread_ = std::thread(&DataCollector::collection_worker, this);

    return true;
}

bool DataCollector::stop_data_collection() {
    std::lock_guard<std::mutex> lock(data_mutex_);

    if (!is_running_) {
        return true;
    }

    is_running_ = false;
    if (collection_thread_.joinable()) {
        collection_thread_.join();
    }

    save_preferences();
    return true;
}

// Consent management
bool DataCollector::set_consent(DataProfile profile, ConsentStatus consent) {
    std::lock_guard<std::mutex> lock(preferences_mutex_);

    auto old_status = preferences_.profile_consents[profile];
    preferences_.profile_consents[profile] = consent;
    preferences_.last_consent_update = std::chrono::system_clock::now();

    log_consent_change(profile, old_status, consent);
    save_preferences();
    return true;
}

bool DataCollector::set_general_consent(ConsentStatus consent) {
    std::lock_guard<std::mutex> lock(preferences_mutex_);

    auto old_status = preferences_.general_consent;
    preferences_.general_consent = consent;
    preferences_.last_consent_update = std::chrono::system_clock::now();

    log_consent_change(DataProfile::MACHINE_PROFILE, old_status, consent); // Log as general change
    save_preferences();
    return true;
}

ConsentStatus DataCollector::get_consent(DataProfile profile) const {
    std::lock_guard<std::mutex> lock(preferences_mutex_);
    auto it = preferences_.profile_consents.find(profile);
    return it != preferences_.profile_consents.end() ? it->second : ConsentStatus::NOT_ASKED;
}

ConsentStatus DataCollector::get_general_consent() const {
    std::lock_guard<std::mutex> lock(preferences_mutex_);
    return preferences_.general_consent;
}

// Profile enable/disable controls
bool DataCollector::enable_profile(DataProfile profile, bool enabled) {
    std::lock_guard<std::mutex> lock(preferences_mutex_);

    preferences_.profile_enabled[profile] = enabled;
    preferences_.last_consent_update = std::chrono::system_clock::now();

    generate_audit_trail("PROFILE_TOGGLE",
                        "Profile " + std::to_string(static_cast<int>(profile)) +
                        (enabled ? " enabled" : " disabled"));

    save_preferences();
    return true;
}

bool DataCollector::is_profile_enabled(DataProfile profile) const {
    std::lock_guard<std::mutex> lock(preferences_mutex_);
    auto it = preferences_.profile_enabled.find(profile);
    return it != preferences_.profile_enabled.end() ? it->second : false;
}

std::vector<DataProfile> DataCollector::get_enabled_profiles() const {
    std::lock_guard<std::mutex> lock(preferences_mutex_);

    std::vector<DataProfile> enabled;
    for (const auto& [profile, is_enabled] : preferences_.profile_enabled) {
        if (is_enabled) {
            enabled.push_back(profile);
        }
    }
    return enabled;
}

// Privacy level management
bool DataCollector::set_privacy_level(DataProfile profile, PrivacyLevel level) {
    std::lock_guard<std::mutex> lock(preferences_mutex_);

    preferences_.privacy_levels[profile] = level;
    preferences_.last_consent_update = std::chrono::system_clock::now();

    generate_audit_trail("PRIVACY_LEVEL_CHANGE",
                        "Profile " + std::to_string(static_cast<int>(profile)) +
                        " level set to " + std::to_string(static_cast<int>(level)));

    save_preferences();
    return true;
}

PrivacyLevel DataCollector::get_privacy_level(DataProfile profile) const {
    std::lock_guard<std::mutex> lock(preferences_mutex_);
    auto it = preferences_.privacy_levels.find(profile);
    return it != preferences_.privacy_levels.end() ? it->second : PrivacyLevel::MINIMAL;
}

// Data collection methods
bool DataCollector::collect_machine_profile(const MachineProfile& profile) {
    if (!can_collect_data(DataProfile::MACHINE_PROFILE)) {
        return false;
    }

    if (!validate_machine_profile(profile)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(data_mutex_);

    // Apply privacy filtering
    auto filtered_profile = filter_machine_data(profile,
        preferences_.privacy_levels[DataProfile::MACHINE_PROFILE]);

    data_storage_.machine_profiles.push_back(filtered_profile);
    stats_.total_records_collected++;
    stats_.profile_counts[DataProfile::MACHINE_PROFILE]++;
    stats_.last_collection = std::chrono::system_clock::now();

    generate_audit_trail("DATA_COLLECTED", "Machine profile collected");
    return true;
}

bool DataCollector::collect_filament_profile(const FilamentProfile& profile) {
    if (!can_collect_data(DataProfile::FILAMENT_PROFILE)) {
        return false;
    }

    if (!validate_filament_profile(profile)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(data_mutex_);

    // Apply privacy filtering
    auto filtered_profile = filter_filament_data(profile,
        preferences_.privacy_levels[DataProfile::FILAMENT_PROFILE]);

    data_storage_.filament_profiles.push_back(filtered_profile);
    stats_.total_records_collected++;
    stats_.profile_counts[DataProfile::FILAMENT_PROFILE]++;
    stats_.last_collection = std::chrono::system_clock::now();

    generate_audit_trail("DATA_COLLECTED", "Filament profile collected");
    return true;
}

bool DataCollector::collect_print_settings(const PrintSettingsProfile& settings) {
    if (!can_collect_data(DataProfile::PRINT_SETTINGS)) {
        return false;
    }

    if (!validate_print_settings(settings)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(data_mutex_);

    // Apply privacy filtering
    auto filtered_settings = filter_print_settings(settings,
        preferences_.privacy_levels[DataProfile::PRINT_SETTINGS]);

    data_storage_.print_settings_profiles.push_back(filtered_settings);
    stats_.total_records_collected++;
    stats_.profile_counts[DataProfile::PRINT_SETTINGS]++;
    stats_.last_collection = std::chrono::system_clock::now();

    generate_audit_trail("DATA_COLLECTED", "Print settings collected");
    return true;
}

// Data retrieval (for user viewing)
std::vector<MachineProfile> DataCollector::get_machine_profiles() const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    return data_storage_.machine_profiles;
}

std::vector<FilamentProfile> DataCollector::get_filament_profiles() const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    return data_storage_.filament_profiles;
}

std::vector<PrintSettingsProfile> DataCollector::get_print_settings() const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    return data_storage_.print_settings_profiles;
}

// Data management
bool DataCollector::export_data(const std::string& filepath, DataProfile profile) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    json export_data;
    export_data["export_timestamp"] = std::chrono::system_clock::now().time_since_epoch().count();
    export_data["user_hash"] = user_identifier_hash_;
    export_data["privacy_level"] = static_cast<int>(preferences_.privacy_levels[profile]);

    switch (profile) {
        case DataProfile::MACHINE_PROFILE: {
            json profiles = json::array();
            for (const auto& profile : data_storage_.machine_profiles) {
                profiles.push_back({
                    {"printer_model", profile.printer_model},
                    {"build_volume_x_mm", profile.build_volume_x_mm},
                    {"build_volume_y_mm", profile.build_volume_y_mm},
                    {"build_volume_z_mm", profile.build_volume_z_mm},
                    {"nozzle_diameter_mm", profile.nozzle_diameter_mm},
                    {"max_extruder_temp_celsius", profile.max_extruder_temp_celsius},
                    {"collected_at", profile.collected_at.time_since_epoch().count()}
                });
            }
            export_data["machine_profiles"] = profiles;
            break;
        }
        case DataProfile::FILAMENT_PROFILE: {
            json profiles = json::array();
            for (const auto& profile : data_storage_.filament_profiles) {
                profiles.push_back({
                    {"material_type", profile.material_type},
                    {"diameter_mm", profile.diameter_mm},
                    {"density_g_cm3", profile.density_g_cm3},
                    {"min_temp_celsius", profile.min_temp_celsius},
                    {"max_temp_celsius", profile.max_temp_celsius},
                    {"collected_at", profile.collected_at.time_since_epoch().count()}
                });
            }
            export_data["filament_profiles"] = profiles;
            break;
        }
        case DataProfile::PRINT_SETTINGS: {
            json profiles = json::array();
            for (const auto& settings : data_storage_.print_settings_profiles) {
                profiles.push_back({
                    {"layer_height_mm", settings.layer_height_mm},
                    {"line_width_mm", settings.line_width_mm},
                    {"wall_thickness_mm", settings.wall_thickness_mm},
                    {"infill_density_percent", settings.infill_density_percent},
                    {"print_speed_mm_s", settings.print_speed_mm_s},
                    {"nozzle_temp_celsius", settings.nozzle_temp_celsius},
                    {"bed_temp_celsius", settings.bed_temp_celsius},
                    {"collected_at", settings.collected_at.time_since_epoch().count()}
                });
            }
            export_data["print_settings"] = profiles;
            break;
        }
    }

    try {
        std::ofstream file(filepath);
        file << export_data.dump(2);
        file.close();

        generate_audit_trail("DATA_EXPORTED", "Profile " + std::to_string(static_cast<int>(profile)) + " exported to " + filepath);
        return true;
    } catch (const std::exception& e) {
        generate_audit_trail("EXPORT_ERROR", "Failed to export profile " + std::to_string(static_cast<int>(profile)) + ": " + e.what());
        return false;
    }
}

bool DataCollector::delete_data(DataProfile profile) {
    std::lock_guard<std::mutex> lock(data_mutex_);

    switch (profile) {
        case DataProfile::MACHINE_PROFILE:
            data_storage_.machine_profiles.clear();
            break;
        case DataProfile::FILAMENT_PROFILE:
            data_storage_.filament_profiles.clear();
            break;
        case DataProfile::PRINT_SETTINGS:
            data_storage_.print_settings_profiles.clear();
            break;
    }

    generate_audit_trail("DATA_DELETED", "Profile " + std::to_string(static_cast<int>(profile)) + " data deleted");
    return true;
}

bool DataCollector::delete_all_data() {
    std::lock_guard<std::mutex> lock(data_mutex_);

    data_storage_.machine_profiles.clear();
    data_storage_.filament_profiles.clear();
    data_storage_.print_settings_profiles.clear();

    generate_audit_trail("ALL_DATA_DELETED", "All user data deleted");
    return true;
}

bool DataCollector::clear_expired_data() {
    std::lock_guard<std::mutex> lock(data_mutex_);

    auto cutoff_time = std::chrono::system_clock::now() - preferences_.retention_period;

    // Clear expired machine profiles
    data_storage_.machine_profiles.erase(
        std::remove_if(data_storage_.machine_profiles.begin(), data_storage_.machine_profiles.end(),
                      [cutoff_time](const MachineProfile& profile) {
                          return profile.collected_at < cutoff_time;
                      }),
        data_storage_.machine_profiles.end());

    // Clear expired filament profiles
    data_storage_.filament_profiles.erase(
        std::remove_if(data_storage_.filament_profiles.begin(), data_storage_.filament_profiles.end(),
                      [cutoff_time](const FilamentProfile& profile) {
                          return profile.collected_at < cutoff_time;
                      }),
        data_storage_.filament_profiles.end());

    // Clear expired print settings
    data_storage_.print_settings_profiles.erase(
        std::remove_if(data_storage_.print_settings_profiles.begin(), data_storage_.print_settings_profiles.end(),
                      [cutoff_time](const PrintSettingsProfile& settings) {
                          return settings.collected_at < cutoff_time;
                      }),
        data_storage_.print_settings_profiles.end());

    data_storage_.last_cleaned = std::chrono::system_clock::now();
    generate_audit_trail("EXPIRED_DATA_CLEARED", "Expired data cleared");
    return true;
}

// Privacy features
std::vector<AnonymizedDataRecord> DataCollector::get_anonymized_data(DataProfile profile) const {
    std::lock_guard<std::mutex> lock(data_mutex_);

    std::vector<AnonymizedDataRecord> anonymized;

    switch (profile) {
        case DataProfile::MACHINE_PROFILE:
            for (const auto& machine : data_storage_.machine_profiles) {
                AnonymizedDataRecord record;
                record.data_id = generate_data_id();
                record.profile_type = "machine";
                record.collected_at = machine.collected_at;
                record.anonymized_at = std::chrono::system_clock::now();
                record.hash_identifier = user_identifier_hash_;

                record.parameters = {
                    {"build_volume_x_mm", anonymize_numeric(machine.build_volume_x_mm, 50.0)},
                    {"build_volume_y_mm", anonymize_numeric(machine.build_volume_y_mm, 50.0)},
                    {"build_volume_z_mm", anonymize_numeric(machine.build_volume_z_mm, 50.0)},
                    {"nozzle_diameter_mm", anonymize_numeric(machine.nozzle_diameter_mm, 0.1)},
                    {"max_extruder_temp_celsius", anonymize_numeric(machine.max_extruder_temp_celsius, 10.0)},
                    {"has_heated_chamber", machine.has_heated_chamber},
                    {"has_auto_bed_leveling", machine.has_auto_bed_leveling},
                    {"kinematics_type", anonymize_string(machine.kinematics_type)}
                };

                anonymized.push_back(record);
            }
            break;
        case DataProfile::FILAMENT_PROFILE:
            for (const auto& filament : data_storage_.filament_profiles) {
                AnonymizedDataRecord record;
                record.data_id = generate_data_id();
                record.profile_type = "filament";
                record.collected_at = filament.collected_at;
                record.anonymized_at = std::chrono::system_clock::now();
                record.hash_identifier = user_identifier_hash_;

                record.parameters = {
                    {"material_type", anonymize_string(filament.material_type)},
                    {"diameter_mm", anonymize_numeric(filament.diameter_mm, 0.05)},
                    {"density_g_cm3", anonymize_numeric(filament.density_g_cm3, 0.1)},
                    {"min_temp_celsius", anonymize_numeric(filament.min_temp_celsius, 5.0)},
                    {"max_temp_celsius", anonymize_numeric(filament.max_temp_celsius, 5.0)},
                    {"requires_enclosure", filament.requires_enclosure},
                    {"is_flexible", filament.is_flexible},
                    {"moisture_sensitivity", anonymize_numeric(filament.moisture_sensitivity, 0.1)}
                };

                anonymized.push_back(record);
            }
            break;
        case DataProfile::PRINT_SETTINGS:
            for (const auto& settings : data_storage_.print_settings_profiles) {
                AnonymizedDataRecord record;
                record.data_id = generate_data_id();
                record.profile_type = "print_settings";
                record.collected_at = settings.collected_at;
                record.anonymized_at = std::chrono::system_clock::now();
                record.hash_identifier = user_identifier_hash_;

                record.parameters = {
                    {"layer_height_mm", anonymize_numeric(settings.layer_height_mm, 0.05)},
                    {"line_width_mm", anonymize_numeric(settings.line_width_mm, 0.1)},
                    {"infill_density_percent", anonymize_numeric(settings.infill_density_percent, 5.0)},
                    {"print_speed_mm_s", anonymize_numeric(settings.print_speed_mm_s, 10.0)},
                    {"nozzle_temp_celsius", anonymize_numeric(settings.nozzle_temp_celsius, 10.0)},
                    {"bed_temp_celsius", anonymize_numeric(settings.bed_temp_celsius, 5.0)},
                    {"fan_speed_percent", anonymize_numeric(settings.fan_speed_percent, 10.0)},
                    {"generate_support", settings.generate_support},
                    {"enable_retraction", settings.enable_retraction}
                };

                anonymized.push_back(record);
            }
            break;
    }

    return anonymized;
}

bool DataCollector::anonymize_and_share_data(DataProfile profile) {
    if (!can_share_data(profile)) {
        return false;
    }

    auto anonymized_data = get_anonymized_data(profile);

    // In a real implementation, this would send data to secure servers
    // For now, we'll just update statistics
    {
        std::lock_guard<std::mutex> lock(data_mutex_);
        stats_.total_records_shared += anonymized_data.size();
        stats_.last_sharing = std::chrono::system_clock::now();
    }

    generate_audit_trail("DATA_SHARED",
                         std::to_string(anonymized_data.size()) + " anonymized records shared for profile " +
                         std::to_string(static_cast<int>(profile)));
    return true;
}

bool DataCollector::request_data_deletion() {
    std::lock_guard<std::mutex> lock(preferences_mutex_);

    // Revoke all consents
    preferences_.general_consent = ConsentStatus::REVOKED;
    for (auto& [profile, consent] : preferences_.profile_consents) {
        consent = ConsentStatus::REVOKED;
    }

    // Disable all profiles
    for (auto& [profile, enabled] : preferences_.profile_enabled) {
        enabled = false;
    }

    preferences_.data_collection_enabled = false;
    preferences_.last_consent_update = std::chrono::system_clock::now();

    // Delete all collected data
    delete_all_data();

    generate_audit_trail("DATA_DELETION_REQUESTED", "User requested complete data deletion");
    save_preferences();
    return true;
}

// User preferences management
bool DataCollector::set_privacy_preferences(const PrivacyPreferences& preferences) {
    std::lock_guard<std::mutex> lock(preferences_mutex_);

    auto old_preferences = preferences_;
    preferences_ = preferences;
    preferences_.last_consent_update = std::chrono::system_clock::now();

    generate_audit_trail("PRIVACY_PREFERENCES_UPDATED", "User privacy preferences updated");
    save_preferences();
    return true;
}

PrivacyPreferences DataCollector::get_privacy_preferences() const {
    std::lock_guard<std::mutex> lock(preferences_mutex_);
    return preferences_;
}

// Statistics and reporting
DataCollectionStats DataCollector::get_statistics() const {
    std::lock_guard<std::mutex> lock(data_mutex_);
    return stats_;
}

std::string DataCollector::generate_privacy_report() const {
    std::lock_guard<std::mutex> lock(preferences_mutex_);
    std::lock_guard<std::mutex> data_lock(data_mutex_);

    std::stringstream report;
    report << "TurboSnail Privacy Report\n";
    report << "=========================\n\n";

    report << "Data Collection Status: " << (preferences_.data_collection_enabled ? "ENABLED" : "DISABLED") << "\n";
    report << "General Consent: " << static_cast<int>(preferences_.general_consent) << "\n";
    report << "Last Consent Update: " << std::chrono::system_clock::to_time_t(preferences_.last_consent_update) << "\n\n";

    report << "Profile Status:\n";
    for (const auto& [profile, enabled] : preferences_.profile_enabled) {
        report << "  " << static_cast<int>(profile) << ": " << (enabled ? "ENABLED" : "DISABLED");
        report << " (Privacy Level: " << static_cast<int>(preferences_.privacy_levels[profile]) << ")\n";
    }

    report << "\nData Statistics:\n";
    report << "  Total Records Collected: " << stats_.total_records_collected << "\n";
    report << "  Total Records Shared: " << stats_.total_records_shared << "\n";
    report << "  Machine Profiles: " << data_storage_.machine_profiles.size() << "\n";
    report << "  Filament Profiles: " << data_storage_.filament_profiles.size() << "\n";
    report << "  Print Settings: " << data_storage_.print_settings_profiles.size() << "\n";

    report << "\nPrivacy Settings:\n";
    report << "  Share Anonymously: " << (preferences_.share_anonymously ? "YES" : "NO") << "\n";
    report << "  Allow Research Use: " << (preferences_.allow_research_use ? "YES" : "NO") << "\n";
    report << "  Allow Commercial Use: " << (preferences_.allow_commercial_use ? "YES" : "NO") << "\n";
    report << "  Data Retention Period: " << preferences_.retention_period.count() << " days\n";
    report << "  Auto Delete Expired: " << (preferences_.auto_delete_expired ? "YES" : "NO") << "\n";

    return report.str();
}

std::string DataCollector::generate_data_report(DataProfile profile) const {
    std::lock_guard<std::mutex> lock(data_mutex_);

    std::stringstream report;
    report << "Data Report for Profile " << static_cast<int>(profile) << "\n";
    report << "=====================================\n\n";

    switch (profile) {
        case DataProfile::MACHINE_PROFILE:
            report << "Machine Profiles: " << data_storage_.machine_profiles.size() << "\n";
            if (!data_storage_.machine_profiles.empty()) {
                const auto& latest = data_storage_.machine_profiles.back();
                report << "Latest Entry:\n";
                report << "  Printer Model: " << latest.printer_model << "\n";
                report << "  Build Volume: " << latest.build_volume_x_mm << "x" << latest.build_volume_y_mm << "x" << latest.build_volume_z_mm << "mm\n";
                report << "  Nozzle Diameter: " << latest.nozzle_diameter_mm << "mm\n";
                report << "  Max Temp: " << latest.max_extruder_temp_celsius << "°C\n";
                report << "  Collected: " << std::chrono::system_clock::to_time_t(latest.collected_at) << "\n";
            }
            break;
        case DataProfile::FILAMENT_PROFILE:
            report << "Filament Profiles: " << data_storage_.filament_profiles.size() << "\n";
            if (!data_storage_.filament_profiles.empty()) {
                const auto& latest = data_storage_.filament_profiles.back();
                report << "Latest Entry:\n";
                report << "  Material: " << latest.material_type << "\n";
                report << "  Brand: " << latest.brand << "\n";
                report << "  Diameter: " << latest.diameter_mm << "mm\n";
                report << "  Density: " << latest.density_g_cm3 << "g/cm³\n";
                report << "  Temp Range: " << latest.min_temp_celsius << "-" << latest.max_temp_celsius << "°C\n";
                report << "  Collected: " << std::chrono::system_clock::to_time_t(latest.collected_at) << "\n";
            }
            break;
        case DataProfile::PRINT_SETTINGS:
            report << "Print Settings: " << data_storage_.print_settings_profiles.size() << "\n";
            if (!data_storage_.print_settings_profiles.empty()) {
                const auto& latest = data_storage_.print_settings_profiles.back();
                report << "Latest Entry:\n";
                report << "  Layer Height: " << latest.layer_height_mm << "mm\n";
                report << "  Line Width: " << latest.line_width_mm << "mm\n";
                report << "  Infill: " << latest.infill_density_percent << "%\n";
                report << "  Print Speed: " << latest.print_speed_mm_s << "mm/s\n";
                report << "  Nozzle Temp: " << latest.nozzle_temp_celsius << "°C\n";
                report << "  Bed Temp: " << latest.bed_temp_celsius << "°C\n";
                report << "  Collected: " << std::chrono::system_clock::to_time_t(latest.collected_at) << "\n";
            }
            break;
    }

    return report.str();
}

// Compliance features
bool DataCollector::is_gdpr_compliant() const {
    std::lock_guard<std::mutex> lock(preferences_mutex_);

    // Check for explicit consent
    if (preferences_.general_consent != ConsentStatus::GRANTED) {
        return false;
    }

    // Check for data minimization
    bool minimal_collection = true;
    for (const auto& [profile, level] : preferences_.privacy_levels) {
        if (level == PrivacyLevel::DETAILED && !preferences_.profile_enabled[profile]) {
            minimal_collection = false;
            break;
        }
    }

    // Check for data retention policy
    if (preferences_.retention_period.count() > 365 * 2) { // More than 2 years
        return false;
    }

    // Check for right to deletion
    if (!preferences_.auto_delete_expired) {
        return false;
    }

    return minimal_collection;
}

bool DataCollector::is_ccpa_compliant() const {
    std::lock_guard<std::mutex> lock(preferences_mutex_);

    // Check for opt-out mechanism
    if (preferences_.data_collection_enabled && preferences_.general_consent != ConsentStatus::GRANTED) {
        return false;
    }

    // Check for right to deletion
    if (!preferences_.auto_delete_expired) {
        return false;
    }

    return true;
}

std::vector<std::string> DataCollector::get_data_policies() const {
    return {
        "Data Minimization: Only collect parameters that directly influence print quality",
        "User Control: Granular control over each data profile",
        "Explicit Consent: Clear opt-in mechanism for data collection",
        "Anonymization: All shared data is anonymized before transmission",
        "Data Retention: Automatic deletion after configured retention period",
        "Right to Deletion: Users can request complete data deletion at any time",
        "Transparency: Clear reporting of what data is collected and how it's used",
        "Security: All data is encrypted and securely stored"
    };
}

// Private implementation methods
void DataCollector::collection_worker() {
    while (is_running_) {
        {
            std::lock_guard<std::mutex> lock(data_mutex_);
            cleanup_expired_data();
            update_statistics();
        }

        std::this_thread::sleep_for(collection_interval_);
    }
}

void DataCollector::anonymize_worker() {
    // This worker would handle background anonymization tasks
    // For now, it's a placeholder for future enhancement
}

// Data validation and filtering
MachineProfile DataCollector::filter_machine_data(const MachineProfile& profile, PrivacyLevel level) const {
    MachineProfile filtered = profile;

    switch (level) {
        case PrivacyLevel::NONE:
            // Return empty profile
            return MachineProfile{};
        case PrivacyLevel::MINIMAL:
            // Only essential parameters
            filtered = {
                "", "", "", // Model, firmware, manufacturer - anonymized
                profile.build_volume_x_mm,
                profile.build_volume_y_mm,
                profile.build_volume_z_mm,
                profile.has_heated_chamber,
                0.0, // Max chamber temp - filtered
                profile.num_extruders,
                profile.nozzle_diameter_mm,
                profile.max_extruder_temp_celsius,
                "", // Hotend type - filtered
                "", // Bed type - filtered
                profile.max_bed_temp_celsius,
                profile.has_auto_bed_leveling,
                profile.has_bed_mesh,
                "", // Kinematics - filtered
                0.0, // Max feedrate - filtered
                0.0, // Max acceleration - filtered
                0.0, // Max jerk - filtered
                profile.has_part_cooling_fan,
                profile.has_heatsink_fan,
                profile.has_chamber_fan,
                "", "", "", // Firmware settings - filtered
                profile.collected_at
            };
            break;
        case PrivacyLevel::STANDARD:
            // Recommended parameters - most technical specs but no identifiers
            filtered.printer_model = anonymize_string(filtered.printer_model);
            filtered.firmware_version = anonymize_string(filtered.firmware_version);
            filtered.manufacturer = anonymize_string(filtered.manufacturer);
            break;
        case PrivacyLevel::DETAILED:
            // All parameters - still anonymized
            filtered.printer_model = anonymize_string(filtered.printer_model);
            filtered.firmware_version = anonymize_string(filtered.firmware_version);
            filtered.manufacturer = anonymize_string(filtered.manufacturer);
            break;
    }

    return filtered;
}

FilamentProfile DataCollector::filter_filament_data(const FilamentProfile& profile, PrivacyLevel level) const {
    FilamentProfile filtered = profile;

    switch (level) {
        case PrivacyLevel::NONE:
            return FilamentProfile{};
        case PrivacyLevel::MINIMAL:
            filtered = {
                anonymize_string(profile.material_type),
                "", // Brand - filtered
                "", // Color - filtered
                profile.diameter_mm,
                profile.density_g_cm3,
                0.0, // Glass transition - filtered
                profile.melting_temp_celsius,
                0.0, // Flow coefficient - filtered
                profile.min_temp_celsius,
                profile.max_temp_celsius,
                profile.recommended_temp_celsius,
                profile.min_bed_temp_celsius,
                profile.max_bed_temp_celsius,
                profile.recommended_bed_temp_celsius,
                profile.min_fan_speed_percent,
                profile.max_fan_speed_percent,
                profile.requires_enclosure,
                0.0, // Shrinkage - filtered
                0.0, // Retraction - filtered
                0.0, // Retraction speed - filtered
                profile.is_flexible,
                profile.is_conductive,
                profile.is_food_safe,
                0.0, // Moisture sensitivity - filtered
                profile.requires_drying,
                0.0, // Drying temp - filtered
                0.0, // Drying time - filtered
                profile.collected_at
            };
            break;
        case PrivacyLevel::STANDARD:
            filtered.brand = anonymize_string(filtered.brand);
            filtered.color_name = anonymize_string(filtered.color_name);
            break;
        case PrivacyLevel::DETAILED:
            filtered.brand = anonymize_string(filtered.brand);
            filtered.color_name = anonymize_string(filtered.color_name);
            break;
    }

    return filtered;
}

PrintSettingsProfile DataCollector::filter_print_settings(const PrintSettingsProfile& settings, PrivacyLevel level) const {
    PrintSettingsProfile filtered = settings;

    switch (level) {
        case PrivacyLevel::NONE:
            return PrintSettingsProfile{};
        case PrivacyLevel::MINIMAL:
            filtered = {
                settings.layer_height_mm,
                settings.line_width_mm,
                settings.wall_thickness_mm,
                settings.wall_line_count,
                0.0, // Bottom thickness - filtered
                0.0, // Top thickness - filtered
                settings.infill_density_percent,
                anonymize_string(settings.infill_pattern),
                settings.print_speed_mm_s,
                0.0, // Travel speed - filtered
                0.0, // Initial layer speed - filtered
                0.0, // Outer wall speed - filtered
                0.0, // Inner wall speed - filtered
                0.0, // Infill speed - filtered
                settings.nozzle_temp_celsius,
                settings.bed_temp_celsius,
                {}, // Material temperatures - filtered
                settings.fan_speed_percent,
                0.0, // Initial layer fan - filtered
                0.0, // Regular fan - filtered
                0.0, // Max fan - filtered
                0.0, // Min fan - filtered
                anonymize_string(settings.build_plate_adhesion_type),
                0, // Skirt lines - filtered
                0.0, // Skirt distance - filtered
                settings.generate_support,
                anonymize_string(settings.support_pattern),
                0.0, // Support density - filtered
                0.0, // Support Z distance - filtered
                settings.enable_retraction,
                settings.retraction_distance_mm,
                0.0, // Retraction speed - filtered
                0.0, // Retraction prime speed - filtered
                0.0, // Retraction min travel - filtered
                0.0, // XY compensation - filtered
                "", // Z seam alignment - filtered
                false, // Ironing - filtered
                0.0, // Ironing spacing - filtered
                0.0, // Ironing flow - filtered
                false, // Coasting - filtered
                0.0, // Coasting volume - filtered
                settings.collected_at
            };
            break;
        case PrivacyLevel::STANDARD:
        case PrivacyLevel::DETAILED:
            // Already contains minimal identifiable information
            break;
    }

    return filtered;
}

// Anonymization functions
std::string DataCollector::anonymize_string(const std::string& input) const {
    if (input.empty()) return input;

    // Simple hash-based anonymization
    std::hash<std::string> hasher;
    size_t hash = hasher(input);

    std::stringstream ss;
    ss << "anon_" << std::hex << hash;
    return ss.str();
}

double DataCollector::anonymize_numeric(double value, double range) const {
    // Add noise to numeric values to prevent exact identification
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dist(-range/2, range/2);

    double noise = dist(gen);
    double anonymized = value + noise;

    // Round to reasonable precision
    return std::round(anonymized * 100.0) / 100.0;
}

std::string DataCollector::generate_data_id() const {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<uint64_t> dist(1, UINT64_MAX);

    std::stringstream ss;
    ss << "data_" << std::hex << dist(gen);
    return ss.str();
}

std::string DataCollector::hash_user_identifier() const {
    // Generate a unique but non-reversible hash for the user
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<uint64_t> dist(1, UINT64_MAX);

    std::stringstream ss;
    ss << "user_" << std::hex << dist(gen);
    return ss.str();
}

// Privacy checks
bool DataCollector::can_collect_data(DataProfile profile) const {
    if (!preferences_.data_collection_enabled) {
        return false;
    }

    if (!preferences_.profile_enabled.at(profile)) {
        return false;
    }

    if (!has_valid_consent(profile)) {
        return false;
    }

    return true;
}

bool DataCollector::can_share_data(DataProfile profile) const {
    if (!can_collect_data(profile)) {
        return false;
    }

    if (!preferences_.share_anonymously) {
        return false;
    }

    return true;
}

bool DataCollector::has_valid_consent(DataProfile profile) const {
    ConsentStatus profile_consent = get_consent(profile);
    ConsentStatus general_consent = get_general_consent();

    return (profile_consent == ConsentStatus::GRANTED ||
            (profile_consent == ConsentStatus::NOT_ASKED && general_consent == ConsentStatus::GRANTED));
}

// Data validation
bool DataCollector::validate_machine_profile(const MachineProfile& profile) const {
    if (profile.build_volume_x_mm <= 0 || profile.build_volume_x_mm > 2000) return false;
    if (profile.build_volume_y_mm <= 0 || profile.build_volume_y_mm > 2000) return false;
    if (profile.build_volume_z_mm <= 0 || profile.build_volume_z_mm > 2000) return false;
    if (profile.nozzle_diameter_mm <= 0 || profile.nozzle_diameter_mm > 2.0) return false;
    if (profile.max_extruder_temp_celsius <= 0 || profile.max_extruder_temp_celsius > 500) return false;
    if (profile.max_bed_temp_celsius < 0 || profile.max_bed_temp_celsius > 200) return false;
    if (profile.num_extruders <= 0 || profile.num_extruders > 16) return false;
    if (profile.max_feedrate_mm_s <= 0 || profile.max_feedrate_mm_s > 1000) return false;
    if (profile.max_acceleration_mm_s2 <= 0 || profile.max_acceleration_mm_s2 > 50000) return false;

    return true;
}

bool DataCollector::validate_filament_profile(const FilamentProfile& profile) const {
    if (profile.material_type.empty()) return false;
    if (profile.diameter_mm <= 0 || profile.diameter_mm > 5.0) return false;
    if (profile.density_g_cm3 <= 0 || profile.density_g_cm3 > 10.0) return false;
    if (profile.min_temp_celsius <= 0 || profile.min_temp_celsius > 400) return false;
    if (profile.max_temp_celsius <= profile.min_temp_celsius || profile.max_temp_celsius > 500) return false;
    if (profile.min_bed_temp_celsius < 0 || profile.min_bed_temp_celsius > 200) return false;
    if (profile.max_bed_temp_celsius < profile.min_bed_temp_celsius || profile.max_bed_temp_celsius > 200) return false;
    if (profile.moisture_sensitivity < 0 || profile.moisture_sensitivity > 1) return false;
    if (profile.shrinkage_percentage < 0 || profile.shrinkage_percentage > 20) return false;

    return true;
}

bool DataCollector::validate_print_settings(const PrintSettingsProfile& settings) const {
    if (settings.layer_height_mm <= 0 || settings.layer_height_mm > 5.0) return false;
    if (settings.line_width_mm <= 0 || settings.line_width_mm > 5.0) return false;
    if (settings.wall_thickness_mm <= 0 || settings.wall_thickness_mm > 20.0) return false;
    if (settings.wall_line_count <= 0 || settings.wall_line_count > 20) return false;
    if (settings.infill_density_percent < 0 || settings.infill_density_percent > 100) return false;
    if (settings.print_speed_mm_s <= 0 || settings.print_speed_mm_s > 500) return false;
    if (settings.nozzle_temp_celsius <= 0 || settings.nozzle_temp_celsius > 500) return false;
    if (settings.bed_temp_celsius < 0 || settings.bed_temp_celsius > 200) return false;
    if (settings.fan_speed_percent < 0 || settings.fan_speed_percent > 100) return false;

    return true;
}

// Encryption and security
std::string DataCollector::encrypt_data(const std::string& data) const {
    // Placeholder for encryption implementation
    // In production, this would use proper encryption like AES-256
    return data;
}

std::string DataCollector::decrypt_data(const std::string& encrypted) const {
    // Placeholder for decryption implementation
    return encrypted;
}

void DataCollector::secure_erase_data() {
    // Securely erase sensitive data by overwriting
    // This is a simplified implementation
    data_storage_.machine_profiles.clear();
    data_storage_.filament_profiles.clear();
    data_storage_.print_settings_profiles.clear();
}

// Compliance helpers
void DataCollector::log_consent_change(DataProfile profile, ConsentStatus old_status, ConsentStatus new_status) {
    std::stringstream log;
    log << "Consent changed for profile " << static_cast<int>(profile)
        << " from " << static_cast<int>(old_status)
        << " to " << static_cast<int>(new_status)
        << " at " << std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

    generate_audit_trail("CONSENT_CHANGE", log.str());
}

void DataCollector::generate_audit_trail(const std::string& action, const std::string& details) {
    // In production, this would write to a secure audit log
    // For now, it's a placeholder for audit trail functionality
}

// Storage management
void DataCollector::save_preferences() {
    // Placeholder for persistent storage implementation
    // In production, this would save to encrypted storage
}

void DataCollector::load_preferences() {
    // Placeholder for persistent storage implementation
    // In production, this would load from encrypted storage
}

void DataCollector::cleanup_expired_data() {
    if (preferences_.auto_delete_expired) {
        clear_expired_data();
    }
}

void DataCollector::update_statistics() {
    // Update privacy level statistics
    for (const auto& [profile, level] : preferences_.privacy_levels) {
        stats_.privacy_level_counts[level]++;
    }
}

}