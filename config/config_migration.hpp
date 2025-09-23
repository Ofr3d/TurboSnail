/**
 * @file config_migration.hpp
 * @brief Configuration migration utilities for transitioning to unified system
 */

#ifndef CONFIG_MIGRATION_HPP
#define CONFIG_MIGRATION_HPP

#include "unified_config.hpp"
#include "gcode/print_config.hpp"
#include "materials/material_profile.hpp"
#include "printers/printer_profile.hpp"
#include "config_integration.hpp"
#include <vector>
#include <string>
#include <unordered_map>

namespace turbo_snail {
namespace config {

/**
 * @brief Migration result from old configuration systems
 */
struct MigrationResult {
    bool success;
    std::string error_message;
    std::vector<std::string> migrated_settings;
    std::vector<std::string> skipped_settings;
    std::vector<std::string> warnings;
    size_t total_settings_migrated;

    MigrationResult() : success(false), total_settings_migrated(0) {}
};

/**
 * @brief Configuration migration system
 *
 * Provides utilities to migrate from fragmented configuration systems
 * to the unified configuration system while preserving data and
 * maintaining backward compatibility.
 */
class ConfigMigration {
public:
    ConfigMigration();
    ~ConfigMigration();

    // Main migration functions
    MigrationResult migrate_from_print_config(const PrintConfig& old_config);
    MigrationResult migrate_from_material_profiles(const std::vector<MaterialProfile>& materials);
    MigrationResult migrate_from_printer_profiles(const std::vector<PrinterProfile>& printers);
    MigrationResult migrate_from_config_integration(const ConfigIntegration& old_integration);

    // Complete migration
    MigrationResult migrate_all_legacy_configurations();

    // Validation and repair
    bool validate_migration(const MigrationResult& result) const;
    std::vector<std::string> find_migration_issues() const;
    bool repair_migration_issues(const std::vector<std::string>& issues);

    // Backup and rollback
    bool create_migration_backup();
    bool rollback_migration(const std::string& backup_id);
    std::vector<std::string> get_available_migration_backups() const;

    // Migration statistics
    size_t get_total_legacy_configs_found() const;
    size_t get_total_configs_migrated() const;
    std::vector<std::string> get_migration_summary() const;

    // Configuration conversion utilities
    static std::unordered_map<std::string, ConfigValue> print_config_to_unified(const PrintConfig& config);
    static PrintConfig unified_to_print_config(const std::unordered_map<std::string, ConfigValue>& unified_config);
    static MaterialProfile unified_to_material_profile(const std::unordered_map<std::string, ConfigValue>& unified_config);
    static PrinterProfile unified_to_printer_profile(const std::unordered_map<std::string, ConfigValue>& unified_config);

    // Legacy system detection
    static std::vector<std::filesystem::path> find_legacy_config_files();
    static bool has_legacy_configuration();
    static std::string estimate_migration_complexity();

private:
    // Migration state
    std::unordered_map<std::string, std::string> setting_mapping_;  // old_key -> new_key
    std::vector<std::filesystem::path> backup_files_;
    std::vector<std::string> migration_log_;

    // Helper methods
    void initialize_setting_mappings();
    std::string map_legacy_key_to_unified(const std::string& legacy_key) const;
    ConfigValue convert_legacy_value(const std::string& legacy_key, const ConfigValue& legacy_value) const;

    // Migration strategies
    MigrationResult migrate_print_settings(const PrintConfig& config);
    MigrationResult migrate_material_settings(const MaterialProfile& profile);
    MigrationResult migrate_printer_settings(const PrinterProfile& profile);
    MigrationResult migrate_integration_settings(const ConfigIntegration& integration);

    // Validation helpers
    bool validate_converted_config(const std::unordered_map<std::string, ConfigValue>& config) const;
    std::vector<std::string> check_setting_compatibility(const std::string& old_key, const std::string& new_key) const;

    // File operations
    std::filesystem::path create_migration_backup_path(const std::string& backup_id) const;
    bool save_migration_state(const MigrationResult& result) const;
    bool load_migration_state(MigrationResult& result) const;

    // Logging and reporting
    void log_migration_step(const std::string& step, const std::string& details);
    void log_migration_warning(const std::string& warning);
    void log_migration_error(const std::string& error);
};

/**
 * @brief Configuration compatibility layer
 *
 * Provides temporary backward compatibility during transition period.
 * @deprecated Will be removed after migration is complete.
 */
class ConfigCompatibilityLayer {
public:
    // Old-style configuration access (for backward compatibility)
    static PrintConfig get_print_config_legacy();
    static MaterialProfile get_material_profile_legacy(const std::string& name);
    static PrinterProfile get_printer_profile_legacy(const std::string& name);
    static void set_print_config_legacy(const PrintConfig& config);
    static void set_material_profile_legacy(const std::string& name, const MaterialProfile& profile);
    static void set_printer_profile_legacy(const std::string& name, const PrinterProfile& profile);

    // Compatibility flags
    static void enable_legacy_mode(bool enable);
    static bool is_legacy_mode_enabled();
    static void set_compatibility_warnings(bool enable);
    static bool are_compatibility_warnings_enabled();

private:
    static bool legacy_mode_enabled_;
    static bool compatibility_warnings_enabled_;
    static void log_compatibility_warning(const std::string& message);
};

/**
 * @brief Migration utility functions
 */
namespace migration_utils {
    // Path utilities
    std::filesystem::path get_legacy_config_directory();
    std::filesystem::path get_unified_config_directory();
    std::vector<std::filesystem::path> find_config_files(const std::filesystem::path& directory);

    // Configuration analysis
    std::vector<std::string> analyze_legacy_config_usage();
    std::vector<std::string> identify_deprecated_settings();
    std::vector<std::string> suggest_migration_order();

    // Migration planning
    struct MigrationPlan {
        std::vector<std::string> steps;
        std::vector<std::string> prerequisites;
        std::string estimated_duration;
        std::vector<std::string> risk_factors;
    };

    MigrationPlan create_migration_plan();
    bool validate_migration_plan(const MigrationPlan& plan);

    // Post-migration utilities
    void cleanup_legacy_files(const std::vector<std::filesystem::path>& files_to_remove);
    void generate_migration_report(const MigrationResult& result);
    void send_migration_statistics();

    // Configuration comparison
    std::vector<std::string> compare_before_after_migration(
        const std::unordered_map<std::string, ConfigValue>& before,
        const std::unordered_map<std::string, ConfigValue>& after);

    // Testing utilities
    bool test_migration_integrity();
    bool test_configuration_functionality();
    std::vector<std::string> run_migration_tests();
}

/**
 * @brief Configuration migration wizard
 *
 * Interactive migration wizard for GUI applications
 */
class ConfigMigrationWizard {
public:
    ConfigMigrationWizard();
    ~ConfigMigrationWizard();

    // Wizard steps
    void show_welcome_screen();
    void show_analysis_screen();
    void show_migration_plan_screen();
    void show_execution_screen();
    void show_completion_screen();

    // Wizard state
    void set_migration_result(const MigrationResult& result);
    MigrationResult get_migration_result() const;

    // Wizard navigation
    void next_step();
    void previous_step();
    void cancel_migration();
    void restart_wizard();

    // Wizard configuration
    void enable_dry_run(bool enable);
    void enable_verbose_logging(bool enable);
    void set_backup_option(const std::string& option);

private:
    // Wizard state
    int current_step_;
    MigrationResult migration_result_;
    bool dry_run_enabled_;
    bool verbose_logging_;
    std::string backup_option_;

    // Step implementations
    void analyze_legacy_configurations();
    void create_migration_plan();
    void execute_migration();
    void generate_report();

    // UI helpers
    void render_step_progress();
    void render_step_description();
    void render_action_buttons();
    void render_migration_summary();

    // Validation
    bool validate_current_step();
    bool can_proceed_to_next_step();
    bool can_go_back_to_previous_step();
};

} // namespace config
} // namespace turbo_snail

#endif // CONFIG_MIGRATION_HPP