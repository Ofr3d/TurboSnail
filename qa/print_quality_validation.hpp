/**
 * @file print_quality_validation.hpp
 * @brief Print quality validation framework for TurboSnail
 *
 * This module provides comprehensive print quality validation capabilities
 * including real-world testing, dimensional accuracy verification, and
 * comparison with commercial slicers.
 */

#pragma once

#include "quality_standards.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace quality {

/**
 * @brief Physical measurement types for print validation
 */
enum class MeasurementType {
    LINEAR_DIMENSION,     // Length, width, height measurements
    ANGULAR_DIMENSION,    // Angle measurements
    SURFACE_ROUGHNESS,    // Surface texture measurements
    FLATNESS,            // Surface flatness measurements
    PARALLELISM,         // Parallel surface measurements
    CONCENTRICITY,       // Concentric feature measurements
    WEIGHT,              // Mass measurements
    DENSITY,             // Material density measurements
    TENSILE_STRENGTH,    // Material strength measurements
    HARDNESS             // Material hardness measurements
};

/**
 * @brief Measurement equipment specifications
 */
struct MeasurementEquipment {
    std::string equipment_name;
    std::string manufacturer;
    std::string model;
    double accuracy;              // Measurement accuracy in appropriate units
    double precision;             // Measurement precision
    std::string calibration_date;
    bool is_calibrated;
    std::vector<MeasurementType> supported_measurements;

    MeasurementEquipment() : accuracy(0.0), precision(0.0), is_calibrated(false) {}
};

/**
 * @brief Test specimen specification
 */
struct TestSpecimen {
    std::string specimen_name;
    std::string model_file_path;
    std::vector<std::string> intended_measurements;
    std::vector<double> target_dimensions;
    std::vector<double> acceptable_tolerances;

    // Printing requirements
    std::string required_material;
    double required_layer_height;
    double required_infill_percentage;
    int required_perimeters;

    // Quality assessment criteria
    bool tests_dimensional_accuracy;
    bool tests_surface_finish;
    bool tests_structural_integrity;
    bool tests_detail_resolution;

    // Difficulty classification
    int difficulty_level;  // 1-10 scale

    TestSpecimen() : required_layer_height(0.0), required_infill_percentage(0.0),
                    required_perimeters(0), tests_dimensional_accuracy(false),
                    tests_surface_finish(false), tests_structural_integrity(false),
                    tests_detail_resolution(false), difficulty_level(0) {}
};

/**
 * @brief Physical measurement result
 */
struct MeasurementResult {
    std::string measurement_id;
    MeasurementType measurement_type;
    std::string specimen_name;
    std::string feature_measured;

    // Measurement values
    double measured_value;
    double target_value;
    double tolerance;
    double deviation;  // Measured - Target
    double percentage_error;

    // Quality assessment
    bool within_tolerance;
    double quality_score;  // 0-100 based on accuracy

    // Measurement metadata
    std::string equipment_used;
    std::string operator_name;
    std::string measurement_date;
    std::vector<double> repeated_measurements;  // For statistical analysis

    // Statistical analysis
    double mean_value;
    double standard_deviation;
    double confidence_interval_95;

    MeasurementResult() : measurement_type(MeasurementType::LINEAR_DIMENSION),
                        measured_value(0.0), target_value(0.0), tolerance(0.0),
                        deviation(0.0), percentage_error(0.0), within_tolerance(false),
                        quality_score(0.0), mean_value(0.0), standard_deviation(0.0),
                        confidence_interval_95(0.0) {}
};

/**
 * @brief Print validation test results
 */
struct PrintValidationResult {
    std::string validation_id;
    std::string specimen_name;
    std::string slicer_name;
    std::string slicer_version;
    std::string printer_used;
    std::string material_used;

    // Printing parameters
    double layer_height;
    double print_time_minutes;
    double material_used_grams;

    // Measurement results
    std::vector<MeasurementResult> measurements;
    std::unordered_map<std::string, double> quality_scores;  // Category scores

    // Overall assessment
    double overall_quality_score;
    QualityLevel overall_quality_level;
    bool meets_quality_standards;

    // Comparison data
    std::unordered_map<std::string, double> competitor_scores;  // Competitor scores for comparison

    // Recommendations
    std::vector<std::string> strength_identified;
    std::vector<std::string> improvement_areas;
    std::vector<std::string> specific_recommendations;

    PrintValidationResult() : layer_height(0.0), print_time_minutes(0.0),
                            material_used_grams(0.0), overall_quality_score(0.0),
                            overall_quality_level(QualityLevel::UNACCEPTABLE),
                            meets_quality_standards(false) {}
};

/**
 * @brief Comparative print analysis between slicers
 */
struct ComparativePrintAnalysis {
    std::string analysis_id;
    std::string specimen_name;
    std::vector<std::string> slicers_tested;

    // Individual results
    std::unordered_map<std::string, PrintValidationResult> slicer_results;

    // Comparative analysis
    std::string best_overall_slicer;
    std::unordered_map<std::string, double> ranking_scores;
    std::vector<std::pair<std::string, double>> performance_ranking;

    // Statistical significance
    double confidence_level;
    double margin_of_error;
    bool results_are_statistically_significant;

    // Detailed comparisons
    std::unordered_map<std::string, std::unordered_map<std::string, double>> category_comparisons;
    std::unordered_map<std::string, std::string> performance_summary;

    ComparativePrintAnalysis() : confidence_level(0.0), margin_of_error(0.0),
                               results_are_statistically_significant(false) {}
};

/**
 * @brief Print quality validation system
 */
class PrintQualityValidator {
public:
    PrintQualityValidator();
    ~PrintQualityValidator();

    // Equipment management
    bool add_measurement_equipment(const MeasurementEquipment& equipment);
    bool remove_equipment(const std::string& equipment_name);
    const std::vector<MeasurementEquipment>& get_equipment_list() const { return equipment_; }
    bool calibrate_equipment(const std::string& equipment_name);
    bool verify_equipment_calibration(const std::string& equipment_name) const;

    // Test specimen management
    bool add_test_specimen(const TestSpecimen& specimen);
    bool remove_test_specimen(const std::string& specimen_name);
    const std::vector<TestSpecimen>& get_test_specimens() const { return test_specimens_; }
    bool load_test_specimens_from_config(const std::string& config_file);
    bool save_test_specimens_to_config(const std::string& config_file) const;

    // Print validation execution
    PrintValidationResult validate_print_quality(const std::string& specimen_name,
                                                 const std::string& slicer_config,
                                                 const std::string& printer_profile,
                                                 const std::string& material_profile);

    bool execute_comparative_validation(const std::string& specimen_name,
                                       const std::vector<std::string>& slicer_configs,
                                       ComparativePrintAnalysis& analysis);

    // Batch testing
    bool execute_batch_validation(const std::vector<std::string>& specimen_names,
                                 const std::vector<std::string>& slicer_configs,
                                 std::vector<PrintValidationResult>& results);

    bool execute_longitudinal_study(const std::string& specimen_name,
                                   const std::string& slicer_config,
                                   int number_of_repetitions,
                                   std::vector<PrintValidationResult>& results);

    // Measurement collection
    std::vector<MeasurementResult> collect_measurements(const std::string& specimen_name,
                                                         const std::vector<MeasurementType>& required_measurements);

    bool validate_measurement_data(const std::vector<MeasurementResult>& measurements,
                                  std::vector<std::string>& validation_errors);

    // Statistical analysis
    bool calculate_statistical_significance(const std::vector<PrintValidationResult>& results,
                                           double& confidence_level,
                                           double& margin_of_error);

    bool identify_quality_trends(const std::vector<PrintValidationResult>& historical_data,
                                std::vector<std::string>& trends);

    bool perform_anova_analysis(const std::unordered_map<std::string, std::vector<PrintValidationResult>>& group_data,
                               std::unordered_map<std::string, double>& f_statistics,
                               std::unordered_map<std::string, double>& p_values);

    // Reporting
    std::string generate_validation_report(const PrintValidationResult& result) const;
    std::string generate_comparative_report(const ComparativePrintAnalysis& analysis) const;
    bool export_validation_data(const PrintValidationResult& result, const std::string& filename) const;
    bool create_validation_dashboard(const std::string& dashboard_path) const;

private:
    std::vector<MeasurementEquipment> equipment_;
    std::vector<TestSpecimen> test_specimens_;
    std::string database_path_;

    // Validation helpers
    bool setup_validation_environment();
    bool prepare_specimen_for_testing(const std::string& specimen_name);
    bool execute_printing_process(const std::string& specimen_name,
                                 const std::string& slicer_config,
                                 const std::string& printer_profile,
                                 const std::string& material_profile);

    bool perform_post_printing_processing(const std::string& specimen_name);
    bool cleanup_validation_environment();

    // Measurement helpers
    MeasurementEquipment* find_equipment_for_measurement(MeasurementType type);
    std::vector<double> take_repeated_measurements(const std::string& specimen_name,
                                                   const std::string& feature_name,
                                                   MeasurementType type,
                                                   int number_of_repetitions = 5);

    double calculate_measurement_quality_score(const MeasurementResult& measurement) const;
    bool validate_measurement_equipment(const MeasurementEquipment& equipment) const;

    // Analysis helpers
    double calculate_overall_quality_score(const PrintValidationResult& result) const;
    QualityLevel determine_quality_level(double score) const;
    std::vector<std::string> identify_strengths(const PrintValidationResult& result) const;
    std::vector<std::string> identify_improvement_areas(const PrintValidationResult& result) const;

    std::string rank_slicers_by_performance(const ComparativePrintAnalysis& analysis) const;
    bool calculate_ranking_scores(ComparativePrintAnalysis& analysis) const;

    // Statistical helpers
    double calculate_mean(const std::vector<double>& values) const;
    double calculate_standard_deviation(const std::vector<double>& values) const;
    double calculate_confidence_interval(const std::vector<double>& values, double confidence_level = 0.95) const;
    double perform_t_test(const std::vector<double>& sample1, const std::vector<double>& sample2) const;
    double perform_anova_single_factor(const std::vector<std::vector<double>>& groups) const;

    // Report generation helpers
    std::string generate_html_report(const PrintValidationResult& result) const;
    std::string generate_json_report(const PrintValidationResult& result) const;
    std::string generate_csv_report(const std::vector<PrintValidationResult>& results) const;

    std::string generate_comparative_html_report(const ComparativePrintAnalysis& analysis) const;
    std::string generate_comparative_json_report(const ComparativePrintAnalysis& analysis) const;
};

/**
 * @brief Standard test specimens for print quality validation
 */
class StandardTestSpecimens {
public:
    // Dimensional accuracy tests
    static TestSpecimen create_accuracy_test_specimen();
    static TestSpecimen create_tolerance_stack_test_specimen();
    static TestSpecimen create_geometric_tolerance_test_specimen();

    // Surface quality tests
    static TestSpecimen create_surface_finish_test_specimen();
    static TestSpecimen create_layer_visibility_test_specimen();
    static TestSpecimen create_texture_reproduction_test_specimen();

    // Structural integrity tests
    static TestSpecimen create_tensile_strength_test_specimen();
    static TestSpecimen create_layer_adhesion_test_specimen();
    static TestSpecimen create_infill_density_test_specimen();

    // Detail resolution tests
    static TestSpecimen create_fine_detail_test_specimen();
    static TestSpecimen create_overhang_test_specimen();
    static TestSpecimen create_bridge_test_specimen();
    static TestSpecimen create_small_holes_test_specimen();

    // Comprehensive tests
    static TestSpecimen create_3d_benchy_test_specimen();
    static TestSpecimen create_calibration_cube_test_specimen();
    static TestSpecimen create_articulated_test_specimen();

    // Get all standard specimens
    static std::vector<TestSpecimen> get_all_standard_specimens();
    static std::vector<TestSpecimen> get_specimens_by_category(const std::string& category);
};

/**
 * @brief Automated measurement system integration
 */
class AutomatedMeasurementSystem {
public:
    AutomatedMeasurementSystem();
    ~AutomatedMeasurementSystem();

    // System configuration
    bool configure_measurement_system(const std::string& config_file);
    bool connect_to_equipment(const std::string& equipment_id);
    bool disconnect_from_equipment(const std::string& equipment_id);

    // Automated measurement execution
    bool execute_automated_measurements(const std::string& specimen_name,
                                       const std::vector<MeasurementType>& measurements,
                                       std::vector<MeasurementResult>& results);

    bool setup_automated_workflow(const std::string& workflow_config);
    bool run_continuous_monitoring(const std::string& specimen_name,
                                  const std::chrono::seconds& interval,
                                  int duration_hours);

    // Data management
    bool store_measurement_results(const std::vector<MeasurementResult>& results);
    bool retrieve_historical_measurements(const std::string& specimen_name,
                                         const std::chrono::system_clock::time_point& start_date,
                                         const std::chrono::system_clock::time_point& end_date,
                                         std::vector<MeasurementResult>& results);

private:
    std::unordered_map<std::string, MeasurementEquipment> connected_equipment_;
    std::string workflow_config_path_;
    bool is_monitoring_active_;

    // Communication helpers
    bool send_measurement_command(const std::string& equipment_id, const std::string& command);
    bool receive_measurement_data(const std::string& equipment_id, MeasurementResult& result);
    bool validate_measurement_connection(const std::string& equipment_id) const;

    // Workflow automation
    bool execute_measurement_workflow(const std::string& specimen_name,
                                     const std::vector<MeasurementType>& measurements);
    bool handle_measurement_errors(const std::string& equipment_id, const std::string& error_message);
};

/**
 * @brief Global print quality validator instance
 */
extern PrintQualityValidator g_print_quality_validator;

/**
 * @brief Convenience functions for print quality validation
 */
bool initialize_print_quality_validation(const std::string& config_file);
PrintValidationResult validate_specimen_print(const std::string& specimen_name);
ComparativePrintAnalysis compare_slicer_performance(const std::string& specimen_name,
                                                   const std::vector<std::string>& slicers);
std::string generate_print_quality_report();
bool setup_standard_test_specimens();

} // namespace quality
} // namespace turbo_snail