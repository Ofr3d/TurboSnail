#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <functional>
#include "../config/materials/material_profile.hpp"
#include "print_quality_validation.hpp"
#include "dimensional_accuracy_validator.hpp"
#include "surface_finish_analyzer.hpp"

namespace turbo_snail::qa {

// Material test specimen types
enum class TestSpecimenType {
    CALIBRATION_CUBE,          // 20mm calibration cube
    TENSILE_BAR,              // ASTM D638 Type I tensile specimen
    FLEXURAL_BAR,             // ASTM D790 flexural test specimen
    IMPACT_SPECIMEN,          // Charpy/Izod impact specimen
    BRIDGING_TEST,            // Bridge span test (50-100mm)
    OVERHANG_TEST,            // Overhang angle test (15-75 degrees)
    ADHESION_TEST,            // Layer adhesion test specimen
    DIMENSIONAL_TEST,         // Precision measurement specimen
    COMPLEX_GEOMETRY,         // Complex multi-feature test part
    TEMPERATURE_TOWER,        // Temperature gradient tower
    SPEED_TOWER               // Speed gradient tower
};

// Material compatibility test categories
enum class CompatibilityTestCategory {
    THERMAL_COMPATIBILITY,    // Temperature range and stability
    MECHANICAL_COMPATIBILITY, // Strength, stiffness, and durability
    DIMENSIONAL_COMPATIBILITY, // Shrinkage and accuracy
    ADHESION_COMPATIBILITY,   // Layer bonding and bed adhesion
    FLOW_COMPATIBILITY,       // Flow behavior and extrusion
    SURFACE_COMPATIBILITY,    // Surface finish and appearance
    ENVIRONMENTAL_COMPATIBILITY, // Environmental factors
    PROCESS_COMPATIBILITY     // Printing process parameters
};

// Test result severity levels
enum class TestSeverity {
    PASS,                     // Test passed successfully
    WARNING,                  // Minor issue, functional but suboptimal
    FAILURE,                  // Significant issue, may affect functionality
    CRITICAL                  // Critical failure, unusable result
};

// Material test parameters
struct MaterialTestParameters {
    TestSpecimenType specimen_type;
    std::string slicer_config;
    std::string printer_profile;
    double layer_height;
    double nozzle_diameter;
    double print_speed;
    double extrusion_multiplier;
    double temperature_offset;  // ±°C from recommended
    double bed_temperature_offset;
    double chamber_temperature;
    int cooling_fan_speed;     // 0-100%
    bool use_raft;
    bool use_supports;
    std::string bed_adhesion_type;

    // Environmental conditions
    double ambient_temperature;
    double ambient_humidity;
    std::string enclosure_type; // "none", "partial", "full"

    // Test metadata
    std::string test_id;
    std::string operator_name;
    std::chrono::system_clock::time_point test_timestamp;
    int test_iteration;
};

// Material property measurement
struct MaterialPropertyMeasurement {
    std::string property_name;
    double measured_value;
    double expected_value;
    double tolerance;
    double deviation;
    TestSeverity severity;
    std::string notes;
    bool within_specification;
};

// Layer adhesion analysis
struct LayerAdhesionAnalysis {
    double tensile_strength;         // MPa
    double flexural_strength;        // MPa
    double impact_strength;          // J/m
    double layer_separation_resistance; // N/mm
    double inter_layer_bond_quality; // 0-100% rating
    bool delamination_detected;
    std::vector<std::string> failure_modes;
    double z_strength_anisotropy;    // Ratio of Z to XY strength
};

// Thermal analysis results
struct ThermalAnalysisResult {
    double glass_transition_temp;    // °C
    double heat_deflection_temp;     // °C
    double thermal_expansion_coeff;  // ppm/°C
    double thermal_conductivity;     // W/m·K
    double max_service_temperature;  // °C
    double min_print_temperature;    // °C
    double optimal_temp_range_low;   // °C
    double optimal_temp_range_high;  // °C
    bool thermal_degradation_detected;
    std::string thermal_stability_rating; // "excellent", "good", "fair", "poor"
};

// Environmental compatibility assessment
struct EnvironmentalCompatibility {
    double moisture_absorption_rate; // %/24h
    double uv_resistance_rating;     // 0-10 scale
    double chemical_resistance_rating; // 0-10 scale
    bool outdoor_suitable;
    bool food_safe_compliant;
    bool medical_grade_compliant;
    std::vector<std::string> environmental_hazards;
    std::vector<std::string> disposal_requirements;
    double biodegradation_period;    // years
};

// Compatibility test result
struct MaterialCompatibilityTest {
    std::string test_id;
    std::string material_profile_name;
    std::string printer_profile_name;
    CompatibilityTestCategory category;
    TestSeverity overall_severity;
    bool passed;

    // Test measurements
    std::vector<MaterialPropertyMeasurement> measurements;
    std::vector<PrintQualityMetric> print_quality_metrics;
    DimensionalAccuracyResult dimensional_accuracy;
    SurfaceFinishReport surface_finish;

    // Specialized analyses
    LayerAdhesionAnalysis layer_adhesion;
    ThermalAnalysisResult thermal_analysis;
    EnvironmentalCompatibility environmental;

    // Test parameters
    MaterialTestParameters test_parameters;

    // Results summary
    double overall_score;           // 0-100%
    int passed_tests;
    int failed_tests;
    int warning_tests;
    std::vector<std::string> recommendations;
    std::vector<std::string> issues_found;

    // Metadata
    std::chrono::system_clock::time_point test_timestamp;
    std::string operator_name;
    std::string test_location;
    std::string equipment_used;

    // Serialization
    std::string to_json() const;
    static MaterialCompatibilityTest from_json(const std::string& json);
};

// Material compatibility report
struct MaterialCompatibilityReport {
    std::string report_id;
    std::string material_profile_name;
    std::string material_type;
    std::string manufacturer;
    std::string report_title;

    // Overall compatibility assessment
    double overall_compatibility_score; // 0-100%
    TestSeverity overall_rating;
    bool is_recommended;
    bool is_certified;

    // Category breakdown
    std::map<CompatibilityTestCategory, double> category_scores;
    std::map<CompatibilityTestCategory, TestSeverity> category_ratings;

    // Test results
    std::vector<MaterialCompatibilityTest> test_results;

    // Performance metrics
    std::map<std::string, double> performance_metrics;
    std::map<std::string, std::string> performance_notes;

    // Compatibility recommendations
    std::vector<std::string> recommended_applications;
    std::vector<std::string> incompatible_applications;
    std::vector<std::string> optimal_conditions;
    std::vector<std::string> usage_guidelines;
    std::vector<std::string> safety_considerations;

    // Certification status
    std::map<std::string, bool> certifications;
    std::map<std::string, std::string> certification_notes;

    // Report metadata
    std::chrono::system_clock::time_point report_date;
    std::string generated_by;
    std::string report_version;
    std::string next_review_date;

    // Serialization
    std::string to_json() const;
    static MaterialCompatibilityReport from_json(const std::string& json);
    void export_to_pdf(const std::string& filename) const;
    void export_to_html(const std::string& filename) const;
};

// Material validation workflow
class MaterialValidationWorkflow {
public:
    MaterialValidationWorkflow(const std::string& material_name, const std::string& printer_profile);
    ~MaterialValidationWorkflow();

    // Core workflow execution
    bool execute_full_validation();
    bool execute_category_validation(CompatibilityTestCategory category);
    bool execute_quick_validation();  // Essential tests only

    // Test setup
    void set_test_parameters(const MaterialTestParameters& params);
    void add_custom_test(const std::string& test_name, std::function<bool()> test_function);
    void set_tolerance_multiplier(double multiplier);  // Adjust test strictness

    // Progress monitoring
    double get_progress_percentage() const;
    std::string get_current_phase() const;
    std::vector<std::string> get_completed_tests() const;
    std::vector<std::string> get_pending_tests() const;

    // Results access
    MaterialCompatibilityReport get_compatibility_report() const;
    std::vector<MaterialCompatibilityTest> get_test_results() const;
    bool is_validation_complete() const;

    // Event callbacks
    void set_progress_callback(std::function<void(double, const std::string&)> callback);
    void set_test_complete_callback(std::function<void(const MaterialCompatibilityTest&)> callback);
    void set_error_callback(std::function<void(const std::string&)> callback);

private:
    std::string material_name_;
    std::string printer_profile_;
    MaterialTestParameters test_params_;
    std::vector<MaterialCompatibilityTest> test_results_;
    MaterialCompatibilityReport final_report_;
    double tolerance_multiplier_ = 1.0;

    // Test functions
    bool run_thermal_compatibility_tests();
    bool run_mechanical_compatibility_tests();
    bool run_dimensional_compatibility_tests();
    bool run_adhesion_compatibility_tests();
    bool run_flow_compatibility_tests();
    bool run_surface_compatibility_tests();
    bool run_environmental_compatibility_tests();
    bool run_process_compatibility_tests();

    // Utility functions
    bool setup_test_environment();
    bool validate_test_specimen(const std::string& specimen_id);
    bool cleanup_test_environment();
    void generate_final_report();

    // Callbacks
    std::function<void(double, const std::string&)> progress_callback_;
    std::function<void(const MaterialCompatibilityTest&)> test_complete_callback_;
    std::function<void(const std::string&)> error_callback_;

    // State tracking
    std::vector<std::string> completed_tests_;
    std::vector<std::string> pending_tests_;
    std::string current_phase_;
    bool validation_complete_ = false;
};

// Material compatibility database
class MaterialCompatibilityDatabase {
public:
    // Database operations
    static bool initialize_database();
    static bool store_compatibility_report(const MaterialCompatibilityReport& report);
    static bool store_test_result(const MaterialCompatibilityTest& test);

    // Query operations
    static MaterialCompatibilityReport get_compatibility_report(const std::string& material_name);
    static std::vector<MaterialCompatibilityTest> get_test_results(const std::string& material_name);
    static std::vector<MaterialCompatibilityReport> get_reports_by_material_type(const std::string& material_type);
    static std::vector<MaterialCompatibilityReport> get_reports_by_manufacturer(const std::string& manufacturer);

    // Compatibility queries
    static std::vector<std::string> get_compatible_materials(const std::string& printer_profile);
    static std::vector<std::string> get_incompatible_materials(const std::string& printer_profile);
    static double get_compatibility_score(const std::string& material_name, const std::string& printer_profile);

    // Analytics
    static std::map<std::string, double> get_material_performance_ratings();
    static std::map<std::string, std::vector<std::string>> get_common_issues_by_material();
    static std::vector<std::string> get_top_performing_materials();
    static std::vector<std::string> get_materials_needing_attention();

    // Maintenance
    static bool archive_old_reports(int days_old = 365);
    static bool cleanup_test_data();
    static bool export_database(const std::string& export_path);
    static bool import_database(const std::string& import_path);

    // Statistics
    static int get_total_test_count();
    static int get_total_report_count();
    static double get_average_compatibility_score();
    static std::map<std::string, int> get_material_test_counts();

private:
    static std::string get_database_path();
    static bool ensure_database_directory();
    static bool create_database_tables();
    static bool validate_database_integrity();
};

// Main material compatibility validator
class MaterialCompatibilityValidator {
public:
    MaterialCompatibilityValidator();
    ~MaterialCompatibilityValidator();

    // Main validation interface
    MaterialCompatibilityReport validate_material_compatibility(
        const std::string& material_name,
        const std::string& printer_profile,
        const MaterialTestParameters& test_params = MaterialTestParameters());

    // Batch validation
    std::vector<MaterialCompatibilityReport> validate_multiple_materials(
        const std::vector<std::string>& material_names,
        const std::string& printer_profile);

    // Quick compatibility check
    bool is_material_compatible(
        const std::string& material_name,
        const std::string& printer_profile,
        double minimum_score = 70.0);

    // Recommendation engine
    std::vector<std::string> get_material_recommendations(
        const std::string& printer_profile,
        const std::string& application_type);

    std::vector<std::string> get_optimal_settings(
        const std::string& material_name,
        const std::string& printer_profile);

    // Validation scheduling
    bool schedule_validation(const std::string& material_name, const std::string& printer_profile);
    bool cancel_scheduled_validation(const std::string& validation_id);
    std::vector<std::string> get_scheduled_validations();

    // Configuration
    void set_validation_standards(double minimum_score = 70.0, bool strict_mode = false);
    void set_test_environment(const std::string& environment_config);
    void enable_auto_calibration(bool enable);

    // Results and reporting
    std::vector<MaterialCompatibilityReport> get_recent_reports(int count = 10);
    MaterialCompatibilityReport get_latest_report(const std::string& material_name);
    std::string generate_compatibility_summary(const std::string& material_name);

    // Monitoring and alerts
    void set_alert_callback(std::function<void(const std::string&, TestSeverity)> callback);
    void enable_real_time_monitoring(bool enable);

private:
    double minimum_score_ = 70.0;
    bool strict_mode_ = false;
    bool auto_calibration_ = false;
    bool real_time_monitoring_ = false;

    std::unique_ptr<MaterialValidationWorkflow> workflow_;
    std::unique_ptr<PrintQualityValidator> quality_validator_;
    std::unique_ptr<DimensionalAccuracyValidator> dimensional_validator_;
    std::unique_ptr<SurfaceFinishAnalyzer> surface_analyzer_;

    // Validation management
    std::map<std::string, std::chrono::system_clock::time_point> scheduled_validations_;
    std::vector<MaterialCompatibilityReport> recent_reports_;

    // Callbacks
    std::function<void(const std::string&, TestSeverity)> alert_callback_;

    // Internal methods
    bool setup_validation_environment();
    bool cleanup_validation_environment();
    bool run_pre_validation_checks(const std::string& material_name);
    bool run_post_validation_analysis(MaterialCompatibilityReport& report);
    void schedule_next_validation();

    // Utility methods
    double calculate_compatibility_score(const MaterialCompatibilityTest& test);
    TestSeverity determine_severity_level(double score, const std::vector<MaterialPropertyMeasurement>& measurements);
    std::vector<std::string> generate_recommendations(const MaterialCompatibilityTest& test);
};

// Factory function for creating validators
std::unique_ptr<MaterialCompatibilityValidator> create_material_compatibility_validator();

} // namespace turbo_snail::qa