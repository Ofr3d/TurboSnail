#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>

namespace turbo_snail {
namespace engine {
namespace multimat {

// Advanced AMS system structures
struct AMSFilamentInfo {
    std::string material_type;
    std::string color_hex;
    double filament_diameter_mm;
    double density_g_per_cm3;
    double moisture_content_percent;
    double remaining_length_mm;
    double spool_weight_grams;
    std::string manufacturer;
    std::string lot_number;
    std::chrono::system_clock::time_point manufacturing_date;
    std::chrono::system_clock::time_point expiry_date;
    std::chrono::system_clock::time_point last_used_date;
    double temperature_coefficient;
    bool is_hygroscopic;
    bool requires_drying;
    double optimal_drying_temperature_c;
    double optimal_drying_hours;
    int usage_count;
    double total_used_length_mm;
    std::map<std::string, std::string> custom_properties;
};

struct AMSSlotStatus {
    int slot_index;
    bool is_loaded;
    bool is_active;
    AMSFilamentInfo filament_info;
    double humidity_percent;
    double temperature_c;
    bool has_filament_runout;
    bool is_jammed;
    bool requires_replacement;
    double estimated_remaining_print_time_hours;
    std::chrono::system_clock::time_point last_maintenance;
    int load_cycle_count;
    std::string status_message;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
};

struct AMSHealthMetrics {
    double overall_health_score;
    std::map<int, double> slot_health_scores;
    double system_temperature_c;
    double power_consumption_watts;
    double motor_vibration_level;
    double noise_level_db;
    int total_operating_hours;
    int filament_changes_count;
    double average_load_time_seconds;
    double success_rate_percent;
    std::vector<std::string> maintenance_recommendations;
    std::vector<std::string> critical_issues;
    bool requires_immediate_attention;
    std::chrono::system_clock::time_point next_maintenance_due;
};

struct AMSConfiguration {
    int max_slots;
    bool supports_humidity_monitoring;
    bool supports_temperature_monitoring;
    bool supports_filament_detection;
    bool supports_automatic_reloading;
    bool supports_predictive_maintenance;
    bool supports_remote_monitoring;
    bool supports_cloud_sync;
    double humidity_warning_threshold;
    double humidity_critical_threshold;
    double temperature_warning_threshold;
    double temperature_critical_threshold;
    double vibration_warning_threshold;
    double noise_warning_threshold;
    std::vector<std::string> supported_materials;
    std::map<std::string, double> material_specific_parameters;
    std::string firmware_version;
    std::string hardware_version;
    std::vector<std::string> capabilities;
    std::map<std::string, std::string> calibration_data;
    std::chrono::hours maintenance_interval;
    int max_load_cycles_before_maintenance;
};

class AdvancedAMSSystem {
public:
    AdvancedAMSSystem();
    ~AdvancedAMSSystem();

    // System initialization and configuration
    bool initialize(const AMSConfiguration& config);
    bool shutdown();
    bool is_initialized() const;

    // AMS status and monitoring
    AMSHealthMetrics get_health_metrics() const;
    std::vector<AMSSlotStatus> get_all_slot_status() const;
    AMSSlotStatus get_slot_status(int slot_index) const;
    bool update_slot_status(int slot_index, const AMSSlotStatus& status);

    // Filament management
    bool load_filament(int slot_index, const AMSFilamentInfo& filament_info);
    bool unload_filament(int slot_index);
    bool replace_filament(int slot_index, const AMSFilamentInfo& new_filament);
    bool update_filament_usage(int slot_index, double used_length_mm);
    bool validate_filament_compatibility(int slot_index, const std::string& material_type) const;

    // Predictive maintenance and health monitoring
    std::vector<std::string> get_maintenance_recommendations() const;
    bool requires_maintenance() const;
    bool run_diagnostics();
    bool calibrate_system();
    std::map<std::string, double> predict_filament_lifetime(int slot_index) const;

    // Humidity and environmental monitoring
    bool enable_humidity_control(bool enable);
    bool set_humidity_target(double target_humidity);
    double get_current_humidity(int slot_index) const;
    std::vector<std::string> get_humidity_warnings() const;

    // Advanced operations
    bool optimize_filament_sequence(const std::vector<int>& required_materials,
                                   std::vector<int>& optimized_sequence);
    bool prepare_for_print(const std::vector<int>& material_requirements);
    bool execute_tool_change(int from_slot, int to_slot, double purge_volume);
    bool handle_filament_error(int slot_index, const std::string& error_type);

    // Cloud and remote features
    bool enable_cloud_sync(bool enable);
    bool sync_to_cloud();
    bool download_from_cloud();
    std::string generate_usage_report() const;
    std::string generate_health_report() const;

    // Event callbacks
    void set_status_callback(std::function<void(const std::vector<AMSSlotStatus>&)> callback);
    void set_error_callback(std::function<void(int, const std::string&)> callback);
    void set_maintenance_callback(std::function<void(const std::vector<std::string>&)> callback);
    void set_health_callback(std::function<void(const AMSHealthMetrics&)> callback);

    // Configuration management
    bool update_configuration(const AMSConfiguration& new_config);
    AMSConfiguration get_configuration() const;
    bool save_configuration(const std::string& filepath) const;
    bool load_configuration(const std::string& filepath);

    // Analytics and reporting
    std::map<std::string, double> get_usage_statistics() const;
    std::map<std::string, double> get_performance_metrics() const;
    std::vector<std::string> get_optimization_recommendations() const;

    // Material compatibility and validation
    bool is_material_supported(const std::string& material_type) const;
    std::vector<std::string> get_compatible_materials(int slot_index) const;
    bool validate_material_combination(const std::vector<std::string>& materials) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> pimpl_;

    // Private helper methods
    void initialize_health_monitoring();
    void start_background_tasks();
    void stop_background_tasks();
    bool perform_self_test();
    void update_health_metrics();
    void check_predictive_maintenance();
    void log_filament_usage(int slot_index, double used_length);
    void schedule_maintenance();
    bool handle_emergency_stop();

    // Data validation and consistency
    bool validate_slot_configuration(int slot_index) const;
    bool validate_filament_data(const AMSFilamentInfo& info) const;
    bool check_system_consistency() const;

    // Background processing
    void humidity_monitoring_task();
    void health_monitoring_task();
    void predictive_analysis_task();
    void cloud_sync_task();

    // Error handling and recovery
    bool handle_humidity_critical();
    bool handle_temperature_critical();
    bool handle_filament_jam(int slot_index);
    bool handle_load_failure(int slot_index);
    bool initiate_recovery_sequence(int slot_index);

    // Constants and limits
    static constexpr int MAX_AMS_SLOTS = 16;
    static constexpr double DEFAULT_HUMIDITY_THRESHOLD = 60.0;
    static constexpr double CRITICAL_HUMIDITY_THRESHOLD = 80.0;
    static constexpr double MAX_TEMPERATURE = 80.0;
    static constexpr double MAX_VIBRATION = 2.0;
    static constexpr double MAX_NOISE = 70.0;
    static constexpr std::chrono::hours DEFAULT_MAINTENANCE_INTERVAL = std::chrono::hours(500);

    // Thread safety
    mutable std::mutex status_mutex_;
    mutable std::mutex config_mutex_;
    mutable std::mutex health_mutex_;
    std::atomic<bool> is_running_;
    std::atomic<bool> shutdown_requested_;

    // Background threads
    std::thread humidity_thread_;
    std::thread health_thread_;
    std::thread predictive_thread_;
    std::thread cloud_thread_;

    // Callback functions
    std::function<void(const std::vector<AMSSlotStatus>&)> status_callback_;
    std::function<void(int, const std::string&)> error_callback_;
    std::function<void(const std::vector<std::string>&)> maintenance_callback_;
    std::function<void(const AMSHealthMetrics&)> health_callback_;
};

// AMS Factory for creating different AMS implementations
class AMSFactory {
public:
    static std::unique_ptr<AdvancedAMSSystem> create_bambu_ams_system();
    static std::unique_ptr<AdvancedAMSSystem> create_generic_ams_system();
    static std::unique_ptr<AdvancedAMSSystem> create_custom_ams_system(const std::string& config);

    static std::vector<std::string> get_supported_ams_types();
    static bool is_ams_supported(const std::string& ams_type);
    static AMSConfiguration get_default_config(const std::string& ams_type);
};

// AMS Analytics and Reporting
class AMSAnalytics {
public:
    static double calculate_efficiency_score(const AMSHealthMetrics& metrics);
    static double estimate_remaining_filament_lifetime(const AMSSlotStatus& slot);
    static std::vector<std::string> generate_maintenance_schedule(const AMSHealthMetrics& metrics);
    static std::map<std::string, double> calculate_cost_savings(const std::map<std::string, double>& usage_stats);
    static std::string generate_performance_report(const AMSHealthMetrics& metrics,
                                                  const std::vector<AMSSlotStatus>& slots);
    static bool predict_potential_failures(const AMSHealthMetrics& metrics);
    static std::vector<std::string> get_optimization_suggestions(const std::vector<AMSSlotStatus>& slots);
};

// Material Compatibility Database
class AMSMaterialDatabase {
public:
    static bool is_compatible_with_ams(const std::string& material_type);
    static std::vector<std::string> get_ams_compatible_materials();
    static double get_optimal_humidity(const std::string& material_type);
    static double get_max_temperature(const std::string& material_type);
    static bool requires_special_handling(const std::string& material_type);
    static std::vector<std::string> get_handling_requirements(const std::string& material_type);
    static bool validate_material_combination(const std::vector<std::string>& materials);
    static std::map<std::string, double> get_material_properties(const std::string& material_type);
};

} // namespace multimat
} // namespace engine
} // namespace turbo_snail