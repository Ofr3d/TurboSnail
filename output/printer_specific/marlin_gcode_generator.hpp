/**
 * @file marlin_gcode_generator.hpp
 * @brief Marlin firmware-specific G-code generator
 *
 * Implements G-code generation optimized for Marlin firmware with
 * advanced features like linear advance, pressure advance, and
 * Marlin-specific optimizations.
 */

#pragma once

#include "../gcode_generator.hpp"
#include "../validation/gcode_validator.hpp"
#include "../../config/printers/printer_profile.hpp"
#include <memory>

namespace turbo_snail {
namespace output {

/**
 * @brief Marlin-specific G-code generation settings
 */
struct MarlinGCodeSettings : public GCodeSettings {
    // Marlin-specific features
    bool enable_linear_advance = true;           // Enable linear advance compensation
    double linear_advance_factor = 0.04;         // Linear advance factor
    bool enable_pressure_advance = true;         // Enable pressure advance
    double pressure_advance_factor = 0.05;       // Pressure advance factor

    // Motion planning
    bool enable_jerk_control = true;               // Enable jerk control
    double max_jerk_x = 8.0;                     // X-axis jerk (mm/s)
    double max_jerk_y = 8.0;                     // Y-axis jerk (mm/s)
    double max_jerk_z = 0.4;                     // Z-axis jerk (mm/s)
    double max_jerk_e = 4.5;                     // Extruder jerk (mm/s)

    // Acceleration settings
    bool enable_acceleration_control = true;      // Enable acceleration control
    double max_acceleration_x = 1500.0;          // X-axis acceleration (mm/s²)
    double max_acceleration_y = 1500.0;          // Y-axis acceleration (mm/s²)
    double max_acceleration_z = 100.0;           // Z-axis acceleration (mm/s²)
    double max_acceleration_e = 5000.0;          // Extruder acceleration (mm/s²)

    // Advanced features
    bool enable_arc_support = true;               // Enable G2/G3 arc commands
    bool enable_s_curve_acceleration = false;     // Enable S-curve acceleration
    bool enable_input_shaping = false;            // Enable input shaping (if available)
    bool enable_dynamic_acceleration = true;       // Enable dynamic acceleration control

    // Marlin-specific G-code
    bool use_m163_m164_for_colors = false;       // Use M163/M164 for multi-material
    bool enable_m220_speed_control = true;         // Enable M220 speed override
    bool enable_m221_extrusion_control = true;    // Enable M221 extrusion multiplier
    bool enable_m900_linear_advance = true;       // Enable M900 linear advance

    // Thermal management
    bool enable_thermal_protection = true;        // Enable thermal protection
    bool enable_pid_autotune = false;             // Enable PID autotune commands
    double thermal_protection_threshold = 5.0;   // Temperature protection threshold (°C)

    // Bed leveling
    bool enable_bed_leveling = true;              // Enable bed leveling commands
    std::string bed_leveling_command = "G29";     // Bed leveling G-code
    bool enable_mesh_bed_leveling = true;         // Enable mesh bed leveling
    bool enable_bilinear_leveling = false;        // Enable bilinear leveling
    bool enable_ubl_leveling = false;             // Enable UBL leveling

    // Probe settings
    bool enable_probe = true;                     // Enable probe commands
    double probe_z_offset = 0.0;                  // Probe Z offset
    std::string probe_deploy_command = "M401";    // Probe deploy command
    std::string probe_stow_command = "M402";      // Probe stow command

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;
};

/**
 * @brief Marlin firmware-specific G-code generator
 *
 * This class extends the base GCodeGenerator with Marlin-specific optimizations
 * and features including linear advance, pressure advance, and Marlin-specific
 * command generation.
 */
class MarlinGCodeGenerator : public GCodeGenerator {
public:
    explicit MarlinGCodeGenerator(const MarlinGCodeSettings& settings = MarlinGCodeSettings());
    ~MarlinGCodeGenerator() = default;

    /**
     * @brief Generate Marlin-optimized G-code
     * @param layer_contours Vector of polygon contours for each layer
     * @param layer_heights Z-heights for each layer
     * @param settings Marlin-specific G-code settings
     * @return Generated G-code result
     */
    GCodeResult generate_marlin_gcode(
        const std::vector<geometry::Polygons>& layer_contours,
        const std::vector<double>& layer_heights,
        const MarlinGCodeSettings& settings);

    /**
     * @brief Generate advanced Marlin G-code with all optimizations
     * @param layer_contours Vector of polygon contours for each layer
     * @param layer_heights Z-heights for each layer
     * @param settings Marlin-specific G-code settings
     * @return Generated G-code result with advanced optimizations
     */
    GCodeResult generate_advanced_marlin_gcode(
        const std::vector<geometry::Polygons>& layer_contours,
        const std::vector<double>& layer_heights,
        const MarlinGCodeSettings& settings);

    /**
     * @brief Configure linear advance settings
     */
    void configure_linear_advance(double factor, bool enable = true);

    /**
     * @brief Configure pressure advance settings
     */
    void configure_pressure_advance(double factor, bool enable = true);

    /**
     * @brief Configure motion parameters
     */
    void configure_motion_parameters(double max_acceleration, double max_jerk);

    /**
     * @brief Enable/disable specific Marlin features
     */
    void enable_arc_fitting(bool enable);
    void enable_s_curve_acceleration(bool enable);
    void enable_dynamic_acceleration(bool enable);

    // Marlin-specific utility functions
    static bool is_marlin_compatible(const std::string& gcode);
    static std::vector<std::string> get_marlin_requirements();
    static std::vector<std::string> get_marlin_recommendations();

private:
    MarlinGCodeSettings marlin_settings_;
    validation::GCodeValidator validator_;

    // Marlin-specific G-code generation
    void generate_marlin_header(const MarlinGCodeSettings& settings);
    void generate_marlin_footer(const MarlinGCodeSettings& settings);
    void generate_marlin_motion_setup(const MarlinGCodeSettings& settings);
    void generate_marlin_thermal_setup(const MarlinGCodeSettings& settings);
    void generate_marlin_bed_leveling(const MarlinGCodeSettings& settings);

    // Linear advance and pressure advance
    void apply_linear_advance(std::stringstream& gcode_stream, const MarlinGCodeSettings& settings);
    void apply_pressure_advance(std::stringstream& gcode_stream, const MarlinGCodeSettings& settings);

    // Motion optimization
    void optimize_for_marlin_motion(std::stringstream& gcode_stream, const MarlinGCodeSettings& settings);
    void apply_acceleration_control(std::stringstream& gcode_stream, const MarlinGCodeSettings& settings);
    void apply_jerk_control(std::stringstream& gcode_stream, const MarlinGCodeSettings& settings);

    // Arc generation
    void generate_arcs_from_segments(const std::vector<geometry::Point3D>& points,
                                   std::stringstream& gcode_stream,
                                   const MarlinGCodeSettings& settings);

    // Thermal management
    void generate_thermal_protection(std::stringstream& gcode_stream, const MarlinGCodeSettings& settings);
    void generate_pid_commands(std::stringstream& gcode_stream, const MarlinGCodeSettings& settings);

    // Advanced features
    void generate_dynamic_acceleration_commands(std::stringstream& gcode_stream, const MarlinGCodeSettings& settings);
    void generate_speed_override_commands(std::stringstream& gcode_stream, const MarlinGCodeSettings& settings);

    // Validation and optimization
    bool validate_marlin_settings(const MarlinGCodeSettings& settings, std::string& error_message);
    void optimize_for_marlin_firmware(std::string& gcode, const MarlinGCodeSettings& settings);

    // Utility methods
    std::string generate_linear_advance_command(double factor) const;
    std::string generate_pressure_advance_command(double factor) const;
    std::string generate_acceleration_command(const std::string& axis, double value) const;
    std::string generate_jerk_command(const std::string& axis, double value) const;
};

/**
 * @brief Marlin G-code utilities
 */
namespace marlin_gcode_utils {
    /**
     * @brief Convert standard G-code to Marlin-optimized G-code
     */
    std::string convert_to_marlin_gcode(const std::string& standard_gcode, const MarlinGCodeSettings& settings);

    /**
     * @brief Calculate optimal linear advance factor
     */
    double calculate_optimal_linear_advance(double nozzle_diameter, double filament_diameter);

    /**
     * @brief Calculate optimal pressure advance factor
     */
    double calculate_optimal_pressure_advance(double nozzle_diameter, double filament_diameter);

    /**
     * @brief Optimize acceleration settings for Marlin
     */
    std::map<std::string, double> optimize_acceleration_settings(
        const config::PrinterProfile& printer_profile,
        const MarlinGCodeSettings& settings);

    /**
     * @brief Validate Marlin firmware compatibility
     */
    bool validate_marlin_version(const std::string& firmware_version, const MarlinGCodeSettings& settings);

    /**
     * @brief Generate Marlin-specific configuration commands
     */
    std::string generate_marlin_config_commands(const MarlinGCodeSettings& settings);

    /**
     * @brief Analyze Marlin G-code performance
     */
    std::map<std::string, double> analyze_marlin_performance(const std::string& gcode);
}

} // namespace output
} // namespace turbo_snail