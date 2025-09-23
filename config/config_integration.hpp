/**
 * @file config_integration.hpp
 * @brief Configuration integration system for TurboSnail
 *
 * Integrates the configuration system with the slicing pipeline, providing
 * change notifications, validation callbacks, and real-time updates.
 */

#ifndef CONFIG_INTEGRATION_HPP
#define CONFIG_INTEGRATION_HPP

#include "../config/gcode/print_config.hpp"
#include "../config/validation/real_time_settings_validator.hpp"
#include "../config/presets/preset_management_interface.hpp"
#include "../application/slicer_app.hpp"
#include <functional>
#include <memory>
#include <vector>
#include <string>

namespace turbo_snail {
namespace config {

/**
 * @brief Configuration change notification types
 */
enum class ConfigChangeType {
    PARAMETER_CHANGED,    // Individual parameter changed
    PRESET_APPLIED,       // Preset was applied
    PROFILE_CHANGED,      // Printer/material profile changed
    VALIDATION_FAILED,    // Settings validation failed
    VALIDATION_PASSED,    // Settings validation passed
    SETTINGS_LOADED,      // Settings loaded from file
    SETTINGS_SAVED        // Settings saved to file
};

/**
 * @brief Configuration change event data
 */
struct ConfigChangeEvent {
    ConfigChangeType type;
    std::string parameter_name;      // For parameter changes
    std::string old_value;           // Previous value (for undo)
    std::string new_value;           // New value
    std::string preset_category;     // For preset changes
    std::string preset_name;         // For preset changes
    std::vector<std::string> validation_errors; // For validation events
    double timestamp;                // Event timestamp

    ConfigChangeEvent() : timestamp(0.0) {}
};

/**
 * @brief Configuration integration system
 *
 * Connects the configuration system with the slicing pipeline,
 * providing change notifications, validation, and real-time updates.
 */
class ConfigIntegration {
public:
    ConfigIntegration();
    ~ConfigIntegration();

    // Initialization
    void initialize(ConfigManager* config_manager,
                   RealTimeSettingsValidator* validator,
                   PresetManagementInterface* preset_manager);
    void set_slicer_app(application::SlicerApp* slicer_app);

    // Configuration change notifications
    using ConfigChangeCallback = std::function<void(const ConfigChangeEvent&)>;
    void register_config_change_callback(ConfigChangeCallback callback);
    void unregister_config_change_callback(ConfigChangeCallback callback);

    // Slicing pipeline integration
    bool validate_slicing_config(const PrintConfig& config);
    bool apply_config_to_slicer(const PrintConfig& config);
    PrintConfig get_current_slicer_config() const;

    // Real-time updates
    void notify_parameter_changed(const std::string& parameter_name,
                                 const std::string& old_value,
                                 const std::string& new_value);
    void notify_preset_applied(const std::string& category,
                              const std::string& preset_name);
    void notify_validation_result(const std::vector<std::string>& errors);

    // Settings synchronization
    void sync_with_slicer_pipeline();
    void push_config_to_slicer();
    void pull_config_from_slicer();

    // Validation integration
    bool validate_before_slicing(const PrintConfig& config);
    std::vector<std::string> get_slicing_validation_warnings() const;
    std::vector<std::string> get_slicing_validation_errors() const;

    // Change tracking for undo/redo
    void push_config_state(const std::string& description);
    bool undo_config_change();
    bool redo_config_change();
    std::vector<std::string> get_undo_history() const;
    std::vector<std::string> get_redo_history() const;

    // Performance optimization
    void enable_deferred_updates(bool enable);
    void set_update_throttle_ms(int milliseconds);
    void flush_pending_updates();

    // Status queries
    bool has_pending_changes() const;
    bool is_config_valid_for_slicing() const;
    int get_pending_update_count() const;

private:
    // Core components
    ConfigManager* config_manager_;
    RealTimeSettingsValidator* validator_;
    PresetManagementInterface* preset_manager_;
    application::SlicerApp* slicer_app_;

    // Callback system
    std::vector<ConfigChangeCallback> change_callbacks_;

    // Change tracking
    std::vector<ConfigChangeEvent> change_history_;
    std::vector<ConfigChangeEvent> redo_history_;
    size_t max_history_size_;

    // Validation state
    std::vector<std::string> validation_errors_;
    std::vector<std::string> validation_warnings_;
    bool config_valid_;

    // Performance optimization
    bool deferred_updates_enabled_;
    int update_throttle_ms_;
    double last_update_time_;
    std::vector<ConfigChangeEvent> pending_updates_;

    // Internal methods
    void dispatch_config_change(const ConfigChangeEvent& event);
    void process_pending_updates();
    bool should_throttle_update() const;
    void update_validation_state(const PrintConfig& config);

    // Parameter conversion utilities
    std::string config_value_to_string(const PrintConfig& config, const std::string& param_name) const;
    bool update_config_parameter(PrintConfig& config, const std::string& param_name, const std::string& value);

    // Validation helpers
    void validate_config_for_slicing(const PrintConfig& config);
    bool check_critical_parameters(const PrintConfig& config) const;
    std::vector<std::string> get_parameter_conflicts(const PrintConfig& config) const;

    // Throttling and timing
    void update_timestamp();
    bool is_time_for_update() const;
};

/**
 * @brief Slicing configuration adapter
 *
 * Provides a clean interface for the slicing pipeline to access configuration data
 * and receive notifications about configuration changes.
 */
class SlicingConfigAdapter {
public:
    SlicingConfigAdapter();
    ~SlicingConfigAdapter();

    // Configuration access
    PrintConfig get_print_config() const;
    bool update_print_config(const PrintConfig& config);

    // Validation
    bool validate_current_config();
    std::vector<std::string> get_validation_messages() const;

    // Change notifications
    using ConfigUpdateCallback = std::function<void(const PrintConfig&)>;
    void set_config_update_callback(ConfigUpdateCallback callback);

    // Settings synchronization
    void sync_with_config_system();
    void refresh_from_config_system();

private:
    ConfigIntegration* integration_;
    ConfigUpdateCallback update_callback_;

    // Cached configuration
    PrintConfig cached_config_;
    double last_sync_time_;

    // Internal methods
    void on_config_changed(const ConfigChangeEvent& event);
    void update_cached_config();
};

/**
 * @brief Configuration monitoring system
 *
 * Monitors configuration changes and provides analytics and diagnostics.
 */
class ConfigMonitor {
public:
    ConfigMonitor();
    ~ConfigMonitor();

    // Monitoring
    void start_monitoring(ConfigIntegration* integration);
    void stop_monitoring();

    // Analytics
    int get_total_changes() const;
    int get_changes_today() const;
    std::vector<std::string> get_most_changed_parameters() const;
    double get_average_validation_score() const;

    // Diagnostics
    void generate_diagnostics_report() const;
    void log_config_statistics() const;

    // Change tracking
    void record_parameter_change(const std::string& parameter_name,
                                const std::string& old_value,
                                const std::string& new_value);
    void record_validation_result(bool is_valid, double score);

private:
    ConfigIntegration* integration_;
    bool monitoring_enabled_;

    // Analytics data
    struct ChangeStats {
        std::string parameter_name;
        int change_count;
        double last_change_time;
    };
    std::vector<ChangeStats> parameter_stats_;

    struct ValidationStats {
        bool is_valid;
        double score;
        double timestamp;
    };
    std::vector<ValidationStats> validation_history_;

    // Internal methods
    void update_parameter_stats(const std::string& parameter_name);
    void cleanup_old_stats();
};

/**
 * @brief Utility functions for configuration integration
 */
namespace config_integration_utils {
    // Event creation
    ConfigChangeEvent create_parameter_change_event(const std::string& param_name,
                                                   const std::string& old_value,
                                                   const std::string& new_value);
    ConfigChangeEvent create_preset_event(const std::string& category,
                                         const std::string& preset_name);
    ConfigChangeEvent create_validation_event(const std::vector<std::string>& errors);

    // Configuration conversion
    PrintConfig slicer_settings_to_config(const application::SlicerSettings& slicer_settings);
    application::SlicerSettings config_to_slicer_settings(const PrintConfig& config);

    // Validation helpers
    bool is_config_slicing_ready(const PrintConfig& config);
    std::string get_config_readiness_report(const PrintConfig& config);

    // Performance monitoring
    void log_config_change_performance(const std::string& operation, double duration_ms);
    void track_validation_performance(double duration_ms);
}

} // namespace config
} // namespace turbo_snail

#endif // CONFIG_INTEGRATION_HPP