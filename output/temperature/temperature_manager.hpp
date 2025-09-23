/**
 * @file temperature_manager.hpp
 * @brief Advanced temperature management system for 3D printing
 *
 * Implements intelligent temperature control with predictive heating,
 * material-specific profiles, and energy-efficient algorithms.
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <chrono>
#include "../core/geometry/geometry_types.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../config/gcode/print_config.hpp"

namespace turbo_snail {
namespace temperature {

/**
 * @brief Material-specific temperature profile
 */
struct MaterialTemperatureProfile {
    std::string material_name;
    std::string material_type;

    // Temperature ranges
    struct TemperatureRange {
        double min_nozzle_temp = 0.0;
        double max_nozzle_temp = 0.0;
        double min_bed_temp = 0.0;
        double max_bed_temp = 0.0;
        double min_chamber_temp = 0.0;
        double max_chamber_temp = 0.0;
    } safe_range;

    // Recommended temperatures
    struct RecommendedTemperatures {
        double nozzle_temp = 0.0;
        double bed_temp = 0.0;
        double chamber_temp = 0.0;
        double first_layer_nozzle_temp = 0.0;
        double first_layer_bed_temp = 0.0;
    } recommended;

    // Cooling requirements
    struct CoolingRequirements {
        bool requires_cooling = false;
        double min_fan_speed = 0.0;      // Minimum fan speed (0-100%)
        double max_fan_speed = 100.0;     // Maximum fan speed (0-100%)
        double cooling_start_layer = 2;   // Layer to start cooling
        double min_layer_time = 8.0;      // Minimum layer time for cooling
    } cooling;

    // Thermal properties
    struct ThermalProperties {
        double glass_transition_temp = 0.0;    // Glass transition temperature (°C)
        double melting_point = 0.0;             // Melting point (°C)
        double thermal_conductivity = 0.0;      // Thermal conductivity (W/m·K)
        double specific_heat_capacity = 0.0;     // Specific heat capacity (J/kg·K)
        double density = 0.0;                     // Density (kg/m³)
    } properties;

    MaterialTemperatureProfile() = default;
};

/**
 * @brief Temperature management configuration
 */
struct TemperatureManagerConfig {
    // General settings
    bool enable_predictive_heating = true;        // Enable predictive heating
    bool enable_energy_efficiency = true;         // Enable energy-saving mode
    bool enable_thermal_monitoring = true;       // Enable thermal monitoring
    bool enable_auto_cooling = true;              // Enable automatic cooling control

    // Predictive heating
    double preheat_lead_time = 30.0;             // Preheat lead time (seconds)
    double preheat_accuracy = 5.0;               // Preheat temperature accuracy (°C)
    bool enable_smart_preheat = true;             // Smart preheat based on print analysis

    // Energy efficiency
    double idle_temperature_reduction = 20.0;    // Temperature reduction when idle (°C)
    double idle_timeout = 60.0;                   // Idle timeout before reduction (seconds)
    bool enable_standby_mode = true;              // Enable standby mode during long pauses

    // Thermal monitoring
    double max_temperature_deviation = 10.0;     // Maximum allowed deviation (°C)
    double thermal_safety_margin = 15.0;         // Safety margin below max temperature (°C)
    bool enable_thermal_protection = true;        // Enable thermal protection

    // PID control
    bool enable_pid_tuning = false;               // Enable automatic PID tuning
    double pid_sample_time = 1.0;                 // PID sample time (seconds)
    struct PIDParameters {
        double kp = 22.2;  // Proportional gain
        double ki = 1.08;  // Integral gain
        double kd = 114.0; // Derivative gain
    } nozzle_pid, bed_pid;

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

/**
 * @brief Temperature command structure
 */
struct TemperatureCommand {
    enum class Type {
        SET_NOZZLE_TEMP,
        SET_BED_TEMP,
        SET_CHAMBER_TEMP,
        WAIT_FOR_TEMPERATURE,
        FAN_CONTROL,
        COOLING_CONTROL
    };

    Type type;
    double target_temperature = 0.0;
    int tool_index = 0;
    double fan_speed = 0.0;
    bool wait = false;
    std::string comment;
    std::chrono::system_clock::time_point execute_time;

    TemperatureCommand() = default;
};

/**
 * @brief Temperature state information
 */
struct TemperatureState {
    // Current temperatures
    std::map<int, double> nozzle_temperatures;    // Current nozzle temperatures
    std::map<int, double> nozzle_target_temps;    // Target nozzle temperatures
    double bed_temperature = 0.0;                  // Current bed temperature
    double bed_target_temp = 0.0;                  // Target bed temperature
    double chamber_temperature = 0.0;              // Current chamber temperature
    double chamber_target_temp = 0.0;              // Target chamber temperature

    // Heater states
    std::map<int, bool> nozzle_heaters_active;     // Nozzle heater states
    bool bed_heater_active = false;                // Bed heater state
    bool chamber_heater_active = false;            // Chamber heater state

    // Fan states
    std::map<int, double> fan_speeds;              // Fan speeds (0-100%)
    std::map<int, bool> fans_active;               // Fan states

    // Thermal monitoring
    std::map<int, double> nozzle_temp_error;       // Temperature errors
    double bed_temp_error = 0.0;                   // Bed temperature error
    std::map<int, bool> temp_stable;              // Temperature stability flags
    std::map<int, std::chrono::system_clock::time_point> last_temp_change;

    // Energy tracking
    double total_energy_used = 0.0;               // Total energy used (Wh)
    double heating_time = 0.0;                     // Total heating time (seconds)
    double idle_time = 0.0;                        // Total idle time (seconds)

    TemperatureState() = default;
};

/**
 * @brief Advanced temperature management system
 *
 * This system provides:
 * - Predictive heating based on print analysis
 * - Material-specific temperature profiles
 * - Energy-efficient temperature control
 * - Real-time thermal monitoring
 * - PID control optimization
 */
class TemperatureManager {
public:
    explicit TemperatureManager(const TemperatureManagerConfig& config = TemperatureManagerConfig());
    ~TemperatureManager();

    /**
     * @brief Initialize the temperature manager
     */
    bool initialize();

    /**
     * @brief Add material temperature profile
     */
    void add_material_profile(const MaterialTemperatureProfile& profile);

    /**
     * @brief Get material temperature profile
     */
    MaterialTemperatureProfile get_material_profile(const std::string& material_name) const;

    /**
     * @brief Plan temperature sequence for print
     * @param print_config Print configuration
     * @param layer_heights Layer heights
     * @param printer_profile Printer profile
     * @return Vector of temperature commands
     */
    std::vector<TemperatureCommand> plan_temperature_sequence(
        const config::PrintConfig& print_config,
        const std::vector<double>& layer_heights,
        const config::PrinterProfile& printer_profile);

    /**
     * @brief Generate start G-code with temperature commands
     */
    std::string generate_temperature_start_gcode(
        const MaterialTemperatureProfile& material_profile,
        const config::PrinterProfile& printer_profile);

    /**
     * @brief Generate layer-specific temperature commands
     */
    std::vector<TemperatureCommand> generate_layer_temperature_commands(
        size_t layer_index,
        double layer_time,
        const MaterialTemperatureProfile& material_profile,
        const TemperatureState& current_state);

    /**
     * @brief Generate cooling fan commands
     */
    std::vector<TemperatureCommand> generate_cooling_commands(
        size_t layer_index,
        double layer_time,
        const MaterialTemperatureProfile& material_profile,
        const TemperatureState& current_state);

    /**
     * @brief Optimize temperatures for energy efficiency
     */
    std::vector<TemperatureCommand> optimize_for_energy_efficiency(
        const std::vector<TemperatureCommand>& commands,
        const std::vector<double>& layer_times);

    /**
     * @brief Update temperature state
     */
    void update_temperature_state(const TemperatureState& new_state);

    /**
     * @brief Get current temperature state
     */
    const TemperatureState& get_current_state() const { return current_state_; }

    /**
     * @brief Set progress callback
     */
    void set_progress_callback(std::function<void(double, const std::string&)> callback);

    /**
     * @brief Enable/disable features
     */
    void enable_predictive_heating(bool enable);
    void enable_energy_efficiency(bool enable);
    void enable_thermal_monitoring(bool enable);

    /**
     * @brief Get thermal analysis
     */
    std::map<std::string, double> get_thermal_analysis() const;

    /**
     * @brief Get energy usage statistics
     */
    std::map<std::string, double> get_energy_statistics() const;

private:
    TemperatureManagerConfig config_;
    TemperatureState current_state_;
    std::map<std::string, MaterialTemperatureProfile> material_profiles_;
    std::function<void(double, const std::string&)> progress_callback_;

    // Temperature planning algorithms
    std::vector<TemperatureCommand> plan_predictive_heating(
        const config::PrintConfig& print_config,
        const std::vector<double>& layer_heights);

    std::vector<TemperatureCommand> plan_energy_optimization(
        const std::vector<TemperatureCommand>& base_commands,
        const std::vector<double>& layer_times);

    // Temperature calculation methods
    double calculate_optimal_nozzle_temperature(
        const MaterialTemperatureProfile& profile,
        size_t layer_index,
        double layer_time);

    double calculate_optimal_bed_temperature(
        const MaterialTemperatureProfile& profile,
        size_t layer_index);

    double calculate_fan_speed(
        const MaterialTemperatureProfile& profile,
        size_t layer_index,
        double layer_time,
        const TemperatureState& current_state);

    // PID control methods
    double calculate_pid_output(
        const PIDParameters& pid_params,
        double current_temp,
        double target_temp,
        double dt);

    void auto_tune_pid(int tool_index);

    // Thermal monitoring methods
    void monitor_temperatures();
    bool check_temperature_safety();
    void handle_temperature_deviations();

    // Energy efficiency methods
    void optimize_idle_temperatures();
    void calculate_energy_usage();
    void apply_energy_saving_strategies();

    // Utility methods
    TemperatureCommand create_temperature_command(
        TemperatureCommand::Type type,
        double temperature,
        int tool_index = 0);

    std::string format_temperature_command(const TemperatureCommand& command) const;
    double estimate_heating_time(double current_temp, double target_temp) const;
    bool is_temperature_stable(double current_temp, double target_temp, double tolerance = 2.0) const;

    void update_progress(double progress, const std::string& message);
    void log_temperature_event(const std::string& event, const std::string& details) const;
};

/**
 * @brief Material profile database
 */
class MaterialProfileDatabase {
public:
    static MaterialProfileDatabase& instance();

    /**
     * @brief Get all available material profiles
     */
    std::vector<MaterialTemperatureProfile> get_all_profiles() const;

    /**
     * @brief Get profile by material name
     */
    MaterialTemperatureProfile get_profile(const std::string& material_name) const;

    /**
     * @brief Add custom material profile
     */
    bool add_custom_profile(const MaterialTemperatureProfile& profile);

    /**
     * @brief Get recommended profiles for printer
     */
    std::vector<MaterialTemperatureProfile> get_compatible_profiles(
        const config::PrinterProfile& printer_profile) const;

private:
    MaterialProfileDatabase();
    ~MaterialProfileDatabase() = default;

    std::map<std::string, MaterialTemperatureProfile> profiles_;
    void initialize_default_profiles();
};

/**
 * @brief Temperature management utilities
 */
namespace temperature_utils {
    /**
     * @brief Calculate optimal printing temperature based on material and geometry
     */
    double calculate_optimal_printing_temperature(
        const std::string& material_type,
        double layer_height,
        double print_speed,
        bool is_first_layer = false);

    /**
     * @brief Estimate layer cooling time
     */
    double estimate_layer_cooling_time(
        double layer_height,
        double material_temp,
        double ambient_temp,
        double fan_speed);

    /**
     * @brief Calculate thermal mass heating requirements
     */
    double calculate_thermal_mass_heating_time(
        double target_temp,
        double current_temp,
        double heater_power,
        double thermal_mass);

    /**
     * @brief Generate temperature recommendations
     */
    std::vector<std::string> generate_temperature_recommendations(
        const MaterialTemperatureProfile& profile,
        const config::PrinterProfile& printer_profile);

    /**
     * @brief Validate temperature settings
     */
    bool validate_temperature_settings(
        const MaterialTemperatureProfile& profile,
        const config::PrinterProfile& printer_profile,
        std::vector<std::string>& warnings);

    /**
     * @brief Calculate energy consumption
     */
    double calculate_energy_consumption(
        const std::vector<TemperatureCommand>& commands,
        const std::vector<double>& layer_times);
}

} // namespace temperature
} // namespace turbo_snail