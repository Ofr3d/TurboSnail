/**
 * @file enhanced_calibration_system.cpp
 * @brief Implementation of enhanced calibration system for professional multi-material printing
 */

#include "enhanced_calibration_system.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <fstream>

namespace turbo_snail {
namespace calibration {

// EnhancedCalibrationEngine implementation
EnhancedCalibrationEngine::EnhancedCalibrationEngine() {
    // Initialize default configuration
    default_config_.calibration_type = EnhancedCalibrationType::FLOW_CALIBRATION;
    default_config_.precision_level = CalibrationPrecision::STANDARD;
    default_config_.pattern_size = 50.0;
    default_config_.pattern_spacing = 5.0;
    default_config_.test_points = 5;
    default_config_.layer_height = 0.2;
    default_config_.enable_auto_optimization = true;
    default_config_.enable_adaptive_testing = true;
    default_config_.maximum_iterations = 10;
    default_config_.convergence_threshold = 0.01;
    default_config_.enable_quality_validation = true;
    default_config_.minimum_quality_score = 0.8;
    default_config_.enable_consistency_check = true;
    default_config_.consistency_iterations = 3;
    default_config_.enable_detailed_logging = true;
    default_config_.enable_export_optimization = true;
    default_config_.output_directory = "./calibration";

    current_precision_ = CalibrationPrecision::STANDARD;
}

MultiMaterialCalibrationResult EnhancedCalibrationEngine::run_comprehensive_calibration(
    const EnhancedCalibrationConfig& config,
    const std::vector<config::MaterialProfile>& materials,
    const config::printers::PrinterProfile& printer) {

    update_progress(0.0);

    MultiMaterialCalibrationResult result;
    result.calibration_session_id = generate_session_id();
    result.start_time = std::chrono::system_clock::now();

    try {
        // Individual calibration types to run
        std::vector<EnhancedCalibrationType> calibration_types = {
            EnhancedCalibrationType::FLOW_CALIBRATION,
            EnhancedCalibrationType::PRESSURE_ADVANCE,
            EnhancedCalibrationType::TEMPERATURE_CALIBRATION,
            EnhancedCalibrationType::RETRACTION_CALIBRATION,
            EnhancedCalibrationType::TOOL_CHANGE_CALIBRATION
        };

        double progress_per_calibration = 1.0 / calibration_types.size();
        double current_progress = 0.0;

        // Run each calibration type
        for (const auto& calibration_type : calibration_types) {
            EnhancedCalibrationConfig type_config = config;
            type_config.calibration_type = calibration_type;

            auto optimization_result = run_single_calibration(calibration_type, type_config);
            result.calibration_results[calibration_type] = optimization_result;

            current_progress += progress_per_calibration;
            update_progress(current_progress);
        }

        // Material-specific calibrations
        for (const auto& material : materials) {
            EnhancedCalibrationConfig material_config = config;
            material_config.material_profile = material;
            material_config.calibration_type = EnhancedCalibrationType::TEMPERATURE_CALIBRATION;

            auto material_result = run_single_calibration(EnhancedCalibrationType::TEMPERATURE_CALIBRATION, material_config);
            result.material_calibrations[material.material_type] = material_result;
        }

        // Calculate overall quality score
        result.overall_quality_score = calculate_overall_quality(result);

        // Generate recommendations
        result.global_recommendations = generate_global_recommendations(result);

        result.end_time = std::chrono::system_clock::now();

        // Add to history
        add_to_history(result);

        update_progress(1.0);

    } catch (const std::exception& e) {
        result.overall_quality_score = 0.0;
        result.global_recommendations.push_back("Calibration failed: " + std::string(e.what()));
    }

    return result;
}

CalibrationOptimizationResult EnhancedCalibrationEngine::run_single_calibration(
    EnhancedCalibrationType calibration_type,
    const EnhancedCalibrationConfig& config) {

    CalibrationOptimizationResult result;
    result.optimization_id = generate_optimization_id();
    result.calibration_type = calibration_type;

    try {
        // Generate calibration pattern
        auto pattern = generate_calibration_pattern(calibration_type, config);

        // Simulate measurements (in real implementation, these would come from actual printing)
        auto measurements = simulate_measurements(calibration_type, config);

        // Optimize parameters
        result = optimize_parameters(measurements, config);

        // Store original parameters for comparison
        result.original_parameters = get_default_parameters(calibration_type);

        // Calculate improvement
        result.improvement_percentage = calculate_improvement_percentage(result);

        // Validate results
        result.is_valid = validate_calibration_results(result);

        update_progress(1.0);

    } catch (const std::exception& e) {
        result.is_valid = false;
        result.validation_errors.push_back("Calibration failed: " + std::string(e.what()));
    }

    if (optimization_callback_) {
        optimization_callback_(result);
    }

    return result;
}

EnhancedCalibrationPattern EnhancedCalibrationEngine::generate_calibration_pattern(
    EnhancedCalibrationType calibration_type,
    const EnhancedCalibrationConfig& config) {

    switch (calibration_type) {
        case EnhancedCalibrationType::FLOW_CALIBRATION:
            return generate_flow_pattern(config);
        case EnhancedCalibrationType::PRESSURE_ADVANCE:
            return generate_pressure_advance_pattern(config);
        case EnhancedCalibrationType::TEMPERATURE_CALIBRATION:
            return generate_temperature_pattern(config);
        case EnhancedCalibrationType::VIBRATION_CALIBRATION:
            return generate_vibration_pattern(config);
        case EnhancedCalibrationType::RETRACTION_CALIBRATION:
            return generate_retraction_pattern(config);
        default:
            return generate_generic_pattern(config);
    }
}

std::vector<EnhancedCalibrationPattern> EnhancedCalibrationEngine::generate_comprehensive_test_suite(
    const std::vector<EnhancedCalibrationType>& calibration_types,
    const EnhancedCalibrationConfig& config) {

    std::vector<EnhancedCalibrationPattern> patterns;

    for (const auto& calibration_type : calibration_types) {
        auto pattern = generate_calibration_pattern(calibration_type, config);
        patterns.push_back(pattern);
    }

    return patterns;
}

std::vector<CalibrationMeasurement> EnhancedCalibrationEngine::analyze_calibration_results(
    const EnhancedCalibrationPattern& pattern,
    const std::map<std::string, double>& measurements) {

    std::vector<CalibrationMeasurement> results;

    for (const auto& [parameter_name, measured_value] : measurements) {
        // Find target value and tolerance for this parameter
        double target_value = get_target_value(parameter_name);
        double tolerance = get_tolerance(parameter_name);

        CalibrationMeasurement measurement;
        measurement.measurement_id = generate_measurement_id();
        measurement.parameter_name = parameter_name;
        measurement.measured_value = measured_value;
        measurement.target_value = target_value;
        measurement.tolerance = tolerance;

        // Calculate quality metrics
        measurement.error_percentage = std::abs(measured_value - target_value) / target_value * 100.0;
        measurement.is_within_tolerance = measurement.error_percentage <= tolerance;
        measurement.quality_score = calculate_measurement_quality(measurement);

        measurement.is_valid = validate_measurement_range(measurement);
        measurement.timestamp = std::chrono::system_clock::now();

        results.push_back(measurement);

        if (measurement_callback_) {
            measurement_callback_(measurement);
        }
    }

    return results;
}

CalibrationMeasurement EnhancedCalibrationEngine::analyze_single_measurement(
    const std::string& parameter_name,
    double measured_value,
    double target_value,
    double tolerance) {

    CalibrationMeasurement measurement;
    measurement.measurement_id = generate_measurement_id();
    measurement.parameter_name = parameter_name;
    measurement.measured_value = measured_value;
    measurement.target_value = target_value;
    measurement.tolerance = tolerance;

    measurement.error_percentage = std::abs(measured_value - target_value) / target_value * 100.0;
    measurement.is_within_tolerance = measurement.error_percentage <= tolerance;
    measurement.quality_score = calculate_measurement_quality(measurement);
    measurement.is_valid = validate_measurement_range(measurement);
    measurement.timestamp = std::chrono::system_clock::now();

    return measurement;
}

CalibrationOptimizationResult EnhancedCalibrationEngine::optimize_parameters(
    const std::vector<CalibrationMeasurement>& measurements,
    const EnhancedCalibrationConfig& config) {

    CalibrationOptimizationResult result;
    result.calibration_type = config.calibration_type;

    // Group measurements by parameter name
    std::map<std::string, std::vector<CalibrationMeasurement>> parameter_measurements;
    for (const auto& measurement : measurements) {
        parameter_measurements[measurement.parameter_name].push_back(measurement);
    }

    // Optimize each parameter
    for (const auto& [parameter_name, param_measurements] : parameter_measurements) {
        double optimized_value = optimize_single_parameter(param_measurements, config);
        result.optimized_parameters[parameter_name] = optimized_value;
        result.original_parameters[parameter_name] = calculate_average_value(param_measurements);
    }

    // Calculate quality metrics
    result.quality_score = calculate_overall_parameter_quality(result.optimized_parameters, measurements);
    result.confidence_score = calculate_confidence_score(measurements);
    result.optimization_iterations = config.maximum_iterations;

    // Check convergence
    result.has_converged = check_convergence(result.optimized_parameters, measurements);
    result.convergence_rate = calculate_convergence_rate(result.convergence_history);

    // Generate notes and recommendations
    result.optimization_notes = generate_optimization_notes(result, measurements);
    result.recommendations = generate_parameter_recommendations(result, measurements);

    // Validate results
    result.is_valid = validate_parameter_constraints(result.optimized_parameters);

    return result;
}

CalibrationOptimizationResult EnhancedCalibrationEngine::optimize_flow_parameters(
    const std::vector<CalibrationMeasurement>& flow_measurements) {

    CalibrationOptimizationResult result;
    result.calibration_type = EnhancedCalibrationType::FLOW_CALIBRATION;

    if (flow_measurements.empty()) {
        result.is_valid = false;
        result.validation_errors.push_back("No flow measurements provided");
        return result;
    }

    // Calculate optimal flow rate using weighted average
    double total_weight = 0.0;
    double weighted_sum = 0.0;

    for (const auto& measurement : flow_measurements) {
        double weight = measurement.quality_score;
        weighted_sum += measurement.measured_value * weight;
        total_weight += weight;
    }

    double optimal_flow = weighted_sum / total_weight;

    result.optimized_parameters["flow_rate"] = optimal_flow;
    result.original_parameters["flow_rate"] = calculate_average_value(flow_measurements);
    result.quality_score = calculate_flow_quality(optimal_flow, flow_measurements);
    result.improvement_percentage = calculate_flow_improvement(optimal_flow, flow_measurements);

    result.is_valid = result.quality_score >= 0.8;

    return result;
}

CalibrationOptimizationResult EnhancedCalibrationEngine::optimize_temperature_parameters(
    const std::vector<CalibrationMeasurement>& temp_measurements) {

    CalibrationOptimizationResult result;
    result.calibration_type = EnhancedCalibrationType::TEMPERATURE_CALIBRATION;

    if (temp_measurements.empty()) {
        result.is_valid = false;
        result.validation_errors.push_back("No temperature measurements provided");
        return result;
    }

    // Find temperature with best quality score
    const auto& best_measurement = *std::max_element(
        temp_measurements.begin(), temp_measurements.end(),
        [](const CalibrationMeasurement& a, const CalibrationMeasurement& b) {
            return a.quality_score < b.quality_score;
        });

    double optimal_temp = best_measurement.measured_value;

    result.optimized_parameters["nozzle_temperature"] = optimal_temp;
    result.original_parameters["nozzle_temperature"] = calculate_average_value(temp_measurements);
    result.quality_score = best_measurement.quality_score;
    result.improvement_percentage = calculate_temperature_improvement(optimal_temp, temp_measurements);

    result.is_valid = result.quality_score >= 0.8;

    return result;
}

CalibrationOptimizationResult EnhancedCalibrationEngine::optimize_pressure_advance(
    const std::vector<CalibrationMeasurement>& pressure_measurements) {

    CalibrationOptimizationResult result;
    result.calibration_type = EnhancedCalibrationType::PRESSURE_ADVANCE;

    if (pressure_measurements.empty()) {
        result.is_valid = false;
        result.validation_errors.push_back("No pressure advance measurements provided");
        return result;
    }

    // Use quadratic interpolation to find optimal pressure advance
    std::vector<double> pressures;
    std::vector<double> qualities;

    for (const auto& measurement : pressure_measurements) {
        pressures.push_back(measurement.measured_value);
        qualities.push_back(measurement.quality_score);
    }

    double optimal_pressure = find_quadratic_maximum(pressures, qualities);

    result.optimized_parameters["pressure_advance"] = optimal_pressure;
    result.original_parameters["pressure_advance"] = calculate_average_value(pressure_measurements);
    result.quality_score = interpolate_quality(optimal_pressure, pressures, qualities);
    result.improvement_percentage = calculate_pressure_improvement(optimal_pressure, pressure_measurements);

    result.is_valid = result.quality_score >= 0.8;

    return result;
}

MultiMaterialCalibrationResult EnhancedCalibrationEngine::calibrate_multi_material_setup(
    const std::vector<config::MaterialProfile>& materials,
    const config::printers::PrinterProfile& printer,
    const EnhancedCalibrationConfig& base_config) {

    MultiMaterialCalibrationResult result;
    result.calibration_session_id = generate_session_id();
    result.start_time = std::chrono::system_clock::now();

    try {
        // Calibrate each material individually
        for (const auto& material : materials) {
            EnhancedCalibrationConfig material_config = base_config;
            material_config.material_profile = material;

            // Temperature calibration for each material
            auto temp_result = run_single_calibration(EnhancedCalibrationType::TEMPERATURE_CALIBRATION, material_config);
            result.material_calibrations[material.material_type] = temp_result;

            // Flow calibration for each material
            auto flow_result = run_single_calibration(EnhancedCalibrationType::FLOW_CALIBRATION, material_config);
            result.material_calibrations[material.material_type + "_flow"] = flow_result;
        }

        // Material transition calibration
        for (size_t i = 0; i < materials.size(); ++i) {
            for (size_t j = i + 1; j < materials.size(); ++j) {
                auto transition_result = calibrate_material_transitions(materials[i], materials[j], base_config);
                result.material_calibrations[materials[i].material_type + "_to_" + materials[j].material_type] = transition_result;
            }
        }

        // Calculate overall metrics
        result.overall_quality_score = calculate_overall_quality(result);
        result.estimated_time_savings = calculate_time_savings(result);
        result.estimated_material_savings = calculate_material_savings(result);
        result.estimated_quality_improvement = calculate_quality_improvement(result);

        result.end_time = std::chrono::system_clock::now();

    } catch (const std::exception& e) {
        result.overall_quality_score = 0.0;
        result.global_recommendations.push_back("Multi-material calibration failed: " + std::string(e.what()));
    }

    return result;
}

CalibrationOptimizationResult EnhancedCalibrationEngine::calibrate_material_transitions(
    const config::MaterialProfile& from_material,
    const config::MaterialProfile& to_material,
    const EnhancedCalibrationConfig& config) {

    CalibrationOptimizationResult result;
    result.calibration_type = EnhancedCalibrationType::MATERIAL_TRANSITION;

    try {
        // Calculate optimal transition parameters
        double temp_diff = std::abs(from_material.thermal.nozzle_temperature - to_material.thermal.nozzle_temperature);
        double viscosity_diff = std::abs(from_material.flow.viscosity_factor - to_material.flow.viscosity_factor);

        // Calculate purge volume based on material differences
        double base_purge = 50.0; // Base purge volume
        double temp_factor = 1.0 + (temp_diff / 100.0) * 0.5;
        double viscosity_factor = 1.0 + viscosity_diff * 0.3;

        double optimal_purge_volume = base_purge * temp_factor * viscosity_factor;

        result.optimized_parameters["purge_volume"] = optimal_purge_volume;
        result.optimized_parameters["transition_speed"] = 25.0; // mm/s
        result.optimized_parameters["temperature_change_rate"] = temp_diff / 10.0; // °C/s

        result.quality_score = calculate_transition_quality(from_material, to_material, optimal_purge_volume);
        result.improvement_percentage = 30.0; // Estimated improvement

        result.is_valid = result.quality_score >= 0.7;

    } catch (const std::exception& e) {
        result.is_valid = false;
        result.validation_errors.push_back("Material transition calibration failed: " + std::string(e.what()));
    }

    return result;
}

double EnhancedCalibrationEngine::calculate_calibration_quality(
    const CalibrationOptimizationResult& result) const {

    if (result.optimized_parameters.empty()) {
        return 0.0;
    }

    double quality_score = result.quality_score;

    // Penalty for validation errors
    double error_penalty = result.validation_errors.size() * 0.1;
    quality_score = std::max(0.0, quality_score - error_penalty);

    // Bonus for convergence
    if (result.has_converged) {
        quality_score += 0.1;
    }

    // Bonus for high confidence
    quality_score += result.confidence_score * 0.1;

    return std::min(1.0, quality_score);
}

bool EnhancedCalibrationEngine::validate_calibration_results(
    const CalibrationOptimizationResult& result) const {

    if (!result.is_valid) {
        return false;
    }

    // Check if all parameters are within reasonable ranges
    for (const auto& [param_name, value] : result.optimized_parameters) {
        if (!is_parameter_valid(param_name, value)) {
            return false;
        }
    }

    // Check quality score
    if (result.quality_score < 0.6) {
        return false;
    }

    // Check convergence
    if (!result.has_converged && result.optimization_iterations >= result.maximum_iterations) {
        return false;
    }

    return true;
}

std::vector<std::string> EnhancedCalibrationEngine::generate_quality_report(
    const CalibrationOptimizationResult& result) const {

    std::vector<std::string> report;

    report.push_back("=== Calibration Quality Report ===");
    report.push_back("Calibration Type: " + std::to_string(static_cast<int>(result.calibration_type)));
    report.push_back("Quality Score: " + std::to_string(result.quality_score));
    report.push_back("Confidence Score: " + std::to_string(result.confidence_score));
    report.push_back("Improvement: " + std::to_string(result.improvement_percentage) + "%");

    if (result.is_valid) {
        report.push_back("Status: VALID");
    } else {
        report.push_back("Status: INVALID");
        for (const auto& error : result.validation_errors) {
            report.push_back("Error: " + error);
        }
    }

    report.push_back("Parameters Optimized:");
    for (const auto& [param_name, value] : result.optimized_parameters) {
        report.push_back("  " + param_name + ": " + std::to_string(value));
    }

    if (!result.recommendations.empty()) {
        report.push_back("Recommendations:");
        for (const auto& recommendation : result.recommendations) {
            report.push_back("  - " + recommendation);
        }
    }

    return report;
}

// Pattern generation methods
EnhancedCalibrationPattern EnhancedCalibrationEngine::generate_flow_pattern(const EnhancedCalibrationConfig& config) {
    EnhancedCalibrationPattern pattern;
    pattern.pattern_id = "flow_calibration";
    pattern.pattern_name = "Flow Rate Calibration Tower";
    pattern.pattern_type = "tower";

    // Generate tower vertices
    double base_size = config.pattern_size;
    double height = base_size * 2;
    int levels = config.test_points;

    pattern.vertices = generate_tower_vertices(base_size, height, levels);
    pattern.faces = generate_tower_faces(8, levels); // 8-sided tower

    // Calculate test values
    double flow_min = 0.8; // 80% flow
    double flow_max = 1.2; // 120% flow
    double flow_step = (flow_max - flow_min) / (levels - 1);

    for (int i = 0; i < levels; ++i) {
        double flow_value = flow_min + i * flow_step;
        pattern.test_values.push_back(std::to_string(flow_value));
        pattern.test_parameters["flow_level_" + std::to_string(i)] = flow_value;
    }

    pattern.estimated_print_time = height / (config.layer_height * 50.0); // Simplified estimate
    pattern.estimated_material_usage = base_size * base_size * height * 0.001; // Simplified estimate
    pattern.complexity_score = 0.6;

    return pattern;
}

EnhancedCalibrationPattern EnhancedCalibrationEngine::generate_pressure_advance_pattern(const EnhancedCalibrationConfig& config) {
    EnhancedCalibrationPattern pattern;
    pattern.pattern_id = "pressure_advance_calibration";
    pattern.pattern_name = "Pressure Advance Calibration Pattern";
    pattern.pattern_type = "linear";

    // Generate linear test pattern
    double pattern_length = config.pattern_size * 2;
    double pattern_width = config.pattern_size;

    pattern.vertices = generate_linear_pattern_vertices(pattern_length, pattern_width, config.test_points);
    pattern.faces = generate_linear_pattern_faces(config.test_points);

    // Calculate test values
    double pressure_min = 0.0;
    double pressure_max = 0.1;
    double pressure_step = (pressure_max - pressure_min) / (config.test_points - 1);

    for (int i = 0; i < config.test_points; ++i) {
        double pressure_value = pressure_min + i * pressure_step;
        pattern.test_values.push_back(std::to_string(pressure_value));
        pattern.test_parameters["pressure_advance_" + std::to_string(i)] = pressure_value;
    }

    pattern.estimated_print_time = pattern_length / 50.0; // Simplified estimate
    pattern.estimated_material_usage = pattern_length * pattern_width * config.layer_height * 0.001;
    pattern.complexity_score = 0.4;

    return pattern;
}

EnhancedCalibrationPattern EnhancedCalibrationEngine::generate_temperature_pattern(const EnhancedCalibrationConfig& config) {
    EnhancedCalibrationPattern pattern;
    pattern.pattern_id = "temperature_calibration";
    pattern.pattern_name = "Temperature Calibration Tower";
    pattern.pattern_type = "tower";

    // Generate temperature tower
    double base_size = config.pattern_size;
    double height = config.pattern_size * 1.5;
    int levels = config.test_points;

    pattern.vertices = generate_tower_vertices(base_size, height, levels);
    pattern.faces = generate_tower_faces(6, levels); // 6-sided tower

    // Calculate test values
    double temp_min = 180.0; // 180°C
    double temp_max = 220.0; // 220°C
    double temp_step = (temp_max - temp_min) / (levels - 1);

    for (int i = 0; i < levels; ++i) {
        double temp_value = temp_min + i * temp_step;
        pattern.test_values.push_back(std::to_string(temp_value));
        pattern.test_parameters["temperature_level_" + std::to_string(i)] = temp_value;
    }

    pattern.estimated_print_time = height / (config.layer_height * 40.0); // Temperature printing is slower
    pattern.estimated_material_usage = base_size * base_size * height * 0.001;
    pattern.complexity_score = 0.7;

    return pattern;
}

EnhancedCalibrationPattern EnhancedCalibrationEngine::generate_vibration_pattern(const EnhancedCalibrationConfig& config) {
    EnhancedCalibrationPattern pattern;
    pattern.pattern_id = "vibration_calibration";
    pattern.pattern_name = "Vibration Compensation Pattern";
    pattern.pattern_type = "resonance";

    // Generate resonance test pattern
    double pattern_size = config.pattern_size;
    int frequencies = config.test_points;

    pattern.vertices = generate_resonance_pattern_vertices(pattern_size, frequencies);
    pattern.faces = generate_resonance_pattern_faces(frequencies);

    // Calculate test values
    double freq_min = 20.0; // 20 Hz
    double freq_max = 100.0; // 100 Hz
    double freq_step = (freq_max - freq_min) / (frequencies - 1);

    for (int i = 0; i < frequencies; ++i) {
        double freq_value = freq_min + i * freq_step;
        pattern.test_values.push_back(std::to_string(freq_value));
        pattern.test_parameters["frequency_" + std::to_string(i)] = freq_value;
    }

    pattern.estimated_print_time = 30.0; // Vibration tests take longer
    pattern.estimated_material_usage = pattern_size * pattern_size * 5.0 * 0.001; // Multiple layers
    pattern.complexity_score = 0.9;

    return pattern;
}

EnhancedCalibrationPattern EnhancedCalibrationEngine::generate_retraction_pattern(const EnhancedCalibrationConfig& config) {
    EnhancedCalibrationPattern pattern;
    pattern.pattern_id = "retraction_calibration";
    pattern.pattern_name = "Retraction Calibration Pattern";
    pattern.pattern_type = "grid";

    // Generate grid test pattern
    double spacing = config.pattern_spacing;
    int grid_size = static_cast<int>(std::sqrt(config.test_points));

    pattern.vertices = generate_grid_vertices(spacing, grid_size);
    pattern.faces = generate_grid_faces(grid_size);

    // Calculate test values
    double retraction_min = 0.5; // 0.5mm
    double retraction_max = 5.0; // 5.0mm
    double retraction_step = (retraction_max - retraction_min) / (config.test_points - 1);

    for (int i = 0; i < config.test_points; ++i) {
        double retraction_value = retraction_min + i * retraction_step;
        pattern.test_values.push_back(std::to_string(retraction_value));
        pattern.test_parameters["retraction_" + std::to_string(i)] = retraction_value;
    }

    pattern.estimated_print_time = grid_size * grid_size * 2.0; // 2 seconds per test
    pattern.estimated_material_usage = spacing * spacing * grid_size * grid_size * config.layer_height * 0.001;
    pattern.complexity_score = 0.5;

    return pattern;
}

EnhancedCalibrationPattern EnhancedCalibrationEngine::generate_generic_pattern(const EnhancedCalibrationConfig& config) {
    EnhancedCalibrationPattern pattern;
    pattern.pattern_id = "generic_calibration";
    pattern.pattern_name = "Generic Calibration Pattern";
    pattern.pattern_type = "basic";

    // Simple rectangular pattern
    pattern.vertices = {
        geometry::Point3D{0, 0, 0},
        geometry::Point3D{config.pattern_size, 0, 0},
        geometry::Point3D{config.pattern_size, config.pattern_size, 0},
        geometry::Point3D{0, config.pattern_size, 0}
    };

    pattern.faces = {{0, 1, 2, 3}};

    pattern.estimated_print_time = 5.0;
    pattern.estimated_material_usage = config.pattern_size * config.pattern_size * config.layer_height * 0.001;
    pattern.complexity_score = 0.2;

    return pattern;
}

// Utility methods for pattern generation
std::vector<geometry::Point3D> EnhancedCalibrationEngine::generate_tower_vertices(
    double base_size, double height, int levels) const {

    std::vector<geometry::Point3D> vertices;

    // Generate vertices for each level
    for (int level = 0; level < levels; ++level) {
        double z = level * height / levels;
        double level_size = base_size * (1.0 - level * 0.05); // Slight taper

        // 8 vertices per level (octagonal)
        for (int i = 0; i < 8; ++i) {
            double angle = i * 2.0 * M_PI / 8.0;
            double x = level_size * 0.5 * std::cos(angle);
            double y = level_size * 0.5 * std::sin(angle);
            vertices.push_back(geometry::Point3D{x, y, z});
        }
    }

    return vertices;
}

std::vector<std::vector<int>> EnhancedCalibrationEngine::generate_tower_faces(int segments, int levels) const {
    std::vector<std::vector<int>> faces;

    // Generate side faces
    for (int level = 0; level < levels - 1; ++level) {
        for (int segment = 0; segment < segments; ++segment) {
            int current = level * segments + segment;
            int next = level * segments + ((segment + 1) % segments);
            int above_current = (level + 1) * segments + segment;
            int above_next = (level + 1) * segments + ((segment + 1) % segments);

            faces.push_back({current, next, above_next, above_current});
        }
    }

    // Generate top and bottom faces
    std::vector<int> bottom_face, top_face;
    for (int i = 0; i < segments; ++i) {
        bottom_face.push_back(i);
        top_face.push_back((levels - 1) * segments + segments - 1 - i);
    }
    faces.push_back(bottom_face);
    faces.push_back(top_face);

    return faces;
}

std::vector<geometry::Point3D> EnhancedCalibrationEngine::generate_linear_pattern_vertices(
    double length, double width, int segments) const {

    std::vector<geometry::Point3D> vertices;

    double segment_length = length / segments;

    for (int i = 0; i <= segments; ++i) {
        double x = i * segment_length;
        vertices.push_back(geometry::Point3D{x, 0, 0});
        vertices.push_back(geometry::Point3D{x, width, 0});
    }

    return vertices;
}

std::vector<std::vector<int>> EnhancedCalibrationEngine::generate_linear_pattern_faces(int segments) const {
    std::vector<std::vector<int>> faces;

    for (int i = 0; i < segments; ++i) {
        faces.push_back({i * 2, i * 2 + 1, (i + 1) * 2 + 1, (i + 1) * 2});
    }

    return faces;
}

std::vector<geometry::Point3D> EnhancedCalibrationEngine::generate_resonance_pattern_vertices(
    double size, int frequencies) const {

    std::vector<geometry::Point3D> vertices;

    double segment_size = size / frequencies;

    for (int i = 0; i <= frequencies; ++i) {
        double x = i * segment_size;
        vertices.push_back(geometry::Point3D{x, 0, 0});
        vertices.push_back(geometry::Point3D{x, size, 0});
    }

    return vertices;
}

std::vector<std::vector<int>> EnhancedCalibrationEngine::generate_resonance_pattern_faces(int frequencies) const {
    std::vector<std::vector<int>> faces;

    for (int i = 0; i < frequencies; ++i) {
        faces.push_back({i * 2, i * 2 + 1, (i + 1) * 2 + 1, (i + 1) * 2});
    }

    return faces;
}

std::vector<geometry::Point3D> EnhancedCalibrationEngine::generate_grid_vertices(double spacing, int grid_size) const {
    std::vector<geometry::Point3D> vertices;

    for (int y = 0; y < grid_size; ++y) {
        for (int x = 0; x < grid_size; ++x) {
            vertices.push_back(geometry::Point3D{x * spacing, y * spacing, 0});
        }
    }

    return vertices;
}

std::vector<std::vector<int>> EnhancedCalibrationEngine::generate_grid_faces(int grid_size) const {
    std::vector<std::vector<int>> faces;

    for (int y = 0; y < grid_size - 1; ++y) {
        for (int x = 0; x < grid_size - 1; ++x) {
            int current = y * grid_size + x;
            int right = current + 1;
            int above = current + grid_size;
            int above_right = above + 1;

            faces.push_back({current, right, above_right, above});
        }
    }

    return faces;
}

// Measurement simulation (in real implementation, these would come from actual printing)
std::vector<CalibrationMeasurement> EnhancedCalibrationEngine::simulate_measurements(
    EnhancedCalibrationType calibration_type,
    const EnhancedCalibrationConfig& config) {

    std::vector<CalibrationMeasurement> measurements;

    std::random_device rd;
    std::mt19937 gen(rd());

    switch (calibration_type) {
        case EnhancedCalibrationType::FLOW_CALIBRATION: {
            std::uniform_real_distribution<double> flow_dist(0.85, 1.15);
            for (int i = 0; i < config.test_points; ++i) {
                double measured_value = flow_dist(gen);
                double target_value = 1.0 + (i - config.test_points / 2) * 0.05;
                measurements.push_back(analyze_single_measurement("flow_rate", measured_value, target_value, 0.05));
            }
            break;
        }
        case EnhancedCalibrationType::TEMPERATURE_CALIBRATION: {
            std::uniform_real_distribution<double> temp_dist(190.0, 210.0);
            for (int i = 0; i < config.test_points; ++i) {
                double measured_value = temp_dist(gen);
                double target_value = 200.0 + (i - config.test_points / 2) * 5.0;
                measurements.push_back(analyze_single_measurement("nozzle_temperature", measured_value, target_value, 5.0));
            }
            break;
        }
        case EnhancedCalibrationType::PRESSURE_ADVANCE: {
            std::uniform_real_distribution<double> pressure_dist(0.02, 0.08);
            for (int i = 0; i < config.test_points; ++i) {
                double measured_value = pressure_dist(gen);
                double target_value = 0.05;
                measurements.push_back(analyze_single_measurement("pressure_advance", measured_value, target_value, 0.01));
            }
            break;
        }
        default: {
            std::uniform_real_distribution<double> generic_dist(0.8, 1.2);
            for (int i = 0; i < config.test_points; ++i) {
                double measured_value = generic_dist(gen);
                double target_value = 1.0;
                measurements.push_back(analyze_single_measurement("generic_parameter", measured_value, target_value, 0.1));
            }
            break;
        }
    }

    return measurements;
}

// Optimization helper methods
double EnhancedCalibrationEngine::optimize_single_parameter(
    const std::vector<CalibrationMeasurement>& measurements,
    const EnhancedCalibrationConfig& config) {

    if (measurements.empty()) {
        return 0.0;
    }

    // Use weighted average based on quality scores
    double total_weight = 0.0;
    double weighted_sum = 0.0;

    for (const auto& measurement : measurements) {
        double weight = measurement.quality_score;
        weighted_sum += measurement.measured_value * weight;
        total_weight += weight;
    }

    return total_weight / total_weight;
}

double EnhancedCalibrationEngine::calculate_overall_parameter_quality(
    const std::map<std::string, double>& optimized_parameters,
    const std::vector<CalibrationMeasurement>& measurements) {

    if (measurements.empty()) {
        return 0.0;
    }

    double total_quality = 0.0;
    int parameter_count = 0;

    for (const auto& [param_name, optimized_value] : optimized_parameters) {
        // Find measurements for this parameter
        std::vector<CalibrationMeasurement> param_measurements;
        for (const auto& measurement : measurements) {
            if (measurement.parameter_name == param_name) {
                param_measurements.push_back(measurement);
            }
        }

        if (!param_measurements.empty()) {
            // Calculate quality for this parameter
            double param_quality = calculate_parameter_quality(optimized_value, param_measurements);
            total_quality += param_quality;
            parameter_count++;
        }
    }

    return parameter_count > 0 ? total_quality / parameter_count : 0.0;
}

double EnhancedCalibrationEngine::calculate_parameter_quality(
    double optimized_value,
    const std::vector<CalibrationMeasurement>& measurements) {

    if (measurements.empty()) {
        return 0.0;
    }

    // Calculate quality based on how close optimized value is to high-quality measurements
    double total_quality = 0.0;
    double total_weight = 0.0;

    for (const auto& measurement : measurements) {
        double distance = std::abs(optimized_value - measurement.measured_value);
        double quality_contribution = measurement.quality_score * std::exp(-distance * 10.0); // Exponential decay
        total_quality += quality_contribution;
        total_weight += measurement.quality_score;
    }

    return total_weight > 0.0 ? total_quality / total_weight : 0.0;
}

double EnhancedCalibrationEngine::calculate_confidence_score(
    const std::vector<CalibrationMeasurement>& measurements) {

    if (measurements.empty()) {
        return 0.0;
    }

    // Calculate confidence based on consistency of measurements
    std::vector<double> values;
    for (const auto& measurement : measurements) {
        values.push_back(measurement.measured_value);
    }

    double mean = calculate_average_value(measurements);
    double variance = 0.0;

    for (double value : values) {
        variance += std::pow(value - mean, 2);
    }
    variance /= values.size();

    double standard_deviation = std::sqrt(variance);
    double coefficient_of_variation = standard_deviation / mean;

    // Higher consistency = higher confidence
    return std::max(0.0, 1.0 - coefficient_of_variation * 2.0);
}

bool EnhancedCalibrationEngine::check_convergence(
    const std::map<std::string, double>& optimized_parameters,
    const std::vector<CalibrationMeasurement>& measurements) {

    // Simple convergence check based on quality score
    double quality_score = calculate_overall_parameter_quality(optimized_parameters, measurements);
    return quality_score >= 0.9;
}

double EnhancedCalibrationEngine::calculate_convergence_rate(const std::vector<double>& convergence_history) {
    if (convergence_history.size() < 2) {
        return 0.0;
    }

    // Calculate convergence rate as improvement per iteration
    double initial_value = convergence_history.front();
    double final_value = convergence_history.back();
    double total_improvement = final_value - initial_value;

    return total_improvement / convergence_history.size();
}

std::vector<std::string> EnhancedCalibrationEngine::generate_optimization_notes(
    const CalibrationOptimizationResult& result,
    const std::vector<CalibrationMeasurement>& measurements) {

    std::vector<std::string> notes;

    notes.push_back("Optimization completed with " + std::to_string(result.optimization_iterations) + " iterations");
    notes.push_back("Final quality score: " + std::to_string(result.quality_score));
    notes.push_back("Confidence score: " + std::to_string(result.confidence_score));

    if (result.has_converged) {
        notes.push_back("Optimization successfully converged");
    } else {
        notes.push_back("Optimization did not fully converge");
    }

    if (result.improvement_percentage > 20.0) {
        notes.push_back("Significant improvement achieved");
    } else if (result.improvement_percentage > 5.0) {
        notes.push_back("Moderate improvement achieved");
    } else {
        notes.push_back("Limited improvement achieved");
    }

    return notes;
}

std::vector<std::string> EnhancedCalibrationEngine::generate_parameter_recommendations(
    const CalibrationOptimizationResult& result,
    const std::vector<CalibrationMeasurement>& measurements) {

    std::vector<std::string> recommendations;

    if (result.quality_score < 0.8) {
        recommendations.push_back("Consider running additional calibration tests");
    }

    if (result.confidence_score < 0.7) {
        recommendations.push_back("Low confidence in results - verify measurements");
    }

    for (const auto& [param_name, optimized_value] : result.optimized_parameters) {
        if (!is_parameter_valid(param_name, optimized_value)) {
            recommendations.push_back("Parameter " + param_name + " may be outside optimal range");
        }
    }

    if (result.improvement_percentage < 5.0) {
        recommendations.push_back("Consider adjusting calibration parameters or test method");
    }

    return recommendations;
}

// Utility methods
double EnhancedCalibrationEngine::calculate_average_value(const std::vector<CalibrationMeasurement>& measurements) {
    if (measurements.empty()) {
        return 0.0;
    }

    double sum = 0.0;
    for (const auto& measurement : measurements) {
        sum += measurement.measured_value;
    }

    return sum / measurements.size();
}

double EnhancedCalibrationEngine::calculate_measurement_quality(const CalibrationMeasurement& measurement) const {
    if (measurement.is_within_tolerance) {
        return 1.0 - (measurement.error_percentage / measurement.tolerance) * 0.5;
    } else {
        return std::max(0.0, 1.0 - (measurement.error_percentage / measurement.tolerance));
    }
}

bool EnhancedCalibrationEngine::validate_measurement_range(const CalibrationMeasurement& measurement) const {
    // Basic range validation
    switch (measurement.parameter_name[0]) {
        case 'f': // flow_rate
            return measurement.measured_value >= 0.5 && measurement.measured_value <= 2.0;
        case 't': // temperature
            return measurement.measured_value >= 150.0 && measurement.measured_value <= 300.0;
        case 'p': // pressure_advance
            return measurement.measured_value >= 0.0 && measurement.measured_value <= 0.2;
        default:
            return true; // Unknown parameter, assume valid
    }
}

bool EnhancedCalibrationEngine::validate_parameter_constraints(const std::map<std::string, double>& parameters) const {
    for (const auto& [param_name, value] : parameters) {
        if (!is_parameter_valid(param_name, value)) {
            return false;
        }
    }
    return true;
}

bool EnhancedCalibrationEngine::is_parameter_valid(const std::string& param_name, double value) const {
    // Parameter-specific validation
    if (param_name.find("flow") != std::string::npos) {
        return value >= 0.5 && value <= 2.0;
    } else if (param_name.find("temperature") != std::string::npos) {
        return value >= 150.0 && value <= 300.0;
    } else if (param_name.find("pressure") != std::string::npos) {
        return value >= 0.0 && value <= 0.2;
    } else if (param_name.find("retraction") != std::string::npos) {
        return value >= 0.0 && value <= 10.0;
    }
    return true;
}

double EnhancedCalibrationEngine::get_target_value(const std::string& parameter_name) const {
    // Default target values for common parameters
    if (parameter_name.find("flow") != std::string::npos) {
        return 1.0;
    } else if (parameter_name.find("temperature") != std::string::npos) {
        return 200.0;
    } else if (parameter_name.find("pressure") != std::string::npos) {
        return 0.05;
    } else if (parameter_name.find("retraction") != std::string::npos) {
        return 1.0;
    }
    return 1.0;
}

double EnhancedCalibrationEngine::get_tolerance(const std::string& parameter_name) const {
    // Default tolerances for common parameters
    if (parameter_name.find("flow") != std::string::npos) {
        return 5.0; // 5%
    } else if (parameter_name.find("temperature") != std::string::npos) {
        return 5.0; // 5°C
    } else if (parameter_name.find("pressure") != std::string::npos) {
        return 0.01; // 0.01
    } else if (parameter_name.find("retraction") != std::string::npos) {
        return 0.5; // 0.5mm
    }
    return 10.0; // 10% default
}

double EnhancedCalibrationEngine::calculate_improvement_percentage(const CalibrationOptimizationResult& result) const {
    // Simple improvement calculation based on quality score
    return result.quality_score * 100.0;
}

double EnhancedCalibrationEngine::calculate_flow_quality(double optimal_flow, const std::vector<CalibrationMeasurement>& measurements) {
    double total_deviation = 0.0;
    for (const auto& measurement : measurements) {
        total_deviation += std::abs(measurement.measured_value - optimal_flow);
    }
    double average_deviation = total_deviation / measurements.size();
    return std::max(0.0, 1.0 - average_deviation * 2.0); // Linear penalty
}

double EnhancedCalibrationEngine::calculate_flow_improvement(double optimal_flow, const std::vector<CalibrationMeasurement>& measurements) {
    double original_avg = calculate_average_value(measurements);
    return std::abs(1.0 - original_avg) * 100.0; // Improvement toward perfect flow (1.0)
}

double EnhancedCalibrationEngine::calculate_temperature_improvement(double optimal_temp, const std::vector<CalibrationMeasurement>& measurements) {
    double original_avg = calculate_average_value(measurements);
    return std::abs(200.0 - original_avg) * 2.0; // Improvement toward ideal temperature (200°C)
}

double EnhancedCalibrationEngine::calculate_pressure_improvement(double optimal_pressure, const std::vector<CalibrationMeasurement>& measurements) {
    double original_avg = calculate_average_value(measurements);
    return std::abs(0.05 - original_avg) * 100.0; // Improvement toward ideal pressure advance (0.05)
}

double EnhancedCalibrationEngine::calculate_transition_quality(
    const config::MaterialProfile& from_material,
    const config::MaterialProfile& to_material,
    double purge_volume) {

    // Calculate quality based on material compatibility and purge volume
    double temp_diff = std::abs(from_material.thermal.nozzle_temperature - to_material.thermal.nozzle_temperature);
    double viscosity_diff = std::abs(from_material.flow.viscosity_factor - to_material.flow.viscosity_factor);

    // Base quality from material compatibility
    double compatibility_score = 1.0 - (temp_diff / 100.0 + viscosity_diff) * 0.3;

    // Adjust based on purge volume
    double required_purge = 50.0 * (1.0 + temp_diff / 100.0 + viscosity_diff);
    double purge_score = std::min(1.0, purge_volume / required_purge);

    return (compatibility_score + purge_score) / 2.0;
}

double EnhancedCalibrationEngine::find_quadratic_maximum(const std::vector<double>& x, const std::vector<double>& y) {
    if (x.size() < 3 || y.size() < 3) {
        return x.empty() ? 0.0 : x[0];
    }

    // Simple quadratic interpolation to find maximum
    // Find the three points with highest y values
    std::vector<size_t> indices(x.size());
    std::iota(indices.begin(), indices.end(), 0);
    std::sort(indices.begin(), indices.end(),
        [&y](size_t a, size_t b) { return y[a] > y[b]; });

    if (indices.size() >= 3) {
        size_t i1 = indices[0];
        size_t i2 = indices[1];
        size_t i3 = indices[2];

        // Quadratic interpolation: y = ax² + bx + c
        double x1 = x[i1], y1 = y[i1];
        double x2 = x[i2], y2 = y[i2];
        double x3 = x[i3], y3 = y[i3];

        // Solve for a, b, c
        double denominator = (x1 - x2) * (x1 - x3) * (x2 - x3);
        if (std::abs(denominator) > 1e-10) {
            double a = (x3 * (y2 - y1) + x2 * (y1 - y3) + x1 * (y3 - y2)) / denominator;
            double b = (x3*x3 * (y1 - y2) + x2*x2 * (y3 - y1) + x1*x1 * (y2 - y3)) / denominator;

            // Maximum at x = -b/(2a) for quadratic y = ax² + bx + c
            if (a < 0) { // Concave down (maximum exists)
                double optimal_x = -b / (2 * a);
                return optimal_x;
            }
        }
    }

    // Fallback to the point with highest y value
    return x[indices[0]];
}

double EnhancedCalibrationEngine::interpolate_quality(double x, const std::vector<double>& x_values, const std::vector<double>& y_values) {
    if (x_values.empty() || y_values.empty()) {
        return 0.0;
    }

    // Linear interpolation
    for (size_t i = 0; i < x_values.size() - 1; ++i) {
        if (x >= x_values[i] && x <= x_values[i + 1]) {
            double t = (x - x_values[i]) / (x_values[i + 1] - x_values[i]);
            return y_values[i] + t * (y_values[i + 1] - y_values[i]);
        }
    }

    // Extrapolation for out-of-range values
    if (x < x_values.front()) {
        return y_values.front();
    } else {
        return y_values.back();
    }
}

double EnhancedCalibrationEngine::calculate_overall_quality(const MultiMaterialCalibrationResult& result) const {
    if (result.calibration_results.empty()) {
        return 0.0;
    }

    double total_quality = 0.0;
    int result_count = 0;

    for (const auto& [type, cal_result] : result.calibration_results) {
        if (cal_result.is_valid) {
            total_quality += cal_result.quality_score;
            result_count++;
        }
    }

    for (const auto& [material, cal_result] : result.material_calibrations) {
        if (cal_result.is_valid) {
            total_quality += cal_result.quality_score;
            result_count++;
        }
    }

    return result_count > 0 ? total_quality / result_count : 0.0;
}

std::vector<std::string> EnhancedCalibrationEngine::generate_global_recommendations(const MultiMaterialCalibrationResult& result) const {
    std::vector<std::string> recommendations;

    if (result.overall_quality_score < 0.7) {
        recommendations.push_back("Overall calibration quality is low - consider comprehensive recalibration");
    }

    // Check individual calibration results
    for (const auto& [type, cal_result] : result.calibration_results) {
        if (!cal_result.is_valid) {
            recommendations.push_back(std::to_string(static_cast<int>(type)) + " calibration failed - retry with different parameters");
        } else if (cal_result.quality_score < 0.7) {
            recommendations.push_back(std::to_string(static_cast<int>(type)) + " calibration quality is poor - consider additional testing");
        }
    }

    // Check material-specific results
    for (const auto& [material, cal_result] : result.material_calibrations) {
        if (cal_result.quality_score < 0.6) {
            recommendations.push_back(material + " calibration needs attention");
        }
    }

    if (result.overall_quality_score > 0.9) {
        recommendations.push_back("Excellent calibration results - ready for production");
    }

    return recommendations;
}

double EnhancedCalibrationEngine::calculate_time_savings(const MultiMaterialCalibrationResult& result) const {
    // Estimate time savings from optimized parameters
    double total_savings = 0.0;

    for (const auto& [type, cal_result] : result.calibration_results) {
        if (cal_result.is_valid && cal_result.quality_score > 0.8) {
            // Each good calibration saves approximately 5% of print time
            total_savings += 5.0;
        }
    }

    return std::min(30.0, total_savings); // Cap at 30% savings
}

double EnhancedCalibrationEngine::calculate_material_savings(const MultiMaterialCalibrationResult& result) const {
    // Estimate material savings from optimized parameters
    double total_savings = 0.0;

    for (const auto& [type, cal_result] : result.calibration_results) {
        if (cal_result.is_valid && cal_result.quality_score > 0.8) {
            // Each good calibration saves approximately 3% of material
            total_savings += 3.0;
        }
    }

    return std::min(20.0, total_savings); // Cap at 20% savings
}

double EnhancedCalibrationEngine::calculate_quality_improvement(const MultiMaterialCalibrationResult& result) const {
    // Estimate quality improvement from calibrated parameters
    return result.overall_quality_score * 50.0; // Scale to percentage
}

std::string EnhancedCalibrationEngine::generate_session_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    return "cal_session_" + std::to_string(timestamp);
}

std::string EnhancedCalibrationEngine::generate_optimization_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    return "opt_" + std::to_string(timestamp);
}

std::string EnhancedCalibrationEngine::generate_measurement_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count();
    return "meas_" + std::to_string(timestamp);
}

// Configuration management
void EnhancedCalibrationEngine::set_default_config(const EnhancedCalibrationConfig& config) {
    default_config_ = config;
}

EnhancedCalibrationConfig EnhancedCalibrationEngine::get_default_config() const {
    return default_config_;
}

void EnhancedCalibrationEngine::set_precision_level(CalibrationPrecision precision) {
    current_precision_ = precision;

    // Update default config based on precision
    switch (precision) {
        case CalibrationPrecision::BASIC:
            default_config_.maximum_iterations = 5;
            default_config_.minimum_quality_score = 0.6;
            break;
        case CalibrationPrecision::STANDARD:
            default_config_.maximum_iterations = 10;
            default_config_.minimum_quality_score = 0.8;
            break;
        case CalibrationPrecision::HIGH_PRECISION:
            default_config_.maximum_iterations = 20;
            default_config_.minimum_quality_score = 0.9;
            break;
        case CalibrationPrecision::ULTRA_PRECISION:
        case CalibrationPrecision::LABORATORY_GRADE:
            default_config_.maximum_iterations = 50;
            default_config_.minimum_quality_score = 0.95;
            break;
    }
}

CalibrationPrecision EnhancedCalibrationEngine::get_precision_level() const {
    return current_precision_;
}

void EnhancedCalibrationEngine::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void EnhancedCalibrationEngine::set_measurement_callback(std::function<void(const CalibrationMeasurement&)> callback) {
    measurement_callback_ = callback;
}

void EnhancedCalibrationEngine::set_optimization_callback(std::function<void(const CalibrationOptimizationResult&)> callback) {
    optimization_callback_ = callback;
}

// Progress and notification methods
void EnhancedCalibrationEngine::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void EnhancedCalibrationEngine::notify_measurement(const CalibrationMeasurement& measurement) {
    if (measurement_callback_) {
        measurement_callback_(measurement);
    }
}

void EnhancedCalibrationEngine::notify_optimization(const CalibrationOptimizationResult& result) {
    if (optimization_callback_) {
        optimization_callback_(result);
    }
}

void EnhancedCalibrationEngine::add_to_history(const MultiMaterialCalibrationResult& result) {
    calibration_history_.push_back(result);

    // Also add to type-specific history
    for (const auto& [type, cal_result] : result.calibration_results) {
        type_specific_history_[type].push_back(cal_result);
    }

    // Limit history size
    const size_t max_history = 100;
    if (calibration_history_.size() > max_history) {
        calibration_history_.erase(calibration_history_.begin());
    }

    for (auto& [type, history] : type_specific_history_) {
        if (history.size() > max_history) {
            history.erase(history.begin());
        }
    }
}

std::map<std::string, double> EnhancedCalibrationEngine::get_default_parameters(EnhancedCalibrationType calibration_type) const {
    std::map<std::string, double> parameters;

    switch (calibration_type) {
        case EnhancedCalibrationType::FLOW_CALIBRATION:
            parameters["flow_rate"] = 1.0;
            break;
        case EnhancedCalibrationType::TEMPERATURE_CALIBRATION:
            parameters["nozzle_temperature"] = 200.0;
            parameters["bed_temperature"] = 60.0;
            break;
        case EnhancedCalibrationType::PRESSURE_ADVANCE:
            parameters["pressure_advance"] = 0.05;
            break;
        case EnhancedCalibrationType::RETRACTION_CALIBRATION:
            parameters["retraction_length"] = 1.0;
            parameters["retraction_speed"] = 25.0;
            break;
        default:
            parameters["generic_parameter"] = 1.0;
            break;
    }

    return parameters;
}

// Real-time monitoring methods
void EnhancedCalibrationEngine::start_real_time_monitoring(
    const EnhancedCalibrationConfig& config,
    std::function<void(const CalibrationMeasurement&)> measurement_callback) {

    is_monitoring_ = true;
    monitoring_config_ = config;
    real_time_measurements_.clear();

    if (measurement_callback) {
        measurement_callback_ = measurement_callback;
    }
}

void EnhancedCalibrationEngine::stop_real_time_monitoring() {
    is_monitoring_ = false;
    real_time_measurements_.clear();
}

void EnhancedCalibrationEngine::update_monitoring_data(const std::map<std::string, double>& sensor_data) {
    if (!is_monitoring_) {
        return;
    }

    for (const auto& [parameter_name, value] : sensor_data) {
        CalibrationMeasurement measurement;
        measurement.measurement_id = generate_measurement_id();
        measurement.parameter_name = parameter_name;
        measurement.measured_value = value;
        measurement.target_value = get_target_value(parameter_name);
        measurement.tolerance = get_tolerance(parameter_name);
        measurement.error_percentage = std::abs(value - measurement.target_value) / measurement.target_value * 100.0;
        measurement.is_within_tolerance = measurement.error_percentage <= measurement.tolerance;
        measurement.quality_score = calculate_measurement_quality(measurement);
        measurement.is_valid = validate_measurement_range(measurement);
        measurement.timestamp = std::chrono::system_clock::now();

        real_time_measurements_.push_back(measurement);

        if (measurement_callback_) {
            measurement_callback_(measurement);
        }
    }

    // Limit real-time measurements history
    const size_t max_measurements = 1000;
    if (real_time_measurements_.size() > max_measurements) {
        real_time_measurements_.erase(real_time_measurements_.begin());
    }
}

} // namespace calibration
} // namespace turbo_snail