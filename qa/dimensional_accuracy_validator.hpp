/**
 * @file dimensional_accuracy_validator.hpp
 * @brief Dimensional accuracy validation system with coordinate measurement protocols
 *
 * This module provides comprehensive dimensional accuracy validation capabilities
 * including coordinate measurement machine (CMM) integration, optical measurement,
 * and statistical process control for achieving ±0.02mm accuracy targets.
 */

#pragma once

#include "print_quality_validation.hpp"
#include "../utils/logging.hpp"
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>
#include <chrono>
#include <fstream>
#include <sstream>
#include <cmath>
#include <Eigen/Dense>

namespace turbo_snail {
namespace quality {

/**
 * @brief Coordinate system types for dimensional measurements
 */
enum class CoordinateSystem {
    CARTESIAN,           // Standard XYZ coordinate system
    CYLINDRICAL,         // Cylindrical coordinates (r, θ, z)
    SPHERICAL,           // Spherical coordinates (r, θ, φ)
    POLAR,              // 2D polar coordinates (r, θ)
    MACHINE_COORDINATES  // Native machine coordinate system
};

/**
 * @brief Measurement datum types for GD&T (Geometric Dimensioning and Tolerancing)
 */
enum class DatumType {
    PRIMARY_DATUM,       // Primary reference datum (A)
    SECONDARY_DATUM,     // Secondary reference datum (B)
    TERTIARY_DATUM,      // Tertiary reference datum (C)
    FEATURE_DATUM,       // Feature-specific datum
    PATTERN_DATUM        // Pattern reference datum
};

/**
 * @brief Geometric tolerance types per ASME Y14.5 standard
 */
enum class GeometricToleranceType {
    STRAIGHTNESS,        // Straightness tolerance
    FLATNESS,           // Flatness tolerance
    CIRCULARITY,        // Circularity tolerance
    CYLINDRICITY,       // Cylindricity tolerance
    PROFILE_LINE,        // Profile of a line
    PROFILE_SURFACE,     // Profile of a surface
    ANGULARITY,         // Angularity tolerance
    PERPENDICULARITY,   // Perpendicularity tolerance
    PARALLELISM,        // Parallelism tolerance
    POSITION,           // Position tolerance
    CONCENTRICITY,      // Concentricity tolerance
    SYMMETRY,           // Symmetry tolerance
    CIRCULAR_RUNOUT,     // Circular runout
    TOTAL_RUNOUT        // Total runout
};

/**
 * @brief Coordinate measurement point
 */
struct CoordinatePoint {
    double x, y, z;              // Cartesian coordinates
    double i, j, k;              // Direction vector (for normals)
    double radius;              // Radial distance (for cylindrical/spherical)
    double theta;               // Angular position
    double measurement_uncertainty; // Point uncertainty
    std::chrono::system_clock::time_point timestamp;

    CoordinatePoint() : x(0.0), y(0.0), z(0.0), i(0.0), j(0.0), k(1.0),
                       radius(0.0), theta(0.0), measurement_uncertainty(0.0) {}
};

/**
 * @brief Measurement datum specification
 */
struct MeasurementDatum {
    std::string datum_id;        // Datum identifier (A, B, C, etc.)
    DatumType datum_type;        // Type of datum
    std::vector<CoordinatePoint> datum_points;  // Points defining the datum
    Eigen::Vector3d datum_normal;       // Normal vector
    Eigen::Vector3d datum_origin;       // Origin point
    double tolerance;            // Datum tolerance
    bool is_valid;              // Datum validation status

    MeasurementDatum() : datum_type(DatumType::PRIMARY_DATUM), tolerance(0.0), is_valid(false) {}
};

/**
 * @brief Geometric feature measurement result
 */
struct GeometricFeature {
    std::string feature_id;      // Unique feature identifier
    std::string feature_name;    // Human-readable feature name
    GeometricToleranceType tolerance_type;  // Type of geometric tolerance
    double nominal_value;        // Nominal dimension/angle
    double tolerance_upper;      // Upper tolerance limit
    double tolerance_lower;      // Lower tolerance limit
    double measured_value;       // Actual measured value
    double deviation;            // Deviation from nominal
    double percentage_error;     // Error as percentage
    bool within_tolerance;      // Tolerance compliance status
    double quality_score;        // Quality assessment score

    // Measurement statistics
    double mean_value;           // Mean of repeated measurements
    double standard_deviation;  // Standard deviation
    double uncertainty_95;       // 95% confidence interval

    // Coordinate data
    std::vector<CoordinatePoint> measurement_points;  // Raw measurement points
    Eigen::Vector3d feature_center;       // Calculated feature center
    Eigen::Vector3d feature_normal;       // Feature normal vector

    GeometricFeature() : tolerance_type(GeometricToleranceType::POSITION),
                        nominal_value(0.0), tolerance_upper(0.0), tolerance_lower(0.0),
                        measured_value(0.0), deviation(0.0), percentage_error(0.0),
                        within_tolerance(false), quality_score(0.0),
                        mean_value(0.0), standard_deviation(0.0), uncertainty_95(0.0) {}
};

/**
 * @brief Dimensional accuracy measurement campaign
 */
struct MeasurementCampaign {
    std::string campaign_id;    // Unique campaign identifier
    std::string specimen_name;  // Specimen being measured
    std::string equipment_used; // Measurement equipment used
    std::string operator_name;  // Measurement operator
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;

    // Environmental conditions
    double temperature_celsius;  // Measurement temperature
    double humidity_percent;    // Relative humidity
    double atmospheric_pressure_hpa; // Atmospheric pressure

    // Coordinate system setup
    CoordinateSystem coord_system;          // Active coordinate system
    std::vector<MeasurementDatum> datums;  // Measurement datums

    // Feature measurements
    std::vector<GeometricFeature> features; // Measured features

    // Campaign results
    double overall_accuracy_score;           // Overall dimensional accuracy
    double precision_score;                 // Measurement precision score
    double completeness_score;              // Measurement completeness
    bool meets_02mm_standard;               // Meets ±0.02mm standard

    MeasurementCampaign() : temperature_celsius(20.0), humidity_percent(45.0),
                           atmospheric_pressure_hpa(1013.25), coord_system(CoordinateSystem::CARTESIAN),
                           overall_accuracy_score(0.0), precision_score(0.0),
                           completeness_score(0.0), meets_02mm_standard(false) {}
};

/**
 * @brief Statistical process control (SPC) data
 */
struct SPCData {
    std::string feature_id;      // Associated feature
    std::vector<double> measurements; // Historical measurements
    double upper_control_limit;  // UCL
    double lower_control_limit;  // LCL
    double upper_spec_limit;     // USL
    double lower_spec_limit;     // LSL
    double process_mean;         // Process mean
    double process_std_dev;     // Process standard deviation
    double cp_index;            // Process capability index
    double cpk_index;           // Process capability index accounting for centering

    // Control chart data
    std::vector<double> control_chart_values;  // X-bar values
    std::vector<double> range_values;          // R values
    std::vector<bool> out_of_control_points;   // Out-of-control flags

    SPCData() : upper_control_limit(0.0), lower_control_limit(0.0),
               upper_spec_limit(0.0), lower_spec_limit(0.0),
               process_mean(0.0), process_std_dev(0.0),
               cp_index(0.0), cpk_index(0.0) {}
};

/**
 * @brief Dimensional accuracy validator class
 */
class DimensionalAccuracyValidator {
public:
    DimensionalAccuracyValidator();
    ~DimensionalAccuracyValidator();

    // Equipment setup and calibration
    bool initialize_cmm_equipment(const std::string& config_file);
    bool calibrate_measurement_system(const std::string& calibration_artifact);
    bool verify_equipment_accuracy(double& measured_accuracy);
    bool setup_coordinate_system(CoordinateSystem system_type);
    bool establish_measurement_datums(const std::vector<DatumType>& required_datums);

    // Feature measurement execution
    bool measure_linear_feature(const std::string& feature_id, double nominal_length,
                               double tolerance, GeometricFeature& result);
    bool measure_angular_feature(const std::string& feature_id, double nominal_angle,
                               double tolerance, GeometricFeature& result);
    bool measure_circular_feature(const std::string& feature_id, double nominal_diameter,
                                double tolerance, GeometricFeature& result);
    bool measure_flat_surface(const std::string& feature_id, double nominal_flatness,
                            double tolerance, GeometricFeature& result);
    bool measure_profile_feature(const std::string& feature_id,
                                const std::vector<CoordinatePoint>& nominal_profile,
                                double tolerance, GeometricFeature& result);

    // Advanced measurement techniques
    bool perform_scanning_measurement(const std::string& feature_id,
                                     double scan_resolution_mm,
                                     GeometricFeature& result);
    bool perform_contact_probing(const std::string& feature_id,
                                 int number_of_points,
                                 GeometricFeature& result);
    bool perform_non_contact_measurement(const std::string& feature_id,
                                       GeometricFeature& result);

    // Geometric analysis and GD&T
    bool calculate_straightness(const std::vector<CoordinatePoint>& points,
                              double& straightness_value);
    bool calculate_flatness(const std::vector<CoordinatePoint>& points,
                          double& flatness_value);
    bool calculate_circularity(const std::vector<CoordinatePoint>& points,
                              double& circularity_value);
    bool calculate_cylindricity(const std::vector<CoordinatePoint>& points,
                                double& cylindricity_value);
    bool calculate_position_tolerance(const GeometricFeature& feature,
                                     const MeasurementDatum& reference_datum,
                                     double& position_error);

    // Statistical process control
    bool update_spc_data(const std::string& feature_id, double measured_value);
    bool calculate_process_capability(const std::string& feature_id,
                                     double& cp, double& cpk);
    bool detect_process_trends(const std::string& feature_id,
                               std::vector<std::string>& trends);
    bool generate_control_charts(const std::string& feature_id,
                                std::string& chart_data);

    // Measurement campaign management
    bool start_measurement_campaign(const std::string& specimen_name,
                                  const std::string& operator_name);
    bool add_feature_to_campaign(const GeometricFeature& feature);
    bool finalize_measurement_campaign(MeasurementCampaign& result);
    bool execute_comprehensive_validation(const std::string& specimen_name,
                                        MeasurementCampaign& result);

    // Accuracy validation and reporting
    bool validate_02mm_accuracy(const MeasurementCampaign& campaign,
                               bool& meets_standard,
                               double& achieved_accuracy);
    bool generate_dimensional_report(const MeasurementCampaign& campaign,
                                   const std::string& report_format);
    bool export_measurement_data(const MeasurementCampaign& campaign,
                                const std::string& filename);
    bool create_dimensional_dashboard(const std::string& dashboard_path);

    // Quality improvement analysis
    bool identify_dimensional_issues(const MeasurementCampaign& campaign,
                                   std::vector<std::string>& issues);
    bool suggest_correction_factors(const MeasurementCampaign& campaign,
                                    std::unordered_map<std::string, double>& corrections);
    bool optimize_measurement_strategy(const std::string& feature_id,
                                      std::vector<std::string>& recommendations);

private:
    // Equipment configuration
    std::string equipment_config_path_;
    std::vector<MeasurementDatum> established_datums_;
    CoordinateSystem active_coord_system_;

    // Current campaign data
    std::unique_ptr<MeasurementCampaign> current_campaign_;

    // Historical data storage
    std::unordered_map<std::string, SPCData> spc_database_;
    std::vector<MeasurementCampaign> historical_campaigns_;

    // Measurement configuration
    double target_accuracy_mm_;           // Target accuracy (±0.02mm)
    double measurement_uncertainty_;      // System measurement uncertainty
    int number_of_repetitions_;          // Number of measurement repetitions

    // CMM communication
    bool cmm_connected_;
    std::string cmm_connection_string_;

    // Internal helper methods
    bool establish_datum_plane(DatumType datum_type, const std::vector<CoordinatePoint>& points,
                               MeasurementDatum& datum);
    bool establish_datum_line(DatumType datum_type, const std::vector<CoordinatePoint>& points,
                              MeasurementDatum& datum);
    bool establish_datum_point(DatumType datum_type, const CoordinatePoint& point,
                               MeasurementDatum& datum);

    bool transform_coordinates(CoordinateSystem target_system,
                              const CoordinatePoint& input_point,
                              CoordinatePoint& output_point);

    bool calculate_feature_statistics(const std::vector<CoordinatePoint>& points,
                                     Eigen::Vector3d& center,
                                     Eigen::Vector3d& normal,
                                     double& std_deviation);

    bool fit_least_squares_plane(const std::vector<CoordinatePoint>& points,
                                 Eigen::Vector3d& normal,
                                 Eigen::Vector3d& point_on_plane);

    bool fit_least_squares_circle(const std::vector<CoordinatePoint>& points,
                                  Eigen::Vector3d& center,
                                  double& radius,
                                  double& roundness);

    bool fit_least_squares_cylinder(const std::vector<CoordinatePoint>& points,
                                    Eigen::Vector3d& axis,
                                    Eigen::Vector3d& center,
                                    double& radius);

    double calculate_distance_from_plane(const CoordinatePoint& point,
                                        const Eigen::Vector3d& plane_normal,
                                        const Eigen::Vector3d& plane_point);

    double calculate_distance_from_line(const CoordinatePoint& point,
                                        const Eigen::Vector3d& line_direction,
                                        const Eigen::Vector3d& line_point);

    double calculate_point_to_point_distance(const CoordinatePoint& point1,
                                           const CoordinatePoint& point2);

    // Statistical analysis methods
    double calculate_mean(const std::vector<double>& values) const;
    double calculate_standard_deviation(const std::vector<double>& values) const;
    double calculate_uncertainty(const std::vector<double>& measurements) const;
    bool perform_outlier_detection(std::vector<double>& values);

    // Quality assessment methods
    double calculate_accuracy_score(const GeometricFeature& feature) const;
    double calculate_precision_score(const GeometricFeature& feature) const;
    bool assess_trend_compliance(const std::vector<double>& historical_data,
                                double tolerance);

    // Report generation methods
    std::string generate_html_dimensional_report(const MeasurementCampaign& campaign) const;
    std::string generate_json_dimensional_report(const MeasurementCampaign& campaign) const;
    std::string generate_csv_measurement_data(const MeasurementCampaign& campaign) const;

    // Data management methods
    bool load_historical_data(const std::string& database_path);
    bool save_campaign_data(const MeasurementCampaign& campaign);
    std::vector<MeasurementCampaign> get_historical_campaigns(const std::string& specimen_name) const;

    // CMM communication methods
    bool connect_to_cmm(const std::string& connection_string);
    bool disconnect_from_cmm();
    bool send_cmm_command(const std::string& command, std::string& response);
    bool execute_cmm_measurement(const std::string& feature_id,
                                const std::string& measurement_type,
                                std::vector<CoordinatePoint>& points);

    // Validation and verification methods
    bool validate_measurement_points(const std::vector<CoordinatePoint>& points);
    bool verify_datum_consistency(const std::vector<MeasurementDatum>& datums);
    bool check_measurement_completeness(const MeasurementCampaign& campaign);
};

/**
 * @brief Automated measurement workflow
 */
class AutomatedMeasurementWorkflow {
public:
    struct WorkflowStep {
        std::string step_id;
        std::string description;
        std::string feature_id;
        std::string measurement_type;
        int number_of_points;
        double tolerance;
        std::chrono::seconds timeout;
        bool is_critical;
        std::vector<std::string> prerequisites;
    };

    struct WorkflowResult {
        std::string workflow_id;
        bool completed_successfully;
        std::chrono::seconds execution_time;
        std::vector<std::string> completed_steps;
        std::vector<std::string> failed_steps;
        std::vector<std::string> warnings;
        MeasurementCampaign measurement_campaign;
    };

    AutomatedMeasurementWorkflow();
    ~AutomatedMeasurementWorkflow();

    // Workflow management
    bool load_workflow_from_file(const std::string& workflow_file);
    bool save_workflow_to_file(const std::string& workflow_file) const;
    bool add_workflow_step(const WorkflowStep& step);
    bool remove_workflow_step(const std::string& step_id);
    void set_workflow_timeout(std::chrono::seconds timeout);

    // Workflow execution
    bool execute_workflow(const std::string& specimen_name,
                         const std::string& operator_name,
                         WorkflowResult& result);
    bool execute_step(const WorkflowStep& step, GeometricFeature& result);
    bool pause_workflow();
    bool resume_workflow();
    bool abort_workflow();

    // Monitoring and status
    bool is_workflow_running() const;
    double get_workflow_progress() const;
    std::string get_current_step() const;
    std::vector<std::string> get_workflow_status() const;

private:
    std::vector<WorkflowStep> workflow_steps_;
    std::chrono::seconds workflow_timeout_;
    std::atomic<bool> workflow_running_;
    std::atomic<bool> workflow_paused_;
    std::string current_step_id_;
    std::thread workflow_thread_;
    std::mutex workflow_mutex_;

    bool validate_workflow_dependencies() const;
    bool check_step_prerequisites(const WorkflowStep& step) const;
    void execute_workflow_async(const std::string& specimen_name,
                                const std::string& operator_name);
    void handle_workflow_error(const std::string& step_id, const std::string& error);
    void log_workflow_event(const std::string& event);
};

/**
 * @brief Global dimensional accuracy validator instance
 */
extern DimensionalAccuracyValidator g_dimensional_accuracy_validator;

/**
 * @brief Convenience functions for dimensional accuracy validation
 */
bool initialize_dimensional_validation();
bool validate_specimen_dimensional_accuracy(const std::string& specimen_name,
                                           MeasurementCampaign& result);
bool check_02mm_accuracy_compliance(const std::string& specimen_name,
                                    bool& meets_standard);
std::string generate_dimensional_accuracy_report();
bool setup_automated_dimensional_workflow();

} // namespace quality
} // namespace turbo_snail