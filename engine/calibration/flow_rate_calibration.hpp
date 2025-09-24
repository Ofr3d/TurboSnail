/**
 * @file flow_rate_calibration.hpp
 * @brief Flow rate calibration system for TurboSnail
 *
 * Provides comprehensive flow rate calibration with pattern generation,
 * width measurement analysis, and automatic optimization algorithms.
 */

#pragma once

#include "enhanced_calibration_system.hpp"
#include "../../config/materials/material_profile.hpp"
#include "../../config/printers/printer_profile.hpp"
#include <vector>
#include <string>
#include <map>

namespace turbo_snail {
namespace calibration {

/**
 * @brief Material properties affecting flow calibration
 */
struct MaterialProperties {
    double flow_sensitivity = 1.0;        // Material flow sensitivity factor
    double thermal_expansion = 0.0;      // Thermal expansion coefficient
    double viscosity_factor = 1.0;       // Flow viscosity factor
    double shrinkage_rate = 0.0;         // Material shrinkage rate
    double optimal_temperature = 200.0;   // Optimal printing temperature (°C)
};

/**
 * @brief Printer properties affecting flow calibration
 */
struct PrinterProperties {
    double extrusion_multiplier_factor = 1.0;  // Extrusion multiplier accuracy
    double nozzle_wear_factor = 1.0;          // Nozzle wear compensation
    double extruder_precision = 0.98;         // Extruder mechanical precision
    double pressure_advance_factor = 0.0;      // Pressure advance setting
    double max_extrusion_speed = 35.0;        // Maximum extrusion speed (mm/s)
};

/**
 * @brief Flow rate calibration configuration
 */
struct FlowCalibrationConfig {
    // Test pattern parameters
    double test_extrusion_width = 0.4;       // Target extrusion width (mm)
    double test_line_length = 100.0;         // Length of test lines (mm)
    double test_layer_height = 0.2;           // Layer height for calibration (mm)

    // Flow rate range
    double flow_rate_min = 0.85;              // Minimum flow rate (85%)
    double flow_rate_max = 1.15;              // Maximum flow rate (115%)
    int test_steps = 7;                       // Number of flow rate test steps

    // Measurement configuration
    int measurement_points = 5;              // Number of measurement points per line
    double target_width_tolerance = 0.02;     // Acceptable width tolerance (mm)

    // Optimization settings
    int optimization_iterations = 10;          // Maximum optimization iterations
    bool enable_adaptive_refinement = true;   // Enable adaptive test refinement
    double convergence_threshold = 0.01;      // Convergence threshold

    FlowCalibrationConfig() = default;
};

/**
 * @brief Flow rate calibration system
 *
 * This class implements comprehensive flow rate calibration with:
 * - Automatic test pattern generation
 * - Width measurement and analysis
 * - Non-linear flow response modeling
 * - Statistical optimization algorithms
 * - Quality assessment and validation
 */
class FlowRateCalibration {
public:
    FlowRateCalibration();

    // Main calibration interface
    CalibrationOptimizationResult calibrate_flow_rate(
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material);

    // Pattern generation
    EnhancedCalibrationPattern generate_flow_calibration_pattern(
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material) const;

    // Measurement simulation (in real implementation, this would interface with actual measurement hardware)
    std::vector<CalibrationMeasurement> simulate_flow_measurements(
        const EnhancedCalibrationPattern& pattern,
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material) const;

    // Optimization algorithms
    CalibrationOptimizationResult optimize_flow_parameters(
        const std::vector<CalibrationMeasurement>& measurements);

    // Configuration
    void set_material_properties(const MaterialProperties& properties);
    void set_printer_properties(const PrinterProperties& properties);
    void set_configuration(const FlowCalibrationConfig& config);

    // Analysis utilities
    double calculate_flow_quality_score(
        double optimal_flow_rate,
        const std::vector<CalibrationMeasurement>& measurements) const;

    double calculate_flow_confidence_score(
        const std::vector<CalibrationMeasurement>& measurements) const;

    std::vector<std::string> generate_flow_recommendations(
        const CalibrationOptimizationResult& result) const;

private:
    // Pattern generation algorithms
    std::vector<geometry::Point3D> generate_flow_test_vertices(
        const std::vector<double>& flow_rates,
        double line_spacing,
        double line_length) const;

    std::vector<std::vector<int>> generate_flow_test_faces(int num_lines) const;

    // Measurement simulation
    double simulate_width_measurement(double flow_rate, double target_width) const;

    // Optimization algorithms
    double calculate_optimal_flow_rate(
        const std::vector<double>& flow_rates,
        const std::vector<double>& measured_widths,
        const std::vector<double>& target_widths) const;

    double calculate_average_error(
        const std::vector<double>& flow_rates,
        const std::vector<double>& measured_widths,
        const std::vector<double>& target_widths,
        double test_flow_rate) const;

    // Quality assessment
    double calculate_width_quality(double measured_width, double target_width) const;
    double calculate_response_linearity(const std::vector<CalibrationMeasurement>& measurements) const;
    double calculate_standard_deviation(const std::vector<double>& values) const;

    // Convergence analysis
    std::vector<double> generate_convergence_history(double initial_error, double final_error) const;

    // Utility methods
    std::vector<double> calculate_measurement_residuals(
        const std::vector<CalibrationMeasurement>& measurements) const;

    double estimate_flow_print_time(const std::vector<double>& flow_rates, double line_length) const;
    double estimate_flow_material_usage(const std::vector<double>& flow_rates, double line_length) const;

    std::string generate_calibration_id() const;
    std::string generate_session_id() const;

    bool validate_calibration_results(const CalibrationOptimizationResult& result) const;

    // Member variables
    FlowCalibrationConfig default_config_;
    MaterialProperties material_properties_;
    PrinterProperties printer_properties_;
};

} // namespace calibration
} // namespace turbo_snail