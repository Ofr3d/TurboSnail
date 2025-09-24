/**
 * @file temperature_calibration.cpp
 * @brief Temperature calibration implementation for TurboSnail
 *
 * Implements comprehensive temperature calibration with tower generation,
 * visual quality analysis, and automatic optimization algorithms.
 */

#include "temperature_calibration.hpp"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <sstream>
#include <iomanip>
#include <random>

namespace turbo_snail {
namespace calibration {

TemperatureCalibration::TemperatureCalibration() {
    // Initialize default configuration
    default_config_.test_model_height = 20.0;      // mm
    default_config_.test_model_width = 20.0;       // mm
    default_config_.layer_height = 0.2;            // mm
    default_config_.temp_min = 180.0;              // °C
    default_config_.temp_max = 240.0;              // °C
    default_config_.temp_steps = 7;                // Number of temperature sections
    default_config_.layers_per_section = 50;      // Layers per temperature section
    default_config_.quality_assessment_points = 10; // Points for quality assessment
    default_config_.enable_visual_analysis = true;
    default_config_.optimization_iterations = 8;
}

CalibrationOptimizationResult TemperatureCalibration::calibrate_temperature(
    const config::printers::PrinterProfile& printer,
    const config::MaterialProfile& material) {

    CalibrationOptimizationResult result;
    result.optimization_id = generate_calibration_id();
    result.calibration_type = EnhancedCalibrationType::TEMPERATURE_CALIBRATION;

    try {
        // Generate temperature tower pattern
        EnhancedCalibrationPattern pattern = generate_temperature_tower_pattern(printer, material);

        // Simulate quality measurements (in real implementation, this would come from camera/analysis)
        std::vector<CalibrationMeasurement> measurements =
            simulate_temperature_quality_measurements(pattern, printer, material);

        // Analyze measurements and optimize temperature
        result = optimize_temperature_parameters(measurements);

        // Validate results
        result.is_valid = validate_temperature_calibration(result, material);
        if (!result.is_valid) {
            result.validation_errors.push_back("Temperature calibration validation failed");
        }

        // Generate recommendations
        result.recommendations = generate_temperature_recommendations(result, material);

    } catch (const std::exception& e) {
        result.is_valid = false;
        result.validation_errors.push_back("Temperature calibration failed: " + std::string(e.what()));
    }

    return result;
}

EnhancedCalibrationPattern TemperatureCalibration::generate_temperature_tower_pattern(
    const config::printers::PrinterProfile& printer,
    const config::MaterialProfile& material) const {

    EnhancedCalibrationPattern pattern;
    pattern.pattern_id = "temp_calibration_" + generate_session_id();
    pattern.pattern_name = "Temperature Calibration Tower";
    pattern.pattern_type = "temperature_tower";

    // Calculate temperature steps
    std::vector<double> temperatures;
    for (int i = 0; i < default_config_.temp_steps; ++i) {
        double temp = default_config_.temp_min +
                     (default_config_.temp_max - default_config_.temp_min) * i /
                     (default_config_.temp_steps - 1);
        temperatures.push_back(temp);
        pattern.test_values.push_back(std::to_string(static_cast<int>(temp)));
    }

    pattern.test_parameters["temperatures"] = default_config_.temp_steps;
    pattern.test_parameters["min_temp"] = default_config_.temp_min;
    pattern.test_parameters["max_temp"] = default_config_.temp_max;

    // Generate vertices for temperature tower
    pattern.vertices = generate_temperature_tower_vertices(temperatures);

    // Generate faces
    pattern.faces = generate_temperature_tower_faces();

    // Calculate pattern bounds
    double total_height = default_config_.temp_steps * default_config_.layers_per_section * default_config_.layer_height;
    geometry::BoundingBox bounds;
    bounds.min = geometry::Point3D(0, 0, 0);
    bounds.max = geometry::Point3D(default_config_.test_model_width, default_config_.test_model_width, total_height);
    pattern.bounds = bounds;

    // Estimate print time and material usage
    pattern.estimated_print_time = estimate_temperature_print_time(temperatures);
    pattern.estimated_material_usage = estimate_temperature_material_usage(temperatures);
    pattern.complexity_score = 0.5;  // Medium complexity pattern

    return pattern;
}

std::vector<geometry::Point3D> TemperatureCalibration::generate_temperature_tower_vertices(
    const std::vector<double>& temperatures) const {

    std::vector<geometry::Point3D> vertices;

    double base_size = default_config_.test_model_width;
    double total_height = default_config_.temp_steps * default_config_.layers_per_section * default_config_.layer_height;

    // Create vertices for each temperature section
    for (size_t section = 0; section < temperatures.size(); ++section) {
        double z_start = section * default_config_.layers_per_section * default_config_.layer_height;
        double z_end = (section + 1) * default_config_.layers_per_section * default_config_.layer_height;

        // Bottom face of section
        vertices.push_back(geometry::Point3D(0, 0, z_start));
        vertices.push_back(geometry::Point3D(base_size, 0, z_start));
        vertices.push_back(geometry::Point3D(base_size, base_size, z_start));
        vertices.push_back(geometry::Point3D(0, base_size, z_start));

        // Top face of section
        vertices.push_back(geometry::Point3D(0, 0, z_end));
        vertices.push_back(geometry::Point3D(base_size, 0, z_end));
        vertices.push_back(geometry::Point3D(base_size, base_size, z_end));
        vertices.push_back(geometry::Point3D(0, base_size, z_end));
    }

    return vertices;
}

std::vector<std::vector<int>> TemperatureCalibration::generate_temperature_tower_faces() const {
    std::vector<std::vector<int>> faces;
    int vertices_per_section = 8;

    for (int section = 0; section < default_config_.temp_steps; ++section) {
        int base_vertex = section * vertices_per_section;

        // Bottom face
        faces.push_back({base_vertex, base_vertex + 1, base_vertex + 2, base_vertex + 3});

        // Top face
        faces.push_back({base_vertex + 4, base_vertex + 5, base_vertex + 6, base_vertex + 7});

        // Side faces
        faces.push_back({base_vertex, base_vertex + 1, base_vertex + 5, base_vertex + 4});
        faces.push_back({base_vertex + 1, base_vertex + 2, base_vertex + 6, base_vertex + 5});
        faces.push_back({base_vertex + 2, base_vertex + 3, base_vertex + 7, base_vertex + 6});
        faces.push_back({base_vertex + 3, base_vertex, base_vertex + 4, base_vertex + 7});
    }

    return faces;
}

std::vector<CalibrationMeasurement> TemperatureCalibration::simulate_temperature_quality_measurements(
    const EnhancedCalibrationPattern& pattern,
    const config::printers::PrinterProfile& printer,
    const config::MaterialProfile& material) const {

    std::vector<CalibrationMeasurement> measurements;
    std::vector<double> temperatures;

    // Extract temperatures from pattern
    for (int i = 0; i < default_config_.temp_steps; ++i) {
        double temp = default_config_.temp_min +
                     (default_config_.temp_max - default_config_.temp_min) * i /
                     (default_config_.temp_steps - 1);
        temperatures.push_back(temp);
    }

    // Simulate quality measurements for each temperature
    for (size_t i = 0; i < temperatures.size(); ++i) {
        double temperature = temperatures[i];

        // Simulate various quality metrics
        double layer_adhesion_quality = simulate_layer_adhesion_quality(temperature, material);
        double surface_quality = simulate_surface_quality(temperature, material);
        double dimensional_accuracy = simulate_dimensional_accuracy(temperature, material);
        double bridging_quality = simulate_bridging_quality(temperature, material);

        // Calculate overall quality score
        double overall_quality = calculate_overall_quality(
            layer_adhesion_quality, surface_quality, dimensional_accuracy, bridging_quality);

        CalibrationMeasurement measurement;
        measurement.measurement_id = "temp_" + std::to_string(i);
        measurement.parameter_name = "print_quality";
        measurement.measured_value = overall_quality;
        measurement.target_value = 1.0;  // Perfect quality
        measurement.tolerance = 0.1;     // 10% tolerance
        measurement.error_percentage = std::abs(overall_quality - 1.0) * 100.0;
        measurement.quality_score = overall_quality;
        measurement.is_within_tolerance = measurement.error_percentage <= 10.0;
        measurement.timestamp = std::chrono::system_clock::now();
        measurement.is_valid = true;
        measurement.validation_message = "Valid quality measurement";

        // Add context data
        measurement.context_data["temperature"] = temperature;
        measurement.context_data["section_index"] = static_cast<double>(i);
        measurement.context_data["layer_adhesion"] = layer_adhesion_quality;
        measurement.context_data["surface_quality"] = surface_quality;
        measurement.context_data["dimensional_accuracy"] = dimensional_accuracy;
        measurement.context_data["bridging_quality"] = bridging_quality;

        measurements.push_back(measurement);
    }

    return measurements;
}

double TemperatureCalibration::simulate_layer_adhesion_quality(
    double temperature, const config::MaterialProfile& material) const {

    // Model layer adhesion quality based on temperature
    double optimal_temp = get_optimal_temperature(material);
    double temp_diff = std::abs(temperature - optimal_temp);

    // Quality decreases as temperature deviates from optimal
    double base_quality = std::exp(-temp_diff * temp_diff / (2 * 400));  // Gaussian response

    // Material-specific factors
    double material_factor = material.layer_adhesion_sensitivity;

    // Add some noise for realism
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> noise(0.0, 0.02);
    double noise_factor = 1.0 + noise(gen);

    return std::clamp(base_quality * material_factor * noise_factor, 0.0, 1.0);
}

double TemperatureCalibration::simulate_surface_quality(
    double temperature, const config::MaterialProfile& material) const {

    // Model surface finish quality
    double optimal_temp = get_optimal_temperature(material);
    double temp_diff = std::abs(temperature - optimal_temp);

    // Surface quality has different temperature sensitivity
    double base_quality = std::exp(-temp_diff * temp_diff / (2 * 600));

    // Higher temperatures generally improve surface finish but have diminishing returns
    if (temperature > optimal_temp + 20) {
        base_quality *= std::exp(-(temperature - optimal_temp - 20) / 50);
    }

    // Material-specific surface characteristics
    double material_factor = material.surface_finish_quality;

    // Add noise
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> noise(0.0, 0.03);
    double noise_factor = 1.0 + noise(gen);

    return std::clamp(base_quality * material_factor * noise_factor, 0.0, 1.0);
}

double TemperatureCalibration::simulate_dimensional_accuracy(
    double temperature, const config::MaterialProfile& material) const {

    // Model dimensional accuracy based on thermal expansion and cooling
    double optimal_temp = get_optimal_temperature(material);
    double temp_diff = temperature - optimal_temp;

    // Higher temperatures lead to more thermal expansion and potential inaccuracies
    double thermal_expansion_factor = 1.0 - std::abs(temp_diff) * 0.002;

    // Cooling rate affects dimensional stability
    double cooling_factor = 1.0;
    if (temperature < optimal_temp - 10) {
        cooling_factor = 0.9 + 0.1 * std::exp(-(optimal_temp - temperature - 10) / 20);
    }

    // Material-specific thermal properties
    double material_factor = material.thermal_expansion_coefficient;

    double base_quality = thermal_expansion_factor * cooling_factor * (2.0 - material_factor);

    // Add noise
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> noise(0.0, 0.015);
    double noise_factor = 1.0 + noise(gen);

    return std::clamp(base_quality * noise_factor, 0.0, 1.0);
}

double TemperatureCalibration::simulate_bridging_quality(
    double temperature, const config::MaterialProfile& material) const {

    // Model bridging capability
    double optimal_temp = get_optimal_temperature(material);
    double temp_diff = temperature - optimal_temp;

    // Bridging improves with higher temperatures (up to a point)
    double temp_factor;
    if (temp_diff < 0) {
        temp_factor = 0.7 + 0.3 * std::exp(temp_diff / 15);
    } else {
        temp_factor = 1.0 - 0.2 * (1.0 - std::exp(-temp_diff / 30));
    }

    // Material-specific bridging characteristics
    double material_factor = material.bridging_capability;

    // Add noise
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> noise(0.0, 0.04);
    double noise_factor = 1.0 + noise(gen);

    return std::clamp(temp_factor * material_factor * noise_factor, 0.0, 1.0);
}

CalibrationOptimizationResult TemperatureCalibration::optimize_temperature_parameters(
    const std::vector<CalibrationMeasurement>& measurements) {

    CalibrationOptimizationResult result;
    result.optimization_id = "temp_optimization_" + generate_session_id();
    result.calibration_type = EnhancedCalibrationType::TEMPERATURE_CALIBRATION;
    result.measurements = measurements;

    // Extract temperatures and quality scores
    std::vector<double> temperatures;
    std::vector<double> quality_scores;

    for (const auto& measurement : measurements) {
        temperatures.push_back(measurement.context_data.at("temperature"));
        quality_scores.push_back(measurement.measured_value);
    }

    // Find optimal temperature using quality curve analysis
    double optimal_temperature = calculate_optimal_temperature(temperatures, quality_scores);

    // Store original and optimized parameters
    result.original_parameters["temperature"] = 210.0;  // Typical default temperature
    result.optimized_parameters["temperature"] = optimal_temperature;

    // Calculate improvement metrics
    double original_quality = estimate_quality_at_temperature(temperatures, quality_scores, 210.0);
    double optimized_quality = estimate_quality_at_temperature(temperatures, quality_scores, optimal_temperature);
    result.improvement_percentage = (optimized_quality - original_quality) / original_quality * 100.0;

    // Calculate quality score
    result.quality_score = optimized_quality;
    result.confidence_score = calculate_temperature_confidence_score(temperatures, quality_scores);

    // Check convergence
    result.has_converged = result.improvement_percentage > 5.0;  // At least 5% improvement
    result.convergence_rate = result.improvement_percentage / default_config_.optimization_iterations;

    // Optimization iterations
    result.optimization_iterations = default_config_.optimization_iterations;
    result.convergence_history = generate_temperature_convergence_history(original_quality, optimized_quality);

    result.is_valid = result.quality_score > 0.7 && optimal_temperature >= 180.0 && optimal_temperature <= 280.0;

    return result;
}

double TemperatureCalibration::calculate_optimal_temperature(
    const std::vector<double>& temperatures,
    const std::vector<double>& quality_scores) const {

    if (temperatures.size() != quality_scores.size() || temperatures.empty()) {
        return 210.0;  // Default fallback temperature
    }

    // Find temperature with maximum quality
    auto max_it = std::max_element(quality_scores.begin(), quality_scores.end());
    size_t max_index = std::distance(quality_scores.begin(), max_it);

    double best_temp = temperatures[max_index];
    double best_quality = quality_scores[max_index];

    // Use quadratic interpolation around the peak for better precision
    if (max_index > 0 && max_index < quality_scores.size() - 1) {
        double x0 = temperatures[max_index - 1];
        double x1 = temperatures[max_index];
        double x2 = temperatures[max_index + 1];
        double y0 = quality_scores[max_index - 1];
        double y1 = quality_scores[max_index];
        double y2 = quality_scores[max_index + 1];

        // Quadratic interpolation: y = ax² + bx + c
        double a = (x2 * (y1 - y0) + x1 * (y0 - y2) + x0 * (y2 - y1)) /
                  (x2 * (x2 - x0) * (x2 - x1) + x1 * (x1 - x0) * (x1 - x2) + x0 * (x0 - x1) * (x0 - x2));
        double b = (y1 - y0) / (x1 - x0) - a * (x1 + x0);
        double c = y0 - a * x0 * x0 - b * x0;

        // Peak of parabola at x = -b/(2a)
        if (std::abs(a) > 1e-10) {
            double interpolated_temp = -b / (2 * a);
            double interpolated_quality = a * interpolated_temp * interpolated_temp + b * interpolated_temp + c;

            if (interpolated_quality > best_quality) {
                best_temp = interpolated_temp;
            }
        }
    }

    return best_temp;
}

double TemperatureCalibration::estimate_quality_at_temperature(
    const std::vector<double>& temperatures,
    const std::vector<double>& quality_scores,
    double target_temperature) const {

    if (temperatures.empty() || temperatures.size() != quality_scores.size()) {
        return 0.5;  // Default quality
    }

    // Find nearest temperature points and interpolate
    auto it = std::lower_bound(temperatures.begin(), temperatures.end(), target_temperature);

    if (it == temperatures.begin()) {
        return quality_scores[0];
    }
    if (it == temperatures.end()) {
        return quality_scores.back();
    }

    size_t upper_index = std::distance(temperatures.begin(), it);
    size_t lower_index = upper_index - 1;

    double t0 = temperatures[lower_index];
    double t1 = temperatures[upper_index];
    double q0 = quality_scores[lower_index];
    double q1 = quality_scores[upper_index];

    // Linear interpolation
    if (std::abs(t1 - t0) > 1e-6) {
        double alpha = (target_temperature - t0) / (t1 - t0);
        return q0 + alpha * (q1 - q0);
    }

    return (q0 + q1) / 2.0;
}

double TemperatureCalibration::calculate_temperature_confidence_score(
    const std::vector<double>& temperatures,
    const std::vector<double>& quality_scores) const {

    if (temperatures.size() < 3) {
        return 0.3;  // Low confidence with insufficient data
    }

    // Factor 1: Quality curve clarity (peak sharpness)
    double max_quality = *std::max_element(quality_scores.begin(), quality_scores.end());
    double min_quality = *std::min_element(quality_scores.begin(), quality_scores.end());
    double quality_range = max_quality - min_quality;
    double peak_sharpness = quality_range;  // Higher range = clearer peak

    // Factor 2: Temperature range coverage
    double temp_range = *std::max_element(temperatures.begin(), temperatures.end()) -
                       *std::min_element(temperatures.begin(), temperatures.end());
    double range_factor = std::min(temp_range / 60.0, 1.0);  // 60°C range is ideal

    // Factor 3: Measurement consistency (smoothness of curve)
    double smoothness = calculate_curve_smoothness(quality_scores);

    // Factor 4: Number of measurements
    double count_factor = std::min(temperatures.size() / 7.0, 1.0);

    // Combine factors
    double confidence_score = (peak_sharpness * 0.3 + range_factor * 0.2 +
                               smoothness * 0.3 + count_factor * 0.2);

    return std::clamp(confidence_score, 0.0, 1.0);
}

std::vector<double> TemperatureCalibration::generate_temperature_convergence_history(
    double initial_quality,
    double final_quality) const {

    std::vector<double> history;
    history.push_back(initial_quality);

    // Simulate convergence over iterations
    for (int i = 1; i < default_config_.optimization_iterations; ++i) {
        double progress = static_cast<double>(i) / default_config_.optimization_iterations;
        double quality = initial_quality + (final_quality - initial_quality) * progress;
        history.push_back(quality);
    }

    history.push_back(final_quality);

    return history;
}

std::vector<std::string> TemperatureCalibration::generate_temperature_recommendations(
    const CalibrationOptimizationResult& result,
    const config::MaterialProfile& material) const {

    std::vector<std::string> recommendations;

    double optimal_temp = result.optimized_parameters.at("temperature");
    double material_min_temp = material.print_temp_min;
    double material_max_temp = material.print_temp_max;

    // Temperature recommendation
    recommendations.push_back("Optimal printing temperature: " + std::to_string(static_cast<int>(optimal_temp)) + "°C");

    // Material compatibility check
    if (optimal_temp < material_min_temp) {
        recommendations.push_back("WARNING: Recommended temperature is below material minimum (" +
                               std::to_string(static_cast<int>(material_min_temp)) + "°C)");
    } else if (optimal_temp > material_max_temp) {
        recommendations.push_back("WARNING: Recommended temperature exceeds material maximum (" +
                               std::to_string(static_cast<int>(material_max_temp)) + "°C)");
    } else {
        recommendations.push_back("Temperature is within recommended material range");
    }

    // Quality-based recommendations
    if (result.quality_score < 0.8) {
        recommendations.push_back("Moderate print quality expected - Consider material quality or printer maintenance");
    } else if (result.quality_score > 0.9) {
        recommendations.push_back("Excellent print quality expected at this temperature");
    }

    // Safety recommendations
    if (optimal_temp > 250) {
        recommendations.push_back("High temperature printing - Ensure adequate ventilation and safety measures");
    }

    // Improvement-based recommendations
    if (result.improvement_percentage > 15) {
        recommendations.push_back("Significant quality improvement achievable - Temperature was poorly calibrated");
    } else if (result.improvement_percentage < 3) {
        recommendations.push_back("Minimal improvement - Original temperature settings were reasonable");
    }

    return recommendations;
}

double TemperatureCalibration::calculate_overall_quality(
    double layer_adhesion,
    double surface_quality,
    double dimensional_accuracy,
    double bridging_quality) const {

    // Weighted combination of quality factors
    double weights[4] = {0.3, 0.3, 0.2, 0.2};  // Layer adhesion, surface, dimensional, bridging

    double overall_quality = layer_adhesion * weights[0] +
                           surface_quality * weights[1] +
                           dimensional_accuracy * weights[2] +
                           bridging_quality * weights[3];

    return std::clamp(overall_quality, 0.0, 1.0);
}

double TemperatureCalibration::calculate_curve_smoothness(const std::vector<double>& values) const {
    if (values.size() < 3) {
        return 0.5;
    }

    // Calculate second derivatives as a measure of smoothness
    std::vector<double> second_derivatives;
    for (size_t i = 1; i < values.size() - 1; ++i) {
        double second_deriv = values[i - 1] - 2 * values[i] + values[i + 1];
        second_derivatives.push_back(std::abs(second_deriv));
    }

    // Lower second derivatives = smoother curve
    double avg_second_deriv = std::accumulate(second_derivatives.begin(), second_derivatives.end(), 0.0) /
                             second_derivatives.size();

    // Convert to smoothness score (inverse of roughness)
    double smoothness = std::exp(-avg_second_deriv * 10);
    return std::clamp(smoothness, 0.0, 1.0);
}

double TemperatureCalibration::get_optimal_temperature(const config::MaterialProfile& material) const {
    // Calculate optimal temperature based on material properties
    double base_temp = material.print_temp_min;

    // Adjust for material type
    if (material.material_type.find("PLA") != std::string::npos) {
        return base_temp + 20;
    } else if (material.material_type.find("ABS") != std::string::npos) {
        return base_temp + 40;
    } else if (material.material_type.find("PETG") != std::string::npos) {
        return base_temp + 30;
    } else if (material.material_type.find("TPU") != std::string::npos) {
        return base_temp + 15;
    }

    return base_temp + 25;  // Default offset
}

double TemperatureCalibration::estimate_temperature_print_time(const std::vector<double>& temperatures) const {
    // Estimate print time based on total layers and print speed
    double total_layers = default_config_.temp_steps * default_config_.layers_per_section;
    double layer_time = default_config_.test_model_width * default_config_.test_model_width /
                       (50.0 * default_config_.layer_height);  // Assuming 50mm/s print speed

    return total_layers * layer_time / 60.0;  // Convert to minutes
}

double TemperatureCalibration::estimate_temperature_material_usage(const std::vector<double>& temperatures) const {
    // Calculate total volume of temperature tower
    double base_area = default_config_.test_model_width * default_config_.test_model_width;
    double total_height = default_config_.temp_steps * default_config_.layers_per_section * default_config_.layer_height;
    double total_volume = base_area * total_height;

    // Convert to grams
    double volume_cm3 = total_volume / 1000.0;
    double density_g_cm3 = 1.24;  // PLA density

    return volume_cm3 * density_g_cm3 * 0.8;  // 80% infill
}

bool TemperatureCalibration::validate_temperature_calibration(
    const CalibrationOptimizationResult& result,
    const config::MaterialProfile& material) const {

    // Validate optimization results
    if (result.quality_score < 0.6) {
        return false;
    }

    if (result.confidence_score < 0.5) {
        return false;
    }

    // Validate optimized temperature is in reasonable range
    auto temp_it = result.optimized_parameters.find("temperature");
    if (temp_it == result.optimized_parameters.end()) {
        return false;
    }

    double temperature = temp_it->second;
    if (temperature < 150.0 || temperature > 300.0) {
        return false;
    }

    // Check against material limits
    if (temperature < material.print_temp_min - 10 || temperature > material.print_temp_max + 20) {
        return false;
    }

    return true;
}

std::string TemperatureCalibration::generate_calibration_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
    return "temp_" + std::to_string(timestamp);
}

std::string TemperatureCalibration::generate_session_id() const {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
    return "session_" + std::to_string(timestamp);
}

void TemperatureCalibration::set_configuration(const TemperatureCalibrationConfig& config) {
    default_config_ = config;
}

} // namespace calibration
} // namespace turbo_snail