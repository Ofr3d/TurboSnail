#include "bed_leveling_calibration.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <thread>
#include <chrono>
#include <fstream>
#include <numeric>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail::calibration {

// BedLevelingCalibration implementation
BedLevelingCalibration::BedLevelingCalibration() {
    // Initialize default measurement pattern for 220x220 bed
    measurement_pattern_ = get_5_point_pattern(220.0, 220.0);

    // Set default settings
    settings_["safety_height"] = "5.0";
    settings_["measurement_speed"] = "30.0";
    settings_["probe_height"] = "0.2";
    settings_["point_tolerance"] = "0.05";
    settings_["max_deviation"] = "0.3";
    settings_["auto_save"] = "true";
    settings_["create_report"] = "true";
}

std::string BedLevelingCalibration::get_description() const {
    return "Advanced bed leveling calibration supporting manual, automatic, and assisted methods "
           "for precise bed surface leveling. Includes mesh leveling, Z-offset calibration, and "
           "comprehensive analysis with quality assessment.";
}

std::vector<std::string> BedLevelingCalibration::get_required_capabilities() const {
    std::vector<std::string> capabilities;

    switch (method_) {
        case BedLevelingMethod::AUTO_MESH:
            capabilities.push_back("auto_bed_leveling");
            capabilities.push_back("probe");
            break;
        case BedLevelingMethod::ASSISTED_MANUAL:
            capabilities.push_back("manual_leveling");
            capabilities.push_back("display");
            break;
        case BedLevelingMethod::PROBE_CALIBRATION:
            capabilities.push_back("probe");
            capabilities.push_back("z_probe");
            break;
        default:
            capabilities.push_back("manual_leveling");
            break;
    }

    capabilities.push_back("temperature_control");
    capabilities.push_back("movement_control");

    return capabilities;
}

bool BedLevelingCalibration::can_calibrate(const printer::PrinterCapabilities& capabilities) const {
    auto required_caps = get_required_capabilities();

    for (const auto& cap : required_caps) {
        if (cap == "auto_bed_leveling" && !capabilities.supports_bed_leveling) {
            return false;
        }
        if (cap == "probe" && !capabilities.supports_temperature_control) {
            return false; // Simplified check - would need more detailed capability check
        }
    }

    return true;
}

bool BedLevelingCalibration::validate_parameters(const CalibrationParameters& params) const {
    // Validate basic parameters
    if (params.printer_id.empty()) {
        return false;
    }

    // Validate bed dimensions
    double bed_width = params.safety_limits.max_print_area_x;
    double bed_height = params.safety_limits.max_print_area_y;

    if (bed_width <= 0 || bed_height <= 0) {
        return false;
    }

    // Validate measurement pattern
    if (measurement_pattern_.empty()) {
        return false;
    }

    // Validate pattern fits within bed
    for (const auto& point : measurement_pattern_) {
        if (point.x < 0 || point.x > bed_width ||
            point.y < 0 || point.y > bed_height) {
            return false;
        }
    }

    // Validate temperature limits
    if (params.safety_limits.max_temperature > 300) {
        return false;
    }

    return true;
}

std::vector<std::string> BedLevelingCalibration::get_prerequisites() const {
    std::vector<std::string> prerequisites;

    prerequisites.push_back("Printer must be connected and responsive");
    prerequisites.push_back("Bed surface must be clean and free of debris");
    prerequisites.push_back("Nozzle must be clean and at correct temperature");
    prerequisites.push_back("Printer must be homed before starting");
    prerequisites.push_back("Bed temperature must be stable at printing temperature");

    if (method_ == BedLevelingMethod::AUTO_MESH ||
        method_ == BedLevelingMethod::PROBE_CALIBRATION) {
        prerequisites.push_back("Z-probe must be calibrated and functional");
    }

    return prerequisites;
}

bool BedLevelingCalibration::start_calibration(const CalibrationParameters& params,
                                              CalibrationProgressCallback progress,
                                              CalibrationStatusCallback status,
                                              CalibrationResultCallback result,
                                              CalibrationErrorCallback error) {
    if (!validate_parameters(params)) {
        if (error) {
            error("INVALID_PARAMETERS", "Bed leveling calibration parameters are invalid");
        }
        return false;
    }

    if (status_ == CalibrationStatus::RUNNING) {
        if (error) {
            error("ALREADY_RUNNING", "Bed leveling calibration is already in progress");
        }
        return false;
    }

    // Store callbacks
    progress_callback_ = progress;
    status_callback_ = status;
    result_callback_ = result;
    error_callback_ = error;

    // Initialize calibration state
    status_ = CalibrationStatus::PREPARING;
    progress_ = 0;
    current_step_ = "Initializing calibration";
    current_result_ = CalibrationResult{};
    state_ = CalibrationState{};

    state_.start_time = std::chrono::system_clock::now();
    running_ = true;
    cancelled_ = false;

    // Start calibration thread
    calibration_thread_ = std::make_unique<std::thread>(
        &BedLevelingCalibration::calibration_thread_main, this, params);

    return true;
}

void BedLevelingCalibration::calibration_thread_main(const CalibrationParameters& params) {
    try {
        progress_update(0, "Starting bed leveling calibration");
        status_update(CalibrationStatus::PREPARING, "Initializing calibration procedure");

        // Execute calibration steps
        execute_calibration_steps(params);

        if (!cancelled_) {
            // Finalize results
            state_.end_time = std::chrono::system_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::seconds>(
                state_.end_time - state_.start_time);
            current_result_.duration_seconds = duration.count();

            // Set final status
            status_ = CalibrationStatus::COMPLETED;
            progress_ = 100;
            current_step_ = "Calibration completed";

            progress_update(100, "Bed leveling calibration completed successfully");
            status_update(CalibrationStatus::COMPLETED, "Calibration completed successfully");

            // Send result
            result_ready(current_result_);
        } else {
            status_ = CalibrationStatus::CANCELLED;
            status_update(CalibrationStatus::CANCELLED, "Calibration was cancelled");
        }

    } catch (const std::exception& e) {
        status_ = CalibrationStatus::FAILED;
        error_occurred("CALIBRATION_EXCEPTION", std::string("Calibration failed: ") + e.what());
    }

    running_ = false;
}

void BedLevelingCalibration::execute_calibration_steps(const CalibrationParameters& params) {
    // Step 1: Validate bed safety
    if (!validate_bed_safety(params)) {
        error_occurred("SAFETY_VALIDATION_FAILED", "Bed safety validation failed");
        return;
    }
    progress_update(10, "Bed safety validation completed");

    // Step 2: Prepare bed surface
    if (!prepare_bed_surface(params)) {
        error_occurred("BED_PREPARATION_FAILED", "Failed to prepare bed surface");
        return;
    }
    progress_update(20, "Bed surface preparation completed");

    // Step 3: Execute point measurements
    status_update(CalibrationStatus::RUNNING, "Measuring bed surface points");
    for (size_t i = 0; i < measurement_pattern_.size() && !cancelled_; ++i) {
        if (!execute_point_measurement(static_cast<int>(i), params)) {
            error_occurred("MEASUREMENT_FAILED", "Failed to measure point " + std::to_string(i));
            return;
        }

        int step_progress = 30 + static_cast<int>((i + 1) * 50.0 / measurement_pattern_.size());
        progress_update(step_progress, "Measured point " + std::to_string(i + 1) + "/" + std::to_string(measurement_pattern_.size()));
    }

    if (cancelled_) return;

    // Step 4: Analyze results
    if (!analyze_leveling_results(params)) {
        error_occurred("ANALYSIS_FAILED", "Failed to analyze leveling results");
        return;
    }
    progress_update(85, "Leveling analysis completed");

    // Step 5: Generate corrections
    if (!generate_correction_commands(params)) {
        error_occurred("CORRECTION_GENERATION_FAILED", "Failed to generate correction commands");
        return;
    }
    progress_update(90, "Correction commands generated");

    // Step 6: Validate final results
    if (!validate_final_results(params)) {
        error_occurred("VALIDATION_FAILED", "Final result validation failed");
        return;
    }
    progress_update(95, "Final validation completed");
}

bool BedLevelingCalibration::validate_bed_safety(const CalibrationParameters& params) const {
    current_step_ = "Validating bed safety";

    // Check if printer is at safe temperature
    double bed_temp = std::stod(settings_["bed_temperature"]);
    double max_bed_temp = params.safety_limits.max_temperature - 50; // Safety margin

    if (bed_temp > max_bed_temp) {
        error_occurred("BED_TEMPERATURE_TOO_HIGH", "Bed temperature exceeds safety limits");
        return false;
    }

    // Check measurement pattern safety
    double safety_height = std::stod(settings_["safety_height"]);
    if (safety_height < 3.0) {
        error_occurred("SAFETY_HEIGHT_TOO_LOW", "Safety height is too low");
        return false;
    }

    return true;
}

bool BedLevelingCalibration::prepare_bed_surface(const CalibrationParameters& params) {
    current_step_ = "Preparing bed surface";

    // Generate G-code for bed preparation
    std::string prep_gcode =
        "G28 ; Home all axes\n"
        "G1 Z" + settings_["safety_height"] + " F3000 ; Move to safe height\n"
        "M190 S" + settings_["bed_temperature"] + " ; Wait for bed temperature\n"
        "M109 S" + settings_["nozzle_temperature"] + " ; Wait for nozzle temperature\n"
        "G1 X10 Y10 Z0.2 F3000 ; Move to starting position\n";

    // In a real implementation, this would be sent to the printer
    // For now, we'll simulate the preparation

    std::this_thread::sleep_for(std::chrono::seconds(2)); // Simulate preparation time

    return true;
}

bool BedLevelingCalibration::execute_point_measurement(int point_index, const CalibrationParameters& params) {
    if (point_index < 0 || point_index >= static_cast<int>(measurement_pattern_.size())) {
        return false;
    }

    const auto& point = measurement_pattern_[point_index];

    current_step_ = "Measuring point " + std::to_string(point_index + 1) +
                   " at (" + std::to_string(point.x) + ", " + std::to_string(point.y) + ")";

    // Generate G-code for point measurement
    std::string measurement_gcode =
        "G1 X" + std::to_string(point.x) + " Y" + std::to_string(point.y) + " F" +
        settings_["measurement_speed"] + " ; Move to measurement point\n"
        "G1 Z" + settings_["probe_height"] + " F300 ; Approach surface\n";

    // Simulate measurement (in real implementation, this would read from printer)
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // Generate simulated measurement with some noise
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<double> noise(0.0, 0.02);

    BedPoint measured_point = point;
    measured_point.z_offset = noise(gen); // Simulated measurement
    measured_point.quality = 0.9 + noise(gen) * 0.1; // Random quality
    measured_point.quality = std::max(0.0, std::min(1.0, measured_point.quality));

    state_.user_measurements.push_back(measured_point);
    state_.current_point_index = point_index + 1;

    return true;
}

bool BedLevelingCalibration::analyze_leveling_results(const CalibrationParameters& params) {
    current_step_ = "Analyzing leveling results";

    if (state_.user_measurements.empty()) {
        return false;
    }

    // Calculate leveling corrections
    if (!calculate_bed_leveling_corrections(state_.user_measurements, leveling_result_)) {
        return false;
    }

    // Validate quality
    CalibrationQuality quality;
    if (!validate_bed_leveling_quality(leveling_result_, quality)) {
        return false;
    }

    // Generate improvement suggestions
    leveling_result_.recommendations = get_improvement_suggestions(leveling_result_);

    // Update result
    current_result_.type = CalibrationType::BED_LEVELING;
    current_result_.status = CalibrationStatus::COMPLETED;
    current_result_.quality = quality;
    current_result_.measurements["avg_deviation"] = leveling_result_.avg_height_deviation;
    current_result_.measurements["max_deviation"] = leveling_result_.max_height_deviation;
    current_result_.measurements["bed_tilt_x"] = leveling_result_.bed_tilt_x;
    current_result_.measurements["bed_tilt_y"] = leveling_result_.bed_tilt_y;

    // Calculate quality metrics
    leveling_result_.quality_metrics.accuracy_score = 100.0 - (leveling_result_.max_height_deviation * 100.0);
    leveling_result_.quality_metrics.precision_score = std::max(0.0, leveling_result_.quality_metrics.accuracy_score);
    leveling_result_.quality_metrics.consistency_score = 85.0 + (leveling_result_.avg_height_deviation * 50.0);

    // Normalize scores
    leveling_result_.quality_metrics.accuracy_score = std::max(0.0, std::min(100.0, leveling_result_.quality_metrics.accuracy_score));
    leveling_result_.quality_metrics.precision_score = std::max(0.0, std::min(100.0, leveling_result_.quality_metrics.precision_score));
    leveling_result_.quality_metrics.consistency_score = std::max(0.0, std::min(100.0, leveling_result_.quality_metrics.consistency_score));

    // Calculate overall quality score
    double overall_score = (leveling_result_.quality_metrics.accuracy_score +
                          leveling_result_.quality_metrics.precision_score +
                          leveling_result_.quality_metrics.consistency_score) / 3.0;

    current_result_.quality_metrics = leveling_result_.quality_metrics;
    current_result_.quality_metrics.mean_value = overall_score;

    // Determine quality level
    if (overall_score >= 95.0) {
        current_result_.quality = CalibrationQuality::EXCELLENT;
    } else if (overall_score >= 85.0) {
        current_result_.quality = CalibrationQuality::GOOD;
    } else if (overall_score >= 70.0) {
        current_result_.quality = CalibrationQuality::ACCEPTABLE;
    } else if (overall_score >= 50.0) {
        current_result_.quality = CalibrationQuality::POOR;
    } else {
        current_result_.quality = CalibrationQuality::FAILED;
    }

    // Store validation results
    current_result_.validation.is_valid = current_result_.quality != CalibrationQuality::FAILED;
    current_result_.validation.confidence_score = overall_score;
    current_result_.validation.validation_method = "bed_leveling_analysis";

    return true;
}

bool BedLevelingCalibration::calculate_bed_leveling_corrections(const std::vector<BedPoint>& measurements,
                                                               BedLevelingResult& result) const {
    if (measurements.empty()) {
        return false;
    }

    result.measurement_points = measurements;

    // Calculate average deviation
    double total_deviation = 0.0;
    double max_deviation = 0.0;

    for (const auto& point : measurements) {
        double deviation = std::abs(point.z_offset);
        total_deviation += deviation;
        max_deviation = std::max(max_deviation, deviation);
    }

    result.avg_height_deviation = total_deviation / measurements.size();
    result.max_height_deviation = max_deviation;

    // Calculate bed tilt
    result.bed_tilt_x = 0.0;
    result.bed_tilt_y = 0.0;
    calculate_bed_tilt(measurements, result.bed_tilt_x, result.bed_tilt_y);

    // Check if bed is level
    double tolerance = std::stod(settings_["max_deviation"]);
    result.is_level = result.max_height_deviation <= tolerance;

    result.leveling_method_used = calibration_type_to_string(get_type());

    return true;
}

double BedLevelingCalibration::calculate_bed_tilt(const std::vector<BedPoint>& points,
                                                 double& tilt_x, double& tilt_y) const {
    if (points.size() < 3) {
        return 0.0;
    }

    // Simple plane fitting using least squares
    // Find best fit plane: z = ax + by + c

    double sum_x = 0.0, sum_y = 0.0, sum_z = 0.0;
    double sum_xx = 0.0, sum_yy = 0.0, sum_xy = 0.0;
    double sum_xz = 0.0, sum_yz = 0.0;
    int n = points.size();

    for (const auto& point : points) {
        sum_x += point.x;
        sum_y += point.y;
        sum_z += point.z_offset;
        sum_xx += point.x * point.x;
        sum_yy += point.y * point.y;
        sum_xy += point.x * point.y;
        sum_xz += point.x * point.z_offset;
        sum_yz += point.y * point.z_offset;
    }

    // Solve system of equations using least squares
    double denominator = n * sum_xx * sum_yy - n * sum_xy * sum_xy -
                       sum_x * sum_x * sum_yy + 2 * sum_x * sum_xy * sum_y -
                       sum_y * sum_y * sum_xx;

    if (std::abs(denominator) < 1e-10) {
        return 0.0;
    }

    double a = (n * sum_xz * sum_yy - n * sum_xy * sum_yz -
                sum_x * sum_z * sum_yy + sum_x * sum_y * sum_yz +
                sum_y * sum_xy * sum_z - sum_y * sum_y * sum_xz) / denominator;

    double b = (n * sum_xx * sum_yz - n * sum_xz * sum_xy -
                sum_x * sum_xx * sum_z + sum_x * sum_x * sum_xz +
                sum_z * sum_xy * sum_x - sum_x * sum_yz * sum_x) / denominator;

    tilt_x = std::atan(a) * 180.0 / M_PI;  // Convert to degrees
    tilt_y = std::atan(b) * 180.0 / M_PI;

    // Calculate RMS error
    double rms_error = 0.0;
    for (const auto& point : points) {
        double predicted_z = a * point.x + b * point.y +
                           (sum_z - a * sum_x - b * sum_y) / n;
        double error = point.z_offset - predicted_z;
        rms_error += error * error;
    }

    return std::sqrt(rms_error / n);
}

bool BedLevelingCalibration::generate_correction_commands(const CalibrationParameters& params) {
    current_step_ = "Generating correction commands";

    std::string correction_gcode;
    if (!generate_mesh_correction_gcode(leveling_result_, correction_gcode)) {
        return false;
    }

    current_result_.generated_gcode_path = "bed_leveling_correction.gcode";

    // Save G-code to file
    std::ofstream file(current_result_.generated_gcode_path);
    if (file.is_open()) {
        file << correction_gcode;
        file.close();
    }

    // Store correction settings
    current_result_.settings["bed_leveling_enabled"] = "true";
    current_result_.settings["mesh_size_x"] = std::to_string(static_cast<int>(std::sqrt(measurement_pattern_.size())));
    current_result_.settings["mesh_size_y"] = std::to_string(static_cast<int>(std::sqrt(measurement_pattern_.size())));
    current_result_.settings["tilt_compensation_x"] = std::to_string(leveling_result_.bed_tilt_x);
    current_result_.settings["tilt_compensation_y"] = std::to_string(leveling_result_.bed_tilt_y);

    return true;
}

bool BedLevelingCalibration::generate_mesh_correction_gcode(const BedLevelingResult& result,
                                                            std::string& gcode) const {
    std::ostringstream oss;

    oss << "; Bed Leveling Correction G-code\n";
    oss << "; Generated by TurboSnail Calibration System\n";
    oss << "; Method: " << result.leveling_method_used << "\n";
    oss << "; Average Deviation: " << std::fixed << std::setprecision(3) << result.avg_height_deviation << " mm\n";
    oss << "; Maximum Deviation: " << std::fixed << std::setprecision(3) << result.max_height_deviation << " mm\n";
    oss << "; Bed Tilt X: " << std::fixed << std::setprecision(3) << result.bed_tilt_x << " degrees\n";
    oss << "; Bed Tilt Y: " << std::fixed << std::setprecision(3) << result.bed_tilt_y << " degrees\n";
    oss << "\n";

    // For mesh leveling, generate mesh bed leveling commands
    if (method_ == BedLevelingMethod::AUTO_MESH) {
        oss << "; Mesh Bed Leveling Commands\n";
        oss << "G29 ; Auto bed leveling\n";

        // Generate mesh points if available
        if (!result.mesh_data.empty()) {
            oss << "; Mesh data:\n";
            for (size_t i = 0; i < result.mesh_data.size(); ++i) {
                for (size_t j = 0; j < result.mesh_data[i].size(); ++j) {
                    oss << "M421 I" << i << " J" << j << " Z" << std::fixed << std::setprecision(3) << result.mesh_data[i][j] << "\n";
                }
            }
        }
    } else {
        // For manual leveling, generate adjustment commands
        oss << "; Manual Leveling Adjustment Commands\n";
        oss << "G1 Z" << settings_["safety_height"] << " F3000 ; Move to safe height\n";

        // Generate movement commands to each point for manual adjustment
        for (size_t i = 0; i < result.measurement_points.size(); ++i) {
            const auto& point = result.measurement_points[i];
            oss << "G1 X" << std::fixed << std::setprecision(1) << point.x
                << " Y" << point.y << " Z0.2 F3000 ; Move to point " << (i+1) << "\n";
            oss << "M400 ; Finish moves\n";
            oss << "M300 P1000 S1000 ; Beep to indicate manual adjustment needed\n";
        }
    }

    gcode = oss.str();
    return true;
}

bool BedLevelingCalibration::validate_bed_leveling_quality(const BedLevelingResult& result,
                                                         CalibrationQuality& quality) const {
    double max_allowed = std::stod(settings_["max_deviation"]);

    if (result.max_height_deviation <= max_allowed * 0.3) {
        quality = CalibrationQuality::EXCELLENT;
    } else if (result.max_height_deviation <= max_allowed * 0.6) {
        quality = CalibrationQuality::GOOD;
    } else if (result.max_height_deviation <= max_allowed) {
        quality = CalibrationQuality::ACCEPTABLE;
    } else if (result.max_height_deviation <= max_allowed * 2.0) {
        quality = CalibrationQuality::POOR;
    } else {
        quality = CalibrationQuality::FAILED;
    }

    return true;
}

bool BedLevelingCalibration::validate_final_results(const CalibrationParameters& params) {
    current_step_ = "Validating final results";

    // Check if results meet quality thresholds
    if (current_result_.quality == CalibrationQuality::FAILED) {
        current_result_.validation.error_message = "Bed leveling quality below acceptable threshold";
        return false;
    }

    // Validate measurement consistency
    if (leveling_result_.quality_metrics.consistency_score < 60.0) {
        current_result_.validation.error_message = "Measurement consistency too low";
        return false;
    }

    // Validate that corrections are reasonable
    if (std::abs(leveling_result_.bed_tilt_x) > 5.0 || std::abs(leveling_result_.bed_tilt_y) > 5.0) {
        current_result_.validation.error_message = "Bed tilt exceeds safe limits";
        return false;
    }

    // Mark validation as complete
    current_result_.validation.validation_steps.push_back("safety_validation");
    current_result_.validation.validation_steps.push_back("quality_assessment");
    current_result_.validation.validation_steps.push_back("consistency_check");
    current_result_.validation.validation_steps.push_back("correction_validation");

    current_result_.validation.validation_results["safety_validation"] = true;
    current_result_.validation.validation_results["quality_assessment"] = true;
    current_result_.validation.validation_results["consistency_check"] = true;
    current_result_.validation.validation_results["correction_validation"] = true;

    return true;
}

// Remaining interface implementations
bool BedLevelingCalibration::pause_calibration() {
    if (status_ == CalibrationStatus::RUNNING) {
        status_ = CalibrationStatus::PAUSED;
        state_.is_paused = true;
        state_.pause_reason = "User requested pause";
        return true;
    }
    return false;
}

bool BedLevelingCalibration::resume_calibration() {
    if (status_ == CalibrationStatus::PAUSED) {
        status_ = CalibrationStatus::RUNNING;
        state_.is_paused = false;
        return true;
    }
    return false;
}

bool BedLevelingCalibration::cancel_calibration() {
    cancelled_ = true;
    status_ = CalibrationStatus::CANCELLED;
    return true;
}

CalibrationStatus BedLevelingCalibration::get_status() const {
    return status_;
}

int BedLevelingCalibration::get_progress() const {
    return progress_;
}

std::string BedLevelingCalibration::get_current_step() const {
    return current_step_;
}

CalibrationResult BedLevelingCalibration::get_result() const {
    return current_result_;
}

std::vector<CalibrationResult> BedLevelingCalibration::get_historical_results() const {
    // In a real implementation, this would load from storage
    return {};
}

std::map<std::string, std::string> BedLevelingCalibration::get_default_settings() const {
    std::map<std::string, std::string> defaults;
    defaults["method"] = "manual_5_point";
    defaults["safety_height"] = "5.0";
    defaults["measurement_speed"] = "30.0";
    defaults["probe_height"] = "0.2";
    defaults["point_tolerance"] = "0.05";
    defaults["max_deviation"] = "0.3";
    defaults["bed_temperature"] = "60.0";
    defaults["nozzle_temperature"] = "200.0";
    defaults["auto_save"] = "true";
    defaults["create_report"] = "true";
    defaults["mesh_size"] = "3x3";
    return defaults;
}

bool BedLevelingCalibration::apply_settings(const std::map<std::string, std::string>& settings) {
    for (const auto& [key, value] : settings) {
        settings_[key] = value;
    }

    // Apply method setting
    if (settings.count("method")) {
        std::string method_str = settings.at("method");
        if (method_str == "manual_3_point") {
            method_ = BedLevelingMethod::MANUAL_3_POINT;
        } else if (method_str == "manual_5_point") {
            method_ = BedLevelingMethod::MANUAL_5_POINT;
        } else if (method_str == "auto_mesh") {
            method_ = BedLevelingMethod::AUTO_MESH;
        } else if (method_str == "assisted_manual") {
            method_ = BedLevelingMethod::ASSISTED_MANUAL;
        }
    }

    return true;
}

std::string BedLevelingCalibration::generate_calibration_gcode(const CalibrationParameters& params) const {
    switch (method_) {
        case BedLevelingMethod::AUTO_MESH:
            return generate_auto_leveling_gcode(params);
        case BedLevelingMethod::PROBE_CALIBRATION:
            return generate_probe_calibration_gcode(params);
        case BedLevelingMethod::Z_OFFSET_CALIBRATION:
            return generate_z_offset_calibration_gcode(params);
        default:
            return generate_manual_leveling_gcode(params);
    }
}

bool BedLevelingCalibration::validate_generated_gcode(const std::string& gcode) const {
    // Basic validation - check for essential commands
    return gcode.find("G28") != std::string::npos && // Home command
           gcode.find("G1") != std::string::npos &&   // Movement command
           gcode.find(";") != std::string::npos;      // Comments
}

// Pattern generators
std::vector<BedPoint> BedLevelingCalibration::get_3_point_pattern(double bed_width, double bed_height) {
    std::vector<BedPoint> pattern;
    double margin = 20.0;

    pattern.push_back({margin, margin, 0.0, 1.0, "Front left corner"});
    pattern.push_back({bed_width - margin, margin, 0.0, 1.0, "Front right corner"});
    pattern.push_back({bed_width / 2, bed_height - margin, 0.0, 1.0, "Back center"});

    return pattern;
}

std::vector<BedPoint> BedLevelingCalibration::get_5_point_pattern(double bed_width, double bed_height) {
    std::vector<BedPoint> pattern;
    double margin = 30.0;

    pattern.push_back({margin, margin, 0.0, 1.0, "Front left corner"});
    pattern.push_back({bed_width - margin, margin, 0.0, 1.0, "Front right corner"});
    pattern.push_back({bed_width - margin, bed_height - margin, 0.0, 1.0, "Back right corner"});
    pattern.push_back({margin, bed_height - margin, 0.0, 1.0, "Back left corner"});
    pattern.push_back({bed_width / 2, bed_height / 2, 0.0, 1.0, "Center"});

    return pattern;
}

std::vector<BedPoint> BedLevelingCalibration::get_9_point_pattern(double bed_width, double bed_height) {
    std::vector<BedPoint> pattern;
    double step_x = bed_width / 4.0;
    double step_y = bed_height / 4.0;

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            double x = step_x * (i + 1);
            double y = step_y * (j + 1);
            pattern.push_back({x, y, 0.0, 1.0, "Grid point (" + std::to_string(i) + "," + std::to_string(j) + ")"});
        }
    }

    return pattern;
}

std::vector<BedPoint> BedLevelingCalibration::get_grid_pattern(double bed_width, double bed_height, int grid_size) {
    std::vector<BedPoint> pattern;
    double step_x = bed_width / (grid_size + 1);
    double step_y = bed_height / (grid_size + 1);

    for (int i = 0; i < grid_size; ++i) {
        for (int j = 0; j < grid_size; ++j) {
            double x = step_x * (i + 1);
            double y = step_y * (j + 1);
            pattern.push_back({x, y, 0.0, 1.0, "Grid point (" + std::to_string(i) + "," + std::to_string(j) + ")"});
        }
    }

    return pattern;
}

// G-code generation helpers
std::string BedLevelingCalibration::generate_manual_leveling_gcode(const CalibrationParameters& params) const {
    std::ostringstream oss;

    oss << "; Manual Bed Leveling Calibration\n";
    oss << "; Generated by TurboSnail Calibration System\n";
    oss << "G28 ; Home all axes\n";
    oss << "G1 Z10 F3000 ; Move to safe height\n";
    oss << "M190 S" << settings_["bed_temperature"] << " ; Heat bed\n";
    oss << "M109 S" << settings_["nozzle_temperature"] << " ; Heat nozzle\n";

    // Generate movement to each measurement point
    for (size_t i = 0; i < measurement_pattern_.size(); ++i) {
        const auto& point = measurement_pattern_[i];
        oss << "\n; Point " << (i+1) << ": " << point.notes << "\n";
        oss << "G1 X" << point.x << " Y" << point.y << " F3000 ; Move to measurement point\n";
        oss << "G1 Z0.2 F100 ; Approach surface slowly\n";
        oss << "M400 ; Finish moves\n";
        oss << "M300 P2000 S1000 ; Beep for manual adjustment\n";
        oss << "G1 Z5 F3000 ; Retract for safety\n";
    }

    return oss.str();
}

std::string BedLevelingCalibration::generate_auto_leveling_gcode(const CalibrationParameters& params) const {
    std::ostringstream oss;

    oss << "; Automatic Bed Leveling Calibration\n";
    oss << "; Generated by TurboSnail Calibration System\n";
    oss << "G28 ; Home all axes\n";
    oss << "G1 Z10 F3000 ; Move to safe height\n";
    oss << "M190 S" << settings_["bed_temperature"] << " ; Heat bed\n";
    oss << "M109 S" << settings_["nozzle_temperature"] << " ; Heat nozzle\n";
    oss << "G29 ; Auto bed leveling\n";

    return oss.str();
}

std::string BedLevelingCalibration::generate_z_offset_calibration_gcode(const CalibrationParameters& params) const {
    std::ostringstream oss;

    oss << "; Z Offset Calibration\n";
    oss << "; Generated by TurboSnail Calibration System\n";
    oss << "G28 ; Home all axes\n";
    oss << "G1 Z10 F3000 ; Move to safe height\n";
    oss << "M190 S" << settings_["bed_temperature"] << " ; Heat bed\n";
    oss << "M109 S" << settings_["nozzle_temperature"] << " ; Heat nozzle\n";
    oss << "G1 X100 Y100 Z0 ; Move to center\n";
    oss << "M851 Z0 ; Reset Z offset\n";
    oss << "M500 ; Save settings\n";

    return oss.str();
}

std::string BedLevelingCalibration::generate_probe_calibration_gcode(const CalibrationParameters& params) const {
    std::ostringstream oss;

    oss << "; Probe Calibration\n";
    oss << "; Generated by TurboSnail Calibration System\n";
    oss << "G28 ; Home all axes\n";
    oss << "G1 Z10 F3000 ; Move to safe height\n";
    oss << "M851 Z0 ; Reset probe offset\n";
    oss << "G29 P9 ; Probe calibration\n";
    oss << "M500 ; Save settings\n";

    return oss.str();
}

// Other interface implementations would continue...
bool BedLevelingCalibration::set_leveling_method(BedLevelingMethod method) {
    method_ = method;
    return true;
}

BedLevelingMethod BedLevelingCalibration::get_leveling_method() const {
    return method_;
}

bool BedLevelingCalibration::set_measurement_pattern(const std::vector<BedPoint>& pattern) {
    measurement_pattern_ = pattern;
    return true;
}

std::vector<BedPoint> BedLevelingCalibration::get_measurement_pattern() const {
    return measurement_pattern_;
}

std::string BedLevelingCalibration::get_current_instruction() const {
    return "Please wait while calibration is in progress...";
}

std::vector<std::string> BedLevelingCalibration::get_safety_warnings() const {
    return {
        "Ensure printer is on stable surface",
        "Keep hands clear of moving parts",
        "Monitor printer during calibration",
        "Have fire extinguisher nearby"
    };
}

bool BedLevelingCalibration::set_user_measurement(const BedPoint& point, int point_index) {
    if (point_index < 0 || point_index >= static_cast<int>(measurement_pattern_.size())) {
        return false;
    }

    // Validate measurement
    if (!validate_user_input(point, point_index)) {
        return false;
    }

    // Store measurement
    state_.user_measurements[point_index] = point;

    return true;
}

BedPoint BedLevelingCalibration::get_expected_measurement_point(int point_index) const {
    if (point_index >= 0 && point_index < static_cast<int>(measurement_pattern_.size())) {
        return measurement_pattern_[point_index];
    }
    return BedPoint{};
}

std::string BedLevelingCalibration::generate_bed_leveling_report(const BedLevelingResult& result) const {
    std::ostringstream oss;

    oss << "=== Bed Leveling Calibration Report ===\n\n";
    oss << "Method: " << result.leveling_method_used << "\n";
    oss << "Average Deviation: " << std::fixed << std::setprecision(3) << result.avg_height_deviation << " mm\n";
    oss << "Maximum Deviation: " << std::fixed << std::setprecision(3) << result.max_height_deviation << " mm\n";
    oss << "Bed Tilt X: " << std::fixed << std::setprecision(3) << result.bed_tilt_x << " degrees\n";
    oss << "Bed Tilt Y: " << std::fixed << std::setprecision(3) << result.bed_tilt_y << " degrees\n";
    oss << "Is Level: " << (result.is_level ? "Yes" : "No") << "\n\n";

    oss << "=== Measurement Points ===\n";
    for (size_t i = 0; i < result.measurement_points.size(); ++i) {
        const auto& point = result.measurement_points[i];
        oss << "Point " << (i+1) << ": (" << point.x << ", " << point.y << ") = "
            << point.z_offset << " mm (Quality: " << point.quality << ")\n";
    }

    if (!result.recommendations.empty()) {
        oss << "\n=== Recommendations ===\n";
        for (const auto& rec : result.recommendations) {
            oss << "- " << rec << "\n";
        }
    }

    return oss.str();
}

std::vector<std::string> BedLevelingCalibration::get_improvement_suggestions(const BedLevelingResult& result) const {
    std::vector<std::string> suggestions;

    if (result.max_height_deviation > 0.5) {
        suggestions.push_back("Consider checking bed mounting and springs");
    }

    if (std::abs(result.bed_tilt_x) > 2.0 || std::abs(result.bed_tilt_y) > 2.0) {
        suggestions.push_back("Check if printer frame is level and stable");
    }

    if (result.avg_height_deviation > 0.2) {
        suggestions.push_back("Consider using auto bed leveling if available");
    }

    if (!result.is_level) {
        suggestions.push_back("Perform manual leveling adjustment");
    }

    suggestions.push_back("Regular cleaning of bed surface recommended");

    return suggestions;
}

bool BedLevelingCalibration::is_bed_within_specifications(const BedLevelingResult& result, double tolerance) const {
    return result.max_height_deviation <= tolerance;
}

// Additional helper methods
void BedLevelingCalibration::progress_update(int percent, const std::string& description) {
    progress_ = percent;
    current_step_ = description;
    if (progress_callback_) {
        progress_callback_(percent, description);
    }
}

void BedLevelingCalibration::status_update(CalibrationStatus status, const std::string& message) {
    status_ = status;
    if (status_callback_) {
        status_callback_(status, message);
    }
}

void BedLevelingCalibration::result_ready(const CalibrationResult& result) {
    if (result_callback_) {
        result_callback_(result);
    }
}

void BedLevelingCalibration::error_occurred(const std::string& error_code, const std::string& error_message) {
    if (error_callback_) {
        error_callback_(error_code, error_message);
    }
}

bool BedLevelingCalibration::validate_user_input(const BedPoint& point, int point_index) const {
    // Validate coordinates are reasonable
    if (point.x < 0 || point.y < 0) {
        return false;
    }

    // Validate Z offset is within reasonable range
    if (point.z_offset < -2.0 || point.z_offset > 2.0) {
        return false;
    }

    // Validate quality score
    if (point.quality < 0.0 || point.quality > 1.0) {
        return false;
    }

    return true;
}

// BedLevelingWizard implementation
BedLevelingWizard::BedLevelingWizard() {
    current_step_ = 0;
    wizard_complete_ = false;
}

std::string BedLevelingWizard::get_welcome_description() const {
    return "This wizard will guide you through the bed leveling calibration process. "
           "Proper bed leveling is essential for successful 3D prints and ensures "
           "good first-layer adhesion.";
}

std::string BedLevelingWizard::get_welcome_instructions() const {
    return "Click 'Next' to begin the bed leveling calibration process. "
           "Make sure your printer is connected and ready.";
}

std::string BedLevelingWizard::get_method_selection_description() const {
    return "Select the bed leveling method that best suits your printer and preferences. "
           "Different methods offer varying levels of automation and precision.";
}

std::string BedLevelingWizard::get_method_selection_instructions() const {
    return "Choose one of the available leveling methods:\n"
           "- Manual 3-point: Traditional manual leveling at 3 corners\n"
           "- Manual 5-point: Enhanced precision with 5 measurement points\n"
           "- Auto Mesh: Fully automatic using probe (if available)\n"
           "- Assisted Manual: Software-guided manual leveling";
}

std::string BedLevelingWizard::get_safety_description() const {
    return "Safety is paramount during calibration. Please review these important "
           "precautions before proceeding.";
}

std::string BedLevelingWizard::get_safety_instructions() const {
    return "Please ensure:\n"
           "1. Printer is on a stable, level surface\n"
           "2. Bed is clean and free of debris\n"
           "3. Nozzle is clean and at correct temperature\n"
           "4. Keep hands clear of moving parts\n"
           "5. Monitor the printer throughout the process";
}

std::string BedLevelingWizard::get_preparation_description() const {
    return "Prepare your printer and bed surface for calibration. "
           "Proper preparation ensures accurate measurements.";
}

std::string BedLevelingWizard::get_preparation_instructions() const {
    return "1. Clean the bed surface with isopropyl alcohol\n"
           "2. Preheat bed to printing temperature (60°C for PLA)\n"
           "3. Preheat nozzle to printing temperature (200°C for PLA)\n"
           "4. Home all axes (G28 command)\n"
           "5. Ensure filament is loaded correctly";
}

std::string BedLevelingWizard::get_measurement_description() const {
    return "The calibration system will now measure various points on the bed surface. "
           "Follow the on-screen instructions carefully.";
}

std::string BedLevelingWizard::get_measurement_instructions() const {
    return "The system will guide you through measuring multiple points:\n"
           "1. Watch as the printer moves to each point\n"
           "2. For manual methods, adjust bed level as needed\n"
           "3. Wait for each measurement to complete\n"
           "4. Do not touch the printer during measurements";
}

std::string BedLevelingWizard::get_analysis_description() const {
    return "Analyzing the measurement data to determine bed level and "
           "calculate any necessary corrections.";
}

std::string BedLevelingWizard::get_analysis_instructions() const {
    return "Please wait while the system:\n"
           "1. Calculates bed flatness and tilt\n"
           "2. Determines leveling corrections needed\n"
           "3. Assesses calibration quality\n"
           "4. Generates improvement recommendations";
}

std::string BedLevelingWizard::get_corrections_description() const {
    return "Applying the calculated corrections to your printer settings. "
           "This step ensures your bed is properly leveled for printing.";
}

std::string BedLevelingWizard::get_corrections_instructions() const {
    return "The system will:\n"
           "1. Generate correction G-code commands\n"
           "2. Apply mesh leveling data (if applicable)\n"
           "3. Set Z-offset corrections\n"
           "4. Save settings to printer memory";
}

std::string BedLevelingWizard::get_completion_description() const {
    return "Bed leveling calibration has been completed successfully. "
           "Your printer is now ready for high-quality printing.";
}

std::string BedLevelingWizard::get_completion_instructions() const {
    return "Calibration complete! Next steps:\n"
           "1. Review the calibration report\n"
           "2. Test with a small print object\n"
           "3. Monitor first layer quality\n"
           "4. Repeat calibration if needed\n"
           "5. Regular maintenance recommended";
}

bool BedLevelingWizard::start_wizard() {
    current_step_ = 0;
    wizard_complete_ = false;
    user_input_.clear();
    completed_steps_.clear();
    return true;
}

bool BedLevelingWizard::next_step() {
    if (current_step_ < get_step_count() - 1) {
        if (validate_current_step()) {
            completed_steps_[current_step_] = true;
            current_step_++;
            return true;
        }
    } else if (current_step_ == get_step_count() - 1) {
        if (validate_current_step()) {
            wizard_complete_ = true;
            return true;
        }
    }
    return false;
}

bool BedLevelingWizard::previous_step() {
    if (current_step_ > 0) {
        current_step_--;
        return true;
    }
    return false;
}

bool BedLevelingWizard::skip_step() {
    if (current_step_ < get_step_count() - 1) {
        current_step_++;
        return true;
    }
    return false;
}

std::string BedLevelingWizard::get_step_title() const {
    switch (current_step_) {
        case 0: return get_welcome_title();
        case 1: return get_method_selection_title();
        case 2: return get_safety_title();
        case 3: return get_preparation_title();
        case 4: return get_measurement_title();
        case 5: return get_analysis_title();
        case 6: return get_corrections_title();
        case 7: return get_completion_title();
        default: return "Unknown Step";
    }
}

std::string BedLevelingWizard::get_step_description() const {
    switch (current_step_) {
        case 0: return get_welcome_description();
        case 1: return get_method_selection_description();
        case 2: return get_safety_description();
        case 3: return get_preparation_description();
        case 4: return get_measurement_description();
        case 5: return get_analysis_description();
        case 6: return get_corrections_description();
        case 7: return get_completion_description();
        default: return "";
    }
}

std::string BedLevelingWizard::get_step_instructions() const {
    switch (current_step_) {
        case 0: return get_welcome_instructions();
        case 1: return get_method_selection_instructions();
        case 2: return get_safety_instructions();
        case 3: return get_preparation_instructions();
        case 4: return get_measurement_instructions();
        case 5: return get_analysis_instructions();
        case 6: return get_corrections_instructions();
        case 7: return get_completion_instructions();
        default: return "";
    }
}

std::vector<std::string> BedLevelingWizard::get_step_warnings() const {
    std::vector<std::string> warnings;

    switch (current_step_) {
        case 1:
            warnings.push_back("Not all methods may be available on your printer");
            break;
        case 2:
            warnings.push_back("Never leave printer unattended during calibration");
            break;
        case 3:
            warnings.push_back("Bed must be clean for accurate measurements");
            break;
        case 4:
            warnings.push_back("Do not touch printer during automatic measurements");
            break;
    }

    return warnings;
}

bool BedLevelingWizard::set_user_input(const std::string& parameter, const std::string& value) {
    user_input_[parameter] = value;
    return true;
}

std::string BedLevelingWizard::get_user_input(const std::string& parameter) const {
    auto it = user_input_.find(parameter);
    return it != user_input_.end() ? it->second : "";
}

std::map<std::string, std::string> BedLevelingWizard::get_all_user_input() const {
    return user_input_;
}

bool BedLevelingWizard::validate_current_step() const {
    switch (current_step_) {
        case 1: return validate_method_selection();
        case 2: return validate_safety_checks();
        case 3: return validate_bed_preparation();
        case 4: return validate_measurements();
        case 6: return validate_corrections();
        default: return true;
    }
}

std::vector<std::string> BedLevelingWizard::get_validation_errors() const {
    std::vector<std::string> errors;

    switch (current_step_) {
        case 1:
            if (!validate_method_selection()) {
                errors.push_back("Please select a leveling method");
            }
            break;
        case 2:
            if (!validate_safety_checks()) {
                errors.push_back("Please acknowledge all safety warnings");
            }
            break;
        case 3:
            if (!validate_bed_preparation()) {
                errors.push_back("Please complete all bed preparation steps");
            }
            break;
    }

    return errors;
}

bool BedLevelingWizard::is_complete() const {
    return wizard_complete_;
}

CalibrationParameters BedLevelingWizard::get_final_parameters() const {
    if (!wizard_complete_) {
        return CalibrationParameters{};
    }

    return build_final_parameters();
}

bool BedLevelingWizard::validate_method_selection() const {
    return user_input_.count("method") > 0;
}

bool BedLevelingWizard::validate_safety_checks() const {
    return user_input_.count("safety_acknowledged") > 0 &&
           user_input_.at("safety_acknowledged") == "true";
}

bool BedLevelingWizard::validate_bed_preparation() const {
    return user_input_.count("bed_cleaned") > 0 &&
           user_input_.count("temperature_set") > 0 &&
           user_input_.at("bed_cleaned") == "true" &&
           user_input_.at("temperature_set") == "true";
}

bool BedLevelingWizard::validate_measurements() const {
    return user_input_.count("measurements_completed") > 0 &&
           user_input_.at("measurements_completed") == "true";
}

bool BedLevelingWizard::validate_corrections() const {
    return user_input_.count("corrections_applied") > 0 &&
           user_input_.at("corrections_applied") == "true";
}

CalibrationParameters BedLevelingWizard::build_final_parameters() const {
    CalibrationParameters params;

    params.type = CalibrationType::BED_LEVELING;
    params.name = "Bed Leveling Calibration";
    params.description = "Wizard-guided bed leveling calibration";

    // Apply user-selected method
    if (user_input_.count("method")) {
        std::string method = user_input_.at("method");
        if (method == "manual_3_point") {
            params.settings["method"] = "manual_3_point";
        } else if (method == "manual_5_point") {
            params.settings["method"] = "manual_5_point";
        } else if (method == "auto_mesh") {
            params.settings["method"] = "auto_mesh";
        }
    }

    // Apply other settings
    if (user_input_.count("bed_temperature")) {
        params.settings["bed_temperature"] = user_input_.at("bed_temperature");
    }

    if (user_input_.count("nozzle_temperature")) {
        params.settings["nozzle_temperature"] = user_input_.at("nozzle_temperature");
    }

    params.user_preferences.auto_validate = true;
    params.user_preferences.save_results = true;

    return params;
}

BedLevelingMethod BedLevelingWizard::get_selected_method() const {
    if (user_input_.count("method")) {
        std::string method = user_input_.at("method");
        if (method == "manual_3_point") return BedLevelingMethod::MANUAL_3_POINT;
        if (method == "manual_5_point") return BedLevelingMethod::MANUAL_5_POINT;
        if (method == "auto_mesh") return BedLevelingMethod::AUTO_MESH;
        if (method == "assisted_manual") return BedLevelingMethod::ASSISTED_MANUAL;
    }
    return BedLevelingMethod::MANUAL_5_POINT;
}

std::vector<BedPoint> BedLevelingWizard::get_measurement_pattern() const {
    BedLevelingMethod method = get_selected_method();

    switch (method) {
        case BedLevelingMethod::MANUAL_3_POINT:
            return BedLevelingCalibration::get_3_point_pattern(220.0, 220.0);
        case BedLevelingMethod::MANUAL_5_POINT:
            return BedLevelingCalibration::get_5_point_pattern(220.0, 220.0);
        case BedLevelingMethod::AUTO_MESH:
            return BedLevelingCalibration::get_grid_pattern(220.0, 220.0, 3);
        default:
            return BedLevelingCalibration::get_5_point_pattern(220.0, 220.0);
    }
}

// Factory functions
std::unique_ptr<BedLevelingCalibration> create_bed_leveling_calibration() {
    return std::make_unique<BedLevelingCalibration>();
}

std::unique_ptr<BedLevelingWizard> create_bed_leveling_wizard() {
    return std::make_unique<BedLevelingWizard>();
}

} // namespace turbo_snail::calibration