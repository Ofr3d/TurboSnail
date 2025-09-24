#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <functional>
#include "../types.hpp"
#include "../config/calibration/calibration_framework.hpp"
#include "../config/calibration/calibration_types.hpp"
#include "../config/materials/material_profile.hpp"
#include "../config/printers/printer_profile.hpp"
#include "../printer/communication/printer_interface.hpp"

namespace turbo_snail {
namespace calibration {

/**
 * @brief Enhanced calibration system for professional multi-material printing
 *
 * Provides comprehensive calibration workflows with automated pattern generation,
 * real-time analysis, and intelligent optimization for multi-material setups.
 */

// Enhanced calibration types
enum class EnhancedCalibrationType {
    FLOW_CALIBRATION,           // Precise flow rate calibration
    PRESSURE_ADVANCE,           // Pressure advance/linear advance calibration
    TEMPERATURE_CALIBRATION,     // Optimal temperature calibration
    BED_LEVELING,               // Advanced bed leveling calibration
    VIBRATION_CALIBRATION,       // Resonance and vibration compensation
    RETRACTION_CALIBRATION,      // Retraction optimization
    TOOL_CHANGE_CALIBRATION,     // Multi-material tool change calibration
    MATERIAL_TRANSITION,         // Material transition optimization
    EXTRUDER_CALIBRATION,       // Extruder steps and accuracy
    AXIS_ALIGNMENT,             // Axis perpendicularity and alignment
    AUTO_LEVELING,              // Automatic bed leveling systems
    BACKLASH_COMPENSATION,      // Mechanical backlash compensation
    COOLING_OPTIMIZATION,       // Fan and cooling optimization
    ACCELERATION_TUNING,        // Motion acceleration optimization
    JERK_TUNING,               // Motion jerk optimization
    LINEAR_ADVANCE,            // Linear advance pressure tuning
    PRESSURE_TOWER,            // Pressure tower calibration
    TEMPERATURE_TOWER,         // Temperature tower calibration
    SPEED_TOWER,               // Speed tower calibration
    MULTI_MATERIAL_CALIBRATION // Comprehensive multi-material calibration
};

// Calibration precision levels
enum class CalibrationPrecision {
    BASIC,                      // Basic calibration for general use
    STANDARD,                   // Standard precision for most users
    HIGH_PRECISION,             // High precision for professional use
    ULTRA_PRECISION,            // Ultra precision for industrial applications
    LABORATORY_GRADE            // Laboratory grade calibration
};

// Enhanced calibration configuration
struct EnhancedCalibrationConfig {
    EnhancedCalibrationType calibration_type;
    CalibrationPrecision precision_level = CalibrationPrecision::STANDARD;

    // Test pattern settings
    double pattern_size = 50.0;                // Pattern size (mm)
    double pattern_spacing = 5.0;               // Spacing between test elements
    int test_points = 5;                        // Number of test points
    double layer_height = 0.2;                 // Layer height for test patterns

    // Optimization settings
    bool enable_auto_optimization = true;       // Enable automatic optimization
    bool enable_adaptive_testing = true;        // Adaptive test refinement
    bool enable_ml_prediction = false;          // Machine learning predictions
    int maximum_iterations = 10;                // Maximum optimization iterations
    double convergence_threshold = 0.01;       // Convergence threshold

    // Material and printer settings
    config::MaterialProfile material_profile;   // Material to use for calibration
    config::printers::PrinterProfile printer_profile; // Printer configuration
    std::map<std::string, double> custom_parameters; // Custom calibration parameters

    // Quality and validation settings
    bool enable_quality_validation = true;      // Validate calibration results
    double minimum_quality_score = 0.8;         // Minimum acceptable quality
    bool enable_consistency_check = true;       // Check result consistency
    int consistency_iterations = 3;            // Number of consistency checks

    // Advanced settings
    bool enable_real_time_monitoring = false;   // Real-time calibration monitoring
    bool enable_detailed_logging = true;        // Detailed logging for analysis
    bool enable_export_optimization = true;     // Export optimization results
    std::string output_directory = "./calibration"; // Output directory for results
};

// Calibration test pattern
struct EnhancedCalibrationPattern {
    std::string pattern_id;                     // Unique pattern identifier
    std::string pattern_name;                   // Human-readable pattern name
    std::string pattern_type;                   // Type of calibration pattern

    // Pattern geometry
    std::vector<geometry::Point3D> vertices;    // Pattern vertices
    std::vector<std::vector<int>> faces;         // Pattern faces
    geometry::BoundingBox bounds;              // Pattern bounds

    // Test parameters
    std::map<std::string, double> test_parameters; // Test parameter variations
    std::vector<std::string> test_values;       // Test value variations

    // Quality assessment
    double estimated_print_time;                // Estimated print time (minutes)
    double estimated_material_usage;            // Estimated material usage (grams)
    double complexity_score;                    // Pattern complexity score (0.0-1.0)

    // Pattern generation
    std::string generate_gcode(const EnhancedCalibrationConfig& config) const;
    std::string generate_preview_data() const;
};

// Calibration measurement result
struct CalibrationMeasurement {
    std::string measurement_id;                 // Measurement identifier
    std::string parameter_name;                 // Parameter being measured
    double measured_value;                      // Measured value
    double target_value;                        // Target value
    double tolerance;                           // Acceptable tolerance

    // Quality metrics
    double error_percentage;                    // Error percentage
    double quality_score;                       // Quality score (0.0-1.0)
    bool is_within_tolerance;                   // Is measurement within tolerance

    // Measurement context
    std::map<std::string, double> context_data; // Additional context data
    std::vector<std::string> notes;            // Measurement notes
    std::chrono::system_clock::time_point timestamp; // Measurement timestamp

    // Validation
    bool is_valid;                              // Is measurement valid
    std::string validation_message;             // Validation message
};

// Calibration optimization result
struct CalibrationOptimizationResult {
    std::string optimization_id;                // Optimization identifier
    EnhancedCalibrationType calibration_type;   // Type of calibration

    // Optimized parameters
    std::map<std::string, double> optimized_parameters; // Optimized parameter values
    std::map<std::string, double> original_parameters;   // Original parameter values

    // Performance metrics
    double improvement_percentage;               // Improvement percentage
    double quality_score;                       // Overall quality score
    double confidence_score;                    // Confidence in results (0.0-1.0)
    int optimization_iterations;                // Number of iterations performed

    // Convergence analysis
    bool has_converged;                         // Has optimization converged
    double convergence_rate;                     // Convergence rate
    std::vector<double> convergence_history;    // Convergence history

    // Quality assessment
    std::vector<CalibrationMeasurement> measurements; // Individual measurements
    std::vector<std::string> optimization_notes; // Optimization notes
    std::vector<std::string> recommendations;  // Recommendations for improvement

    // Validation
    bool is_valid;                              // Are results valid
    std::vector<std::string> validation_errors; // Validation errors
    std::vector<std::string> validation_warnings; // Validation warnings
};

// Multi-material calibration result
struct MultiMaterialCalibrationResult {
    std::string calibration_session_id;         // Session identifier
    std::chrono::system_clock::time_point start_time; // Calibration start time
    std::chrono::system_clock::time_point end_time;   // Calibration end time

    // Individual calibration results
    std::map<EnhancedCalibrationType, CalibrationOptimizationResult> calibration_results;

    // Multi-material specific results
    std::map<std::string, CalibrationOptimizationResult> material_calibrations; // Material-specific results
    std::map<int, CalibrationOptimizationResult> tool_calibrations; // Tool-specific results

    // Overall performance metrics
    double overall_quality_score;               // Overall quality score
    double estimated_time_savings;              // Estimated time savings (percentage)
    double estimated_material_savings;          // Estimated material savings (percentage)
    double estimated_quality_improvement;       // Estimated quality improvement (percentage)

    // Recommendations
    std::vector<std::string> global_recommendations; // Global recommendations
    std::map<std::string, std::vector<std::string>> material_recommendations; // Material-specific recommendations
    std::map<int, std::vector<std::string>> tool_recommendations; // Tool-specific recommendations

    // Export data
    std::map<std::string, std::string> export_data; // Export data for various formats
    std::string calibration_report;             // Detailed calibration report
};

/**
 * @brief Enhanced calibration engine for professional multi-material printing
 */
class EnhancedCalibrationEngine {
public:
    EnhancedCalibrationEngine();
    ~EnhancedCalibrationEngine() = default;

    // Main calibration interface
    MultiMaterialCalibrationResult run_comprehensive_calibration(
        const EnhancedCalibrationConfig& config,
        const std::vector<config::MaterialProfile>& materials,
        const config::printers::PrinterProfile& printer);

    CalibrationOptimizationResult run_single_calibration(
        EnhancedCalibrationType calibration_type,
        const EnhancedCalibrationConfig& config);

    // Pattern generation
    EnhancedCalibrationPattern generate_calibration_pattern(
        EnhancedCalibrationType calibration_type,
        const EnhancedCalibrationConfig& config);

    std::vector<EnhancedCalibrationPattern> generate_comprehensive_test_suite(
        const std::vector<EnhancedCalibrationType>& calibration_types,
        const EnhancedCalibrationConfig& config);

    // Measurement and analysis
    std::vector<CalibrationMeasurement> analyze_calibration_results(
        const EnhancedCalibrationPattern& pattern,
        const std::map<std::string, double>& measurements);

    CalibrationMeasurement analyze_single_measurement(
        const std::string& parameter_name,
        double measured_value,
        double target_value,
        double tolerance);

    // Optimization algorithms
    CalibrationOptimizationResult optimize_parameters(
        const std::vector<CalibrationMeasurement>& measurements,
        const EnhancedCalibrationConfig& config);

    CalibrationOptimizationResult optimize_flow_parameters(
        const std::vector<CalibrationMeasurement>& flow_measurements);

    CalibrationOptimizationResult optimize_temperature_parameters(
        const std::vector<CalibrationMeasurement>& temp_measurements);

    CalibrationOptimizationResult optimize_pressure_advance(
        const std::vector<CalibrationMeasurement>& pressure_measurements);

    // Multi-material calibration
    MultiMaterialCalibrationResult calibrate_multi_material_setup(
        const std::vector<config::MaterialProfile>& materials,
        const config::printers::PrinterProfile& printer,
        const EnhancedCalibrationConfig& base_config);

    CalibrationOptimizationResult calibrate_material_transitions(
        const config::MaterialProfile& from_material,
        const config::MaterialProfile& to_material,
        const EnhancedCalibrationConfig& config);

    // Quality assessment and validation
    double calculate_calibration_quality(
        const CalibrationOptimizationResult& result) const;

    bool validate_calibration_results(
        const CalibrationOptimizationResult& result) const;

    std::vector<std::string> generate_quality_report(
        const CalibrationOptimizationResult& result) const;

    // Real-time monitoring and adaptation
    void start_real_time_monitoring(
        const EnhancedCalibrationConfig& config,
        std::function<void(const CalibrationMeasurement&)> measurement_callback);

    void stop_real_time_monitoring();
    void update_monitoring_data(const std::map<std::string, double>& sensor_data);

    // Machine learning integration (simplified)
    CalibrationOptimizationResult ml_optimize_calibration(
        const std::vector<CalibrationMeasurement>& historical_data,
        const EnhancedCalibrationConfig& config);

    // Configuration management
    void set_default_config(const EnhancedCalibrationConfig& config);
    EnhancedCalibrationConfig get_default_config() const;

    void set_precision_level(CalibrationPrecision precision);
    CalibrationPrecision get_precision_level() const;

    // Progress and callbacks
    void set_progress_callback(std::function<void(double)> callback);
    void set_measurement_callback(std::function<void(const CalibrationMeasurement&)> callback);
    void set_optimization_callback(std::function<void(const CalibrationOptimizationResult&)> callback);

    // Export and persistence
    bool save_calibration_results(
        const std::string& filepath,
        const MultiMaterialCalibrationResult& results) const;

    bool load_calibration_results(
        const std::string& filepath,
        MultiMaterialCalibrationResult& results) const;

    std::string generate_calibration_report(
        const MultiMaterialCalibrationResult& results) const;

    // Statistics and analytics
    std::map<std::string, double> get_calibration_statistics() const;
    double get_average_improvement_rate() const;
    std::vector<double> get_calibration_history() const;

private:
    EnhancedCalibrationConfig default_config_;
    CalibrationPrecision current_precision_;
    std::function<void(double)> progress_callback_;
    std::function<void(const CalibrationMeasurement&)> measurement_callback_;
    std::function<void(const CalibrationOptimizationResult&)> optimization_callback_;

    // Calibration history and statistics
    std::vector<MultiMaterialCalibrationResult> calibration_history_;
    std::map<EnhancedCalibrationType, std::vector<CalibrationOptimizationResult>> type_specific_history_;

    // Real-time monitoring state
    bool is_monitoring_ = false;
    EnhancedCalibrationConfig monitoring_config_;
    std::vector<CalibrationMeasurement> real_time_measurements_;

    // Pattern generation algorithms
    EnhancedCalibrationPattern generate_flow_pattern(const EnhancedCalibrationConfig& config);
    EnhancedCalibrationPattern generate_pressure_advance_pattern(const EnhancedCalibrationConfig& config);
    EnhancedCalibrationPattern generate_temperature_pattern(const EnhancedCalibrationConfig& config);
    EnhancedCalibrationPattern generate_vibration_pattern(const EnhancedCalibrationConfig& config);
    EnhancedCalibrationPattern generate_retraction_pattern(const EnhancedCalibrationConfig& config);

    // Optimization algorithms
    std::map<std::string, double> optimize_using_gradient_descent(
        const std::vector<CalibrationMeasurement>& measurements,
        const std::map<std::string, double>& initial_parameters);

    std::map<std::string, double> optimize_using_genetic_algorithm(
        const std::vector<CalibrationMeasurement>& measurements,
        const std::map<std::string, double>& initial_parameters);

    std::map<std::string, double> optimize_using_particle_swarm(
        const std::vector<CalibrationMeasurement>& measurements,
        const std::map<std::string, double>& initial_parameters);

    // Quality assessment algorithms
    double calculate_measurement_quality(const CalibrationMeasurement& measurement) const;
    double calculate_parameter_sensitivity(const std::string& parameter_name) const;
    double calculate_convergence_rate(const std::vector<double>& convergence_history) const;

    // Utility methods
    void update_progress(double progress);
    void notify_measurement(const CalibrationMeasurement& measurement);
    void notify_optimization(const CalibrationOptimizationResult& result);
    void add_to_history(const MultiMaterialCalibrationResult& result);

    // Validation helpers
    bool validate_measurement_range(const CalibrationMeasurement& measurement) const;
    bool validate_parameter_constraints(const std::map<std::string, double>& parameters) const;
    bool validate_convergence_criteria(const CalibrationOptimizationResult& result) const;
};

/**
 * @brief Calibration pattern generator for test models
 */
class CalibrationPatternGenerator {
public:
    CalibrationPatternGenerator();
    ~CalibrationPatternGenerator() = default;

    // Basic pattern generation
    EnhancedCalibrationPattern create_flow_calibration_tower(
        double flow_min, double flow_max, int steps,
        const EnhancedCalibrationConfig& config);

    EnhancedCalibrationPattern create_pressure_advance_tower(
        double pressure_min, double pressure_max, int steps,
        const EnhancedCalibrationConfig& config);

    EnhancedCalibrationPattern create_temperature_tower(
        double temp_min, double temp_max, int steps,
        const EnhancedCalibrationConfig& config);

    EnhancedCalibrationPattern create_vibration_test_pattern(
        double frequency_min, double frequency_max, int steps,
        const EnhancedCalibrationConfig& config);

    EnhancedCalibrationPattern create_retraction_test_pattern(
        double retraction_min, double retraction_max, int steps,
        const EnhancedCalibrationConfig& config);

    // Advanced pattern generation
    EnhancedCalibrationPattern create_multi_material_calibration_pattern(
        const std::vector<config::MaterialProfile>& materials,
        const EnhancedCalibrationConfig& config);

    EnhancedCalibrationPattern create_bed_leveling_pattern(
        int grid_points_x, int grid_points_y,
        const EnhancedCalibrationConfig& config);

    EnhancedCalibrationPattern create_acceleration_test_pattern(
        double accel_min, double accel_max, int steps,
        const EnhancedCalibrationConfig& config);

    // Pattern optimization
    EnhancedCalibrationPattern optimize_pattern_for_printer(
        const EnhancedCalibrationPattern& pattern,
        const config::printers::PrinterProfile& printer);

    EnhancedCalibrationPattern optimize_pattern_for_material(
        const EnhancedCalibrationPattern& pattern,
        const config::MaterialProfile& material);

    // G-code generation
    std::string generate_pattern_gcode(
        const EnhancedCalibrationPattern& pattern,
        const EnhancedCalibrationConfig& config) const;

    std::string generate_preview_gcode(
        const EnhancedCalibrationPattern& pattern) const;

    // Pattern validation
    bool validate_pattern_geometry(const EnhancedCalibrationPattern& pattern) const;
    bool validate_pattern_parameters(const EnhancedCalibrationPattern& pattern, const EnhancedCalibrationConfig& config) const;
    std::vector<std::string> get_pattern_validation_report(const EnhancedCalibrationPattern& pattern) const;

private:
    // Pattern generation utilities
    std::vector<geometry::Point3D> generate_tower_vertices(
        double base_size, double height, int levels) const;

    std::vector<std::vector<int>> generate_tower_faces(
        int segments, int levels) const;

    std::vector<geometry::Point3D> generate_test_grid(
        double spacing, int points_x, int points_y) const;

    double calculate_optimal_layer_height(const config::MaterialProfile& material) const;
    double calculate_optimal_print_speed(const config::MaterialProfile& material) const;
};

/**
 * @brief Calibration result analyzer and validator
 */
class CalibrationResultAnalyzer {
public:
    CalibrationResultAnalyzer();
    ~CalibrationResultAnalyzer() = default;

    // Result analysis
    double calculate_overall_quality_score(
        const MultiMaterialCalibrationResult& result) const;

    std::vector<std::string> generate_recommendations(
        const CalibrationOptimizationResult& result) const;

    std::vector<std::string> identify_calibration_issues(
        const MultiMaterialCalibrationResult& result) const;

    // Statistical analysis
    std::map<std::string, double> calculate_parameter_statistics(
        const std::vector<CalibrationMeasurement>& measurements) const;

    double calculate_measurement_consistency(
        const std::vector<CalibrationMeasurement>& measurements) const;

    double calculate_calibration_reliability(
        const MultiMaterialCalibrationResult& result) const;

    // Trend analysis
    std::map<std::string, double> analyze_calibration_trends(
        const std::vector<MultiMaterialCalibrationResult>& history) const;

    std::chrono::system_clock::time_point predict_next_calibration(
        const std::vector<MultiMaterialCalibrationResult>& history) const;

    double predict_calibration_degradation(
        const std::vector<MultiMaterialCalibrationResult>& history) const;

    // Comparative analysis
    std::map<std::string, double> compare_calibrations(
        const MultiMaterialCalibrationResult& before,
        const MultiMaterialCalibrationResult& after) const;

    double calculate_improvement_percentage(
        const CalibrationOptimizationResult& before,
        const CalibrationOptimizationResult& after) const;

    // Report generation
    std::string generate_detailed_report(
        const MultiMaterialCalibrationResult& result) const;

    std::string generate_summary_report(
        const std::vector<MultiMaterialCalibrationResult>& results) const;

    std::string generate_trend_analysis_report(
        const std::vector<MultiMaterialCalibrationResult>& history) const;

private:
    // Analysis algorithms
    double calculate_parameter_stability(const std::vector<double>& values) const;
    double calculate_outlier_detection(const std::vector<double>& values) const;
    double calculate_correlation_coefficient(const std::vector<double>& x, const std::vector<double>& y) const;

    // Trend analysis algorithms
    std::vector<double> calculate_moving_average(const std::vector<double>& values, int window_size) const;
    double calculate_trend_slope(const std::vector<double>& values) const;
    double calculate_seasonal_pattern(const std::vector<double>& values) const;

    // Utility methods
    std::string format_quality_score(double score) const;
    std::string format_improvement(double improvement) const;
    std::string format_duration(std::chrono::system_clock::duration duration) const;
};

} // namespace calibration
} // namespace turbo_snail