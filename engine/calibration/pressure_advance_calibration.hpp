/**
 * @file pressure_advance_calibration.hpp
 * @brief Pressure advance calibration system for TurboSnail
 *
 * Provides comprehensive pressure advance calibration with pressure tower generation,
 * blob/oozing analysis, and automatic optimization algorithms.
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
 * @brief Pressure advance calibration configuration
 */
struct PressureAdvanceCalibrationConfig {
    // Test pattern parameters
    double test_line_length = 100.0;       // Length of test lines (mm)
    double test_line_width = 0.4;          // Width of test lines (mm)
    double layer_height = 0.2;             // Layer height for calibration (mm)

    // Pressure advance range
    double pressure_min = 0.0;             // Minimum pressure advance (seconds)
    double pressure_max = 0.15;           // Maximum pressure advance (seconds)
    int test_steps = 9;                    // Number of pressure advance values

    // Test conditions
    double test_speed = 50.0;              // Print speed for calibration (mm/s)
    double acceleration = 1000.0;          // Acceleration for test (mm/s²)

    // Analysis settings
    double blob_detection_sensitivity = 0.8;   // Sensitivity for blob detection
    bool enable_detailed_analysis = true;      // Enable detailed analysis
    int optimization_iterations = 8;          // Maximum optimization iterations
    double convergence_threshold = 0.01;       // Convergence threshold

    PressureAdvanceCalibrationConfig() = default;
};

/**
 * @brief Pressure advance calibration system
 *
 * This class implements comprehensive pressure advance calibration with:
 * - Automatic pressure advance test pattern generation
 * - Multi-factor quality assessment (corner sharpness, blob formation, start/stop quality, line consistency)
 * - Quadratic interpolation for optimal pressure advance calculation
 * - Material-specific pressure advance optimization
 * - Detailed blob and corner quality analysis
 */
class PressureAdvanceCalibration {
public:
    PressureAdvanceCalibration();

    // Main calibration interface
    CalibrationOptimizationResult calibrate_pressure_advance(
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material);

    // Pattern generation
    EnhancedCalibrationPattern generate_pressure_advance_pattern(
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material) const;

    // Measurement simulation (in real implementation, this would interface with vision system)
    std::vector<CalibrationMeasurement> simulate_pressure_advance_measurements(
        const EnhancedCalibrationPattern& pattern,
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material) const;

    // Optimization algorithms
    CalibrationOptimizationResult optimize_pressure_advance_parameters(
        const std::vector<CalibrationMeasurement>& measurements);

    // Configuration
    void set_configuration(const PressureAdvanceCalibrationConfig& config);

    // Analysis utilities
    double calculate_pressure_confidence_score(
        const std::vector<double>& pressure_values,
        const std::vector<double>& quality_scores) const;

    std::vector<std::string> generate_pressure_advance_recommendations(
        const CalibrationOptimizationResult& result,
        const config::MaterialProfile& material) const;

private:
    // Pattern generation algorithms
    std::vector<geometry::Point3D> generate_pressure_test_vertices(
        const std::vector<double>& pressure_values) const;

    std::vector<std::vector<int>> generate_pressure_test_faces(int num_tests) const;

    // Quality simulation algorithms
    double simulate_corner_sharpness(double pressure_advance, const config::MaterialProfile& material) const;
    double simulate_blob_formation(double pressure_advance, const config::MaterialProfile& material) const;
    double simulate_start_stop_quality(double pressure_advance, const config::MaterialProfile& material) const;
    double simulate_line_consistency(double pressure_advance, const config::MaterialProfile& material) const;

    // Optimization algorithms
    double calculate_optimal_pressure_advance(
        const std::vector<double>& pressure_values,
        const std::vector<double>& quality_scores) const;

    double estimate_quality_at_pressure(
        const std::vector<double>& pressure_values,
        const std::vector<double>& quality_scores,
        double target_pressure) const;

    // Quality assessment
    double calculate_pressure_advance_quality(double corner_sharpness, double blob_size,
                                           double start_stop_quality, double line_consistency) const;
    double calculate_curve_smoothness(const std::vector<double>& values) const;

    // Convergence analysis
    std::vector<double> generate_pressure_convergence_history(double initial_quality, double final_quality) const;

    // Utility methods
    double get_optimal_pressure_advance(const config::MaterialProfile& material) const;
    double estimate_pressure_print_time(const std::vector<double>& pressure_values) const;
    double estimate_pressure_material_usage(const std::vector<double>& pressure_values) const;

    std::string generate_calibration_id() const;
    std::string generate_session_id() const;

    bool validate_pressure_advance_calibration(const CalibrationOptimizationResult& result) const;

    // Member variables
    PressureAdvanceCalibrationConfig default_config_;
};

} // namespace calibration
} // namespace turbo_snail