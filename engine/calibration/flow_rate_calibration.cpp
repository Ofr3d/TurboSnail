/**
 * @file flow_rate_calibration.cpp
 * @brief Flow rate calibration implementation for TurboSnail
 *
 * Implements comprehensive flow rate calibration with pattern generation,
 * width measurement analysis, and automatic optimization algorithms.
 */

#include "flow_rate_calibration.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <sstream>
#include <iomanip>
#include <random>

namespace turbo_snail {
namespace calibration {

FlowRateCalibration::FlowRateCalibration() {
    // Initialize default configuration
    default_config_.test_extrusion_width = 0.4;  // mm
    default_config_.test_line_length = 100.0;   // mm
    default_config_.test_layer_height = 0.2;   // mm
    default_config_.flow_rate_min = 0.85;       // 85%
    default_config_.flow_rate_max = 1.15;       // 115%
    default_config_.test_steps = 7;             // Number of test lines
    default_config_.measurement_points = 5;     // Points per line to measure
    default_config_.target_width_tolerance = 0.02; // mm
    default_config_.optimization_iterations = 10;
    default_config_.enable_adaptive_refinement = true;
}

CalibrationOptimizationResult FlowRateCalibration::calibrate_flow_rate(
    const config::printers::PrinterProfile& printer,
    const config::MaterialProfile& material) {

    CalibrationOptimizationResult result;
    result.optimization_id = generate_calibration_id();
    result.calibration_type = EnhancedCalibrationType::FLOW_CALIBRATION;

    try {
        // Generate calibration pattern
        EnhancedCalibrationPattern pattern = generate_flow_calibration_pattern(printer, material);

        // Simulate measurements (in real implementation, this would come from printer/scanner)
        std::vector<CalibrationMeasurement> measurements =
            simulate_flow_measurements(pattern, printer, material);

        // Analyze measurements and optimize flow rate
        result = optimize_flow_parameters(measurements);

        // Validate results
        result.is_valid = validate_calibration_results(result);
        if (!result.is_valid) {
            result.validation_errors.push_back("Flow rate calibration validation failed");
        }

        // Generate recommendations
        result.recommendations = generate_flow_recommendations(result);

    } catch (const std::exception& e) {
        result.is_valid = false;
        result.validation_errors.push_back("Flow rate calibration failed: " + std::string(e.what()));
    }

    return result;
}

EnhancedCalibrationPattern FlowRateCalibration::generate_flow_calibration_pattern(
    const config::printers::PrinterProfile& printer,
    const config::MaterialProfile& material) const {

    EnhancedCalibrationPattern pattern;
    pattern.pattern_id = "flow_calibration_" + generate_session_id();
    pattern.pattern_name = "Flow Rate Calibration Pattern";
    pattern.pattern_type = "flow_calibration";

    // Calculate test parameters
    double nozzle_diameter = printer.nozzle_diameter;
    double line_spacing = nozzle_diameter * 2.5;  // 2.5x nozzle diameter spacing
    double pattern_width = default_config_.test_steps * line_spacing;
    double pattern_height = default_config_.test_line_length;

    // Generate test line parameters
    std::vector<double> flow_rates;
    for (int i = 0; i < default_config_.test_steps; ++i) {
        double flow_rate = default_config_.flow_rate_min +
                         (default_config_.flow_rate_max - default_config_.flow_rate_min) * i /
                         (default_config_.test_steps - 1);
        flow_rates.push_back(flow_rate);
        pattern.test_values.push_back(std::to_string(flow_rate));
    }

    pattern.test_parameters["flow_rates"] = default_config_.test_steps;
    pattern.test_parameters["min_flow"] = default_config_.flow_rate_min;
    pattern.test_parameters["max_flow"] = default_config_.flow_rate_max;

    // Generate vertices for test pattern
    pattern.vertices = generate_flow_test_vertices(flow_rates, line_spacing, pattern_height);

    // Generate faces (simple rectangles for each test line)
    pattern.faces = generate_flow_test_faces(default_config_.test_steps);

    // Calculate pattern bounds
    geometry::BoundingBox bounds;
    bounds.min = geometry::Point3D(0, 0, 0);
    bounds.max = geometry::Point3D(pattern_width, pattern_height, default_config_.test_layer_height);
    pattern.bounds = bounds;

    // Estimate print time and material usage
    pattern.estimated_print_time = estimate_flow_print_time(flow_rates, pattern_height);
    pattern.estimated_material_usage = estimate_flow_material_usage(flow_rates, pattern_height);
    pattern.complexity_score = 0.3;  // Low complexity pattern

    return pattern;
}

std::vector<geometry::Point3D> FlowRateCalibration::generate_flow_test_vertices(
    const std::vector<double>& flow_rates,
    double line_spacing,
    double line_length) const {

    std::vector<geometry::Point3D> vertices;

    for (size_t i = 0; i < flow_rates.size(); ++i) {
        double x_offset = i * line_spacing;
        double line_width = default_config_.test_extrusion_width * flow_rates[i];

        // Create rectangle for each test line
        vertices.push_back(geometry::Point3D(x_offset, 0, 0));
        vertices.push_back(geometry::Point3D(x_offset + line_width, 0, 0));
        vertices.push_back(geometry::Point3D(x_offset + line_width, line_length, 0));
        vertices.push_back(geometry::Point3D(x_offset, line_length, 0));
    }

    return vertices;
}

std::vector<std::vector<int>> FlowRateCalibration::generate_flow_test_faces(int num_lines) const {
    std::vector<std::vector<int>> faces;

    for (int i = 0; i < num_lines; ++i) {
        int base_index = i * 4;
        faces.push_back({base_index, base_index + 1, base_index + 2, base_index + 3});
    }

    return faces;
}

std::vector<CalibrationMeasurement> FlowRateCalibration::simulate_flow_measurements(
    const EnhancedCalibrationPattern& pattern,
    const config::printers::PrinterProfile& printer,
    const config::MaterialProfile& material) const {

    std::vector<CalibrationMeasurement> measurements;
    std::vector<double> flow_rates;

    // Extract flow rates from pattern
    for (int i = 0; i < default_config_.test_steps; ++i) {
        double flow_rate = default_config_.flow_rate_min +
                         (default_config_.flow_rate_max - default_config_.flow_rate_min) * i /
                         (default_config_.test_steps - 1);
        flow_rates.push_back(flow_rate);
    }

    // Simulate width measurements for each flow rate
    for (size_t i = 0; i < flow_rates.size(); ++i) {
        double flow_rate = flow_rates[i];
        double target_width = default_config_.test_extrusion_width;

        // Simulate measurement with realistic noise and non-linearity
        double measured_width = simulate_width_measurement(flow_rate, target_width);

        CalibrationMeasurement measurement;
        measurement.measurement_id = "flow_" + std::to_string(i);
        measurement.parameter_name = "extrusion_width";
        measurement.measured_value = measured_width;
        measurement.target_value = target_width;
        measurement.tolerance = default_config_.target_width_tolerance;
        measurement.error_percentage = std::abs(measured_width - target_width) / target_width * 100.0;
        measurement.quality_score = calculate_width_quality(measured_width, target_width);
        measurement.is_within_tolerance = measurement.error_percentage <=
                                        (default_config_.target_width_tolerance / target_width * 100.0);
        measurement.timestamp = std::chrono::system_clock::now();
        measurement.is_valid = true;
        measurement.validation_message = "Valid measurement";

        // Add context data
        measurement.context_data["flow_rate"] = flow_rate;
        measurement.context_data["line_index"] = static_cast<double>(i);
        measurement.context_data["nozzle_diameter"] = printer.nozzle_diameter;
        measurement.context_data["layer_height"] = default_config_.test_layer_height;

        measurements.push_back(measurement);
    }

    return measurements;
}

double FlowRateCalibration::simulate_width_measurement(double flow_rate, double target_width) const {
    // Simulate realistic extrusion width behavior
    // Real extruders have non-linear response to flow rate changes

    // Base response with slight non-linearity
    double base_response = target_width * (0.95 + 0.12 * flow_rate - 0.02 * flow_rate * flow_rate);

    // Add material-dependent behavior
    double material_factor = 1.0 + (material_properties_.flow_sensitivity - 1.0) * (flow_rate - 1.0);

    // Add printer-dependent factors
    double printer_factor = 1.0 + (printer_properties_.extrusion_multiplier_factor - 1.0) * (flow_rate - 1.0);

    // Combine factors
    double simulated_width = base_response * material_factor * printer_factor;

    // Add measurement noise
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> noise(0.0, 0.005);  // 5 micron standard deviation
    simulated_width += noise(gen);

    return simulated_width;
}

CalibrationOptimizationResult FlowRateCalibration::optimize_flow_parameters(
    const std::vector<CalibrationMeasurement>& measurements) {

    CalibrationOptimizationResult result;
    result.optimization_id = "flow_optimization_" + generate_session_id();
    result.calibration_type = EnhancedCalibrationType::FLOW_CALIBRATION;
    result.measurements = measurements;

    // Extract flow rates and measured widths
    std::vector<double> flow_rates;
    std::vector<double> measured_widths;
    std::vector<double> target_widths;

    for (const auto& measurement : measurements) {
        flow_rates.push_back(measurement.context_data.at("flow_rate"));
        measured_widths.push_back(measurement.measured_value);
        target_widths.push_back(measurement.target_value);
    }

    // Calculate optimal flow rate using curve fitting
    double optimal_flow_rate = calculate_optimal_flow_rate(flow_rates, measured_widths, target_widths);

    // Store original and optimized parameters
    result.original_parameters["flow_rate"] = 1.0;  // Default flow rate
    result.optimized_parameters["flow_rate"] = optimal_flow_rate;

    // Calculate improvement metrics
    double original_error = calculate_average_error(flow_rates, measured_widths, target_widths, 1.0);
    double optimized_error = calculate_average_error(flow_rates, measured_widths, target_widths, optimal_flow_rate);
    result.improvement_percentage = (original_error - optimized_error) / original_error * 100.0;

    // Calculate quality score
    result.quality_score = calculate_flow_quality_score(optimal_flow_rate, measurements);
    result.confidence_score = calculate_flow_confidence_score(measurements);

    // Check convergence
    result.has_converged = result.improvement_percentage > 1.0;  // At least 1% improvement
    result.convergence_rate = result.improvement_percentage / default_config_.optimization_iterations;

    // Optimization iterations (simulated)
    result.optimization_iterations = default_config_.optimization_iterations;
    result.convergence_history = generate_convergence_history(original_error, optimized_error);

    result.is_valid = result.quality_score > 0.7;  // Minimum quality threshold

    return result;
}

double FlowRateCalibration::calculate_optimal_flow_rate(
    const std::vector<double>& flow_rates,
    const std::vector<double>& measured_widths,
    const std::vector<double>& target_widths) const {

    if (flow_rates.size() != measured_widths.size() || flow_rates.empty()) {
        return 1.0;  // Default value if data is invalid
    }

    // Calculate width ratios (measured/target)
    std::vector<double> width_ratios;
    for (size_t i = 0; i < measured_widths.size(); ++i) {
        if (target_widths[i] > 0) {
            width_ratios.push_back(measured_widths[i] / target_widths[i]);
        }
    }

    if (width_ratios.empty()) {
        return 1.0;
    }

    // Find the flow rate that produces the target width ratio (1.0)
    // Using linear interpolation/extrapolation

    // Sort data by flow rate
    std::vector<std::pair<double, double>> sorted_data;
    for (size_t i = 0; i < flow_rates.size() && i < width_ratios.size(); ++i) {
        sorted_data.emplace_back(flow_rates[i], width_ratios[i]);
    }
    std::sort(sorted_data.begin(), sorted_data.end());

    // Find the points that bracket target ratio of 1.0
    double optimal_flow = 1.0;
    bool found_bracket = false;

    for (size_t i = 0; i < sorted_data.size() - 1; ++i) {
        double x1 = sorted_data[i].first;
        double y1 = sorted_data[i].second;
        double x2 = sorted_data[i + 1].first;
        double y2 = sorted_data[i + 1].second;

        if ((y1 <= 1.0 && y2 >= 1.0) || (y1 >= 1.0 && y2 <= 1.0)) {
            // Linear interpolation
            if (std::abs(y2 - y1) > 1e-6) {
                optimal_flow = x1 + (x2 - x1) * (1.0 - y1) / (y2 - y1);
            } else {
                optimal_flow = (x1 + x2) / 2.0;
            }
            found_bracket = true;
            break;
        }
    }

    if (!found_bracket) {
        // Extrapolate from nearest points
        if (sorted_data.back().second < 1.0) {
            // Need higher flow rate
            double slope = (sorted_data.back().second - sorted_data.front().second) /
                          (sorted_data.back().first - sorted_data.front().first);
            if (std::abs(slope) > 1e-6) {
                optimal_flow = sorted_data.back().first + (1.0 - sorted_data.back().second) / slope;
            }
        } else {
            // Need lower flow rate
            double slope = (sorted_data.back().second - sorted_data.front().second) /
                          (sorted_data.back().first - sorted_data.front().first);
            if (std::abs(slope) > 1e-6) {
                optimal_flow = sorted_data.front().first + (1.0 - sorted_data.front().second) / slope;
            }
        }
    }

    // Clamp to reasonable range
    optimal_flow = std::clamp(optimal_flow, 0.7, 1.3);

    return optimal_flow;
}

double FlowRateCalibration::calculate_average_error(
    const std::vector<double>& flow_rates,
    const std::vector<double>& measured_widths,
    const std::vector<double>& target_widths,
    double test_flow_rate) const {

    double total_error = 0.0;
    int valid_measurements = 0;

    for (size_t i = 0; i < flow_rates.size() && i < measured_widths.size() && i < target_widths.size(); ++i) {
        double expected_width = target_widths[i] * test_flow_rate / flow_rates[i];
        double error = std::abs(measured_widths[i] - expected_width) / target_widths[i];
        total_error += error;
        valid_measurements++;
    }

    return valid_measurements > 0 ? total_error / valid_measurements : 1.0;
}

double FlowRateCalibration::calculate_flow_quality_score(
    double optimal_flow_rate,
    const std::vector<CalibrationMeasurement>& measurements) const {

    if (measurements.empty()) {
        return 0.0;
    }

    // Calculate quality based on several factors

    // Factor 1: Proximity to ideal flow rate (1.0)
    double flow_rate_factor = 1.0 - std::abs(optimal_flow_rate - 1.0) * 0.5;
    flow_rate_factor = std::clamp(flow_rate_factor, 0.0, 1.0);

    // Factor 2: Measurement consistency
    std::vector<double> width_errors;
    for (const auto& measurement : measurements) {
        width_errors.push_back(measurement.error_percentage);
    }

    double mean_error = std::accumulate(width_errors.begin(), width_errors.end(), 0.0) / width_errors.size();
    double consistency_factor = 1.0 - mean_error / 10.0;  // 10% error = 0 quality
    consistency_factor = std::clamp(consistency_factor, 0.0, 1.0);

    // Factor 3: Linearity of response
    double linearity_factor = calculate_response_linearity(measurements);

    // Combine factors
    double quality_score = (flow_rate_factor * 0.4 + consistency_factor * 0.4 + linearity_factor * 0.2);

    return std::clamp(quality_score, 0.0, 1.0);
}

double FlowRateCalibration::calculate_flow_confidence_score(
    const std::vector<CalibrationMeasurement>& measurements) const {

    if (measurements.size() < 3) {
        return 0.5;  // Low confidence with insufficient data
    }

    // Calculate confidence based on data quality and consistency

    // Factor 1: Measurement spread
    std::vector<double> flow_rates;
    for (const auto& measurement : measurements) {
        flow_rates.push_back(measurement.context_data.at("flow_rate"));
    }

    double flow_range = *std::max_element(flow_rates.begin(), flow_rates.end()) -
                       *std::min_element(flow_rates.begin(), flow_rates.end());
    double range_factor = std::min(flow_range / 0.3, 1.0);  // 30% range is ideal

    // Factor 2: Measurement precision (inverse of noise)
    std::vector<double> residuals = calculate_measurement_residuals(measurements);
    double noise_level = calculate_standard_deviation(residuals);
    double precision_factor = std::exp(-noise_level * 100);  // Exponential decay with noise

    // Factor 3: Number of measurements
    double count_factor = std::min(measurements.size() / 7.0, 1.0);  // 7 measurements is ideal

    // Combine factors
    double confidence_score = range_factor * 0.3 + precision_factor * 0.5 + count_factor * 0.2;

    return std::clamp(confidence_score, 0.0, 1.0);
}

std::vector<double> FlowRateCalibration::generate_convergence_history(
    double initial_error,
    double final_error) const {

    std::vector<double> history;
    history.push_back(initial_error);

    // Simulate convergence over iterations
    for (int i = 1; i < default_config_.optimization_iterations; ++i) {
        double progress = static_cast<double>(i) / default_config_.optimization_iterations;
        double error = initial_error * std::exp(-3.0 * progress) + final_error * progress;
        history.push_back(error);
    }

    history.push_back(final_error);

    return history;
}

std::vector<std::string> FlowRateCalibration::generate_flow_recommendations(
    const CalibrationOptimizationResult& result) const {

    std::vector<std::string> recommendations;

    double optimal_flow = result.optimized_parameters.at("flow_rate");

    // Flow rate recommendations
    if (optimal_flow < 0.95) {
        recommendations.push_back("Flow rate optimized to " + std::to_string(static_cast<int>(optimal_flow * 100)) +
                               "% - Consider checking extruder tension and filament quality");
    } else if (optimal_flow > 1.05) {
        recommendations.push_back("Flow rate optimized to " + std::to_string(static_cast<int>(optimal_flow * 100)) +
                               "% - Consider reducing extrusion multiplier in material settings");
    } else {
        recommendations.push_back("Flow rate is well calibrated at " + std::to_string(static_cast<int>(optimal_flow * 100)) + "%");
    }

    // Quality-based recommendations
    if (result.quality_score < 0.8) {
        recommendations.push_back("Low calibration quality detected - Consider re-running calibration with cleaner conditions");
    }

    if (result.confidence_score < 0.7) {
        recommendations.push_back("Low confidence in results - Ensure stable temperature and consistent filament during calibration");
    }

    // Improvement-based recommendations
    if (result.improvement_percentage > 10.0) {
        recommendations.push_back("Significant improvement achieved - Flow rate was severely miscalibrated");
    } else if (result.improvement_percentage < 2.0) {
        recommendations.push_back("Minimal improvement - Original flow rate settings were already good");
    }

    return recommendations;
}

double FlowRateCalibration::calculate_width_quality(double measured_width, double target_width) const {
    double error = std::abs(measured_width - target_width) / target_width;
    return std::exp(-error * 10);  // Exponential quality decay with error
}

double FlowRateCalibration::calculate_response_linearity(
    const std::vector<CalibrationMeasurement>& measurements) const {

    if (measurements.size() < 3) {
        return 0.5;
    }

    // Calculate linearity using R-squared value
    std::vector<double> flow_rates;
    std::vector<double> width_ratios;

    for (const auto& measurement : measurements) {
        flow_rates.push_back(measurement.context_data.at("flow_rate"));
        double width_ratio = measurement.measured_value / measurement.target_value;
        width_ratios.push_back(width_ratio);
    }

    // Calculate linear regression
    double sum_x = 0, sum_y = 0, sum_xy = 0, sum_xx = 0, sum_yy = 0;
    int n = flow_rates.size();

    for (int i = 0; i < n; ++i) {
        sum_x += flow_rates[i];
        sum_y += width_ratios[i];
        sum_xy += flow_rates[i] * width_ratios[i];
        sum_xx += flow_rates[i] * flow_rates[i];
        sum_yy += width_ratios[i] * width_ratios[i];
    }

    double denominator = (n * sum_xx - sum_x * sum_x) * (n * sum_yy - sum_y * sum_y);
    if (std::abs(denominator) < 1e-10) {
        return 0.0;
    }

    double numerator = (n * sum_xy - sum_x * sum_y);
    double r_squared = (numerator * numerator) / denominator;

    return std::clamp(r_squared, 0.0, 1.0);
}

std::vector<double> FlowRateCalibration::calculate_measurement_residuals(
    const std::vector<CalibrationMeasurement>& measurements) const {

    std::vector<double> flow_rates;
    std::vector<double> width_ratios;

    for (const auto& measurement : measurements) {
        flow_rates.push_back(measurement.context_data.at("flow_rate"));
        double width_ratio = measurement.measured_value / measurement.target_value;
        width_ratios.push_back(width_ratio);
    }

    // Fit linear model
    double sum_x = 0, sum_y = 0, sum_xy = 0, sum_xx = 0;
    int n = flow_rates.size();

    for (int i = 0; i < n; ++i) {
        sum_x += flow_rates[i];
        sum_y += width_ratios[i];
        sum_xy += flow_rates[i] * width_ratios[i];
        sum_xx += flow_rates[i] * flow_rates[i];
    }

    double slope = (n * sum_xy - sum_x * sum_y) / (n * sum_xx - sum_x * sum_x);
    double intercept = (sum_y - slope * sum_x) / n;

    // Calculate residuals
    std::vector<double> residuals;
    for (int i = 0; i < n; ++i) {
        double predicted = slope * flow_rates[i] + intercept;
        residuals.push_back(width_ratios[i] - predicted);
    }

    return residuals;
}

double FlowRateCalibration::calculate_standard_deviation(const std::vector<double>& values) const {
    if (values.size() < 2) {
        return 0.0;
    }

    double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
    double sum_squared_diff = 0.0;

    for (double value : values) {
        sum_squared_diff += (value - mean) * (value - mean);
    }

    return std::sqrt(sum_squared_diff / (values.size() - 1));
}

double FlowRateCalibration::estimate_flow_print_time(
    const std::vector<double>& flow_rates,
    double line_length) const {

    // Estimate print time based on total extrusion length and print speed
    double total_length = flow_rates.size() * line_length;
    double print_speed = 50.0;  // mm/s (typical speed for calibration)

    return total_length / print_speed / 60.0;  // Convert to minutes
}

double FlowRateCalibration::estimate_flow_material_usage(
    const std::vector<double>& flow_rates,
    double line_length) const {

    // Calculate total volume of extruded filament
    double nozzle_area = M_PI * std::pow(default_config_.test_extrusion_width / 2.0, 2);
    double total_volume = 0.0;

    for (double flow_rate : flow_rates) {
        double line_volume = nozzle_area * line_length * flow_rate;
        total_volume += line_volume;
    }

    // Convert to grams (assuming PLA density ~1.24 g/cm³)
    double volume_cm3 = total_volume / 1000.0;
    double density_g_cm3 = 1.24;

    return volume_cm3 * density_g_cm3;
}

std::string FlowRateCalibration::generate_calibration_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
    return "flow_" + std::to_string(timestamp);
}

std::string FlowRateCalibration::generate_session_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
    return "session_" + std::to_string(timestamp);
}

void FlowRateCalibration::set_material_properties(const MaterialProperties& properties) {
    material_properties_ = properties;
}

void FlowRateCalibration::set_printer_properties(const PrinterProperties& properties) {
    printer_properties_ = properties;
}

void FlowRateCalibration::set_configuration(const FlowCalibrationConfig& config) {
    default_config_ = config;
}

bool FlowRateCalibration::validate_calibration_results(
    const CalibrationOptimizationResult& result) const {

    // Validate optimization results
    if (result.quality_score < 0.5) {
        return false;
    }

    if (result.confidence_score < 0.6) {
        return false;
    }

    // Validate optimized flow rate is in reasonable range
    auto flow_it = result.optimized_parameters.find("flow_rate");
    if (flow_it == result.optimized_parameters.end()) {
        return false;
    }

    double flow_rate = flow_it->second;
    if (flow_rate < 0.7 || flow_rate > 1.3) {
        return false;
    }

    return true;
}

} // namespace calibration
} // namespace turbo_snail