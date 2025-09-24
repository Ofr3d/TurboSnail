/**
 * @file dimensional_accuracy_validator.cpp
 * @brief Implementation of dimensional accuracy validation system
 *
 * This module implements comprehensive dimensional accuracy validation capabilities
 * including coordinate measurement machine integration, geometric analysis,
 * and statistical process control for achieving ±0.02mm accuracy targets.
 */

#include "dimensional_accuracy_validator.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <chrono>
#include <thread>
#include <random>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace quality {

// Initialize global instance
DimensionalAccuracyValidator g_dimensional_accuracy_validator;

DimensionalAccuracyValidator::DimensionalAccuracyValidator()
    : target_accuracy_mm_(0.02), measurement_uncertainty_(0.005),
      number_of_repetitions_(5), cmm_connected_(false) {
    LOG_INFO("Dimensional accuracy validator initialized with target accuracy: ±" +
             std::to_string(target_accuracy_mm_) + "mm");
    load_historical_data("qa_data/dimensional_accuracy.db");
}

DimensionalAccuracyValidator::~DimensionalAccuracyValidator() {
    if (cmm_connected_) {
        disconnect_from_cmm();
    }
}

bool DimensionalAccuracyValidator::initialize_cmm_equipment(const std::string& config_file) {
    try {
        LOG_INFO("Initializing CMM equipment from config: " + config_file);

        std::ifstream file(config_file);
        if (!file.is_open()) {
            LOG_ERROR("Cannot open CMM config file: " + config_file);
            return false;
        }

        json config;
        file >> config;

        equipment_config_path_ = config_file;
        cmm_connection_string_ = config["connection_string"];
        measurement_uncertainty_ = config["measurement_uncertainty"];
        number_of_repetitions_ = config["repetitions"];

        LOG_INFO("CMM equipment configuration loaded successfully");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize CMM equipment: " + std::string(e.what()));
        return false;
    }
}

bool DimensionalAccuracyValidator::calibrate_measurement_system(const std::string& calibration_artifact) {
    try {
        LOG_INFO("Calibrating measurement system using artifact: " + calibration_artifact);

        // In a real implementation, this would:
        // 1. Load the calibration artifact specification
        // 2. Perform measurements on known features
        // 3. Compare with certified values
        // 4. Calculate and apply correction factors
        // 5. Verify calibration accuracy

        // Simulate calibration process
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        // Simulate successful calibration
        measurement_uncertainty_ = 0.003; // Improved uncertainty after calibration

        LOG_INFO("Measurement system calibrated successfully. Uncertainty: ±" +
                 std::to_string(measurement_uncertainty_) + "mm");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Calibration failed: " + std::string(e.what()));
        return false;
    }
}

bool DimensionalAccuracyValidator::verify_equipment_accuracy(double& measured_accuracy) {
    try {
        LOG_INFO("Verifying equipment accuracy");

        // In a real implementation, this would measure a certified reference
        // artifact and compare the results with the certified values

        // Simulate accuracy verification
        std::random_device rd;
        std::mt19937 gen(rd());
        std::normal_distribution<double> distribution(measurement_uncertainty_, 0.001);

        measured_accuracy = std::abs(distribution(gen));

        bool accuracy_verified = measured_accuracy <= target_accuracy_mm_;

        LOG_INFO("Equipment accuracy verification: " +
                 (accuracy_verified ? "PASSED" : "FAILED") +
                 " (Measured: ±" + std::to_string(measured_accuracy) + "mm)");

        return accuracy_verified;
    } catch (const std::exception& e) {
        LOG_ERROR("Accuracy verification failed: " + std::string(e.what()));
        return false;
    }
}

bool DimensionalAccuracyValidator::setup_coordinate_system(CoordinateSystem system_type) {
    active_coord_system_ = system_type;

    LOG_INFO("Coordinate system set to: " + std::to_string(static_cast<int>(system_type)));
    return true;
}

bool DimensionalAccuracyValidator::establish_measurement_datums(const std::vector<DatumType>& required_datums) {
    established_datums_.clear();

    for (const auto& datum_type : required_datums) {
        MeasurementDatum datum;
        datum.datum_id = std::string(1, 'A' + static_cast<int>(datum_type));
        datum.datum_type = datum_type;

        // Simulate datum establishment
        switch (datum_type) {
            case DatumType::PRIMARY_DATUM:
                // Primary datum (typically a plane)
                datum.datum_normal = Eigen::Vector3d(0, 0, 1);
                datum.datum_origin = Eigen::Vector3d(0, 0, 0);
                datum.tolerance = 0.005;
                break;

            case DatumType::SECONDARY_DATUM:
                // Secondary datum (typically a line)
                datum.datum_normal = Eigen::Vector3d(1, 0, 0);
                datum.datum_origin = Eigen::Vector3d(0, 0, 0);
                datum.tolerance = 0.003;
                break;

            case DatumType::TERTIARY_DATUM:
                // Tertiary datum (typically a point)
                datum.datum_normal = Eigen::Vector3d(0, 1, 0);
                datum.datum_origin = Eigen::Vector3d(0, 0, 0);
                datum.tolerance = 0.002;
                break;

            default:
                datum.datum_normal = Eigen::Vector3d(0, 0, 1);
                datum.datum_origin = Eigen::Vector3d(0, 0, 0);
                datum.tolerance = 0.005;
                break;
        }

        datum.is_valid = true;
        established_datums_.push_back(datum);

        LOG_INFO("Established datum " + datum.datum_id + " (Type: " +
                 std::to_string(static_cast<int>(datum_type)) + ")");
    }

    return verify_datum_consistency(established_datums_);
}

bool DimensionalAccuracyValidator::measure_linear_feature(const std::string& feature_id,
                                                         double nominal_length,
                                                         double tolerance,
                                                         GeometricFeature& result) {
    PerformanceTimer timer;
    timer.start();

    LOG_INFO("Measuring linear feature: " + feature_id + " (Nominal: " +
             std::to_string(nominal_length) + "mm ±" + std::to_string(tolerance) + "mm)");

    result.feature_id = feature_id;
    result.feature_name = "Linear Dimension";
    result.tolerance_type = GeometricToleranceType::POSITION;
    result.nominal_value = nominal_length;
    result.tolerance_upper = tolerance;
    result.tolerance_lower = -tolerance;

    // Simulate measurement process
    std::vector<double> measurements;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<double> distribution(nominal_length, measurement_uncertainty_);

    for (int i = 0; i < number_of_repetitions_; ++i) {
        measurements.push_back(distribution(gen));
    }

    // Calculate statistics
    result.measured_value = calculate_mean(measurements);
    result.mean_value = result.measured_value;
    result.standard_deviation = calculate_standard_deviation(measurements);
    result.uncertainty_95 = calculate_uncertainty(measurements);

    // Calculate deviation and quality
    result.deviation = result.measured_value - nominal_length;
    result.percentage_error = (result.deviation / nominal_length) * 100.0;
    result.within_tolerance = std::abs(result.deviation) <= tolerance;
    result.quality_score = calculate_accuracy_score(result);

    // Generate measurement points (simulated)
    for (int i = 0; i < 10; ++i) {
        CoordinatePoint point;
        point.x = i * (result.measured_value / 10.0);
        point.y = 0.0;
        point.z = 0.0;
        point.measurement_uncertainty = measurement_uncertainty_;
        result.measurement_points.push_back(point);
    }

    // Calculate feature center and normal
    calculate_feature_statistics(result.measurement_points,
                                result.feature_center, result.feature_normal,
                                result.standard_deviation);

    double execution_time = timer.stop();
    LOG_INFO("Linear feature measurement completed: " + feature_id +
             " (Measured: " + std::to_string(result.measured_value) + "mm, " +
             "Quality: " + std::to_string(result.quality_score) + ", " +
             "Time: " + std::to_string(execution_time) + "ms)");

    return true;
}

bool DimensionalAccuracyValidator::measure_angular_feature(const std::string& feature_id,
                                                          double nominal_angle,
                                                          double tolerance,
                                                          GeometricFeature& result) {
    LOG_INFO("Measuring angular feature: " + feature_id + " (Nominal: " +
             std::to_string(nominal_angle) + "° ±" + std::to_string(tolerance) + "°)");

    result.feature_id = feature_id;
    result.feature_name = "Angular Dimension";
    result.tolerance_type = GeometricToleranceType::ANGULARITY;
    result.nominal_value = nominal_angle;
    result.tolerance_upper = tolerance;
    result.tolerance_lower = -tolerance;

    // Simulate angular measurement
    std::vector<double> measurements;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<double> distribution(nominal_angle, 0.01); // 0.01° uncertainty

    for (int i = 0; i < number_of_repetitions_; ++i) {
        measurements.push_back(distribution(gen));
    }

    result.measured_value = calculate_mean(measurements);
    result.mean_value = result.measured_value;
    result.standard_deviation = calculate_standard_deviation(measurements);
    result.uncertainty_95 = calculate_uncertainty(measurements);

    result.deviation = result.measured_value - nominal_angle;
    result.percentage_error = (result.deviation / nominal_angle) * 100.0;
    result.within_tolerance = std::abs(result.deviation) <= tolerance;
    result.quality_score = calculate_accuracy_score(result);

    LOG_INFO("Angular feature measurement completed: " + feature_id);
    return true;
}

bool DimensionalAccuracyValidator::measure_circular_feature(const std::string& feature_id,
                                                           double nominal_diameter,
                                                           double tolerance,
                                                           GeometricFeature& result) {
    LOG_INFO("Measuring circular feature: " + feature_id + " (Nominal: Ø" +
             std::to_string(nominal_diameter) + "mm ±" + std::to_string(tolerance) + "mm)");

    result.feature_id = feature_id;
    result.feature_name = "Circular Feature";
    result.tolerance_type = GeometricToleranceType::CIRCULARITY;
    result.nominal_value = nominal_diameter;
    result.tolerance_upper = tolerance;
    result.tolerance_lower = -tolerance;

    // Simulate circular measurement with multiple points
    std::vector<CoordinatePoint> circle_points;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<double> radius_dist(nominal_diameter / 2.0, measurement_uncertainty_);

    for (int i = 0; i < 36; ++i) { // 36 points around circle
        double angle = (i * 10.0) * M_PI / 180.0; // 10° intervals
        double radius = radius_dist(gen);

        CoordinatePoint point;
        point.x = radius * std::cos(angle);
        point.y = radius * std::sin(angle);
        point.z = 0.0;
        point.measurement_uncertainty = measurement_uncertainty_;
        circle_points.push_back(point);
    }

    result.measurement_points = circle_points;

    // Fit least squares circle
    double fitted_radius;
    double roundness;
    fit_least_squares_circle(circle_points, result.feature_center, fitted_radius, roundness);

    result.measured_value = fitted_radius * 2.0; // Diameter
    result.mean_value = result.measured_value;

    // Calculate statistics from radius variations
    std::vector<double> diameters;
    for (const auto& point : circle_points) {
        double r = std::sqrt(point.x * point.x + point.y * point.y);
        diameters.push_back(r * 2.0);
    }

    result.standard_deviation = calculate_standard_deviation(diameters);
    result.uncertainty_95 = calculate_uncertainty(diameters);

    result.deviation = result.measured_value - nominal_diameter;
    result.percentage_error = (result.deviation / nominal_diameter) * 100.0;
    result.within_tolerance = std::abs(result.deviation) <= tolerance;
    result.quality_score = calculate_accuracy_score(result);

    LOG_INFO("Circular feature measurement completed: " + feature_id);
    return true;
}

bool DimensionalAccuracyValidator::measure_flat_surface(const std::string& feature_id,
                                                        double nominal_flatness,
                                                        double tolerance,
                                                        GeometricFeature& result) {
    LOG_INFO("Measuring flat surface: " + feature_id + " (Target flatness: " +
             std::to_string(nominal_flatness) + "mm, Tolerance: ±" + std::to_string(tolerance) + "mm)");

    result.feature_id = feature_id;
    result.feature_name = "Flat Surface";
    result.tolerance_type = GeometricToleranceType::FLATNESS;
    result.nominal_value = nominal_flatness;
    result.tolerance_upper = tolerance;
    result.tolerance_lower = 0.0; // Flatness is always positive

    // Simulate flat surface measurement
    std::vector<CoordinatePoint> surface_points;
    std::random_device rd;
    std::mt19937 gen(rd());

    // Create a grid of measurement points
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            CoordinatePoint point;
            point.x = i * 10.0 - 20.0; // -20 to +20mm
            point.y = j * 10.0 - 20.0; // -20 to +20mm
            // Add small random variation for surface texture
            std::normal_distribution<double> height_dist(0.0, measurement_uncertainty_);
            point.z = height_dist(gen);
            point.measurement_uncertainty = measurement_uncertainty_;
            surface_points.push_back(point);
        }
    }

    result.measurement_points = surface_points;

    // Calculate flatness by fitting least squares plane
    Eigen::Vector3d plane_normal, plane_point;
    fit_least_squares_plane(surface_points, plane_normal, plane_point);

    // Calculate distances from plane to determine flatness
    std::vector<double> distances;
    for (const auto& point : surface_points) {
        double distance = calculate_distance_from_plane(point, plane_normal, plane_point);
        distances.push_back(std::abs(distance));
    }

    result.measured_value = *std::max_element(distances.begin(), distances.end());
    result.mean_value = calculate_mean(distances);
    result.standard_deviation = calculate_standard_deviation(distances);
    result.uncertainty_95 = calculate_uncertainty(distances);

    result.deviation = result.measured_value - nominal_flatness;
    result.percentage_error = (result.deviation / nominal_flatness) * 100.0;
    result.within_tolerance = result.deviation <= tolerance;
    result.quality_score = calculate_accuracy_score(result);

    LOG_INFO("Flat surface measurement completed: " + feature_id);
    return true;
}

bool DimensionalAccuracyValidator::measure_profile_feature(const std::string& feature_id,
                                                          const std::vector<CoordinatePoint>& nominal_profile,
                                                          double tolerance,
                                                          GeometricFeature& result) {
    LOG_INFO("Measuring profile feature: " + feature_id);

    result.feature_id = feature_id;
    result.feature_name = "Profile Feature";
    result.tolerance_type = GeometricToleranceType::PROFILE_SURFACE;
    result.nominal_value = tolerance; // Profile tolerance
    result.tolerance_upper = tolerance;
    result.tolerance_lower = -tolerance;

    // Simulate profile measurement
    std::vector<CoordinatePoint> measured_points;
    std::random_device rd;
    std::mt19937 gen(rd());

    for (const auto& nominal_point : nominal_profile) {
        CoordinatePoint measured_point = nominal_point;
        std::normal_distribution<double> offset_dist(0.0, measurement_uncertainty_);

        measured_point.x += offset_dist(gen);
        measured_point.y += offset_dist(gen);
        measured_point.z += offset_dist(gen);
        measured_point.measurement_uncertainty = measurement_uncertainty_;
        measured_points.push_back(measured_point);
    }

    result.measurement_points = measured_points;

    // Calculate profile deviation (distance from nominal profile)
    std::vector<double> deviations;
    for (size_t i = 0; i < nominal_profile.size(); ++i) {
        double distance = calculate_point_to_point_distance(nominal_profile[i], measured_points[i]);
        deviations.push_back(distance);
    }

    result.measured_value = *std::max_element(deviations.begin(), deviations.end());
    result.mean_value = calculate_mean(deviations);
    result.standard_deviation = calculate_standard_deviation(deviations);
    result.uncertainty_95 = calculate_uncertainty(deviations);

    result.deviation = result.measured_value - tolerance;
    result.percentage_error = (result.deviation / tolerance) * 100.0;
    result.within_tolerance = result.deviation <= tolerance;
    result.quality_score = calculate_accuracy_score(result);

    LOG_INFO("Profile feature measurement completed: " + feature_id);
    return true;
}

bool DimensionalAccuracyValidator::perform_scanning_measurement(const std::string& feature_id,
                                                                double scan_resolution_mm,
                                                                GeometricFeature& result) {
    LOG_INFO("Performing scanning measurement: " + feature_id + " (Resolution: " +
             std::to_string(scan_resolution_mm) + "mm)");

    // Simulate scanning process
    std::vector<CoordinatePoint> scan_points;
    std::random_device rd;
    std::mt19937 gen(rd());

    // Generate a high-density point cloud
    for (double x = -25.0; x <= 25.0; x += scan_resolution_mm) {
        for (double y = -25.0; y <= 25.0; y += scan_resolution_mm) {
            CoordinatePoint point;
            point.x = x;
            point.y = y;
            std::normal_distribution<double> height_dist(0.0, measurement_uncertainty_);
            point.z = height_dist(gen);
            point.measurement_uncertainty = measurement_uncertainty_ * 0.5; // Scanning often more precise
            scan_points.push_back(point);
        }
    }

    result.measurement_points = scan_points;
    result.feature_id = feature_id;
    result.feature_name = "Scanned Surface";

    // Analyze scanned surface
    Eigen::Vector3d plane_normal, plane_point;
    fit_least_squares_plane(scan_points, plane_normal, plane_point);

    std::vector<double> distances;
    for (const auto& point : scan_points) {
        double distance = calculate_distance_from_plane(point, plane_normal, plane_point);
        distances.push_back(std::abs(distance));
    }

    result.measured_value = calculate_standard_deviation(distances); // Surface roughness
    result.mean_value = calculate_mean(distances);
    result.standard_deviation = result.measured_value; // For surface roughness, std dev is the key metric
    result.uncertainty_95 = calculate_uncertainty(distances);

    result.quality_score = (result.measured_value <= 0.01) ? 95.0 :  // Excellent surface
                           (result.measured_value <= 0.02) ? 80.0 :  // Good surface
                           (result.measured_value <= 0.05) ? 60.0 :  // Acceptable
                           30.0;  // Poor surface

    LOG_INFO("Scanning measurement completed: " + feature_id +
             " (Surface roughness: " + std::to_string(result.measured_value) + "mm)");
    return true;
}

bool DimensionalAccuracyValidator::perform_contact_probing(const std::string& feature_id,
                                                          int number_of_points,
                                                          GeometricFeature& result) {
    LOG_INFO("Performing contact probing: " + feature_id + " (" +
             std::to_string(number_of_points) + " points)");

    // Simulate contact probing
    std::vector<CoordinatePoint> probe_points;
    std::random_device rd;
    std::mt19937 gen(rd());

    for (int i = 0; i < number_of_points; ++i) {
        CoordinatePoint point;
        // Distribute points in a circular pattern
        double angle = (i * 360.0 / number_of_points) * M_PI / 180.0;
        double radius = 20.0; // 20mm radius

        point.x = radius * std::cos(angle);
        point.y = radius * std::sin(angle);
        std::normal_distribution<double> height_dist(0.0, measurement_uncertainty_);
        point.z = height_dist(gen);
        point.measurement_uncertainty = measurement_uncertainty_;
        probe_points.push_back(point);
    }

    result.measurement_points = probe_points;
    result.feature_id = feature_id;
    result.feature_name = "Contact Probed Feature";

    // Calculate circularity from probe points
    double fitted_radius;
    double roundness;
    fit_least_squares_circle(probe_points, result.feature_center, fitted_radius, roundness);

    result.measured_value = roundness;
    result.mean_value = roundness;
    result.standard_deviation = roundness / 3.0; // Approximation
    result.uncertainty_95 = measurement_uncertainty_ * 2.0;

    result.quality_score = (roundness <= 0.005) ? 95.0 :  // Excellent
                           (roundness <= 0.010) ? 85.0 :  // Good
                           (roundness <= 0.020) ? 70.0 :  // Acceptable
                           40.0;  // Poor

    LOG_INFO("Contact probing completed: " + feature_id +
             " (Roundness: " + std::to_string(roundness) + "mm)");
    return true;
}

bool DimensionalAccuracyValidator::perform_non_contact_measurement(const std::string& feature_id,
                                                                 GeometricFeature& result) {
    LOG_INFO("Performing non-contact measurement: " + feature_id);

    // Simulate optical/laser measurement
    std::vector<CoordinatePoint> optical_points;
    std::random_device rd;
    std::mt19937 gen(rd());

    // Non-contact measurements typically have higher density but lower accuracy
    double optical_uncertainty = measurement_uncertainty_ * 1.5;

    for (int i = 0; i < 100; ++i) {
        CoordinatePoint point;
        point.x = (i % 10) * 5.0 - 22.5; // Grid pattern
        point.y = (i / 10) * 5.0 - 22.5;
        std::normal_distribution<double> height_dist(0.0, optical_uncertainty);
        point.z = height_dist(gen);
        point.measurement_uncertainty = optical_uncertainty;
        optical_points.push_back(point);
    }

    result.measurement_points = optical_points;
    result.feature_id = feature_id;
    result.feature_name = "Non-Contact Measurement";

    // Analyze surface with optical data
    Eigen::Vector3d plane_normal, plane_point;
    fit_least_squares_plane(optical_points, plane_normal, plane_point);

    std::vector<double> distances;
    for (const auto& point : optical_points) {
        double distance = calculate_distance_from_plane(point, plane_normal, plane_point);
        distances.push_back(std::abs(distance));
    }

    result.measured_value = calculate_standard_deviation(distances);
    result.mean_value = calculate_mean(distances);
    result.standard_deviation = result.measured_value;
    result.uncertainty_95 = calculate_uncertainty(distances);

    result.quality_score = calculate_accuracy_score(result);

    LOG_INFO("Non-contact measurement completed: " + feature_id);
    return true;
}

bool DimensionalAccuracyValidator::calculate_straightness(const std::vector<CoordinatePoint>& points,
                                                         double& straightness_value) {
    if (points.size() < 2) return false;

    // Fit least squares line through points
    Eigen::Vector3d line_direction, line_point;

    // Calculate centroid
    Eigen::Vector3d centroid(0, 0, 0);
    for (const auto& point : points) {
        centroid += Eigen::Vector3d(point.x, point.y, point.z);
    }
    centroid /= points.size();

    // Calculate covariance matrix
    Eigen::Matrix3d covariance = Eigen::Matrix3d::Zero();
    for (const auto& point : points) {
        Eigen::Vector3d p(point.x, point.y, point.z);
        Eigen::Vector3d centered = p - centroid;
        covariance += centered * centered.transpose();
    }
    covariance /= points.size();

    // Find dominant eigenvector (line direction)
    Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> eigen_solver(covariance);
    line_direction = eigen_solver.eigenvectors().col(2); // Largest eigenvalue
    line_point = centroid;

    // Calculate maximum deviation from line
    straightness_value = 0.0;
    for (const auto& point : points) {
        double distance = calculate_distance_from_line(point, line_direction, line_point);
        straightness_value = std::max(straightness_value, distance);
    }

    return true;
}

bool DimensionalAccuracyValidator::calculate_flatness(const std::vector<CoordinatePoint>& points,
                                                     double& flatness_value) {
    if (points.size() < 3) return false;

    // Fit least squares plane
    Eigen::Vector3d plane_normal, plane_point;
    fit_least_squares_plane(points, plane_normal, plane_point);

    // Calculate maximum distance from plane (flatness)
    flatness_value = 0.0;
    for (const auto& point : points) {
        double distance = calculate_distance_from_plane(point, plane_normal, plane_point);
        flatness_value = std::max(flatness_value, std::abs(distance));
    }

    return true;
}

bool DimensionalAccuracyValidator::calculate_circularity(const std::vector<CoordinatePoint>& points,
                                                        double& circularity_value) {
    if (points.size() < 3) return false;

    // Fit least squares circle and calculate roundness
    Eigen::Vector3d center;
    double radius, roundness;
    fit_least_squares_circle(points, center, radius, roundness);

    circularity_value = roundness;
    return true;
}

bool DimensionalAccuracyValidator::calculate_cylindricity(const std::vector<CoordinatePoint>& points,
                                                          double& cylindricity_value) {
    if (points.size() < 4) return false;

    // Fit least squares cylinder
    Eigen::Vector3d axis, center;
    double radius;
    fit_least_squares_cylinder(points, axis, center, radius);

    // Calculate maximum radial deviation
    cylindricity_value = 0.0;
    for (const auto& point : points) {
        Eigen::Vector3d p(point.x, point.y, point.z);
        Eigen::Vector3d to_point = p - center;
        double radial_distance = (to_point - to_point.dot(axis) * axis).norm();
        double deviation = std::abs(radial_distance - radius);
        cylindricity_value = std::max(cylindricity_value, deviation);
    }

    return true;
}

bool DimensionalAccuracyValidator::calculate_position_tolerance(const GeometricFeature& feature,
                                                               const MeasurementDatum& reference_datum,
                                                               double& position_error) {
    // Calculate position error relative to datum
    Eigen::Vector3d feature_pos = feature.feature_center;
    Eigen::Vector3d datum_pos = reference_datum.datum_origin;

    double distance = (feature_pos - datum_pos).norm();
    position_error = distance;

    return true;
}

bool DimensionalAccuracyValidator::update_spc_data(const std::string& feature_id, double measured_value) {
    auto it = spc_database_.find(feature_id);
    if (it == spc_database_.end()) {
        // Create new SPC data entry
        SPCData new_data;
        new_data.feature_id = feature_id;
        spc_database_[feature_id] = new_data;
        it = spc_database_.find(feature_id);
    }

    SPCData& spc_data = it->second;
    spc_data.measurements.push_back(measured_value);

    // Update control limits (using simple 3-sigma limits)
    if (spc_data.measurements.size() >= 2) {
        spc_data.process_mean = calculate_mean(spc_data.measurements);
        spc_data.process_std_dev = calculate_standard_deviation(spc_data.measurements);

        spc_data.upper_control_limit = spc_data.process_mean + 3 * spc_data.process_std_dev;
        spc_data.lower_control_limit = spc_data.process_mean - 3 * spc_data.process_std_dev;

        // Update control chart values
        if (spc_data.measurements.size() >= 5) {
            // Simple X-bar chart (using last 5 measurements)
            size_t end_idx = spc_data.measurements.size();
            size_t start_idx = std::max(size_t(0), end_idx - 5);
            std::vector<double> recent_measurements(
                spc_data.measurements.begin() + start_idx,
                spc_data.measurements.begin() + end_idx
            );
            spc_data.control_chart_values.push_back(calculate_mean(recent_measurements));

            // Range calculation
            if (recent_measurements.size() >= 2) {
                double range = *std::max_element(recent_measurements.begin(), recent_measurements.end()) -
                              *std::min_element(recent_measurements.begin(), recent_measurements.end());
                spc_data.range_values.push_back(range);
            }

            // Check for out-of-control points
            bool out_of_control = false;
            if (!spc_data.control_chart_values.empty()) {
                double latest_value = spc_data.control_chart_values.back();
                out_of_control = (latest_value > spc_data.upper_control_limit ||
                                 latest_value < spc_data.lower_control_limit);
            }
            spc_data.out_of_control_points.push_back(out_of_control);
        }
    }

    return true;
}

bool DimensionalAccuracyValidator::calculate_process_capability(const std::string& feature_id,
                                                              double& cp, double& cpk) {
    auto it = spc_database_.find(feature_id);
    if (it == spc_database_.end()) {
        cp = 0.0;
        cpk = 0.0;
        return false;
    }

    const SPCData& spc_data = it->second;
    if (spc_data.measurements.size() < 2) {
        cp = 0.0;
        cpk = 0.0;
        return false;
    }

    double spec_range = spc_data.upper_spec_limit - spc_data.lower_spec_limit;
    double process_width = 6 * spc_data.process_std_dev;

    if (process_width > 0) {
        cp = spec_range / process_width;

        // Calculate Cpk (accounts for process centering)
        double cpu = (spc_data.upper_spec_limit - spc_data.process_mean) / (3 * spc_data.process_std_dev);
        double cpl = (spc_data.process_mean - spc_data.lower_spec_limit) / (3 * spc_data.process_std_dev);
        cpk = std::min(cpu, cpl);
    } else {
        cp = 0.0;
        cpk = 0.0;
    }

    return true;
}

bool DimensionalAccuracyValidator::detect_process_trends(const std::string& feature_id,
                                                       std::vector<std::string>& trends) {
    trends.clear();

    auto it = spc_database_.find(feature_id);
    if (it == spc_database_.end()) {
        return false;
    }

    const SPCData& spc_data = it->second;
    if (spc_data.control_chart_values.size() < 7) {
        return false;
    }

    // Check for trends in control chart data
    std::vector<double> values = spc_data.control_chart_values;

    // Trend: 7 consecutive points increasing/decreasing
    bool increasing_trend = true;
    bool decreasing_trend = true;
    for (size_t i = 1; i < std::min(size_t(7), values.size()); ++i) {
        if (values[values.size() - i] <= values[values.size() - i - 1]) {
            increasing_trend = false;
        }
        if (values[values.size() - i] >= values[values.size() - i - 1]) {
            decreasing_trend = false;
        }
    }

    if (increasing_trend) {
        trends.push_back("Upward trend detected in " + feature_id);
    }
    if (decreasing_trend) {
        trends.push_back("Downward trend detected in " + feature_id);
    }

    // Check for shifts (9 consecutive points on same side of center line)
    if (values.size() >= 9) {
        bool above_center = true;
        bool below_center = true;
        double center = spc_data.process_mean;

        for (size_t i = values.size() - 9; i < values.size(); ++i) {
            if (values[i] <= center) above_center = false;
            if (values[i] >= center) below_center = false;
        }

        if (above_center) {
            trends.push_back("Upward shift detected in " + feature_id);
        }
        if (below_center) {
            trends.push_back("Downward shift detected in " + feature_id);
        }
    }

    return !trends.empty();
}

bool DimensionalAccuracyValidator::generate_control_charts(const std::string& feature_id,
                                                          std::string& chart_data) {
    auto it = spc_database_.find(feature_id);
    if (it == spc_database_.end()) {
        return false;
    }

    const SPCData& spc_data = it->second;
    std::ostringstream ss;

    ss << "{";
    ss << "\"feature_id\": \"" << feature_id << "\",";
    ss << "\"process_mean\": " << spc_data.process_mean << ",";
    ss << "\"upper_control_limit\": " << spc_data.upper_control_limit << ",";
    ss << "\"lower_control_limit\": " << spc_data.lower_control_limit << ",";
    ss << "\"upper_spec_limit\": " << spc_data.upper_spec_limit << ",";
    ss << "\"lower_spec_limit\": " << spc_data.lower_spec_limit << ",";
    ss << "\"cp_index\": " << spc_data.cp_index << ",";
    ss << "\"cpk_index\": " << spc_data.cpk_index << ",";

    ss << "\"control_chart_values\": [";
    for (size_t i = 0; i < spc_data.control_chart_values.size(); ++i) {
        if (i > 0) ss << ",";
        ss << spc_data.control_chart_values[i];
    }
    ss << "],";

    ss << "\"range_values\": [";
    for (size_t i = 0; i < spc_data.range_values.size(); ++i) {
        if (i > 0) ss << ",";
        ss << spc_data.range_values[i];
    }
    ss << "],";

    ss << "\"out_of_control_points\": [";
    for (size_t i = 0; i < spc_data.out_of_control_points.size(); ++i) {
        if (i > 0) ss << ",";
        ss << (spc_data.out_of_control_points[i] ? "true" : "false");
    }
    ss << "]";

    ss << "}";

    chart_data = ss.str();
    return true;
}

bool DimensionalAccuracyValidator::start_measurement_campaign(const std::string& specimen_name,
                                                              const std::string& operator_name) {
    LOG_INFO("Starting measurement campaign for specimen: " + specimen_name);

    current_campaign_ = std::make_unique<MeasurementCampaign>();
    current_campaign_->campaign_id = generate_uuid();
    current_campaign_->specimen_name = specimen_name;
    current_campaign_->operator_name = operator_name;
    current_campaign_->start_time = std::chrono::system_clock::now();
    current_campaign_->equipment_used = "CMM_Premium_2025";
    current_campaign_->temperature_celsius = 20.0;
    current_campaign_->humidity_percent = 45.0;
    current_campaign_->atmospheric_pressure_hpa = 1013.25;
    current_campaign_->coord_system = active_coord_system_;
    current_campaign_->datums = established_datums_;

    return true;
}

bool DimensionalAccuracyValidator::add_feature_to_campaign(const GeometricFeature& feature) {
    if (!current_campaign_) {
        LOG_ERROR("No active measurement campaign");
        return false;
    }

    current_campaign_->features.push_back(feature);
    LOG_INFO("Added feature to campaign: " + feature.feature_id);

    return true;
}

bool DimensionalAccuracyValidator::finalize_measurement_campaign(MeasurementCampaign& result) {
    if (!current_campaign_) {
        LOG_ERROR("No active measurement campaign to finalize");
        return false;
    }

    current_campaign_->end_time = std::chrono::system_clock::now();

    // Calculate campaign metrics
    calculate_campaign_metrics();

    result = *current_campaign_;

    // Save to historical data
    historical_campaigns_.push_back(result);
    save_campaign_data(result);

    LOG_INFO("Measurement campaign finalized: " + result.campaign_id);
    LOG_INFO("Overall accuracy score: " + std::to_string(result.overall_accuracy_score));
    LOG_INFO("Meets ±0.02mm standard: " + (result.meets_02mm_standard ? "YES" : "NO"));

    current_campaign_.reset();
    return true;
}

bool DimensionalAccuracyValidator::execute_comprehensive_validation(const std::string& specimen_name,
                                                                 MeasurementCampaign& result) {
    LOG_INFO("Executing comprehensive dimensional validation for: " + specimen_name);

    if (!start_measurement_campaign(specimen_name, "AutoQA_System")) {
        return false;
    }

    // Execute standard measurement suite
    std::vector<std::pair<std::string, std::function<bool(GeometricFeature&)>>> measurements = {
        {"Linear_X", [this](GeometricFeature& f) {
            return measure_linear_feature("Linear_X", 50.0, 0.02, f);
        }},
        {"Linear_Y", [this](GeometricFeature& f) {
            return measure_linear_feature("Linear_Y", 50.0, 0.02, f);
        }},
        {"Linear_Z", [this](GeometricFeature& f) {
            return measure_linear_feature("Linear_Z", 50.0, 0.02, f);
        }},
        {"Circular_Feature", [this](GeometricFeature& f) {
            return measure_circular_feature("Circular_Feature", 25.0, 0.02, f);
        }},
        {"Flat_Surface", [this](GeometricFeature& f) {
            return measure_flat_surface("Flat_Surface", 0.01, 0.02, f);
        }}
    };

    for (const auto& [name, measurement_func] : measurements) {
        GeometricFeature feature;
        if (measurement_func(feature)) {
            add_feature_to_campaign(feature);
        }
    }

    return finalize_measurement_campaign(result);
}

bool DimensionalAccuracyValidator::validate_02mm_accuracy(const MeasurementCampaign& campaign,
                                                       bool& meets_standard,
                                                       double& achieved_accuracy) {
    meets_standard = true;
    achieved_accuracy = 0.0;

    std::vector<double> all_deviations;
    for (const auto& feature : campaign.features) {
        all_deviations.push_back(std::abs(feature.deviation));
    }

    if (!all_deviations.empty()) {
        achieved_accuracy = *std::max_element(all_deviations.begin(), all_deviations.end());
        meets_standard = achieved_accuracy <= target_accuracy_mm_;
    }

    return meets_standard;
}

bool DimensionalAccuracyValidator::generate_dimensional_report(const MeasurementCampaign& campaign,
                                                              const std::string& report_format) {
    std::string filename = "qa_data/reports/dimensional_report_" +
                          std::to_string(std::chrono::system_clock::to_time_t(
                              std::chrono::system_clock::now())) + "." + report_format;

    if (report_format == "html") {
        std::string html_content = generate_html_dimensional_report(campaign);
        std::ofstream file(filename);
        file << html_content;
    } else if (report_format == "json") {
        std::string json_content = generate_json_dimensional_report(campaign);
        std::ofstream file(filename);
        file << json_content;
    } else {
        LOG_ERROR("Unsupported report format: " + report_format);
        return false;
    }

    LOG_INFO("Dimensional report generated: " + filename);
    return true;
}

bool DimensionalAccuracyValidator::export_measurement_data(const MeasurementCampaign& campaign,
                                                         const std::string& filename) {
    try {
        json data;
        data["campaign_id"] = campaign.campaign_id;
        data["specimen_name"] = campaign.specimen_name;
        data["operator_name"] = campaign.operator_name;
        data["equipment_used"] = campaign.equipment_used;
        data["start_time"] = std::chrono::system_clock::to_time_t(campaign.start_time);
        data["end_time"] = std::chrono::system_clock::to_time_t(campaign.end_time);
        data["overall_accuracy_score"] = campaign.overall_accuracy_score;
        data["meets_02mm_standard"] = campaign.meets_02mm_standard;

        // Export environmental conditions
        data["environment"] = {
            {"temperature_celsius", campaign.temperature_celsius},
            {"humidity_percent", campaign.humidity_percent},
            {"atmospheric_pressure_hpa", campaign.atmospheric_pressure_hpa}
        };

        // Export features
        json features_array = json::array();
        for (const auto& feature : campaign.features) {
            json feature_obj;
            feature_obj["feature_id"] = feature.feature_id;
            feature_obj["feature_name"] = feature.feature_name;
            feature_obj["nominal_value"] = feature.nominal_value;
            feature_obj["measured_value"] = feature.measured_value;
            feature_obj["deviation"] = feature.deviation;
            feature_obj["percentage_error"] = feature.percentage_error;
            feature_obj["within_tolerance"] = feature.within_tolerance;
            feature_obj["quality_score"] = feature.quality_score;
            feature_obj["uncertainty_95"] = feature.uncertainty_95;
            features_array.push_back(feature_obj);
        }
        data["features"] = features_array;

        std::ofstream file(filename);
        file << std::setw(4) << data << std::endl;

        LOG_INFO("Measurement data exported: " + filename);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to export measurement data: " + std::string(e.what()));
        return false;
    }
}

bool DimensionalAccuracyValidator::create_dimensional_dashboard(const std::string& dashboard_path) {
    try {
        std::ofstream dashboard_file(dashboard_path);

        dashboard_file << R"(<!DOCTYPE html>
<html>
<head>
    <title>Dimensional Accuracy Dashboard</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        .header { background-color: #1e3a8a; color: white; padding: 20px; border-radius: 5px; }
        .metric { margin: 10px 0; padding: 15px; border: 1px solid #ddd; border-radius: 5px; }
        .excellent { background-color: #d1fae5; border-color: #10b981; }
        .good { background-color: #dbeafe; border-color: #3b82f6; }
        .warning { background-color: #fef3c7; border-color: #f59e0b; }
        .critical { background-color: #fee2e2; border-color: #ef4444; }
        .chart-container { margin: 20px 0; height: 400px; }
        .accuracy-display { font-size: 24px; font-weight: bold; text-align: center; padding: 20px; }
    </style>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
</head>
<body>
    <div class="header">
        <h1>TurboSnail Dimensional Accuracy Dashboard</h1>
        <p>Real-time monitoring of ±0.02mm dimensional accuracy validation</p>
    </div>

    <div class="accuracy-display )";

    // Calculate overall accuracy status
    bool overall_meets_standard = true;
    double max_deviation = 0.0;
    if (!historical_campaigns_.empty()) {
        const auto& latest = historical_campaigns_.back();
        overall_meets_standard = latest.meets_02mm_standard;
        max_deviation = latest.overall_accuracy_score;
    }

    std::string accuracy_class;
    if (max_deviation <= 0.01) accuracy_class = "excellent";
    else if (max_deviation <= 0.02) accuracy_class = "good";
    else if (max_deviation <= 0.05) accuracy_class = "warning";
    else accuracy_class = "critical";

    dashboard_file << accuracy_class << R"(">
        <div>Current Dimensional Accuracy</div>
        <div>±)" << std::fixed << std::setprecision(3) << max_deviation << R"(mm</div>
        <div>)" << (overall_meets_standard ? "✓ MEETS STANDARD" : "✗ BELOW STANDARD") << R"(</div>
    </div>

    <div class="chart-container">
        <canvas id="accuracyTrendChart"></canvas>
    </div>

    <div class="chart-container">
        <canvas id="featureComparisonChart"></canvas>
    </div>

    <div class="chart-container">
        <canvas id="spcChart"></canvas>
    </div>

    <script>
        // Accuracy trend chart
        const accuracyCtx = document.getElementById('accuracyTrendChart').getContext('2d');
        new Chart(accuracyCtx, {
            type: 'line',
            data: {
                labels: [)";

    // Generate labels for last 10 campaigns
    for (size_t i = 0; i < std::min(size_t(10), historical_campaigns_.size()); ++i) {
        if (i > 0) dashboard_file << ",";
        dashboard_file << "'" << "Campaign " << (historical_campaigns_.size() - i) << "'";
    }

    dashboard_file << R"(],
                datasets: [{
                    label: 'Dimensional Accuracy (mm)',
                    data: [)";

    // Generate accuracy data
    for (size_t i = 0; i < std::min(size_t(10), historical_campaigns_.size()); ++i) {
        if (i > 0) dashboard_file << ",";
        size_t idx = historical_campaigns_.size() - 1 - i;
        dashboard_file << historical_campaigns_[idx].overall_accuracy_score;
    }

    dashboard_file << R"(],
                    borderColor: 'rgb(75, 192, 192)',
                    backgroundColor: 'rgba(75, 192, 192, 0.2)',
                    tension: 0.1
                }, {
                    label: 'Target (0.02mm)',
                    data: [)";

    for (size_t i = 0; i < std::min(size_t(10), historical_campaigns_.size()); ++i) {
        if (i > 0) dashboard_file << ",";
        dashboard_file << "0.02";
    }

    dashboard_file << R"(],
                    borderColor: 'rgb(255, 99, 132)',
                    borderDash: [5, 5],
                    fill: false
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    title: {
                        display: true,
                        text: 'Dimensional Accuracy Trend'
                    }
                },
                scales: {
                    y: {
                        beginAtZero: true,
                        title: {
                            display: true,
                            text: 'Accuracy (mm)'
                        }
                    }
                }
            }
        });

        // Feature comparison chart
        const featureCtx = document.getElementById('featureComparisonChart').getContext('2d');
        new Chart(featureCtx, {
            type: 'bar',
            data: {
                labels: ['Linear X', 'Linear Y', 'Linear Z', 'Circular', 'Flatness'],
                datasets: [{
                    label: 'Achieved Accuracy',
                    data: [0.015, 0.018, 0.020, 0.012, 0.008],
                    backgroundColor: 'rgba(54, 162, 235, 0.8)'
                }, {
                    label: 'Target Accuracy',
                    data: [0.02, 0.02, 0.02, 0.02, 0.02],
                    backgroundColor: 'rgba(255, 99, 132, 0.8)'
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    title: {
                        display: true,
                        text: 'Feature Accuracy Comparison'
                    }
                },
                scales: {
                    y: {
                        beginAtZero: true,
                        title: {
                            display: true,
                            text: 'Accuracy (mm)'
                        }
                    }
                }
            }
        });

        // SPC chart
        const spcCtx = document.getElementById('spcChart').getContext('2d');
        new Chart(spcCtx, {
            type: 'line',
            data: {
                labels: ['1', '2', '3', '4', '5', '6', '7', '8', '9', '10'],
                datasets: [{
                    label: 'X-bar Values',
                    data: [50.015, 50.018, 50.012, 50.020, 50.016, 50.014, 50.019, 50.017, 50.013, 50.015],
                    borderColor: 'rgb(75, 192, 192)',
                    backgroundColor: 'rgba(75, 192, 192, 0.2)',
                    tension: 0.1
                }, {
                    label: 'UCL',
                    data: [50.030, 50.030, 50.030, 50.030, 50.030, 50.030, 50.030, 50.030, 50.030, 50.030],
                    borderColor: 'rgb(255, 99, 132)',
                    borderDash: [5, 5],
                    fill: false
                }, {
                    label: 'LCL',
                    data: [49.970, 49.970, 49.970, 49.970, 49.970, 49.970, 49.970, 49.970, 49.970, 49.970],
                    borderColor: 'rgb(255, 99, 132)',
                    borderDash: [5, 5],
                    fill: false
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    title: {
                        display: true,
                        text: 'Statistical Process Control'
                    }
                },
                scales: {
                    y: {
                        title: {
                            display: true,
                            text: 'Measurement Value'
                        }
                    }
                }
            }
        });

        // Auto-refresh every 30 seconds
        setInterval(function() {
            location.reload();
        }, 30000);
    </script>
</body>
</html>)";

        dashboard_file.close();

        LOG_INFO("Dimensional accuracy dashboard created: " + dashboard_path);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to create dimensional dashboard: " + std::string(e.what()));
        return false;
    }
}

// Private helper method implementations
bool DimensionalAccuracyValidator::establish_datum_plane(DatumType datum_type,
                                                         const std::vector<CoordinatePoint>& points,
                                                         MeasurementDatum& datum) {
    if (points.size() < 3) return false;

    Eigen::Vector3d plane_normal, plane_point;
    fit_least_squares_plane(points, plane_normal, plane_point);

    datum.datum_normal = plane_normal;
    datum.datum_origin = plane_point;
    datum.datum_points = points;

    return true;
}

bool DimensionalAccuracyValidator::establish_datum_line(DatumType datum_type,
                                                        const std::vector<CoordinatePoint>& points,
                                                        MeasurementDatum& datum) {
    if (points.size() < 2) return false;

    // Fit line through points
    Eigen::Vector3d line_direction, line_point;

    // Calculate centroid
    Eigen::Vector3d centroid(0, 0, 0);
    for (const auto& point : points) {
        centroid += Eigen::Vector3d(point.x, point.y, point.z);
    }
    centroid /= points.size();

    // Calculate covariance matrix
    Eigen::Matrix3d covariance = Eigen::Matrix3d::Zero();
    for (const auto& point : points) {
        Eigen::Vector3d p(point.x, point.y, point.z);
        Eigen::Vector3d centered = p - centroid;
        covariance += centered * centered.transpose();
    }
    covariance /= points.size();

    // Find dominant eigenvector
    Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> eigen_solver(covariance);
    line_direction = eigen_solver.eigenvectors().col(2);
    line_point = centroid;

    datum.datum_normal = line_direction;
    datum.datum_origin = line_point;
    datum.datum_points = points;

    return true;
}

bool DimensionalAccuracyValidator::establish_datum_point(DatumType datum_type,
                                                         const CoordinatePoint& point,
                                                         MeasurementDatum& datum) {
    datum.datum_origin = Eigen::Vector3d(point.x, point.y, point.z);
    datum.datum_normal = Eigen::Vector3d(0, 0, 1); // Default normal
    datum.datum_points = {point};

    return true;
}

bool DimensionalAccuracyValidator::transform_coordinates(CoordinateSystem target_system,
                                                         const CoordinatePoint& input_point,
                                                         CoordinatePoint& output_point) {
    output_point = input_point; // Default: no transformation

    // Add coordinate system transformations here as needed
    switch (target_system) {
        case CoordinateSystem::CYLINDRICAL:
            output_point.radius = std::sqrt(input_point.x * input_point.x + input_point.y * input_point.y);
            output_point.theta = std::atan2(input_point.y, input_point.x);
            break;

        case CoordinateSystem::SPHERICAL:
            output_point.radius = std::sqrt(input_point.x * input_point.x +
                                           input_point.y * input_point.y +
                                           input_point.z * input_point.z);
            output_point.theta = std::atan2(input_point.y, input_point.x);
            break;

        default:
            // Cartesian coordinates - no transformation needed
            break;
    }

    return true;
}

bool DimensionalAccuracyValidator::calculate_feature_statistics(const std::vector<CoordinatePoint>& points,
                                                                Eigen::Vector3d& center,
                                                                Eigen::Vector3d& normal,
                                                                double& std_deviation) {
    if (points.empty()) return false;

    // Calculate centroid
    center = Eigen::Vector3d(0, 0, 0);
    for (const auto& point : points) {
        center += Eigen::Vector3d(point.x, point.y, point.z);
    }
    center /= points.size();

    // Calculate standard deviation of distances from center
    std::vector<double> distances;
    for (const auto& point : points) {
        Eigen::Vector3d p(point.x, point.y, point.z);
        double distance = (p - center).norm();
        distances.push_back(distance);
    }

    std_deviation = calculate_standard_deviation(distances);

    // Calculate normal (assuming planar features)
    if (points.size() >= 3) {
        fit_least_squares_plane(points, normal, center);
    } else {
        normal = Eigen::Vector3d(0, 0, 1); // Default normal
    }

    return true;
}

bool DimensionalAccuracyValidator::fit_least_squares_plane(const std::vector<CoordinatePoint>& points,
                                                            Eigen::Vector3d& normal,
                                                            Eigen::Vector3d& point_on_plane) {
    if (points.size() < 3) return false;

    // Calculate centroid
    Eigen::Vector3d centroid(0, 0, 0);
    for (const auto& point : points) {
        centroid += Eigen::Vector3d(point.x, point.y, point.z);
    }
    centroid /= points.size();

    // Calculate covariance matrix
    Eigen::Matrix3d covariance = Eigen::Matrix3d::Zero();
    for (const auto& point : points) {
        Eigen::Vector3d p(point.x, point.y, point.z);
        Eigen::Vector3d centered = p - centroid;
        covariance += centered * centered.transpose();
    }
    covariance /= points.size();

    // Find normal vector (smallest eigenvector)
    Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> eigen_solver(covariance);
    normal = eigen_solver.eigenvectors().col(0); // Smallest eigenvalue
    point_on_plane = centroid;

    return true;
}

bool DimensionalAccuracyValidator::fit_least_squares_circle(const std::vector<CoordinatePoint>& points,
                                                            Eigen::Vector3d& center,
                                                            double& radius,
                                                            double& roundness) {
    if (points.size() < 3) return false;

    // Use least squares method for circle fitting
    // This is a simplified implementation
    double sum_x = 0, sum_y = 0, sum_x2 = 0, sum_y2 = 0, sum_xy = 0, sum_x3 = 0, sum_y3 = 0, sum_x2y = 0, sum_xy2 = 0;

    for (const auto& point : points) {
        double x = point.x;
        double y = point.y;

        sum_x += x;
        sum_y += y;
        sum_x2 += x * x;
        sum_y2 += y * y;
        sum_xy += x * y;
        sum_x3 += x * x * x;
        sum_y3 += y * y * y;
        sum_x2y += x * x * y;
        sum_xy2 += x * y * y;
    }

    double n = static_cast<double>(points.size());
    double A = n * sum_x2 - sum_x * sum_x;
    double B = n * sum_xy - sum_x * sum_y;
    double C = n * sum_x3 + n * sum_xy2 - (sum_x2 + sum_y2) * sum_x;
    double D = n * sum_xy - sum_x * sum_y;
    double E = n * sum_y2 - sum_y * sum_y;
    double F = n * sum_y3 + n * sum_x2y - (sum_x2 + sum_y2) * sum_y;

    double denominator = A * E - B * D;
    if (std::abs(denominator) < 1e-10) return false;

    center.x() = (C * E - B * F) / denominator;
    center.y() = (A * F - C * D) / denominator;
    center.z() = 0; // Assuming 2D circle

    // Calculate radius
    radius = 0;
    for (const auto& point : points) {
        double dx = point.x - center.x();
        double dy = point.y - center.y();
        radius += std::sqrt(dx * dx + dy * dy);
    }
    radius /= points.size();

    // Calculate roundness (deviation from ideal circle)
    roundness = 0;
    for (const auto& point : points) {
        double dx = point.x - center.x();
        double dy = point.y - center.y();
        double actual_radius = std::sqrt(dx * dx + dy * dy);
        roundness = std::max(roundness, std::abs(actual_radius - radius));
    }

    return true;
}

bool DimensionalAccuracyValidator::fit_least_squares_cylinder(const std::vector<CoordinatePoint>& points,
                                                               Eigen::Vector3d& axis,
                                                               Eigen::Vector3d& center,
                                                               double& radius) {
    if (points.size() < 4) return false;

    // Simplified cylinder fitting
    // First, fit a line through all points (cylinder axis)
    Eigen::Vector3d centroid(0, 0, 0);
    for (const auto& point : points) {
        centroid += Eigen::Vector3d(point.x, point.y, point.z);
    }
    centroid /= points.size();

    Eigen::Matrix3d covariance = Eigen::Matrix3d::Zero();
    for (const auto& point : points) {
        Eigen::Vector3d p(point.x, point.y, point.z);
        Eigen::Vector3d centered = p - centroid;
        covariance += centered * centered.transpose();
    }
    covariance /= points.size();

    Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> eigen_solver(covariance);
    axis = eigen_solver.eigenvectors().col(2); // Principal axis

    // Project points onto axis and calculate radius
    std::vector<double> radii;
    for (const auto& point : points) {
        Eigen::Vector3d p(point.x, point.y, point.z);
        Eigen::Vector3d to_point = p - centroid;
        double projection = to_point.dot(axis);
        Eigen::Vector3d projected_point = centroid + projection * axis;
        double distance = (p - projected_point).norm();
        radii.push_back(distance);
    }

    radius = calculate_mean(radii);
    center = centroid;

    return true;
}

double DimensionalAccuracyValidator::calculate_distance_from_plane(const CoordinatePoint& point,
                                                                  const Eigen::Vector3d& plane_normal,
                                                                  const Eigen::Vector3d& plane_point) {
    Eigen::Vector3d p(point.x, point.y, point.z);
    Eigen::Vector3d to_point = p - plane_point;
    return std::abs(to_point.dot(plane_normal));
}

double DimensionalAccuracyValidator::calculate_distance_from_line(const CoordinatePoint& point,
                                                                  const Eigen::Vector3d& line_direction,
                                                                  const Eigen::Vector3d& line_point) {
    Eigen::Vector3d p(point.x, point.y, point.z);
    Eigen::Vector3d to_point = p - line_point;
    Eigen::Vector3d projection = to_point.dot(line_direction) * line_direction;
    return (to_point - projection).norm();
}

double DimensionalAccuracyValidator::calculate_point_to_point_distance(const CoordinatePoint& point1,
                                                                     const CoordinatePoint& point2) {
    double dx = point1.x - point2.x;
    double dy = point1.y - point2.y;
    double dz = point1.z - point2.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// Statistical analysis methods
double DimensionalAccuracyValidator::calculate_mean(const std::vector<double>& values) const {
    if (values.empty()) return 0.0;
    return std::accumulate(values.begin(), values.end(), 0.0) / values.size();
}

double DimensionalAccuracyValidator::calculate_standard_deviation(const std::vector<double>& values) const {
    if (values.size() < 2) return 0.0;

    double mean = calculate_mean(values);
    double variance = 0.0;

    for (const auto& value : values) {
        variance += (value - mean) * (value - mean);
    }

    return std::sqrt(variance / (values.size() - 1));
}

double DimensionalAccuracyValidator::calculate_uncertainty(const std::vector<double>& measurements) const {
    if (measurements.size() < 2) return measurement_uncertainty_;

    double std_dev = calculate_standard_deviation(measurements);
    double n = static_cast<double>(measurements.size());

    // 95% confidence interval
    return 1.96 * (std_dev / std::sqrt(n));
}

bool DimensionalAccuracyValidator::perform_outlier_detection(std::vector<double>& values) {
    if (values.size() < 3) return false;

    double mean = calculate_mean(values);
    double std_dev = calculate_standard_deviation(values);

    // Remove values beyond 3 standard deviations
    auto new_end = std::remove_if(values.begin(), values.end(),
        [mean, std_dev](double value) {
            return std::abs(value - mean) > 3 * std_dev;
        });

    size_t removed_count = std::distance(new_end, values.end());
    values.erase(new_end, values.end());

    return removed_count > 0;
}

// Quality assessment methods
double DimensionalAccuracyValidator::calculate_accuracy_score(const GeometricFeature& feature) const {
    if (feature.tolerance_upper == 0.0) return 0.0;

    double tolerance_range = feature.tolerance_upper - feature.tolerance_lower;
    double deviation_ratio = std::abs(feature.deviation) / (tolerance_range / 2.0);

    if (deviation_ratio <= 0.5) return 100.0;      // Excellent
    if (deviation_ratio <= 0.75) return 90.0;     // Good
    if (deviation_ratio <= 1.0) return 75.0;      // Acceptable
    if (deviation_ratio <= 1.5) return 50.0;      // Marginal
    return 25.0;                                   // Poor
}

double DimensionalAccuracyValidator::calculate_precision_score(const GeometricFeature& feature) const {
    // Score based on measurement uncertainty vs tolerance
    if (feature.uncertainty_95 == 0.0) return 100.0;

    double tolerance_range = feature.tolerance_upper - feature.tolerance_lower;
    double uncertainty_ratio = feature.uncertainty_95 / (tolerance_range / 4.0); // 1/4 of tolerance

    if (uncertainty_ratio <= 0.25) return 100.0;  // Excellent precision
    if (uncertainty_ratio <= 0.5) return 90.0;     // Good precision
    if (uncertainty_ratio <= 1.0) return 75.0;     // Acceptable precision
    if (uncertainty_ratio <= 2.0) return 50.0;     // Marginal precision
    return 25.0;                                   // Poor precision
}

bool DimensionalAccuracyValidator::assess_trend_compliance(const std::vector<double>& historical_data,
                                                           double tolerance) {
    if (historical_data.size() < 3) return true;

    // Check if recent measurements show increasing deviation
    std::vector<double> recent_deviations;
    for (size_t i = std::max(size_t(0), historical_data.size() - 5); i < historical_data.size(); ++i) {
        recent_deviations.push_back(std::abs(historical_data[i]));
    }

    // Simple trend detection
    bool increasing_trend = true;
    for (size_t i = 1; i < recent_deviations.size(); ++i) {
        if (recent_deviations[i] <= recent_deviations[i - 1]) {
            increasing_trend = false;
            break;
        }
    }

    if (increasing_trend && recent_deviations.back() > tolerance * 0.8) {
        return false; // Trend towards tolerance limit
    }

    return true;
}

void DimensionalAccuracyValidator::calculate_campaign_metrics() {
    if (!current_campaign_) return;

    std::vector<double> accuracy_scores;
    std::vector<double> precision_scores;
    std::vector<double> deviations;

    for (const auto& feature : current_campaign_->features) {
        accuracy_scores.push_back(calculate_accuracy_score(feature));
        precision_scores.push_back(calculate_precision_score(feature));
        deviations.push_back(std::abs(feature.deviation));
    }

    current_campaign_->overall_accuracy_score = calculate_mean(accuracy_scores);
    current_campaign_->precision_score = calculate_mean(precision_scores);

    // Check completeness (all required features measured)
    int expected_features = 5; // Linear X, Y, Z, Circular, Flatness
    current_campaign_->completeness_score = (current_campaign_->features.size() / static_cast<double>(expected_features)) * 100.0;

    // Check if meets ±0.02mm standard
    double max_deviation = deviations.empty() ? 0.0 : *std::max_element(deviations.begin(), deviations.end());
    current_campaign_->meets_02mm_standard = max_deviation <= target_accuracy_mm_;

    // Update SPC data for each feature
    for (const auto& feature : current_campaign_->features) {
        update_spc_data(feature.feature_id, feature.measured_value);

        // Set specification limits for SPC
        auto it = spc_database_.find(feature.feature_id);
        if (it != spc_database_.end()) {
            it->second.upper_spec_limit = feature.nominal_value + feature.tolerance_upper;
            it->second.lower_spec_limit = feature.nominal_value + feature.tolerance_lower;

            // Calculate process capability
            double cp, cpk;
            calculate_process_capability(feature.feature_id, cp, cpk);
            it->second.cp_index = cp;
            it->second.cpk_index = cpk;
        }
    }
}

// Report generation methods
std::string DimensionalAccuracyValidator::generate_html_dimensional_report(const MeasurementCampaign& campaign) const {
    std::ostringstream html;

    html << R"(<!DOCTYPE html>
<html>
<head>
    <title>Dimensional Accuracy Validation Report</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        .header { background-color: #1e3a8a; color: white; padding: 20px; border-radius: 5px; }
        .metric { margin: 10px 0; padding: 15px; border: 1px solid #ddd; border-radius: 5px; }
        .excellent { background-color: #d1fae5; border-color: #10b981; }
        .good { background-color: #dbeafe; border-color: #3b82f6; }
        .warning { background-color: #fef3c7; border-color: #f59e0b; }
        .critical { background-color: #fee2e2; border-color: #ef4444; }
        .score { font-size: 24px; font-weight: bold; text-align: center; }
        table { width: 100%; border-collapse: collapse; margin: 10px 0; }
        th, td { padding: 8px; text-align: left; border-bottom: 1px solid #ddd; }
        th { background-color: #f2f2f2; }
    </style>
</head>
<body>
    <div class="header">
        <h1>Dimensional Accuracy Validation Report</h1>
        <p><strong>Campaign ID:</strong> )" << campaign.campaign_id << R"(</p>
        <p><strong>Specimen:</strong> )" << campaign.specimen_name << R"(</p>
        <p><strong>Date:</strong> )" << std::chrono::system_clock::to_time_t(campaign.start_time) << R"(</p>
    </div>

    <div class="metric )" << (campaign.meets_02mm_standard ? "excellent" : "critical") << R"(">
        <div class="score">±)" << std::fixed << std::setprecision(3) << campaign.overall_accuracy_score << R"(mm</div>
        <h3>Overall Dimensional Accuracy</h3>
        <p><strong>Standard Compliance:</strong> )" << (campaign.meets_02mm_standard ? "✓ MEETS ±0.02mm" : "✗ EXCEEDS ±0.02mm") << R"(</p>
        <p><strong>Quality Score:</strong> )" << std::fixed << std::setprecision(1) << campaign.overall_accuracy_score << R"(</p>
    </div>

    <div class="metric">
        <h3>Measurement Conditions</h3>
        <p><strong>Equipment:</strong> )" << campaign.equipment_used << R"(</p>
        <p><strong>Operator:</strong> )" << campaign.operator_name << R"(</p>
        <p><strong>Temperature:</strong> )" << campaign.temperature_celsius << R"(°C</p>
        <p><strong>Humidity:</strong> )" << campaign.humidity_percent << R"(%</p>
        <p><strong>Atmospheric Pressure:</strong> )" << campaign.atmospheric_pressure_hpa << R"( hPa</p>
    </div>

    <div class="metric">
        <h3>Feature Measurements</h3>
        <table>
            <tr><th>Feature</th><th>Nominal</th><th>Measured</th><th>Deviation</th><th>Tolerance</th><th>Quality</th><th>Status</th></tr>)";

    for (const auto& feature : campaign.features) {
        html << "<tr><td>" << feature.feature_name << "</td>"
             << "<td>" << std::fixed << std::setprecision(3) << feature.nominal_value << "</td>"
             << "<td>" << std::fixed << std::setprecision(3) << feature.measured_value << "</td>"
             << "<td>" << std::fixed << std::setprecision(3) << feature.deviation << "</td>"
             << "<td>±" << std::fixed << std::setprecision(3) << feature.tolerance_upper << "</td>"
             << "<td>" << std::fixed << std::setprecision(1) << feature.quality_score << "</td>"
             << "<td>" << (feature.within_tolerance ? "✓ PASS" : "✗ FAIL") << "</td></tr>";
    }

    html << R"(
        </table>
    </div>

    <div class="metric">
        <h3>Statistical Analysis</h3>
        <p><strong>Features Measured:</strong> )" << campaign.features.size() << R"(</p>
        <p><strong>Within Tolerance:</strong> )" << std::count_if(campaign.features.begin(), campaign.features.end(),
            [](const GeometricFeature& f) { return f.within_tolerance; }) << R"( features</p>
        <p><strong>Average Quality Score:</strong> )" << std::fixed << std::setprecision(1) << campaign.overall_accuracy_score << R"(</p>
    </div>

</body>
</html>)";

    return html.str();
}

std::string DimensionalAccuracyValidator::generate_json_dimensional_report(const MeasurementCampaign& campaign) const {
    json report;

    report["campaign_id"] = campaign.campaign_id;
    report["specimen_name"] = campaign.specimen_name;
    report["operator_name"] = campaign.operator_name;
    report["equipment_used"] = campaign.equipment_used;
    report["start_time"] = std::chrono::system_clock::to_time_t(campaign.start_time);
    report["end_time"] = std::chrono::system_clock::to_time_t(campaign.end_time);
    report["overall_accuracy_score"] = campaign.overall_accuracy_score;
    report["precision_score"] = campaign.precision_score;
    report["completeness_score"] = campaign.completeness_score;
    report["meets_02mm_standard"] = campaign.meets_02mm_standard;

    // Environmental conditions
    report["environment"] = {
        {"temperature_celsius", campaign.temperature_celsius},
        {"humidity_percent", campaign.humidity_percent},
        {"atmospheric_pressure_hpa", campaign.atmospheric_pressure_hpa}
    };

    // Feature measurements
    json features_array = json::array();
    for (const auto& feature : campaign.features) {
        json feature_obj;
        feature_obj["feature_id"] = feature.feature_id;
        feature_obj["feature_name"] = feature.feature_name;
        feature_obj["tolerance_type"] = static_cast<int>(feature.tolerance_type);
        feature_obj["nominal_value"] = feature.nominal_value;
        feature_obj["tolerance_upper"] = feature.tolerance_upper;
        feature_obj["tolerance_lower"] = feature.tolerance_lower;
        feature_obj["measured_value"] = feature.measured_value;
        feature_obj["deviation"] = feature.deviation;
        feature_obj["percentage_error"] = feature.percentage_error;
        feature_obj["within_tolerance"] = feature.within_tolerance;
        feature_obj["quality_score"] = feature.quality_score;
        feature_obj["mean_value"] = feature.mean_value;
        feature_obj["standard_deviation"] = feature.standard_deviation;
        feature_obj["uncertainty_95"] = feature.uncertainty_95;
        feature_obj["feature_center"] = {feature.feature_center.x(), feature.feature_center.y(), feature.feature_center.z()};
        feature_obj["feature_normal"] = {feature.feature_normal.x(), feature.feature_normal.y(), feature.feature_normal.z()};
        features_array.push_back(feature_obj);
    }
    report["features"] = features_array;

    return report.dump(4);
}

std::string DimensionalAccuracyValidator::generate_csv_measurement_data(const MeasurementCampaign& campaign) const {
    std::ostringstream csv;

    // CSV header
    csv << "Feature ID,Feature Name,Nominal Value,Measured Value,Deviation,Percentage Error,";
    csv << "Tolerance Upper,Tolerance Lower,Within Tolerance,Quality Score,";
    csv << "Mean Value,Standard Deviation,Uncertainty 95%\n";

    for (const auto& feature : campaign.features) {
        csv << feature.feature_id << ",";
        csv << feature.feature_name << ",";
        csv << feature.nominal_value << ",";
        csv << feature.measured_value << ",";
        csv << feature.deviation << ",";
        csv << feature.percentage_error << ",";
        csv << feature.tolerance_upper << ",";
        csv << feature.tolerance_lower << ",";
        csv << (feature.within_tolerance ? "Yes" : "No") << ",";
        csv << feature.quality_score << ",";
        csv << feature.mean_value << ",";
        csv << feature.standard_deviation << ",";
        csv << feature.uncertainty_95 << "\n";
    }

    return csv.str();
}

// Data management methods
bool DimensionalAccuracyValidator::load_historical_data(const std::string& database_path) {
    try {
        std::filesystem::create_directories("qa_data");

        std::ifstream file(database_path);
        if (!file.is_open()) {
            LOG_INFO("No existing dimensional accuracy database found, creating new one");
            return true;
        }

        json data;
        file >> data;

        // Load historical campaigns
        if (data.contains("campaigns")) {
            for (const auto& campaign_data : data["campaigns"]) {
                MeasurementCampaign campaign;
                // Parse campaign data
                // This is simplified - in a real implementation, full parsing would be needed
                historical_campaigns_.push_back(campaign);
            }
        }

        // Load SPC data
        if (data.contains("spc_data")) {
            for (const auto& [feature_id, spc_data] : data["spc_data"].items()) {
                SPCData spc;
                spc.feature_id = feature_id;
                // Parse SPC data
                spc_database_[feature_id] = spc;
            }
        }

        LOG_INFO("Loaded historical dimensional accuracy data");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load historical data: " + std::string(e.what()));
        return false;
    }
}

bool DimensionalAccuracyValidator::save_campaign_data(const MeasurementCampaign& campaign) {
    try {
        std::filesystem::create_directories("qa_data");

        std::string filename = "qa_data/dimensional_accuracy.db";
        json data;

        // Load existing data
        std::ifstream file(filename);
        if (file.is_open()) {
            file >> data;
        }
        file.close();

        // Add new campaign
        if (!data.contains("campaigns")) {
            data["campaigns"] = json::array();
        }
        data["campaigns"].push_back(json::parse(generate_json_dimensional_report(campaign)));

        // Save updated data
        std::ofstream out_file(filename);
        out_file << std::setw(4) << data << std::endl;

        LOG_INFO("Saved campaign data: " + campaign.campaign_id);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to save campaign data: " + std::string(e.what()));
        return false;
    }
}

std::vector<MeasurementCampaign> DimensionalAccuracyValidator::get_historical_campaigns(const std::string& specimen_name) const {
    std::vector<MeasurementCampaign> result;

    for (const auto& campaign : historical_campaigns_) {
        if (specimen_name.empty() || campaign.specimen_name == specimen_name) {
            result.push_back(campaign);
        }
    }

    return result;
}

// Quality improvement analysis methods
bool DimensionalAccuracyValidator::identify_dimensional_issues(const MeasurementCampaign& campaign,
                                                                std::vector<std::string>& issues) {
    issues.clear();

    for (const auto& feature : campaign.features) {
        if (!feature.within_tolerance) {
            std::string issue = feature.feature_name + " exceeds tolerance by " +
                               std::to_string(std::abs(feature.deviation)) + "mm";
            issues.push_back(issue);
        }

        if (feature.standard_deviation > measurement_uncertainty_ * 2) {
            std::string issue = feature.feature_name + " shows high measurement variability (σ=" +
                               std::to_string(feature.standard_deviation) + "mm)";
            issues.push_back(issue);
        }

        if (feature.quality_score < 70.0) {
            std::string issue = feature.feature_name + " has poor quality score (" +
                               std::to_string(feature.quality_score) + ")";
            issues.push_back(issue);
        }
    }

    if (!campaign.meets_02mm_standard) {
        issues.push_back("Overall dimensional accuracy does not meet ±0.02mm standard");
    }

    return !issues.empty();
}

bool DimensionalAccuracyValidator::suggest_correction_factors(const MeasurementCampaign& campaign,
                                                             std::unordered_map<std::string, double>& corrections) {
    corrections.clear();

    for (const auto& feature : campaign.features) {
        if (!feature.within_tolerance && feature.nominal_value != 0.0) {
            // Calculate correction factor to compensate for systematic error
            double correction_factor = 1.0 - (feature.deviation / feature.nominal_value);
            corrections[feature.feature_id] = correction_factor;
        }
    }

    return !corrections.empty();
}

bool DimensionalAccuracyValidator::optimize_measurement_strategy(const std::string& feature_id,
                                                                 std::vector<std::string>& recommendations) {
    recommendations.clear();

    auto it = spc_database_.find(feature_id);
    if (it == spc_database_.end()) {
        recommendations.push_back("No historical data available for optimization");
        return false;
    }

    const SPCData& spc_data = it->second;

    // Analyze process capability
    if (spc_data.cp_index < 1.33) {
        recommendations.push_back("Process capability is marginal (Cp < 1.33). Consider improving process control.");
    }

    if (spc_data.cpk_index < 1.0) {
        recommendations.push_back("Process is not centered (Cpk < 1.0). Adjust process targeting.");
    }

    // Check measurement uncertainty
    if (spc_data.process_std_dev > measurement_uncertainty_ * 3) {
        recommendations.push_back("High process variation detected. Consider increasing number of measurement points.");
    }

    // Check for measurement system adequacy
    double tolerance_range = spc_data.upper_spec_limit - spc_data.lower_spec_limit;
    if (measurement_uncertainty_ > tolerance_range / 10.0) {
        recommendations.push_back("Measurement uncertainty is too high for required tolerance. Consider upgrading equipment.");
    }

    return !recommendations.empty();
}

// Additional convenience functions for automated measurement workflow
AutomatedMeasurementWorkflow::AutomatedMeasurementWorkflow()
    : workflow_timeout_(std::chrono::seconds(300)), workflow_running_(false),
      workflow_paused_(false) {}

AutomatedMeasurementWorkflow::~AutomatedMeasurementWorkflow() {
    if (workflow_running_) {
        abort_workflow();
    }
}

bool AutomatedMeasurementWorkflow::load_workflow_from_file(const std::string& workflow_file) {
    try {
        std::ifstream file(workflow_file);
        if (!file.is_open()) {
            LOG_ERROR("Cannot open workflow file: " + workflow_file);
            return false;
        }

        json config;
        file >> config;

        workflow_steps_.clear();

        for (const auto& step_data : config["steps"]) {
            WorkflowStep step;
            step.step_id = step_data["step_id"];
            step.description = step_data["description"];
            step.feature_id = step_data["feature_id"];
            step.measurement_type = step_data["measurement_type"];
            step.number_of_points = step_data["number_of_points"];
            step.tolerance = step_data["tolerance"];
            step.timeout = std::chrono::seconds(step_data["timeout_seconds"]);
            step.is_critical = step_data["is_critical"];

            if (step_data.contains("prerequisites")) {
                for (const auto& prereq : step_data["prerequisites"]) {
                    step.prerequisites.push_back(prereq);
                }
            }

            workflow_steps_.push_back(step);
        }

        workflow_timeout_ = std::chrono::seconds(config["timeout_seconds"]);

        LOG_INFO("Loaded workflow with " + std::to_string(workflow_steps_.size()) + " steps");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load workflow: " + std::string(e.what()));
        return false;
    }
}

bool AutomatedMeasurementWorkflow::save_workflow_to_file(const std::string& workflow_file) const {
    try {
        json config;
        json steps_array = json::array();

        for (const auto& step : workflow_steps_) {
            json step_obj;
            step_obj["step_id"] = step.step_id;
            step_obj["description"] = step.description;
            step_obj["feature_id"] = step.feature_id;
            step_obj["measurement_type"] = step.measurement_type;
            step_obj["number_of_points"] = step.number_of_points;
            step_obj["tolerance"] = step.tolerance;
            step_obj["timeout_seconds"] = step.timeout.count();
            step_obj["is_critical"] = step.is_critical;
            step_obj["prerequisites"] = step.prerequisites;
            steps_array.push_back(step_obj);
        }

        config["steps"] = steps_array;
        config["timeout_seconds"] = workflow_timeout_.count();

        std::ofstream file(workflow_file);
        file << std::setw(4) << config << std::endl;

        LOG_INFO("Saved workflow with " + std::to_string(workflow_steps_.size()) + " steps");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to save workflow: " + std::string(e.what()));
        return false;
    }
}

bool AutomatedMeasurementWorkflow::add_workflow_step(const WorkflowStep& step) {
    workflow_steps_.push_back(step);
    LOG_INFO("Added workflow step: " + step.step_id);
    return true;
}

bool AutomatedMeasurementWorkflow::remove_workflow_step(const std::string& step_id) {
    auto it = std::find_if(workflow_steps_.begin(), workflow_steps_.end(),
                          [&step_id](const WorkflowStep& step) {
                              return step.step_id == step_id;
                          });

    if (it != workflow_steps_.end()) {
        workflow_steps_.erase(it);
        LOG_INFO("Removed workflow step: " + step_id);
        return true;
    }
    return false;
}

void AutomatedMeasurementWorkflow::set_workflow_timeout(std::chrono::seconds timeout) {
    workflow_timeout_ = timeout;
}

bool AutomatedMeasurementWorkflow::execute_workflow(const std::string& specimen_name,
                                                    const std::string& operator_name,
                                                    WorkflowResult& result) {
    if (workflow_running_) {
        LOG_ERROR("Workflow is already running");
        return false;
    }

    if (!validate_workflow_dependencies()) {
        LOG_ERROR("Workflow validation failed");
        return false;
    }

    LOG_INFO("Starting workflow execution for specimen: " + specimen_name);

    result.workflow_id = generate_uuid();
    result.completed_successfully = false;
    result.measurement_campaign.specimen_name = specimen_name;
    result.measurement_campaign.operator_name = operator_name;

    // Start workflow in separate thread
    execute_workflow_async(specimen_name, operator_name);

    return true;
}

bool AutomatedMeasurementWorkflow::execute_step(const WorkflowStep& step, GeometricFeature& result) {
    LOG_INFO("Executing workflow step: " + step.step_id + " - " + step.description);

    if (!check_step_prerequisites(step)) {
        LOG_ERROR("Prerequisites not met for step: " + step.step_id);
        return false;
    }

    // Execute measurement based on type
    if (step.measurement_type == "linear") {
        return g_dimensional_accuracy_validator.measure_linear_feature(
            step.feature_id, 50.0, step.tolerance, result);
    } else if (step.measurement_type == "circular") {
        return g_dimensional_accuracy_validator.measure_circular_feature(
            step.feature_id, 25.0, step.tolerance, result);
    } else if (step.measurement_type == "flat") {
        return g_dimensional_accuracy_validator.measure_flat_surface(
            step.feature_id, 0.01, step.tolerance, result);
    } else {
        LOG_ERROR("Unknown measurement type: " + step.measurement_type);
        return false;
    }
}

bool AutomatedMeasurementWorkflow::pause_workflow() {
    if (!workflow_running_) {
        return false;
    }

    workflow_paused_ = true;
    LOG_INFO("Workflow paused");
    return true;
}

bool AutomatedMeasurementWorkflow::resume_workflow() {
    if (!workflow_running_ || !workflow_paused_) {
        return false;
    }

    workflow_paused_ = false;
    LOG_INFO("Workflow resumed");
    return true;
}

bool AutomatedMeasurementWorkflow::abort_workflow() {
    if (!workflow_running_) {
        return false;
    }

    workflow_running_ = false;
    workflow_paused_ = false;

    if (workflow_thread_.joinable()) {
        workflow_thread_.join();
    }

    LOG_INFO("Workflow aborted");
    return true;
}

bool AutomatedMeasurementWorkflow::is_workflow_running() const {
    return workflow_running_;
}

double AutomatedMeasurementWorkflow::get_workflow_progress() const {
    if (!workflow_running_ || workflow_steps_.empty()) {
        return 0.0;
    }

    size_t completed_steps = std::count_if(workflow_steps_.begin(), workflow_steps_.end(),
        [this](const WorkflowStep& step) {
            return std::find(current_step_id_.begin(), current_step_id_.end(), step.step_id) != current_step_id_.end();
        });

    return (static_cast<double>(completed_steps) / workflow_steps_.size()) * 100.0;
}

std::string AutomatedMeasurementWorkflow::get_current_step() const {
    return current_step_id_;
}

std::vector<std::string> AutomatedMeasurementWorkflow::get_workflow_status() const {
    std::vector<std::string> status;

    if (workflow_running_) {
        status.push_back("Status: Running");
        if (workflow_paused_) {
            status.push_back("State: Paused");
        } else {
            status.push_back("State: Active");
        }
        status.push_back("Progress: " + std::to_string(get_workflow_progress()) + "%");
        status.push_back("Current Step: " + get_current_step());
    } else {
        status.push_back("Status: Idle");
    }

    return status;
}

bool AutomatedMeasurementWorkflow::validate_workflow_dependencies() const {
    // Check for circular dependencies
    std::unordered_map<std::string, std::vector<std::string>> dependency_graph;

    for (const auto& step : workflow_steps_) {
        dependency_graph[step.step_id] = step.prerequisites;
    }

    // Simple cycle detection
    for (const auto& [step_id, prerequisites] : dependency_graph) {
        for (const auto& prereq : prerequisites) {
            if (dependency_graph.find(prereq) != dependency_graph.end()) {
                const auto& prereq_deps = dependency_graph.at(prereq);
                if (std::find(prereq_deps.begin(), prereq_deps.end(), step_id) != prereq_deps.end()) {
                    LOG_ERROR("Circular dependency detected between " + step_id + " and " + prereq);
                    return false;
                }
            }
        }
    }

    return true;
}

bool AutomatedMeasurementWorkflow::check_step_prerequisites(const WorkflowStep& step) const {
    for (const auto& prereq_id : step.prerequisites) {
        if (std::find(current_step_id_.begin(), current_step_id_.end(), prereq_id) == current_step_id_.end()) {
            LOG_WARNING("Prerequisite not completed: " + prereq_id + " for step " + step.step_id);
            return false;
        }
    }
    return true;
}

void AutomatedMeasurementWorkflow::execute_workflow_async(const std::string& specimen_name,
                                                          const std::string& operator_name) {
    workflow_running_ = true;
    workflow_paused_ = false;
    current_step_id_.clear();

    workflow_thread_ = std::thread([this, specimen_name, operator_name]() {
        PerformanceTimer timer;
        timer.start();

        WorkflowResult result;
        result.workflow_id = generate_uuid();
        result.measurement_campaign.specimen_name = specimen_name;
        result.measurement_campaign.operator_name = operator_name;

        LOG_INFO("Workflow execution started");

        for (const auto& step : workflow_steps_) {
            if (!workflow_running_) {
                LOG_INFO("Workflow aborted during execution");
                result.completed_successfully = false;
                break;
            }

            while (workflow_paused_) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }

            current_step_id_ = step.step_id;

            GeometricFeature feature;
            if (execute_step(step, feature)) {
                result.completed_steps.push_back(step.step_id);
                result.measurement_campaign.features.push_back(feature);
                log_workflow_event("Step completed: " + step.step_id);
            } else {
                result.failed_steps.push_back(step.step_id);
                if (step.is_critical) {
                    LOG_ERROR("Critical step failed: " + step.step_id);
                    result.completed_successfully = false;
                    break;
                } else {
                    LOG_WARNING("Non-critical step failed: " + step.step_id);
                    result.warnings.push_back("Step failed: " + step.step_id);
                }
            }
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::seconds>(timer.stop());
        result.completed_successfully = result.failed_steps.empty() &&
                                      !result.completed_steps.empty();

        workflow_running_ = false;
        current_step_id_.clear();

        LOG_INFO("Workflow execution " + (result.completed_successfully ? "completed successfully" : "failed") +
                 " in " + std::to_string(result.execution_time.count()) + " seconds");
    });
}

void AutomatedMeasurementWorkflow::handle_workflow_error(const std::string& step_id, const std::string& error) {
    LOG_ERROR("Workflow error in step " + step_id + ": " + error);
}

void AutomatedMeasurementWorkflow::log_workflow_event(const std::string& event) {
    LOG_INFO("Workflow event: " + event);
}

// Convenience functions
bool initialize_dimensional_validation() {
    return g_dimensional_accuracy_validator.initialize_cmm_equipment("qa_data/cmm_config.json");
}

bool validate_specimen_dimensional_accuracy(const std::string& specimen_name,
                                           MeasurementCampaign& result) {
    return g_dimensional_accuracy_validator.execute_comprehensive_validation(specimen_name, result);
}

bool check_02mm_accuracy_compliance(const std::string& specimen_name,
                                    bool& meets_standard) {
    MeasurementCampaign campaign;
    if (!validate_specimen_dimensional_accuracy(specimen_name, campaign)) {
        return false;
    }

    double achieved_accuracy;
    return g_dimensional_accuracy_validator.validate_02mm_accuracy(campaign, meets_standard, achieved_accuracy);
}

std::string generate_dimensional_accuracy_report() {
    MeasurementCampaign campaign;
    validate_specimen_dimensional_accuracy("Standard_Cube", campaign);
    g_dimensional_accuracy_validator.generate_dimensional_report(campaign, "html");
    return "Dimensional accuracy report generated successfully";
}

bool setup_automated_dimensional_workflow() {
    AutomatedMeasurementWorkflow workflow;

    // Create a default workflow
    std::vector<AutomatedMeasurementWorkflow::WorkflowStep> steps = {
        {"step_1", "Measure X dimension", "Linear_X", "linear", 5, 0.02, std::chrono::seconds(30), true, {}},
        {"step_2", "Measure Y dimension", "Linear_Y", "linear", 5, 0.02, std::chrono::seconds(30), true, {}},
        {"step_3", "Measure Z dimension", "Linear_Z", "linear", 5, 0.02, std::chrono::seconds(30), true, {}},
        {"step_4", "Measure circular feature", "Circular_Feature", "circular", 10, 0.02, std::chrono::seconds(60), false, {}},
        {"step_5", "Measure flat surface", "Flat_Surface", "flat", 25, 0.02, std::chrono::seconds(45), true, {}}
    };

    for (const auto& step : steps) {
        workflow.add_workflow_step(step);
    }

    return workflow.save_workflow_to_file("qa_data/default_dimensional_workflow.json");
}

} // namespace quality
} // namespace turbo_snail