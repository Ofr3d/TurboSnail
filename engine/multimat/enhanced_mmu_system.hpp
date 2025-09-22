#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <thread>
#include <mutex>

namespace turbo_snail {
namespace engine {
namespace multimat {

// Enhanced MMU system structures
struct MMUFilamentStatus {
    int slot_index;
    bool is_loaded;
    bool is_available;
    double filament_length_remaining_mm;
    double filament_diameter_mm;
    std::string material_type;
    std::string color_hex;
    double temperature_coefficient;
    double flow_rate_compensation;
    bool is_jammed;
    bool has_runout;
    std::chrono::system_clock::time_point last_load_time;
    std::chrono::system_clock::time_point last_error_time;
    std::string error_message;
    std::vector<std::string> warnings;
    int load_failure_count;
    int unload_failure_count;
    double average_load_time_seconds;
    double average_unload_time_seconds;
};

struct MMUBowdenCompensation {
    double bowden_length_mm;
    double compensation_factor;
    double pressure_advance_factor;
    double retraction_compensation_mm;
    double extra_prime_amount_mm3;
    double max_speed_compensation_factor;
    double acceleration_compensation_factor;
    bool adaptive_compensation_enabled;
    std::map<std::string, double> material_specific_factors;
    std::map<double, double> temperature_based_factors;
    std::vector<double> historical_compensation_values;
    double learning_rate;
    bool auto_calibration_enabled;
};

struct MMUFailureRecovery {
    bool auto_recovery_enabled;
    int max_recovery_attempts;
    double recovery_timeout_seconds;
    std::vector<std::string> supported_recovery_strategies;
    std::map<std::string, int> recovery_success_counts;
    std::map<std::string, int> recovery_failure_counts;
    double success_rate_threshold;
    std::vector<std::string> critical_error_types;
    bool emergency_stop_on_critical;
    std::function<void(const std::string&)> recovery_callback;
    std::function<void(const std::string&)> failure_callback;
};

struct MMUHealthMetrics {
    double overall_health_score;
    double mechanical_wear_level;
    double selector_accuracy_percent;
    double idler_accuracy_percent;
    double filament_sensor_reliability;
    double average_load_time_seconds;
    double average_unload_time_seconds;
    double jam_detection_accuracy;
    double runout_detection_accuracy;
    int total_operations;
    int successful_operations;
    int failed_operations;
    double success_rate_percent;
    std::vector<std::string> maintenance_recommendations;
    std::vector<std::string> critical_issues;
    bool requires_immediate_attention;
    std::chrono::system_clock::time_point next_maintenance_due;
    std::map<std::string, double> component_health_scores;
};

struct MMUConfiguration {
    int max_slots;
    bool supports_selector_sensor;
    bool supports_idler_sensor;
    bool supports_filament_runout;
    bool supports_jam_detection;
    bool supports_bowden_compensation;
    bool supports_pressure_advance;
    bool supports_automatic_recovery;
    bool supports_tool_change_optimization;
    double bowden_tube_length_mm;
    double max_filament_diameter_mm;
    double min_filament_diameter_mm;
    std::vector<std::string> supported_materials;
    std::map<std::string, double> material_specific_parameters;
    std::string firmware_version;
    std::string hardware_version;
    std::vector<std::string> capabilities;
    std::map<std::string, std::string> calibration_data;
    std::chrono::hours maintenance_interval;
    int max_load_cycles_before_maintenance;
};

// MMU operation types
enum class MMUOperationType {
    LOAD_FILAMENT,
    UNLOAD_FILAMENT,
    CHANGE_TOOL,
    PURGE_FILAMENT,
    SENSE_FILAMENT,
    RECOVER_FROM_ERROR,
    CALIBRATE_SELECTOR,
    CALIBRATE_IDLER,
    EMERGENCY_STOP
};

struct MMUOperation {
    MMUOperationType operation_type;
    int slot_index;
    int from_tool;
    int to_tool;
    double parameter; // volume, length, temperature, etc.
    std::string command;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point expected_completion_time;
    bool requires_response;
    int timeout_seconds;
    int max_retries;
    std::vector<std::string> error_conditions;
    std::function<void(bool)> completion_callback;
    std::function<void(const std::string&)> error_callback;
};

class EnhancedMMUSystem {
public:
    EnhancedMMUSystem();
    ~EnhancedMMUSystem();

    // System initialization and configuration
    bool initialize(const MMUConfiguration& config);
    bool shutdown();
    bool is_initialized() const;

    // MMU status and monitoring
    MMUHealthMetrics get_health_metrics() const;
    std::vector<MMUFilamentStatus> get_all_filament_status() const;
    MMUFilamentStatus get_filament_status(int slot_index) const;
    bool update_filament_status(int slot_index, const MMUFilamentStatus& status);

    // Enhanced bowden compensation
    bool configure_bowden_compensation(const MMUBowdenCompensation& config);
    double calculate_bowden_compensation(int slot_index, double extrusion_length,
                                       double print_speed, double temperature) const;
    bool apply_adaptive_compensation(int slot_index, double& extrusion_length,
                                   double print_speed, double temperature);
    bool learn_compensation_parameters(int slot_index, double actual_used_length,
                                    double target_length);
    bool auto_calibrate_bowden_compensation();
    std::map<std::string, double> get_compensation_factors() const;

    // Failure detection and recovery
    bool configure_failure_recovery(const MMUFailureRecovery& config);
    bool detect_filament_jam(int slot_index) const;
    bool detect_filament_runout(int slot_index) const;
    bool detect_selector_misalignment() const;
    bool detect_idler_misalignment() const;
    bool handle_load_failure(int slot_index);
    bool handle_unload_failure(int slot_index);
    bool handle_tool_change_failure(int from_tool, int to_tool);
    bool execute_recovery_strategy(const std::string& error_type, int slot_index);
    bool emergency_stop();
    bool reset_from_emergency();
    std::vector<std::string> get_active_errors() const;

    // Advanced MMU operations
    bool optimized_tool_change(int from_tool, int to_tool, double purge_volume);
    bool smart_filament_load(int slot_index, double target_length);
    bool smart_filament_unload(int slot_index);
    bool precision_purge(int tool_index, double purge_volume, double purge_speed);
    bool filament_sensing_check(int slot_index);
    bool continuous_filament_monitoring(bool enable);
    bool predictive_maintenance_check();
    bool run_diagnostics();
    bool calibrate_selector();
    bool calibrate_idler();
    bool calibrate_sensors();

    // Queue management and optimization
    bool enqueue_operation(const MMUOperation& operation);
    bool cancel_operation(int operation_id);
    bool pause_queue();
    bool resume_queue();
    bool clear_queue();
    bool optimize_tool_sequence(const std::vector<int>& required_tools,
                               std::vector<int>& optimized_sequence);
    bool predict_operation_time(const MMUOperation& operation, double& predicted_time) const;

    // Event callbacks
    void set_status_callback(std::function<void(const std::vector<MMUFilamentStatus>&)> callback);
    void set_error_callback(std::function<void(int, const std::string&)> callback);
    void set_recovery_callback(std::function<void(int, const std::string&, bool)> callback);
    void set_health_callback(std::function<void(const MMUHealthMetrics&)> callback);
    void set_operation_callback(std::function<void(const MMUOperation&, bool)> callback);

    // Configuration management
    bool update_configuration(const MMUConfiguration& new_config);
    MMUConfiguration get_configuration() const;
    bool save_configuration(const std::string& filepath) const;
    bool load_configuration(const std::string& filepath);

    // Analytics and reporting
    std::map<std::string, double> get_usage_statistics() const;
    std::map<std::string, double> get_performance_metrics() const;
    std::vector<std::string> get_optimization_recommendations() const;
    std::string generate_health_report() const;
    std::string generate_performance_report() const;
    double predict_reliability_score() const;

    // Material compatibility and validation
    bool is_material_compatible(int slot_index, const std::string& material_type) const;
    std::vector<std::string> get_compatible_materials(int slot_index) const;
    bool validate_material_combination(const std::vector<std::string>& materials) const;
    double get_optimal_temperature(const std::string& material_type) const;
    double get_optimal_flow_rate(const std::string& material_type) const;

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
    void log_operation_result(const MMUOperation& operation, bool success);
    void schedule_maintenance();

    // Bowden compensation helpers
    double calculate_material_compensation(const std::string& material_type,
                                           double base_length) const;
    double calculate_temperature_compensation(double temperature,
                                           double base_length) const;
    double calculate_speed_compensation(double speed, double base_length) const;
    void update_compensation_learning(int slot_index, double error_amount);
    bool validate_compensation_parameters() const;

    // Failure detection helpers
    bool analyze_load_pattern(int slot_index, bool& likely_jammed, bool& likely_runout);
    bool analyze_unload_pattern(int slot_index, bool& likely_jammed);
    bool detect_anomalous_operation_time(const MMUOperation& operation) const;
    bool detect_sensor_inconsistency() const;
    std::string classify_error_type(const std::string& error_message) const;

    // Recovery strategy helpers
    bool attempt_load_recovery(int slot_index);
    bool attempt_unload_recovery(int slot_index);
    bool attempt_tool_change_recovery(int from_tool, int to_tool);
    bool execute_emergency_procedures();
    bool initiate_restart_sequence();
    bool calibrate_on_failure();
    bool notify_operators(const std::string& message, bool is_critical);

    // Queue management helpers
    bool process_operation_queue();
    void optimize_queue_ordering();
    bool validate_operation(const MMUOperation& operation) const;
    void update_queue_statistics();

    // Background processing
    void health_monitoring_task();
    void filament_monitoring_task();
    void predictive_analysis_task();
    void queue_processing_task();
    void compensation_learning_task();

    // Constants and limits
    static constexpr int MAX_MMU_SLOTS = 16;
    static constexpr double DEFAULT_BOWDEN_LENGTH = 350.0;
    static constexpr double MAX_COMPENSATION_FACTOR = 2.0;
    static constexpr double MAX_OPERATION_TIME = 300.0; // 5 minutes
    static constexpr std::chrono::hours DEFAULT_MAINTENANCE_INTERVAL = std::chrono::hours(200);

    // Thread safety
    mutable std::mutex status_mutex_;
    mutable std::mutex config_mutex_;
    mutable std::mutex health_mutex_;
    mutable std::mutex queue_mutex_;
    std::atomic<bool> is_running_;
    std::atomic<bool> shutdown_requested_;

    // Background threads
    std::thread health_thread_;
    std::thread monitoring_thread_;
    std::thread predictive_thread_;
    std::thread queue_thread_;
    std::thread learning_thread_;

    // Callback functions
    std::function<void(const std::vector<MMUFilamentStatus>&)> status_callback_;
    std::function<void(int, const std::string&)> error_callback_;
    std::function<void(int, const std::string&, bool)> recovery_callback_;
    std::function<void(const MMUHealthMetrics&)> health_callback_;
    std::function<void(const MMUOperation&, bool)> operation_callback_;
};

// MMU Factory for creating different MMU implementations
class MMUFactory {
public:
    static std::unique_ptr<EnhancedMMUSystem> create_prusa_mmu3_system();
    static std::unique_ptr<EnhancedMMUSystem> create_prusa_mmu2s_system();
    static std::unique_ptr<EnhancedMMUSystem> create_generic_mmu_system();
    static std::unique_ptr<EnhancedMMUSystem> create_custom_mmu_system(const std::string& config);

    static std::vector<std::string> get_supported_mmu_types();
    static bool is_mmu_supported(const std::string& mmu_type);
    static MMUConfiguration get_default_config(const std::string& mmu_type);
};

// MMU Analytics and Reporting
class MMUAnalytics {
public:
    static double calculate_reliability_score(const MMUHealthMetrics& metrics);
    static double estimate_maintenance_interval(const MMUHealthMetrics& metrics);
    static std::vector<std::string> generate_maintenance_schedule(const MMUHealthMetrics& metrics);
    static std::map<std::string, double> calculate_failure_rates(const std::map<std::string, int>& failure_counts);
    static std::string generate_detailed_report(const MMUHealthMetrics& metrics,
                                              const std::vector<MMUFilamentStatus>& slots);
    static bool predict_potential_failures(const MMUHealthMetrics& metrics);
    static std::vector<std::string> get_optimization_suggestions(const std::vector<MMUFilamentStatus>& slots);
    static double calculate_efficiency_score(const std::map<std::string, double>& usage_stats);
};

// MMU Material Compatibility Database
class MMUMaterialDatabase {
public:
    static bool is_compatible_with_mmu(const std::string& material_type);
    static std::vector<std::string> get_mmu_compatible_materials();
    static double get_optimal_bowden_compensation(const std::string& material_type);
    static double get_recommended_load_speed(const std::string& material_type);
    static double get_recommended_unload_speed(const std::string& material_type);
    static bool requires_special_handling(const std::string& material_type);
    static std::vector<std::string> get_handling_requirements(const std::string& material_type);
    static std::map<std::string, double> get_material_properties(const std::string& material_type);
    static bool validate_material_combination_for_mmu(const std::vector<std::string>& materials);
};

} // namespace multimat
} // namespace engine
} // namespace turbo_snail