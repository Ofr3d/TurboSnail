/**
 * @file quality_standards.hpp
 * @brief Comprehensive quality standards and metrics for TurboSnail 3D slicer
 *
 * This file defines the quality assurance framework, standards, and metrics
 * that TurboSnail must meet to exceed commercial slicer quality standards.
 */

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <memory>

namespace turbo_snail {
namespace quality {

/**
 * @brief Quality standard categories
 */
enum class QualityCategory {
    PRINT_QUALITY,        // Final print output quality
    PERFORMANCE,          // Speed and resource efficiency
    RELIABILITY,          // Stability and error handling
    USER_EXPERIENCE,      // Usability and workflow
    COMPATIBILITY,        // File and printer compatibility
    ACCURACY,             // Dimensional and geometric accuracy
    SURFACE_FINISH,       // Surface quality assessment
    MATERIAL_USAGE,       // Material efficiency and estimation
    TIME_ESTIMATION,      // Print time prediction accuracy
    STRUCTURAL_INTEGRITY  // Strength and reliability of prints
};

/**
 * @brief Quality levels for different standards
 */
enum class QualityLevel {
    UNACCEPTABLE,         // Fails minimum requirements
    BASIC,               // Meets minimum requirements
    GOOD,                // Above average quality
    EXCELLENT,           // High quality standard
    EXCEPTIONAL,         // Industry-leading quality
    MARKET_LEADING       // Sets new industry standards
};

/**
 * @brief Quality metrics for print quality assessment
 */
struct PrintQualityMetrics {
    // Dimensional accuracy (mm)
    double dimensional_accuracy_xy;     // XY plane accuracy
    double dimensional_accuracy_z;      // Z axis accuracy
    double dimensional_tolerance;       // Overall tolerance

    // Surface quality assessment
    double surface_roughness;          // Ra surface roughness (μm)
    double layer_visibility;           // Visual layer line assessment (1-10)
    double stringing_assessment;       // Stringing quality score (1-10)
    double warping_measurement;        // Warping in mm

    // Structural integrity
    double tensile_strength_mpa;       // Measured tensile strength
    double layer_adhesion_score;       // Layer bonding assessment (1-10)
    double infill_density_accuracy;    // Actual vs intended infill %

    // Fine detail quality
    double detail_resolution_mm;       // Smallest reproducible detail
    double overhang_quality_score;    // Overhang printing quality (1-10)
    double bridge_quality_score;      // Bridge printing quality (1-10)

    // Overall quality scores
    QualityLevel overall_quality;
    double quality_score;              // 0-100 comprehensive score

    PrintQualityMetrics() : dimensional_accuracy_xy(0.0), dimensional_accuracy_z(0.0),
                          dimensional_tolerance(0.0), surface_roughness(0.0),
                          layer_visibility(0.0), stringing_assessment(0.0),
                          warping_measurement(0.0), tensile_strength_mpa(0.0),
                          layer_adhesion_score(0.0), infill_density_accuracy(0.0),
                          detail_resolution_mm(0.0), overhang_quality_score(0.0),
                          bridge_quality_score(0.0), overall_quality(QualityLevel::UNACCEPTABLE),
                          quality_score(0.0) {}
};

/**
 * @brief Performance quality metrics
 */
struct PerformanceMetrics {
    // Slicing performance
    double slicing_time_ms;            // Time to slice benchmark model
    double memory_usage_mb;           // Peak memory usage
    double cpu_usage_percent;          // CPU utilization during slicing
    double gpu_usage_percent;          // GPU utilization when available

    // File I/O performance
    double file_load_time_ms;          // Time to load benchmark file
    double file_save_time_ms;          // Time to save G-code file

    // UI responsiveness
    double ui_response_time_ms;        // UI interaction response time
    double viewport_fps;               // 3D viewport frame rate
    double large_model_handling_ms;   // Time to handle large models

    // Resource efficiency
    double memory_efficiency_score;    // Memory usage vs model size ratio
    double cpu_efficiency_score;       // Instructions per cycle efficiency

    PerformanceMetrics() : slicing_time_ms(0.0), memory_usage_mb(0.0),
                          cpu_usage_percent(0.0), gpu_usage_percent(0.0),
                          file_load_time_ms(0.0), file_save_time_ms(0.0),
                          ui_response_time_ms(0.0), viewport_fps(0.0),
                          large_model_handling_ms(0.0), memory_efficiency_score(0.0),
                          cpu_efficiency_score(0.0) {}
};

/**
 * @brief User experience quality metrics
 */
struct UserExperienceMetrics {
    // Workflow efficiency
    double time_to_first_slice;        // Time from launch to first slice
    double settings_access_time_ms;     // Time to access key settings
    double file_operations_score;     // File operation ease (1-10)

    // Interface quality
    double interface_intuitiveness;    // Interface ease of use (1-10)
    double visual_clarity_score;       // Visual design quality (1-10)
    double error_handling_score;       // Error message quality (1-10)

    // Learning curve
    double new_user_time_to_productivity; // Minutes to become productive
    double feature_discovery_score;    // Ease of finding features (1-10)
    double help_system_effectiveness;   // Help system usefulness (1-10)

    // Satisfaction metrics
    double overall_satisfaction;       // Overall user satisfaction (1-10)
    double recommendation_likelihood; // Likelihood to recommend (1-10)

    UserExperienceMetrics() : time_to_first_slice(0.0), settings_access_time_ms(0.0),
                            file_operations_score(0.0), interface_intuitiveness(0.0),
                            visual_clarity_score(0.0), error_handling_score(0.0),
                            new_user_time_to_productivity(0.0), feature_discovery_score(0.0),
                            help_system_effectiveness(0.0), overall_satisfaction(0.0),
                            recommendation_likelihood(0.0) {}
};

/**
 * @brief Compatibility quality metrics
 */
struct CompatibilityMetrics {
    // File format compatibility
    double stl_compatibility_score;    // STL file handling (1-10)
    double obj_compatibility_score;    // OBJ file handling (1-10)
    double three_mf_compatibility_score; // 3MF file handling (1-10)
    double step_compatibility_score;   // STEP file handling (1-10)

    // Printer compatibility
    size_t supported_printer_profiles; // Number of supported printers
    double printer_discovery_score;    // Auto-detection reliability (1-10)
    double connectivity_success_rate;   // Successful connection rate (%)

    // G-code compatibility
    double gcode_standard_compliance;   // Standards compliance (1-10)
    double manufacturer_specific_score;  // Manufacturer-specific features (1-10)

    CompatibilityMetrics() : stl_compatibility_score(0.0), obj_compatibility_score(0.0),
                           three_mf_compatibility_score(0.0), step_compatibility_score(0.0),
                           supported_printer_profiles(0), printer_discovery_score(0.0),
                           connectivity_success_rate(0.0), gcode_standard_compliance(0.0),
                           manufacturer_specific_score(0.0) {}
};

/**
 * @brief Quality benchmark standards
 */
struct QualityStandards {
    // Print quality standards (must exceed these values)
    PrintQualityMetrics print_quality_minimums;
    PrintQualityMetrics print_quality_targets;
    PrintQualityMetrics print_quality_excellence;

    // Performance standards
    PerformanceMetrics performance_minimums;
    PerformanceMetrics performance_targets;
    PerformanceMetrics performance_excellence;

    // User experience standards
    UserExperienceMetrics ux_minimums;
    UserExperienceMetrics ux_targets;
    UserExperienceMetrics ux_excellence;

    // Compatibility standards
    CompatibilityMetrics compatibility_minimums;
    CompatibilityMetrics compatibility_targets;
    CompatibilityMetrics compatibility_excellence;

    // Overall quality thresholds
    double minimum_overall_score;      // Minimum acceptable score (0-100)
    double target_overall_score;       // Target quality score (0-100)
    double excellence_overall_score;   // Excellence threshold (0-100)

    QualityStandards() : minimum_overall_score(70.0), target_overall_score(85.0),
                       excellence_overall_score(95.0) {}
};

/**
 * @brief Quality assessment result
 */
struct QualityAssessment {
    std::string assessment_id;
    std::string test_model_name;
    std::string slicer_version;
    std::string printer_used;
    std::string material_used;

    std::chrono::system_clock::time_point assessment_date;

    PrintQualityMetrics print_quality;
    PerformanceMetrics performance;
    UserExperienceMetrics user_experience;
    CompatibilityMetrics compatibility;

    double overall_score;
    QualityLevel overall_level;
    std::vector<std::string> strengths;
    std::vector<std::string> weaknesses;
    std::vector<std::string> recommendations;

    bool meets_minimum_standards;
    bool meets_target_standards;
    bool meets_excellence_standards;

    QualityAssessment() : overall_score(0.0), overall_level(QualityLevel::UNACCEPTABLE),
                         meets_minimum_standards(false), meets_target_standards(false),
                         meets_excellence_standards(false) {}
};

/**
 * @brief Benchmark test models for quality assessment
 */
struct BenchmarkModel {
    std::string name;
    std::string file_path;
    std::string description;
    size_t triangle_count;
    double bounding_box_volume_cm3;

    // Quality focus areas
    bool tests_dimensional_accuracy;
    bool tests_surface_quality;
    bool tests_structural_integrity;
    bool tests_detail_resolution;
    bool tests_overhang_performance;
    bool tests_bridge_performance;

    // Difficulty level
    int difficulty_score;  // 1-10, where 10 is most difficult

    // Expected print time (minutes)
    double expected_print_time;

    BenchmarkModel() : triangle_count(0), bounding_box_volume_cm3(0.0),
                      tests_dimensional_accuracy(false), tests_surface_quality(false),
                      tests_structural_integrity(false), tests_detail_resolution(false),
                      tests_overhang_performance(false), tests_bridge_performance(false),
                      difficulty_score(0), expected_print_time(0.0) {}
};

/**
 * @brief Quality assurance manager
 */
class QualityAssuranceManager {
public:
    QualityAssuranceManager();
    ~QualityAssuranceManager();

    // Standards management
    bool load_quality_standards(const std::string& config_file);
    bool save_quality_standards(const std::string& config_file) const;
    const QualityStandards& get_quality_standards() const { return standards_; }
    void set_quality_standards(const QualityStandards& standards) { standards_ = standards; }

    // Benchmark models management
    bool load_benchmark_models(const std::string& config_file);
    bool save_benchmark_models(const std::string& config_file) const;
    const std::vector<BenchmarkModel>& get_benchmark_models() const { return benchmark_models_; }
    void add_benchmark_model(const BenchmarkModel& model);
    bool remove_benchmark_model(const std::string& model_name);

    // Quality assessment
    QualityAssessment assess_print_quality(const std::string& model_name,
                                         const std::string& printer_profile,
                                         const std::string& material_profile);
    QualityAssessment assess_performance(const std::string& test_model);
    QualityAssessment assess_user_experience();
    QualityAssessment assess_compatibility();

    // Comparative analysis
    std::vector<QualityAssessment> compare_with_competitors(const std::string& model_name,
                                                           const std::vector<std::string>& competitor_slicers);

    // Reporting
    std::string generate_quality_report(const QualityAssessment& assessment) const;
    std::string generate_comparative_report(const std::vector<QualityAssessment>& assessments) const;
    bool export_quality_data(const QualityAssessment& assessment, const std::string& filename) const;

    // Quality tracking
    bool initialize_quality_database(const std::string& database_path);
    bool record_quality_assessment(const QualityAssessment& assessment);
    std::vector<QualityAssessment> get_historical_quality_data(const std::string& model_name,
                                                              const std::chrono::system_clock::time_point& start_date,
                                                              const std::chrono::system_clock::time_point& end_date);

    // Quality improvement
    std::vector<std::string> identify_quality_improvement_opportunities();
    bool track_quality_improvements(const std::string& improvement_id,
                                   const std::vector<QualityAssessment>& before_assessments,
                                   const std::vector<QualityAssessment>& after_assessments);

private:
    QualityStandards standards_;
    std::vector<BenchmarkModel> benchmark_models_;
    std::string database_path_;

    // Quality assessment helpers
    bool validate_print_quality_requirements(const PrintQualityMetrics& metrics,
                                            const QualityStandards& standards,
                                            QualityAssessment& assessment);
    bool validate_performance_requirements(const PerformanceMetrics& metrics,
                                          const QualityStandards& standards,
                                          QualityAssessment& assessment);
    bool validate_ux_requirements(const UserExperienceMetrics& metrics,
                                 const QualityStandards& standards,
                                 QualityAssessment& assessment);
    bool validate_compatibility_requirements(const CompatibilityMetrics& metrics,
                                           const QualityStandards& standards,
                                           QualityAssessment& assessment);

    // Benchmark helpers
    BenchmarkModel load_benchmark_model_from_file(const std::string& file_path);
    bool validate_benchmark_model(const BenchmarkModel& model) const;

    // Scoring algorithms
    double calculate_print_quality_score(const PrintQualityMetrics& metrics) const;
    double calculate_performance_score(const PerformanceMetrics& metrics) const;
    double calculate_ux_score(const UserExperienceMetrics& metrics) const;
    double calculate_compatibility_score(const CompatibilityMetrics& metrics) const;

    QualityLevel determine_quality_level(double score) const;
    std::vector<std::string> identify_strengths(const QualityAssessment& assessment) const;
    std::vector<std::string> identify_weaknesses(const QualityAssessment& assessment) const;
    std::vector<std::string> generate_recommendations(const QualityAssessment& assessment) const;

    // Database operations
    bool create_quality_tables();
    bool insert_quality_assessment(const QualityAssessment& assessment);
    std::vector<QualityAssessment> query_quality_assessments(const std::string& where_clause) const;
};

/**
 * @brief Print quality validator for real-world testing
 */
class PrintQualityValidator {
public:
    PrintQualityValidator();
    ~PrintQualityValidator();

    // Test execution
    bool execute_print_test(const std::string& model_path, const std::string& printer_profile,
                           const std::string& material_profile, QualityAssessment& result);
    bool execute_comparative_test(const std::string& model_path,
                                 const std::vector<std::string>& slicer_configs,
                                 std::vector<QualityAssessment>& results);

    // Measurement tools
    bool measure_dimensional_accuracy(const std::string& printed_model_path,
                                     PrintQualityMetrics& metrics);
    bool measure_surface_quality(const std::string& printed_model_path,
                               PrintQualityMetrics& metrics);
    bool measure_structural_integrity(const std::string& printed_model_path,
                                    PrintQualityMetrics& metrics);

    // Statistical analysis
    bool calculate_statistical_significance(const std::vector<QualityAssessment>& assessments,
                                           double& confidence_level,
                                           double& margin_of_error);
    bool identify_quality_trends(const std::vector<QualityAssessment>& historical_data,
                                std::vector<std::string>& trends);

private:
    std::string measurement_equipment_config_;
    std::vector<std::string> calibration_models_;

    // Measurement helpers
    double calibrate_measurement_equipment();
    bool validate_measurement_accuracy();
    std::vector<double> collect_measurements(const std::string& model_path,
                                           const std::string& measurement_type);
};

/**
 * @brief Automated quality testing system
 */
class AutomatedQualityTester {
public:
    AutomatedQualityTester();
    ~AutomatedQualityTester();

    // Test suite management
    bool load_test_suite(const std::string& suite_config);
    bool create_comprehensive_test_suite();
    bool run_quality_tests(bool run_print_tests = false, bool run_performance_tests = true,
                          bool run_ux_tests = true, bool run_compatibility_tests = true);

    // Continuous quality monitoring
    bool setup_continuous_monitoring(const std::string& monitoring_config);
    bool check_quality_regressions();
    bool generate_quality_alerts(const std::vector<QualityAssessment>& latest_results);

    // Reporting and dashboards
    std::string generate_quality_dashboard() const;
    bool export_quality_metrics(const std::string& export_path) const;
    bool setup_quality_web_dashboard(const std::string& dashboard_config);

private:
    std::vector<QualityAssessment> test_results_;
    std::string monitoring_config_path_;

    // Test automation helpers
    bool run_print_quality_tests();
    bool run_performance_tests();
    bool run_user_experience_tests();
    bool run_compatibility_tests();

    // Analysis helpers
    bool analyze_quality_trends();
    bool detect_performance_regressions();
    bool generate_quality_predictions();
};

/**
 * @brief Global quality assurance manager instance
 */
extern QualityAssuranceManager g_quality_assurance_manager;

/**
 * @brief Convenience functions for quality assessment
 */
bool initialize_quality_assurance(const std::string& config_file);
QualityAssessment assess_current_quality(const std::string& benchmark_model = "");
std::string generate_quality_report();
bool check_quality_standards_compliance();
std::vector<std::string> get_quality_improvement_recommendations();

} // namespace quality
} // namespace turbo_snail