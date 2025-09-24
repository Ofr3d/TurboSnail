/**
 * @file temperature_calibration.hpp
 * @brief Temperature calibration system for TurboSnail
 *
 * Provides comprehensive temperature calibration with tower generation,
 * visual quality analysis, and automatic optimization algorithms.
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
 * @brief Temperature calibration configuration
 */
struct TemperatureCalibrationConfig {
    // Test pattern parameters
    double test_model_height = 20.0;       // Height of test model (mm)
    double test_model_width = 20.0;        // Width/depth of test model (mm)
    double layer_height = 0.2;              // Layer height for calibration (mm)

    // Temperature range
    double temp_min = 180.0;                // Minimum test temperature (°C)
    double temp_max = 240.0;                // Maximum test temperature (°C)
    int temp_steps = 7;                     // Number of temperature sections

    // Test configuration
    int layers_per_section = 50;           // Layers per temperature section
    int quality_assessment_points = 10;     // Points for quality assessment
    bool enable_visual_analysis = true;     // Enable visual quality analysis

    // Optimization settings
    int optimization_iterations = 8;        // Maximum optimization iterations
    bool enable_adaptive_refinement = true;  // Enable adaptive test refinement
    double convergence_threshold = 0.01;     // Convergence threshold

    TemperatureCalibrationConfig() = default;
};

/**
 * @brief Temperature calibration system
 *
 * This class implements comprehensive temperature calibration with:
 * - Automatic temperature tower generation
 * - Multi-factor quality assessment (layer adhesion, surface finish, dimensional accuracy, bridging)
 * - Temperature optimization using quadratic interpolation
 * - Material-specific temperature recommendations
 * - Safety validation and compatibility checking
 */
class TemperatureCalibration {
public:
    TemperatureCalibration();

    // Main calibration interface
    CalibrationOptimizationResult calibrate_temperature(
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material);

    // Pattern generation
    EnhancedCalibrationPattern generate_temperature_tower_pattern(
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material) const;

    // Quality measurement simulation (in real implementation, this would interface with camera/analysis)
    std::vector<CalibrationMeasurement> simulate_temperature_quality_measurements(
        const EnhancedCalibrationPattern& pattern,
        const config::printers::PrinterProfile& printer,
        const config::MaterialProfile& material) const;

    // Optimization algorithms
    CalibrationOptimizationResult optimize_temperature_parameters(
        const std::vector<CalibrationMeasurement>& measurements);

    // Configuration
    void set_configuration(const TemperatureCalibrationConfig& config);

    // Analysis utilities
    double calculate_temperature_confidence_score(
        const std::vector<double>& temperatures,
        const std::vector<double>& quality_scores) const;

    std::vector<std::string> generate_temperature_recommendations(
        const CalibrationOptimizationResult& result,
        const config::MaterialProfile& material) const;

private:
    // Pattern generation algorithms
    std::vector<geometry::Point3D> generate_temperature_tower_vertices(
        const std::vector<double>& temperatures) const;

    std::vector<std::vector<int>> generate_temperature_tower_faces() const;

    // Quality simulation algorithms
    double simulate_layer_adhesion_quality(double temperature, const config::MaterialProfile& material) const;
    double simulate_surface_quality(double temperature, const config::MaterialProfile& material) const;
    double simulate_dimensional_accuracy(double temperature, const config::MaterialProfile& material) const;
    double simulate_bridging_quality(double temperature, const config::MaterialProfile& material) const;

    // Optimization algorithms
    double calculate_optimal_temperature(
        const std::vector<double>& temperatures,
        const std::vector<double>& quality_scores) const;

    double estimate_quality_at_temperature(
        const std::vector<double>& temperatures,
        const std::vector<double>& quality_scores,
        double target_temperature) const;

    // Quality assessment
    double calculate_overall_quality(double layer_adhesion, double surface_quality,
                                     double dimensional_accuracy, double bridging_quality) const;
    double calculate_curve_smoothness(const std::vector<double>& values) const;

    // Convergence analysis
    std::vector<double> generate_temperature_convergence_history(double initial_quality, double final_quality) const;

    // Utility methods
    double get_optimal_temperature(const config::MaterialProfile& material) const;
    double estimate_temperature_print_time(const std::vector<double>& temperatures) const;
    double estimate_temperature_material_usage(const std::vector<double>& temperatures) const;

    std::string generate_calibration_id() const;
    std::string generate_session_id() const;

    bool validate_temperature_calibration(const CalibrationOptimizationResult& result,
                                         const config::MaterialProfile& material) const;

    // Member variables
    TemperatureCalibrationConfig default_config_;
};

} // namespace calibration
} // namespace turbo_snail