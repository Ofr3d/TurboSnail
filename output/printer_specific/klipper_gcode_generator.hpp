/**
 * @file klipper_gcode_generator.hpp
 * @brief Klipper firmware-specific G-code generator
 *
 * Implements G-code generation optimized for Klipper firmware with
 * advanced features like input shaping, pressure advance, and
 * Klipper-specific optimizations.
 */

#pragma once

#include "../gcode_generator.hpp"
#include "../validation/gcode_validator.hpp"
#include "../../config/printers/printer_profile.hpp"
#include <memory>

namespace turbo_snail {
namespace output {

/**
 * @brief Klipper-specific G-code generation settings
 */
struct KlipperGCodeSettings : public GCodeSettings {
    // Klipper-specific features
    bool enable_pressure_advance = true;          // Enable Klipper pressure advance
    double pressure_advance = 0.05;              // Pressure advance value
    double smooth_time = 0.04;                    // Pressure advance smooth time

    // Input shaping
    bool enable_input_shaping = true;             // Enable input shaping
    std::string shaper_type = "mzv";             // Shaper type: "mzv", "zv", "ei", "2hump_ei", "3hump_ei"
    double shaper_freq_x = 50.0;                  // X-axis shaper frequency (Hz)
    double shaper_freq_y = 50.0;                  // Y-axis shaper frequency (Hz)
    double damping_ratio_x = 0.1;                // X-axis damping ratio
    double damping_ratio_y = 0.1;                // Y-axis damping ratio

    // Motion control
    bool enable_kinematics = true;                 // Enable kinematic adjustments
    std::string kinematics_type = "cartesian";     // "cartesian", "corexy", "delta", "polar", etc.
    double square_corner_velocity = 5.0;           // Square corner velocity (mm/s)
    double max_accel_to_decel = 1500.0;          // Max acceleration to deceleration (mm/s²)

    // Acceleration settings
    bool enable_accel_control = true;              // Enable acceleration control
    double max_accel = 3000.0;                    // Maximum acceleration (mm/s²)
    double max_accel_to_decel = 1500.0;           // Maximum acceleration to deceleration (mm/s²)
    double max_velocity = 200.0;                  // Maximum velocity (mm/s)

    // Extruder settings
    bool enable_extruder_pressure_advance = true;  // Enable extruder pressure advance
    double extruder_pressure_advance = 0.05;      // Extruder pressure advance
    double extruder_smooth_time = 0.04;           // Extruder smooth time

    // Klipper-specific commands
    bool use_set_gcode_offset = true;             // Use SET_GCODE_OFFSET command
    bool use_set_velocity_factor = true;          // Use SET_VELOCITY_FACTOR command
    bool use_set_extrusion_factor = true;         // Use SET_EXTRUSION_FACTOR command
    bool use_set_pressure_advance = true;          // Use SET_PRESSURE_ADVANCE command
    bool use_input_shaping_command = true;        // Use INPUT_SHAPING command

    // Temperature control
    bool enable_pid_control = true;                // Enable PID control commands
    std::vector<std::string> pid_commands;        // PID tuning commands
    bool enable_thermistor_control = true;        // Enable thermistor control
    bool enable_heater_control = true;            // Enable advanced heater control

    // Calibration support
    bool enable_calibration_commands = true;      // Enable calibration commands
    std::string bed_mesh_command = "BED_MESH_CALIBRATE";
    std::string z_tilt_command = "Z_TILT_ADJUST";
    std::string quad_gantry_command = "QUAD_GANTRY_LEVEL";

    // Multi-material
    bool enable_filament_switch_sensor = true;    // Enable filament switch sensor
    bool enable_runout_sensor = true;              // Enable runout detection
    std::vector<std::string> tool_change_commands; // Tool change commands

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

/**
 * @brief Klipper firmware-specific G-code generator
 *
 * This class extends the base GCodeGenerator with Klipper-specific optimizations
 * and features including input shaping, pressure advance, and Klipper-specific
 * command generation.
 */
class KlipperGCodeGenerator : public GCodeGenerator {
public:
    explicit KlipperGCodeGenerator(const KlipperGCodeSettings& settings = KlipperGCodeSettings());
    ~KlipperGCodeGenerator() = default;

    /**
     * @brief Generate Klipper-optimized G-code
     * @param layer_contours Vector of polygon contours for each layer
     * @param layer_heights Z-heights for each layer
     * @param settings Klipper-specific G-code settings
     * @return Generated G-code result
     */
    GCodeResult generate_klipper_gcode(
        const std::vector<geometry::Polygons>& layer_contours,
        const std::vector<double>& layer_heights,
        const KlipperGCodeSettings& settings);

    /**
     * @brief Generate advanced Klipper G-code with all optimizations
     * @param layer_contours Vector of polygon contours for each layer
     * @param layer_heights Z-heights for each layer
     * @param settings Klipper-specific G-code settings
     * @return Generated G-code result with advanced optimizations
     */
    GCodeResult generate_advanced_klipper_gcode(
        const std::vector<geometry::Polygons>& layer_contours,
        const std::vector<double>& layer_heights,
        const KlipperGCodeSettings& settings);

    /**
     * @brief Configure input shaping settings
     */
    void configure_input_shaping(const std::string& shaper_type, double freq_x, double freq_y);

    /**
     * @brief Configure pressure advance settings
     */
    void configure_pressure_advance(double pressure_advance, double smooth_time);

    /**
     * @brief Configure motion parameters
     */
    void configure_motion_parameters(double max_accel, double max_velocity);

    /**
     * @brief Configure kinematics
     */
    void configure_kinematics(const std::string& kinematics_type);

    /**
     * @brief Enable/disable specific Klipper features
     */
    void enable_input_shaping(bool enable);
    void enable_pressure_advance_control(bool enable);
    void enable_advanced_calibrations(bool enable);

    // Klipper-specific utility functions
    static bool is_klipper_compatible(const std::string& gcode);
    static std::vector<std::string> get_klipper_requirements();
    static std::vector<std::string> get_klipper_recommendations();

private:
    KlipperGCodeSettings klipper_settings_;
    validation::GCodeValidator validator_;

    // Klipper-specific G-code generation
    void generate_klipper_header(const KlipperGCodeSettings& settings);
    void generate_klipper_footer(const KlipperGCodeSettings& settings);
    void generate_klipper_motion_setup(const KlipperGCodeSettings& settings);
    void generate_klipper_thermal_setup(const KlipperGCodeSettings& settings);

    // Input shaping
    void apply_input_shaping(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);
    void generate_input_shaping_commands(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);

    // Pressure advance
    void apply_pressure_advance(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);
    void generate_pressure_advance_commands(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);

    // Motion optimization
    void optimize_for_klipper_motion(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);
    void apply_kinematics_adjustments(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);
    void generate_velocity_control_commands(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);

    // Advanced features
    void generate_calibration_commands(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);
    void generate_pid_control_commands(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);
    void generate_thermistor_control_commands(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);

    // Multi-material support
    void generate_filament_sensor_commands(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);
    void generate_tool_change_commands(std::stringstream& gcode_stream, const KlipperGCodeSettings& settings);

    // Validation and optimization
    bool validate_klipper_settings(const KlipperGCodeSettings& settings, std::string& error_message);
    void optimize_for_klipper_firmware(std::string& gcode, const KlipperGCodeSettings& settings);

    // Utility methods
    std::string generate_input_shaping_command(const std::string& shaper_type, double freq_x, double freq_y) const;
    std::string generate_pressure_advance_command(double pressure_advance, double smooth_time) const;
    std::string generate_set_velocity_factor_command(double factor) const;
    std::string generate_set_extrusion_factor_command(double factor) const;
    std::string generate_set_gcode_offset_command(const std::string& axis, double offset) const;
};

/**
 * @brief Klipper G-code utilities
 */
namespace klipper_gcode_utils {
    /**
     * @brief Convert standard G-code to Klipper-optimized G-code
     */
    std::string convert_to_klipper_gcode(const std::string& standard_gcode, const KlipperGCodeSettings& settings);

    /**
     * @brief Calculate optimal input shaper frequency
     */
    double calculate_optimal_shaper_frequency(const std::string& axis, const config::PrinterProfile& printer_profile);

    /**
     * @brief Calculate optimal pressure advance settings
     */
    std::pair<double, double> calculate_optimal_pressure_advance(double nozzle_diameter, double filament_diameter);

    /**
     * @brief Optimize motion parameters for Klipper
     */
    std::map<std::string, double> optimize_motion_parameters(
        const config::PrinterProfile& printer_profile,
        const KlipperGCodeSettings& settings);

    /**
     * @brief Validate Klipper configuration compatibility
     */
    bool validate_klipper_config(const std::string& config_content, const KlipperGCodeSettings& settings);

    /**
     * @brief Generate Klipper-specific configuration commands
     */
    std::string generate_klipper_config_commands(const KlipperGCodeSettings& settings);

    /**
     * @brief Analyze Klipper G-code performance
     */
    std::map<std::string, double> analyze_klipper_performance(const std::string& gcode);

    /**
     * @brief Generate Klipper calibration scripts
     */
    std::string generate_calibration_scripts(const KlipperGCodeSettings& settings);

    /**
     * @brief Generate Klipper tuning recommendations
     */
    std::vector<std::string> generate_tuning_recommendations(const std::string& gcode);
}

} // namespace output
} // namespace turbo_snail