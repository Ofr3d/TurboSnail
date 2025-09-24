#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>

#include "../discovery/printer_discovery_manager.hpp"
#include "../management/printer_manager.hpp"
#include "../../config/printers/printer_profile.hpp"
#include "../../config/config_integration.hpp"

namespace turbo_snail::printer::integration {

// Profile mapping result
struct ProfileMappingResult {
    bool success = false;
    std::string profile_name;
    double confidence_score = 0.0;
    std::vector<std::string> matched_features;
    std::vector<std::string> missing_features;
    std::vector<std::string> recommendations;
    bool requires_customization = false;
};

// Profile synchronization status
struct ProfileSyncStatus {
    bool is_synchronized = false;
    std::string last_sync_time;
    std::string sync_error;
    std::vector<std::string> unsynced_settings;
    int pending_changes = 0;
};

// Configuration difference
struct ConfigDifference {
    std::string setting_name;
    std::string display_name;
    std::string printer_value;
    std::string profile_value;
    std::string recommended_value;
    bool is_critical = false;
    std::string category;
};

// Auto-configuration result
struct AutoConfigurationResult {
    bool success = false;
    std::string profile_name;
    std::map<std::string, std::string> applied_settings;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
    bool calibration_required = false;
    std::vector<std::string> recommended_calibrations;
};

// Profile integration service
class ProfileIntegrationService {
public:
    static ProfileIntegrationService& instance();

    // Initialization
    void initialize();
    void shutdown();

    // Profile mapping from discovered printer
    ProfileMappingResult map_printer_to_profile(const discovery::DiscoveredPrinter& printer);
    ProfileMappingResult map_managed_printer_to_profile(const management::ManagedPrinter& printer);
    std::vector<ProfileMappingResult> get_compatible_profiles(const discovery::DiscoveredPrinter& printer);

    // Profile synchronization
    ProfileSyncStatus sync_profile_with_printer(const std::string& printer_id, const std::string& profile_name);
    ProfileSyncStatus get_sync_status(const std::string& printer_id);
    bool apply_profile_to_printer(const std::string& printer_id, const std::string& profile_name);
    bool sync_printer_settings_to_profile(const std::string& printer_id, const std::string& profile_name);

    // Configuration differences
    std::vector<ConfigDifference> get_config_differences(const std::string& printer_id, const std::string& profile_name);
    bool resolve_config_differences(const std::string& printer_id, const std::string& profile_name,
                                   const std::vector<ConfigDifference>& differences);
    std::vector<ConfigDifference> get_critical_differences(const std::string& printer_id, const std::string& profile_name);

    // Auto-configuration
    AutoConfigurationResult auto_configure_printer(const discovery::DiscoveredPrinter& printer);
    AutoConfigurationResult auto_configure_from_profile(const std::string& printer_id, const std::string& profile_name);
    bool apply_auto_configuration(const std::string& printer_id, const AutoConfigurationResult& result);

    // Profile management
    bool create_custom_profile(const management::ManagedPrinter& printer, const std::string& profile_name);
    bool update_profile_from_printer(const std::string& printer_id, const std::string& profile_name);
    bool validate_profile_compatibility(const std::string& printer_id, const std::string& profile_name);

    // Bulk operations
    std::map<std::string, ProfileSyncStatus> sync_all_printers();
    std::vector<AutoConfigurationResult> auto_configure_all_printers();
    std::map<std::string, std::vector<std::string>> get_printers_needing_attention();

    // Event callbacks
    using ProfileSyncCallback = std::function<void(const std::string&, const ProfileSyncStatus&)>;
    using AutoConfigCallback = std::function<void(const std::string&, const AutoConfigurationResult&)>;

    void set_profile_sync_callback(ProfileSyncCallback callback);
    void set_auto_config_callback(AutoConfigCallback callback);

private:
    ProfileIntegrationService() = default;

    // Event callbacks
    ProfileSyncCallback profile_sync_callback_;
    AutoConfigCallback auto_config_callback_;

    // Private methods
    config::PrinterProfile discover_to_profile(const discovery::DiscoveredPrinter& printer) const;
    config::PrinterProfile managed_to_profile(const management::ManagedPrinter& printer) const;
    management::ManagedPrinter profile_to_managed(const config::PrinterProfile& profile,
                                                 const management::ManagedPrinter& base_printer) const;

    ProfileMappingResult calculate_profile_match(const discovery::DiscoveredPrinter& printer,
                                                const config::PrinterProfile& profile) const;
    double calculate_confidence_score(const discovery::DiscoveredPrinter& printer,
                                     const config::PrinterProfile& profile) const;

    std::vector<ConfigDifference> compare_configs(const management::ManagedPrinter& printer,
                                                 const config::PrinterProfile& profile) const;
    bool validate_printer_for_profile(const management::ManagedPrinter& printer,
                                    const config::PrinterProfile& profile) const;

    void emit_sync_event(const std::string& printer_id, const ProfileSyncStatus& status);
    void emit_auto_config_event(const std::string& printer_id, const AutoConfigurationResult& result);
};

// Slicing engine integration
class SlicingEngineIntegration {
public:
    struct SlicingJob {
        std::string job_id;
        std::string printer_id;
        std::string input_file;
        std::string output_file;
        std::string profile_name;
        std::map<std::string, std::string> settings_overrides;

        // Job requirements
        std::string required_material;
        double estimated_filament = 0.0;
        double estimated_time = 0.0;
        bool requires_support = false;
        bool requires_brim = false;
    };

    struct SlicingResult {
        bool success = false;
        std::string output_file;
        double processing_time = 0.0;
        std::string error_message;
        std::map<std::string, std::string> generated_settings;
    };

    static SlicingResult slice_for_printer(const SlicingJob& job);
    static bool validate_slicing_requirements(const SlicingJob& job, const management::ManagedPrinter& printer);
    static std::map<std::string, std::string> optimize_settings_for_printer(
        const std::map<std::string, std::string>& base_settings,
        const management::ManagedPrinter& printer);

    // Profile-based slicing
    static SlicingResult slice_with_profile(const SlicingJob& job);
    static std::vector<std::string> get_compatible_profiles(const std::string& input_file);
    static config::PrintConfig create_print_config(const std::string& profile_name,
                                                  const std::map<std::string, std::string>& overrides);

private:
    static bool validate_file_compatibility(const std::string& input_file, const management::ManagedPrinter& printer);
    static std::map<std::string, std::string> adapt_settings_to_printer(
        const std::map<std::string, std::string>& settings,
        const management::ManagedPrinter& printer);
};

// G-code generation integration
class GCodeIntegration {
public:
    struct GCodeGenerationJob {
        std::string job_id;
        std::string printer_id;
        std::string input_file;
        std::string output_file;
        std::string profile_name;

        // Generation options
        bool include_start_gcode = true;
        bool include_end_gcode = true;
        bool include_layer_gcode = true;
        bool optimize_for_printer = true;
        bool include_comments = true;

        // Printer-specific adjustments
        double nozzle_diameter_override = 0.0;
        double filament_diameter_override = 0.0;
        double bed_temperature_override = 0.0;
        double nozzle_temperature_override = 0.0;
    };

    struct GCodeResult {
        bool success = false;
        std::string output_file;
        size_t total_lines = 0;
        size_t total_commands = 0;
        double estimated_print_time = 0.0;
        double filament_usage = 0.0;
        std::vector<std::string> warnings;
        std::string error_message;
    };

    static GCodeResult generate_gcode(const GCodeGenerationJob& job);
    static bool validate_gcode_for_printer(const std::string& gcode_file, const std::string& printer_id);
    static std::vector<std::string> optimize_gcode_for_printer(const std::string& gcode_file, const std::string& printer_id);

    // Printer-specific G-code generation
    static std::string generate_start_gcode(const management::ManagedPrinter& printer);
    static std::string generate_end_gcode(const management::ManagedPrinter& printer);
    static std::string generate_layer_change_gcode(const management::ManagedPrinter& printer, int layer);
    static std::string generate_tool_change_gcode(const management::ManagedPrinter& printer, int tool);

private:
    static std::map<std::string, std::string> get_printer_gcode_macros(const management::ManagedPrinter& printer);
    static bool validate_gcode_syntax(const std::string& gcode_content);
    static double estimate_print_time(const std::string& gcode_content, const management::ManagedPrinter& printer);
};

// Printer capability validation
class CapabilityValidator {
public:
    struct ValidationRequirement {
        std::string capability;
        std::string description;
        bool is_required = false;
        std::string minimum_version;
        std::string minimum_value;
        std::string maximum_value;
        std::vector<std::string> compatible_values;
    };

    struct ValidationResult {
        bool is_valid = true;
        std::vector<std::string> missing_capabilities;
        std::vector<std::string> version_mismatches;
        std::vector<std::string> value_range_violations;
        std::vector<std::string> recommendations;
        double compatibility_score = 0.0;
    };

    static ValidationResult validate_print_job(const std::string& printer_id, const SlicingEngineIntegration::SlicingJob& job);
    static ValidationResult validate_gcode_job(const std::string& printer_id, const GCodeIntegration::GCodeGenerationJob& job);
    static std::vector<ValidationRequirement> get_requirements_for_profile(const std::string& profile_name);
    static std::map<std::string, bool> check_printer_capabilities(const std::string& printer_id);

private:
    static bool check_capability(const management::ManagedPrinter& printer, const ValidationRequirement& requirement);
    static bool check_version_compatibility(const std::string& firmware_version, const std::string& required_version);
    static bool check_value_range(const std::string& value, const std::string& min, const std::string& max);
};

// Configuration synchronization service
class ConfigSyncService {
public:
    struct SyncOperation {
        std::string operation_id;
        std::string printer_id;
        std::string profile_name;
        std::string operation_type; // "sync_to_printer", "sync_to_profile", "merge", "backup"
        std::chrono::system_clock::time_point scheduled_time;
        std::string status; // "pending", "in_progress", "completed", "failed"
        std::string error_message;
    };

    static void start_sync_service();
    static void stop_sync_service();
    static std::string schedule_sync(const SyncOperation& operation);
    static bool cancel_sync(const std::string& operation_id);
    static std::vector<SyncOperation> get_sync_history();
    static std::vector<SyncOperation> get_pending_syncs();

    // Automatic sync
    static void enable_auto_sync(bool enable);
    static void set_auto_sync_interval(const std::chrono::seconds& interval);
    static bool is_auto_sync_enabled();

private:
    static std::thread sync_thread_;
    static std::atomic<bool> running_;
    static std::chrono::seconds auto_sync_interval_;
    static std::map<std::string, SyncOperation> sync_operations_;

    static void sync_worker();
    static void execute_sync_operation(SyncOperation& operation);
    static void cleanup_completed_operations();
};

} // namespace turbo_snail::printer::integration