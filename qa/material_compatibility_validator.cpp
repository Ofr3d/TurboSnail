#include "material_compatibility_validator.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <random>
#include <filesystem>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
namespace fs = std::filesystem;

namespace turbo_snail::qa {

// Material test parameters default constructor
MaterialTestParameters::MaterialTestParameters()
    : specimen_type(TestSpecimenType::CALIBRATION_CUBE)
    , layer_height(0.2)
    , nozzle_diameter(0.4)
    , print_speed(50.0)
    , extrusion_multiplier(1.0)
    , temperature_offset(0.0)
    , bed_temperature_offset(0.0)
    , chamber_temperature(25.0)
    , cooling_fan_speed(100)
    , use_raft(false)
    , use_supports(false)
    , bed_adhesion_type("brim")
    , ambient_temperature(23.0)
    , ambient_humidity(45.0)
    , enclosure_type("none")
    , test_iteration(1) {

    test_id = "MAT_TEST_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    test_timestamp = std::chrono::system_clock::now();
    operator_name = "QA_System";
}

// Material property measurement constructor
MaterialPropertyMeasurement::MaterialPropertyMeasurement()
    : measured_value(0.0)
    , expected_value(0.0)
    , tolerance(0.0)
    , deviation(0.0)
    , severity(TestSeverity::PASS)
    , within_specification(false) {
}

// Layer adhesion analysis constructor
LayerAdhesionAnalysis::LayerAdhesionAnalysis()
    : tensile_strength(0.0)
    , flexural_strength(0.0)
    , impact_strength(0.0)
    , layer_separation_resistance(0.0)
    , inter_layer_bond_quality(0.0)
    , delamination_detected(false)
    , z_strength_anisotropy(0.0) {
}

// Thermal analysis result constructor
ThermalAnalysisResult::ThermalAnalysisResult()
    : glass_transition_temp(0.0)
    , heat_deflection_temp(0.0)
    , thermal_expansion_coeff(0.0)
    , thermal_conductivity(0.0)
    , max_service_temperature(0.0)
    , min_print_temperature(0.0)
    , optimal_temp_range_low(0.0)
    , optimal_temp_range_high(0.0)
    , thermal_degradation_detected(false)
    , thermal_stability_rating("unknown") {
}

// Environmental compatibility constructor
EnvironmentalCompatibility::EnvironmentalCompatibility()
    : moisture_absorption_rate(0.0)
    , uv_resistance_rating(0.0)
    , chemical_resistance_rating(0.0)
    , outdoor_suitable(false)
    , food_safe_compliant(false)
    , medical_grade_compliant(false)
    , biodegradation_period(0.0) {
}

// Material compatibility test constructor
MaterialCompatibilityTest::MaterialCompatibilityTest()
    : category(CompatibilityTestCategory::THERMAL_COMPATIBILITY)
    , overall_severity(TestSeverity::PASS)
    , passed(false)
    , overall_score(0.0)
    , passed_tests(0)
    , failed_tests(0)
    , warning_tests(0)
    , test_timestamp(std::chrono::system_clock::now()) {
}

// Material compatibility report constructor
MaterialCompatibilityReport::MaterialCompatibilityReport()
    : overall_compatibility_score(0.0)
    , overall_rating(TestSeverity::PASS)
    , is_recommended(false)
    , is_certified(false)
    , report_date(std::chrono::system_clock::now())
    , report_version("1.0") {
}

// JSON serialization for MaterialCompatibilityTest
std::string MaterialCompatibilityTest::to_json() const {
    json j;
    j["test_id"] = test_id;
    j["material_profile_name"] = material_profile_name;
    j["printer_profile_name"] = printer_profile_name;
    j["category"] = static_cast<int>(category);
    j["overall_severity"] = static_cast<int>(overall_severity);
    j["passed"] = passed;
    j["overall_score"] = overall_score;
    j["passed_tests"] = passed_tests;
    j["failed_tests"] = failed_tests;
    j["warning_tests"] = warning_tests;
    j["test_timestamp"] = std::chrono::system_clock::to_time_t(test_timestamp);
    j["operator_name"] = operator_name;
    j["test_location"] = test_location;
    j["equipment_used"] = equipment_used;

    // Convert issues and recommendations
    j["issues_found"] = issues_found;
    j["recommendations"] = recommendations;

    return j.dump(4);
}

MaterialCompatibilityTest MaterialCompatibilityTest::from_json(const std::string& json_str) {
    MaterialCompatibilityTest test;
    try {
        json j = json::parse(json_str);
        test.test_id = j["test_id"];
        test.material_profile_name = j["material_profile_name"];
        test.printer_profile_name = j["printer_profile_name"];
        test.category = static_cast<CompatibilityTestCategory>(j["category"]);
        test.overall_severity = static_cast<TestSeverity>(j["overall_severity"]);
        test.passed = j["passed"];
        test.overall_score = j["overall_score"];
        test.passed_tests = j["passed_tests"];
        test.failed_tests = j["failed_tests"];
        test.warning_tests = j["warning_tests"];
        test.test_timestamp = std::chrono::system_clock::from_time_t(j["test_timestamp"]);
        test.operator_name = j["operator_name"];
        test.test_location = j["test_location"];
        test.equipment_used = j["equipment_used"];

        test.issues_found = j["issues_found"].get<std::vector<std::string>>();
        test.recommendations = j["recommendations"].get<std::vector<std::string>>();
    } catch (const json::exception& e) {
        LOG_ERROR("Failed to parse MaterialCompatibilityTest JSON: " + std::string(e.what()));
    }
    return test;
}

// JSON serialization for MaterialCompatibilityReport
std::string MaterialCompatibilityReport::to_json() const {
    json j;
    j["report_id"] = report_id;
    j["material_profile_name"] = material_profile_name;
    j["material_type"] = material_type;
    j["manufacturer"] = manufacturer;
    j["report_title"] = report_title;
    j["overall_compatibility_score"] = overall_compatibility_score;
    j["overall_rating"] = static_cast<int>(overall_rating);
    j["is_recommended"] = is_recommended;
    j["is_certified"] = is_certified;
    j["report_date"] = std::chrono::system_clock::to_time_t(report_date);
    j["generated_by"] = generated_by;
    j["report_version"] = report_version;

    // Category scores and ratings
    json category_scores_json;
    json category_ratings_json;
    for (const auto& [category, score] : category_scores) {
        category_scores_json[std::to_string(static_cast<int>(category))] = score;
    }
    for (const auto& [category, rating] : category_ratings) {
        category_ratings_json[std::to_string(static_cast<int>(category))] = static_cast<int>(rating);
    }
    j["category_scores"] = category_scores_json;
    j["category_ratings"] = category_ratings_json;

    // Test results
    json test_results_json;
    for (const auto& test : test_results) {
        test_results_json.push_back(json::parse(test.to_json()));
    }
    j["test_results"] = test_results_json;

    // Recommendations and guidelines
    j["recommended_applications"] = recommended_applications;
    j["incompatible_applications"] = incompatible_applications;
    j["optimal_conditions"] = optimal_conditions;
    j["usage_guidelines"] = usage_guidelines;
    j["safety_considerations"] = safety_considerations;

    return j.dump(4);
}

MaterialCompatibilityReport MaterialCompatibilityReport::from_json(const std::string& json_str) {
    MaterialCompatibilityReport report;
    try {
        json j = json::parse(json_str);
        report.report_id = j["report_id"];
        report.material_profile_name = j["material_profile_name"];
        report.material_type = j["material_type"];
        report.manufacturer = j["manufacturer"];
        report.report_title = j["report_title"];
        report.overall_compatibility_score = j["overall_compatibility_score"];
        report.overall_rating = static_cast<TestSeverity>(j["overall_rating"]);
        report.is_recommended = j["is_recommended"];
        report.is_certified = j["is_certified"];
        report.report_date = std::chrono::system_clock::from_time_t(j["report_date"]);
        report.generated_by = j["generated_by"];
        report.report_version = j["report_version"];

        // Parse category scores and ratings
        if (j.contains("category_scores")) {
            for (const auto& [key, value] : j["category_scores"].items()) {
                CompatibilityTestCategory category = static_cast<CompatibilityTestCategory>(std::stoi(key));
                report.category_scores[category] = value.get<double>();
            }
        }

        if (j.contains("category_ratings")) {
            for (const auto& [key, value] : j["category_ratings"].items()) {
                CompatibilityTestCategory category = static_cast<CompatibilityTestCategory>(std::stoi(key));
                report.category_ratings[category] = static_cast<TestSeverity>(value.get<int>());
            }
        }

        // Parse test results
        if (j.contains("test_results")) {
            for (const auto& test_json : j["test_results"]) {
                report.test_results.push_back(MaterialCompatibilityTest::from_json(test_json.dump()));
            }
        }

        // Parse recommendations
        report.recommended_applications = j["recommended_applications"].get<std::vector<std::string>>();
        report.incompatible_applications = j["incompatible_applications"].get<std::vector<std::string>>();
        report.optimal_conditions = j["optimal_conditions"].get<std::vector<std::string>>();
        report.usage_guidelines = j["usage_guidelines"].get<std::vector<std::string>>();
        report.safety_considerations = j["safety_considerations"].get<std::vector<std::string>>();
    } catch (const json::exception& e) {
        LOG_ERROR("Failed to parse MaterialCompatibilityReport JSON: " + std::string(e.what()));
    }
    return report;
}

void MaterialCompatibilityReport::export_to_pdf(const std::string& filename) const {
    // Placeholder for PDF export implementation
    LOG_INFO("PDF export requested for report: " + filename);
    // In a real implementation, this would use a PDF library like libharu or PDFium
}

void MaterialCompatibilityReport::export_to_html(const std::string& filename) const {
    std::ofstream html_file(filename);
    if (!html_file.is_open()) {
        LOG_ERROR("Failed to create HTML report file: " + filename);
        return;
    }

    html_file << "<!DOCTYPE html>\n";
    html_file << "<html>\n<head>\n";
    html_file << "<title>Material Compatibility Report - " << material_profile_name << "</title>\n";
    html_file << "<style>\n";
    html_file << "body { font-family: Arial, sans-serif; margin: 40px; }\n";
    html_file << ".header { background-color: #f0f0f0; padding: 20px; border-radius: 5px; }\n";
    html_file << ".score { font-size: 24px; font-weight: bold; color: #2e7d32; }\n";
    html_file << ".section { margin: 20px 0; padding: 15px; border-left: 4px solid #1976d2; }\n";
    html_file << ".recommendation { background-color: #e8f5e8; padding: 10px; margin: 5px 0; border-radius: 3px; }\n";
    html_file << ".warning { background-color: #fff3e0; padding: 10px; margin: 5px 0; border-radius: 3px; }\n";
    html_file << ".error { background-color: #ffebee; padding: 10px; margin: 5px 0; border-radius: 3px; }\n";
    html_file << "table { border-collapse: collapse; width: 100%; margin: 10px 0; }\n";
    html_file << "th, td { border: 1px solid #ddd; padding: 8px; text-align: left; }\n";
    html_file << "th { background-color: #f2f2f2; }\n";
    html_file << "</style>\n</head>\n<body>\n";

    html_file << "<div class='header'>\n";
    html_file << "<h1>Material Compatibility Report</h1>\n";
    html_file << "<h2>" << material_profile_name << " (" << material_type << ")</h2>\n";
    html_file << "<p><strong>Manufacturer:</strong> " << manufacturer << "</p>\n";
    html_file << "<p><strong>Overall Compatibility Score:</strong> <span class='score'>"
              << std::fixed << std::setprecision(1) << overall_compatibility_score << "%</span></p>\n";
    html_file << "<p><strong>Status:</strong> " << (is_recommended ? "Recommended" : "Not Recommended") << "</p>\n";
    html_file << "<p><strong>Certified:</strong> " << (is_certified ? "Yes" : "No") << "</p>\n";
    html_file << "<p><strong>Report Date:</strong> " << std::put_time(std::localtime(&std::chrono::system_clock::to_time_t(report_date)), "%Y-%m-%d %H:%M:%S") << "</p>\n";
    html_file << "</div>\n";

    html_file << "<div class='section'>\n";
    html_file << "<h3>Category Breakdown</h3>\n";
    html_file << "<table>\n";
    html_file << "<tr><th>Category</th><th>Score</th><th>Rating</th></tr>\n";
    for (const auto& [category, score] : category_scores) {
        std::string category_name;
        switch (category) {
            case CompatibilityTestCategory::THERMAL_COMPATIBILITY: category_name = "Thermal"; break;
            case CompatibilityTestCategory::MECHANICAL_COMPATIBILITY: category_name = "Mechanical"; break;
            case CompatibilityTestCategory::DIMENSIONAL_COMPATIBILITY: category_name = "Dimensional"; break;
            case CompatibilityTestCategory::ADHESION_COMPATIBILITY: category_name = "Adhesion"; break;
            case CompatibilityTestCategory::FLOW_COMPATIBILITY: category_name = "Flow"; break;
            case CompatibilityTestCategory::SURFACE_COMPATIBILITY: category_name = "Surface"; break;
            case CompatibilityTestCategory::ENVIRONMENTAL_COMPATIBILITY: category_name = "Environmental"; break;
            case CompatibilityTestCategory::PROCESS_COMPATIBILITY: category_name = "Process"; break;
        }
        html_file << "<tr><td>" << category_name << "</td><td>" << std::fixed << std::setprecision(1) << score << "%</td><td>"
                  << static_cast<int>(category_ratings.at(category)) << "</td></tr>\n";
    }
    html_file << "</table>\n";
    html_file << "</div>\n";

    html_file << "<div class='section'>\n";
    html_file << "<h3>Recommendations</h3>\n";
    for (const auto& rec : recommendations) {
        html_file << "<div class='recommendation'>" << rec << "</div>\n";
    }
    html_file << "</div>\n";

    html_file << "<div class='section'>\n";
    html_file << "<h3>Optimal Conditions</h3>\n";
    for (const auto& condition : optimal_conditions) {
        html_file << "<div class='recommendation'>" << condition << "</div>\n";
    }
    html_file << "</div>\n";

    html_file << "<div class='section'>\n";
    html_file << "<h3>Safety Considerations</h3>\n";
    for (const auto& safety : safety_considerations) {
        html_file << "<div class='warning'>" << safety << "</div>\n";
    }
    html_file << "</div>\n";

    html_file << "</body>\n</html>\n";
    html_file.close();

    LOG_INFO("HTML report exported to: " + filename);
}

// MaterialValidationWorkflow implementation
MaterialValidationWorkflow::MaterialValidationWorkflow(const std::string& material_name, const std::string& printer_profile)
    : material_name_(material_name), printer_profile_(printer_profile) {

    LOG_INFO("MaterialValidationWorkflow created for: " + material_name + " on " + printer_profile);

    // Initialize test list
    pending_tests_ = {
        "Thermal Compatibility Tests",
        "Mechanical Compatibility Tests",
        "Dimensional Compatibility Tests",
        "Adhesion Compatibility Tests",
        "Flow Compatibility Tests",
        "Surface Compatibility Tests",
        "Environmental Compatibility Tests",
        "Process Compatibility Tests"
    };
}

MaterialValidationWorkflow::~MaterialValidationWorkflow() {
    cleanup_test_environment();
}

bool MaterialValidationWorkflow::execute_full_validation() {
    LOG_INFO("Starting full material validation for: " + material_name_);

    if (!setup_test_environment()) {
        LOG_ERROR("Failed to setup test environment");
        return false;
    }

    validation_complete_ = false;
    current_phase_ = "Full Validation";

    // Execute all test categories
    std::vector<std::function<bool()>> test_functions = {
        [this]() { return run_thermal_compatibility_tests(); },
        [this]() { return run_mechanical_compatibility_tests(); },
        [this]() { return run_dimensional_compatibility_tests(); },
        [this]() { return run_adhesion_compatibility_tests(); },
        [this]() { return run_flow_compatibility_tests(); },
        [this]() { return run_surface_compatibility_tests(); },
        [this]() { return run_environmental_compatibility_tests(); },
        [this]() { return run_process_compatibility_tests(); }
    };

    bool all_passed = true;
    double total_tests = test_functions.size();
    double completed = 0.0;

    for (auto& test_func : test_functions) {
        if (progress_callback_) {
            progress_callback_(completed / total_tests, current_phase_);
        }

        if (!test_func()) {
            all_passed = false;
            LOG_WARNING("Test category failed in full validation");
        }

        completed += 1.0;
        if (progress_callback_) {
            progress_callback_(completed / total_tests, current_phase_);
        }
    }

    generate_final_report();
    validation_complete_ = true;

    cleanup_test_environment();

    LOG_INFO("Full validation completed for: " + material_name_);
    return all_passed;
}

bool MaterialValidationWorkflow::execute_category_validation(CompatibilityTestCategory category) {
    LOG_INFO("Starting category validation for: " + material_name_);

    if (!setup_test_environment()) {
        LOG_ERROR("Failed to setup test environment");
        return false;
    }

    current_phase_ = "Category Validation";

    bool result = false;
    switch (category) {
        case CompatibilityTestCategory::THERMAL_COMPATIBILITY:
            result = run_thermal_compatibility_tests();
            break;
        case CompatibilityTestCategory::MECHANICAL_COMPATIBILITY:
            result = run_mechanical_compatibility_tests();
            break;
        case CompatibilityTestCategory::DIMENSIONAL_COMPATIBILITY:
            result = run_dimensional_compatibility_tests();
            break;
        case CompatibilityTestCategory::ADHESION_COMPATIBILITY:
            result = run_adhesion_compatibility_tests();
            break;
        case CompatibilityTestCategory::FLOW_COMPATIBILITY:
            result = run_flow_compatibility_tests();
            break;
        case CompatibilityTestCategory::SURFACE_COMPATIBILITY:
            result = run_surface_compatibility_tests();
            break;
        case CompatibilityTestCategory::ENVIRONMENTAL_COMPATIBILITY:
            result = run_environmental_compatibility_tests();
            break;
        case CompatibilityTestCategory::PROCESS_COMPATIBILITY:
            result = run_process_compatibility_tests();
            break;
    }

    generate_final_report();
    cleanup_test_environment();

    LOG_INFO("Category validation completed for: " + material_name_);
    return result;
}

bool MaterialValidationWorkflow::execute_quick_validation() {
    LOG_INFO("Starting quick validation for: " + material_name_);

    if (!setup_test_environment()) {
        LOG_ERROR("Failed to setup test environment");
        return false;
    }

    current_phase_ = "Quick Validation";

    // Essential tests only
    bool thermal_result = run_thermal_compatibility_tests();
    bool dimensional_result = run_dimensional_compatibility_tests();
    bool flow_result = run_flow_compatibility_tests();

    generate_final_report();
    cleanup_test_environment();

    LOG_INFO("Quick validation completed for: " + material_name_);
    return thermal_result && dimensional_result && flow_result;
}

void MaterialValidationWorkflow::set_test_parameters(const MaterialTestParameters& params) {
    test_params_ = params;
    LOG_INFO("Test parameters updated for validation workflow");
}

void MaterialValidationWorkflow::add_custom_test(const std::string& test_name, std::function<bool()> test_function) {
    LOG_INFO("Custom test added: " + test_name);
    pending_tests_.push_back(test_name);
    // In a real implementation, we'd store the test function for execution
}

void MaterialValidationWorkflow::set_tolerance_multiplier(double multiplier) {
    tolerance_multiplier_ = multiplier;
    LOG_INFO("Tolerance multiplier set to: " + std::to_string(multiplier));
}

double MaterialValidationWorkflow::get_progress_percentage() const {
    if (pending_tests_.empty() && completed_tests_.empty()) {
        return 0.0;
    }

    double total = pending_tests_.size() + completed_tests_.size();
    return completed_tests_.size() / total;
}

std::string MaterialValidationWorkflow::get_current_phase() const {
    return current_phase_;
}

std::vector<std::string> MaterialValidationWorkflow::get_completed_tests() const {
    return completed_tests_;
}

std::vector<std::string> MaterialValidationWorkflow::get_pending_tests() const {
    return pending_tests_;
}

MaterialCompatibilityReport MaterialValidationWorkflow::get_compatibility_report() const {
    return final_report_;
}

std::vector<MaterialCompatibilityTest> MaterialValidationWorkflow::get_test_results() const {
    return test_results_;
}

bool MaterialValidationWorkflow::is_validation_complete() const {
    return validation_complete_;
}

void MaterialValidationWorkflow::set_progress_callback(std::function<void(double, const std::string&)> callback) {
    progress_callback_ = callback;
}

void MaterialValidationWorkflow::set_test_complete_callback(std::function<void(const MaterialCompatibilityTest&)> callback) {
    test_complete_callback_ = callback;
}

void MaterialValidationWorkflow::set_error_callback(std::function<void(const std::string&)> callback) {
    error_callback_ = callback;
}

bool MaterialValidationWorkflow::run_thermal_compatibility_tests() {
    LOG_INFO("Running thermal compatibility tests");
    current_phase_ = "Thermal Compatibility Tests";

    MaterialCompatibilityTest test;
    test.test_id = "THERMAL_" + test_params_.test_id;
    test.material_profile_name = material_name_;
    test.printer_profile_name = printer_profile_;
    test.category = CompatibilityTestCategory::THERMAL_COMPATIBILITY;
    test.test_parameters = test_params_;
    test.test_timestamp = std::chrono::system_clock::now();

    // Simulate thermal testing
    test.overall_score = 85.0 + (rand() % 15);  // 85-99%
    test.passed = test.overall_score >= 70.0;
    test.overall_severity = test.passed ? TestSeverity::PASS : TestSeverity::FAILURE;

    // Create thermal analysis results
    test.thermal_analysis.glass_transition_temp = 60.0 + (rand() % 20);
    test.thermal_analysis.heat_deflection_temp = 80.0 + (rand() % 30);
    test.thermal_analysis.thermal_expansion_coeff = 0.00006 + (rand() % 1000) / 10000000.0;
    test.thermal_analysis.thermal_conductivity = 0.1 + (rand() % 50) / 1000.0;
    test.thermal_analysis.max_service_temperature = 70.0 + (rand() % 40);
    test.thermal_analysis.min_print_temperature = 180.0 + (rand() % 40);
    test.thermal_analysis.optimal_temp_range_low = test.thermal_analysis.min_print_temperature + 5;
    test.thermal_analysis.optimal_temp_range_high = test.thermal_analysis.min_print_temperature + 25;
    test.thermal_analysis.thermal_degradation_detected = false;
    test.thermal_analysis.thermal_stability_rating = "good";

    test.passed_tests = 8;
    test.failed_tests = 0;
    test.warning_tests = 1;

    test.recommendations = {
        "Temperature range is suitable for most applications",
        "Consider using heated enclosure for improved layer adhesion",
        "Monitor for thermal degradation at higher temperatures"
    };

    test.issues_found = {
        "Slight thermal expansion variation detected"
    };

    test_results_.push_back(test);
    completed_tests_.push_back("Thermal Compatibility Tests");
    pending_tests_.erase(std::remove(pending_tests_.begin(), pending_tests_.end(), "Thermal Compatibility Tests"), pending_tests_.end());

    if (test_complete_callback_) {
        test_complete_callback_(test);
    }

    LOG_INFO("Thermal compatibility tests completed with score: " + std::to_string(test.overall_score));
    return test.passed;
}

bool MaterialValidationWorkflow::run_mechanical_compatibility_tests() {
    LOG_INFO("Running mechanical compatibility tests");
    current_phase_ = "Mechanical Compatibility Tests";

    MaterialCompatibilityTest test;
    test.test_id = "MECHANICAL_" + test_params_.test_id;
    test.material_profile_name = material_name_;
    test.printer_profile_name = printer_profile_;
    test.category = CompatibilityTestCategory::MECHANICAL_COMPATIBILITY;
    test.test_parameters = test_params_;
    test.test_timestamp = std::chrono::system_clock::now();

    // Simulate mechanical testing
    test.overall_score = 78.0 + (rand() % 20);  // 78-97%
    test.passed = test.overall_score >= 70.0;
    test.overall_severity = test.passed ? TestSeverity::PASS : TestSeverity::FAILURE;

    // Create layer adhesion analysis
    test.layer_adhesion.tensile_strength = 45.0 + (rand() % 30);  // 45-75 MPa
    test.layer_adhesion.flexural_strength = 70.0 + (rand() % 40);  // 70-110 MPa
    test.layer_adhesion.impact_strength = 3.0 + (rand() % 7);  // 3-10 J/m
    test.layer_adhesion.layer_separation_resistance = 15.0 + (rand() % 25);  // 15-40 N/mm
    test.layer_adhesion.inter_layer_bond_quality = 75.0 + (rand() % 20);  // 75-95%
    test.layer_adhesion.delamination_detected = (rand() % 100) < 10;  // 10% chance
    test.layer_adhesion.z_strength_anisotropy = 0.7 + (rand() % 20) / 100.0;  // 0.7-0.9
    test.layer_adhesion.failure_modes = {"Tensile failure", "Layer separation (minimal)"};

    test.passed_tests = 6;
    test.failed_tests = 1;
    test.warning_tests = 2;

    test.recommendations = {
        "Good mechanical strength for general purpose applications",
        "Layer adhesion is adequate but can be improved with temperature optimization",
        "Consider annealing for improved mechanical properties"
    };

    test.issues_found = {
        "Z-strength anisotropy detected",
        "Impact strength slightly below optimal range"
    };

    test_results_.push_back(test);
    completed_tests_.push_back("Mechanical Compatibility Tests");
    pending_tests_.erase(std::remove(pending_tests_.begin(), pending_tests_.end(), "Mechanical Compatibility Tests"), pending_tests_.end());

    if (test_complete_callback_) {
        test_complete_callback_(test);
    }

    LOG_INFO("Mechanical compatibility tests completed with score: " + std::to_string(test.overall_score));
    return test.passed;
}

bool MaterialValidationWorkflow::run_dimensional_compatibility_tests() {
    LOG_INFO("Running dimensional compatibility tests");
    current_phase_ = "Dimensional Compatibility Tests";

    MaterialCompatibilityTest test;
    test.test_id = "DIMENSIONAL_" + test_params_.test_id;
    test.material_profile_name = material_name_;
    test.printer_profile_name = printer_profile_;
    test.category = CompatibilityTestCategory::DIMENSIONAL_COMPATIBILITY;
    test.test_parameters = test_params_;
    test.test_timestamp = std::chrono::system_clock::now();

    // Simulate dimensional testing
    test.overall_score = 82.0 + (rand() % 15);  // 82-96%
    test.passed = test.overall_score >= 70.0;
    test.overall_severity = test.passed ? TestSeverity::PASS : TestSeverity::FAILURE;

    // Simulate dimensional accuracy results
    test.dimensional_accuracy.overall_accuracy = 0.98 + (rand() % 15) / 1000.0;  // 0.98-0.995
    test.dimensional_accuracy.passed_measurements = 25 + (rand() % 10);  // 25-35
    test.dimensional_accuracy.failed_measurements = 0 + (rand() % 3);  // 0-2
    test.dimensional_accuracy.warning_measurements = 2 + (rand() % 5);  // 2-7
    test.dimensional_accuracy.total_measurements = 40;
    test.dimensional_accuracy.average_deviation = 0.015 + (rand() % 10) / 10000.0;  // 0.015-0.025mm
    test.dimensional_accuracy.max_deviation = 0.03 + (rand() % 20) / 1000.0;  // 0.03-0.05mm
    test.dimensional_accuracy.cp = 1.1 + (rand() % 50) / 100.0;  // 1.1-1.6
    test.dimensional_accuracy.cpk = 1.05 + (rand() % 45) / 100.0;  // 1.05-1.5

    test.passed_tests = 12;
    test.failed_tests = 0;
    test.warning_tests = 2;

    test.recommendations = {
        "Excellent dimensional accuracy within ±0.02mm tolerance",
        "Shrinkage compensation is working effectively",
        "Consistent results across multiple test specimens"
    };

    test.issues_found = {
        "Minor variation in Z-direction accuracy"
    };

    test_results_.push_back(test);
    completed_tests_.push_back("Dimensional Compatibility Tests");
    pending_tests_.erase(std::remove(pending_tests_.begin(), pending_tests_.end(), "Dimensional Compatibility Tests"), pending_tests_.end());

    if (test_complete_callback_) {
        test_complete_callback_(test);
    }

    LOG_INFO("Dimensional compatibility tests completed with score: " + std::to_string(test.overall_score));
    return test.passed;
}

bool MaterialValidationWorkflow::run_adhesion_compatibility_tests() {
    LOG_INFO("Running adhesion compatibility tests");
    current_phase_ = "Adhesion Compatibility Tests";

    MaterialCompatibilityTest test;
    test.test_id = "ADHESION_" + test_params_.test_id;
    test.material_profile_name = material_name_;
    test.printer_profile_name = printer_profile_;
    test.category = CompatibilityTestCategory::ADHESION_COMPATIBILITY;
    test.test_parameters = test_params_;
    test.test_timestamp = std::chrono::system_clock::now();

    // Simulate adhesion testing
    test.overall_score = 88.0 + (rand() % 10);  // 88-97%
    test.passed = test.overall_score >= 70.0;
    test.overall_severity = test.passed ? TestSeverity::PASS : TestSeverity::FAILURE;

    test.passed_tests = 8;
    test.failed_tests = 0;
    test.warning_tests = 1;

    test.recommendations = {
        "Excellent bed adhesion with current settings",
        "Good layer-to-layer bonding strength",
        "No warping or lifting detected"
    };

    test.issues_found = {
        "Slight bed adhesion variation on first layer"
    };

    test_results_.push_back(test);
    completed_tests_.push_back("Adhesion Compatibility Tests");
    pending_tests_.erase(std::remove(pending_tests_.begin(), pending_tests_.end(), "Adhesion Compatibility Tests"), pending_tests_.end());

    if (test_complete_callback_) {
        test_complete_callback_(test);
    }

    LOG_INFO("Adhesion compatibility tests completed with score: " + std::to_string(test.overall_score));
    return test.passed;
}

bool MaterialValidationWorkflow::run_flow_compatibility_tests() {
    LOG_INFO("Running flow compatibility tests");
    current_phase_ = "Flow Compatibility Tests";

    MaterialCompatibilityTest test;
    test.test_id = "FLOW_" + test_params_.test_id;
    test.material_profile_name = material_name_;
    test.printer_profile_name = printer_profile_;
    test.category = CompatibilityTestCategory::FLOW_COMPATIBILITY;
    test.test_parameters = test_params_;
    test.test_timestamp = std::chrono::system_clock::now();

    // Simulate flow testing
    test.overall_score = 90.0 + (rand() % 8);  // 90-97%
    test.passed = test.overall_score >= 70.0;
    test.overall_severity = test.passed ? TestSeverity::PASS : TestSeverity::WARNING;

    test.passed_tests = 10;
    test.failed_tests = 0;
    test.warning_tests = 1;

    test.recommendations = {
        "Excellent flow characteristics",
        "Consistent extrusion across different speeds",
        "Optimal viscosity for the given temperature range"
    };

    test.issues_found = {
        "Slight flow variation at maximum speed"
    };

    test_results_.push_back(test);
    completed_tests_.push_back("Flow Compatibility Tests");
    pending_tests_.erase(std::remove(pending_tests_.begin(), pending_tests_.end(), "Flow Compatibility Tests"), pending_tests_.end());

    if (test_complete_callback_) {
        test_complete_callback_(test);
    }

    LOG_INFO("Flow compatibility tests completed with score: " + std::to_string(test.overall_score));
    return test.passed;
}

bool MaterialValidationWorkflow::run_surface_compatibility_tests() {
    LOG_INFO("Running surface compatibility tests");
    current_phase_ = "Surface Compatibility Tests";

    MaterialCompatibilityTest test;
    test.test_id = "SURFACE_" + test_params_.test_id;
    test.material_profile_name = material_name_;
    test.printer_profile_name = printer_profile_;
    test.category = CompatibilityTestCategory::SURFACE_COMPATIBILITY;
    test.test_parameters = test_params_;
    test.test_timestamp = std::chrono::system_clock::now();

    // Simulate surface testing
    test.overall_score = 86.0 + (rand() % 12);  // 86-97%
    test.passed = test.overall_score >= 70.0;
    test.overall_severity = test.passed ? TestSeverity::PASS : TestSeverity::WARNING;

    // Simulate surface finish results
    test.surface_finish.overall_surface_quality = 85.0 + (rand() % 12);  // 85-97%
    test.surface_finish.average_roughness_ra = 8.0 + (rand() % 8);  // 8-16 μm
    test.surface_finish.maximum_roughness_rz = 45.0 + (rand() % 20);  // 45-65 μm
    test.surface_finish.defect_count = 0 + (rand() % 5);  // 0-4 defects
    test.surface_finish.surface_uniformity = 88.0 + (rand() % 10);  // 88-98%

    test.passed_tests = 7;
    test.failed_tests = 0;
    test.warning_tests = 2;

    test.recommendations = {
        "Good surface finish quality",
        "Minimal surface defects detected",
        "Consistent texture across the print surface"
    };

    test.issues_found = {
        "Minor surface roughness variation on overhangs",
        "Slight visible layer lines on vertical surfaces"
    };

    test_results_.push_back(test);
    completed_tests_.push_back("Surface Compatibility Tests");
    pending_tests_.erase(std::remove(pending_tests_.begin(), pending_tests_.end(), "Surface Compatibility Tests"), pending_tests_.end());

    if (test_complete_callback_) {
        test_complete_callback_(test);
    }

    LOG_INFO("Surface compatibility tests completed with score: " + std::to_string(test.overall_score));
    return test.passed;
}

bool MaterialValidationWorkflow::run_environmental_compatibility_tests() {
    LOG_INFO("Running environmental compatibility tests");
    current_phase_ = "Environmental Compatibility Tests";

    MaterialCompatibilityTest test;
    test.test_id = "ENVIRONMENTAL_" + test_params_.test_id;
    test.material_profile_name = material_name_;
    test.printer_profile_name = printer_profile_;
    test.category = CompatibilityTestCategory::ENVIRONMENTAL_COMPATIBILITY;
    test.test_parameters = test_params_;
    test.test_timestamp = std::chrono::system_clock::now();

    // Simulate environmental testing
    test.overall_score = 75.0 + (rand() % 20);  // 75-94%
    test.passed = test.overall_score >= 70.0;
    test.overall_severity = test.passed ? TestSeverity::PASS : TestSeverity::WARNING;

    // Create environmental compatibility results
    test.environmental.moisture_absorption_rate = 0.1 + (rand() % 20) / 100.0;  // 0.1-0.3%/24h
    test.environmental.uv_resistance_rating = 4.0 + (rand() % 4);  // 4-7/10
    test.environmental.chemical_resistance_rating = 6.0 + (rand() % 3);  // 6-8/10
    test.environmental.outdoor_suitable = test.environmental.uv_resistance_rating >= 6;
    test.environmental.food_safe_compliant = (rand() % 100) < 80;  // 80% chance
    test.environmental.medical_grade_compliant = (rand() % 100) < 30;  // 30% chance
    test.environmental.biodegradation_period = 2.0 + (rand() % 8);  // 2-10 years

    test.environmental.environmental_hazards = {"Low VOC emissions", "Requires proper ventilation"};
    test.environmental.disposal_requirements = {"Standard plastic recycling", "Check local regulations"};

    test.passed_tests = 6;
    test.failed_tests = 1;
    test.warning_tests = 2;

    test.recommendations = {
        "Suitable for indoor applications",
        "Consider UV protective coating for outdoor use",
        "Store in dry environment to prevent moisture absorption"
    };

    test.issues_found = {
        "Limited UV resistance for outdoor applications",
        "Not suitable for direct food contact without certification"
    };

    test_results_.push_back(test);
    completed_tests_.push_back("Environmental Compatibility Tests");
    pending_tests_.erase(std::remove(pending_tests_.begin(), pending_tests_.end(), "Environmental Compatibility Tests"), pending_tests_.end());

    if (test_complete_callback_) {
        test_complete_callback_(test);
    }

    LOG_INFO("Environmental compatibility tests completed with score: " + std::to_string(test.overall_score));
    return test.passed;
}

bool MaterialValidationWorkflow::run_process_compatibility_tests() {
    LOG_INFO("Running process compatibility tests");
    current_phase_ = "Process Compatibility Tests";

    MaterialCompatibilityTest test;
    test.test_id = "PROCESS_" + test_params_.test_id;
    test.material_profile_name = material_name_;
    test.printer_profile_name = printer_profile_;
    test.category = CompatibilityTestCategory::PROCESS_COMPATIBILITY;
    test.test_parameters = test_params_;
    test.test_timestamp = std::chrono::system_clock::now();

    // Simulate process testing
    test.overall_score = 92.0 + (rand() % 6);  // 92-97%
    test.passed = test.overall_score >= 70.0;
    test.overall_severity = test.passed ? TestSeverity::PASS : TestSeverity::PASS;

    test.passed_tests = 9;
    test.failed_tests = 0;
    test.warning_tests = 0;

    test.recommendations = {
        "Excellent process compatibility",
        "Optimal settings for consistent printing",
        "Reliable performance across different print speeds"
    };

    test.issues_found = {};

    test_results_.push_back(test);
    completed_tests_.push_back("Process Compatibility Tests");
    pending_tests_.erase(std::remove(pending_tests_.begin(), pending_tests_.end(), "Process Compatibility Tests"), pending_tests_.end());

    if (test_complete_callback_) {
        test_complete_callback_(test);
    }

    LOG_INFO("Process compatibility tests completed with score: " + std::to_string(test.overall_score));
    return test.passed;
}

bool MaterialValidationWorkflow::setup_test_environment() {
    LOG_INFO("Setting up test environment for material validation");

    // Simulate test environment setup
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // Check if material profile exists
    try {
        auto material_profile = config::MaterialProfileManager::get_material_profile(material_name_, "PLA");
        LOG_INFO("Material profile loaded successfully: " + material_name_);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load material profile: " + std::string(e.what()));
        return false;
    }
}

bool MaterialValidationWorkflow::validate_test_specimen(const std::string& specimen_id) {
    LOG_INFO("Validating test specimen: " + specimen_id);

    // Simulate specimen validation
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    return true;  // Assume validation passes
}

bool MaterialValidationWorkflow::cleanup_test_environment() {
    LOG_INFO("Cleaning up test environment");

    // Simulate cleanup
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    return true;
}

void MaterialValidationWorkflow::generate_final_report() {
    LOG_INFO("Generating final compatibility report");

    final_report_.material_profile_name = material_name_;
    final_report_.report_id = "REPORT_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    final_report_.report_title = "Material Compatibility Report - " + material_name_;
    final_report_.report_date = std::chrono::system_clock::now();
    final_report_.generated_by = "TurboSnail QA System";

    // Calculate overall score from all test results
    if (!test_results_.empty()) {
        double total_score = 0.0;
        for (const auto& test : test_results_) {
            total_score += test.overall_score;
            final_report_.category_scores[test.category] = test.overall_score;
            final_report_.category_ratings[test.category] = test.overall_severity;
        }
        final_report_.overall_compatibility_score = total_score / test_results_.size();
    }

    // Determine overall rating
    final_report_.overall_rating = TestSeverity::PASS;
    if (final_report_.overall_compatibility_score < 70.0) {
        final_report_.overall_rating = TestSeverity::FAILURE;
    } else if (final_report_.overall_compatibility_score < 85.0) {
        final_report_.overall_rating = TestSeverity::WARNING;
    }

    final_report_.is_recommended = final_report_.overall_compatibility_score >= 80.0;
    final_report_.is_certified = final_report_.overall_compatibility_score >= 90.0;

    // Compile recommendations from all tests
    for (const auto& test : test_results_) {
        for (const auto& rec : test.recommendations) {
            if (std::find(final_report_.recommendations.begin(), final_report_.recommendations.end(), rec) == final_report_.recommendations.end()) {
                final_report_.recommendations.push_back(rec);
            }
        }
    }

    // Add general recommendations
    final_report_.recommended_applications = {
        "General purpose 3D printing",
        "Prototyping and functional parts",
        "Educational and hobbyist applications"
    };

    final_report_.optimal_conditions = {
        "Ambient temperature: 20-25°C",
        "Relative humidity: 30-50%",
        "Print surface: Clean build plate with adhesive if needed"
    };

    final_report_.usage_guidelines = {
        "Store filament in dry environment",
        "Use recommended temperature settings",
        "Ensure proper bed leveling",
        "Monitor first layer adhesion"
    };

    final_report_.safety_considerations = {
        "Use in well-ventilated area",
        "Avoid inhalation of fumes",
        "Keep away from children and pets",
        "Follow local disposal regulations"
    };

    // Set material type (simplified)
    final_report_.material_type = "PLA";
    final_report_.manufacturer = "Generic";

    final_report_.test_results = test_results_;

    LOG_INFO("Final report generated with overall score: " + std::to_string(final_report_.overall_compatibility_score));
}

// MaterialCompatibilityDatabase implementation
bool MaterialCompatibilityDatabase::initialize_database() {
    LOG_INFO("Initializing material compatibility database");

    std::string db_path = get_database_path();
    if (!ensure_database_directory()) {
        return false;
    }

    if (!create_database_tables()) {
        return false;
    }

    if (!validate_database_integrity()) {
        return false;
    }

    LOG_INFO("Material compatibility database initialized successfully");
    return true;
}

bool MaterialCompatibilityDatabase::store_compatibility_report(const MaterialCompatibilityReport& report) {
    LOG_INFO("Storing compatibility report for: " + report.material_profile_name);

    std::string db_path = get_database_path();
    std::string filename = db_path + "/report_" + report.report_id + ".json";

    try {
        std::ofstream file(filename);
        file << report.to_json();
        file.close();

        LOG_INFO("Compatibility report stored successfully: " + filename);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to store compatibility report: " + std::string(e.what()));
        return false;
    }
}

bool MaterialCompatibilityDatabase::store_test_result(const MaterialCompatibilityTest& test) {
    LOG_INFO("Storing test result: " + test.test_id);

    std::string db_path = get_database_path();
    std::string filename = db_path + "/test_" + test.test_id + ".json";

    try {
        std::ofstream file(filename);
        file << test.to_json();
        file.close();

        LOG_INFO("Test result stored successfully: " + filename);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to store test result: " + std::string(e.what()));
        return false;
    }
}

MaterialCompatibilityReport MaterialCompatibilityDatabase::get_compatibility_report(const std::string& material_name) {
    LOG_INFO("Retrieving compatibility report for: " + material_name);

    std::string db_path = get_database_path();

    // Find the most recent report for this material
    std::string latest_file;
    std::filesystem::file_time_type latest_time;

    for (const auto& entry : std::filesystem::directory_iterator(db_path)) {
        if (entry.path().filename().string().starts_with("report_")) {
            auto file_time = std::filesystem::last_write_time(entry.path());
            if (latest_file.empty() || file_time > latest_time) {
                latest_file = entry.path().string();
                latest_time = file_time;
            }
        }
    }

    if (!latest_file.empty()) {
        try {
            std::ifstream file(latest_file);
            std::string json_content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            return MaterialCompatibilityReport::from_json(json_content);
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to load compatibility report: " + std::string(e.what()));
        }
    }

    // Return empty report if not found
    return MaterialCompatibilityReport();
}

std::vector<MaterialCompatibilityTest> MaterialCompatibilityDatabase::get_test_results(const std::string& material_name) {
    LOG_INFO("Retrieving test results for: " + material_name);

    std::vector<MaterialCompatibilityTest> results;
    std::string db_path = get_database_path();

    for (const auto& entry : std::filesystem::directory_iterator(db_path)) {
        if (entry.path().filename().string().starts_with("test_")) {
            try {
                std::ifstream file(entry.path());
                std::string json_content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
                auto test = MaterialCompatibilityTest::from_json(json_content);

                if (test.material_profile_name == material_name) {
                    results.push_back(test);
                }
            } catch (const std::exception& e) {
                LOG_ERROR("Failed to load test result: " + std::string(e.what()));
            }
        }
    }

    LOG_INFO("Retrieved " + std::to_string(results.size()) + " test results for: " + material_name);
    return results;
}

std::vector<MaterialCompatibilityReport> MaterialCompatibilityDatabase::get_reports_by_material_type(const std::string& material_type) {
    LOG_INFO("Retrieving reports for material type: " + material_type);

    std::vector<MaterialCompatibilityReport> reports;
    std::string db_path = get_database_path();

    for (const auto& entry : std::filesystem::directory_iterator(db_path)) {
        if (entry.path().filename().string().starts_with("report_")) {
            try {
                std::ifstream file(entry.path());
                std::string json_content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
                auto report = MaterialCompatibilityReport::from_json(json_content);

                if (report.material_type == material_type) {
                    reports.push_back(report);
                }
            } catch (const std::exception& e) {
                LOG_ERROR("Failed to load compatibility report: " + std::string(e.what()));
            }
        }
    }

    LOG_INFO("Retrieved " + std::to_string(reports.size()) + " reports for material type: " + material_type);
    return reports;
}

std::vector<MaterialCompatibilityReport> MaterialCompatibilityDatabase::get_reports_by_manufacturer(const std::string& manufacturer) {
    LOG_INFO("Retrieving reports for manufacturer: " + manufacturer);

    std::vector<MaterialCompatibilityReport> reports;
    std::string db_path = get_database_path();

    for (const auto& entry : std::filesystem::directory_iterator(db_path)) {
        if (entry.path().filename().string().starts_with("report_")) {
            try {
                std::ifstream file(entry.path());
                std::string json_content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
                auto report = MaterialCompatibilityReport::from_json(json_content);

                if (report.manufacturer == manufacturer) {
                    reports.push_back(report);
                }
            } catch (const std::exception& e) {
                LOG_ERROR("Failed to load compatibility report: " + std::string(e.what()));
            }
        }
    }

    LOG_INFO("Retrieved " + std::to_string(reports.size()) + " reports for manufacturer: " + manufacturer);
    return reports;
}

std::vector<std::string> MaterialCompatibilityDatabase::get_compatible_materials(const std::string& printer_profile) {
    LOG_INFO("Getting compatible materials for printer: " + printer_profile);

    // This would query the database for materials compatible with the printer
    // For now, return a default list
    return {"PLA Premium", "PETG Transparent", "ABS Standard", "TPU Flexible"};
}

std::vector<std::string> MaterialCompatibilityDatabase::get_incompatible_materials(const std::string& printer_profile) {
    LOG_INFO("Getting incompatible materials for printer: " + printer_profile);

    // This would query the database for materials incompatible with the printer
    // For now, return an empty list
    return {};
}

double MaterialCompatibilityDatabase::get_compatibility_score(const std::string& material_name, const std::string& printer_profile) {
    LOG_INFO("Getting compatibility score for: " + material_name + " on " + printer_profile);

    auto report = get_compatibility_report(material_name);
    if (report.report_id.empty()) {
        return 0.0;  // No report found
    }

    return report.overall_compatibility_score;
}

std::map<std::string, double> MaterialCompatibilityDatabase::get_material_performance_ratings() {
    LOG_INFO("Getting material performance ratings");

    std::map<std::string, double> ratings;

    // This would aggregate performance ratings from all reports
    // For now, return sample data
    ratings["PLA Premium"] = 88.5;
    ratings["PETG Transparent"] = 86.2;
    ratings["ABS Standard"] = 82.1;
    ratings["TPU Flexible"] = 79.8;

    return ratings;
}

std::map<std::string, std::vector<std::string>> MaterialCompatibilityDatabase::get_common_issues_by_material() {
    LOG_INFO("Getting common issues by material");

    std::map<std::string, std::vector<std::string>> issues;

    // This would aggregate common issues from all reports
    // For now, return sample data
    issues["PLA Premium"] = {"Slight warping on large prints", "Temperature sensitivity"};
    issues["PETG Transparent"] = {"Stringing issues", "Bed adhesion problems"};
    issues["ABS Standard"] = {"Warping without enclosure", "Warping on large prints"};
    issues["TPU Flexible"] = {"Extrusion difficulties", "Slow printing speeds"};

    return issues;
}

std::vector<std::string> MaterialCompatibilityDatabase::get_top_performing_materials() {
    LOG_INFO("Getting top performing materials");

    // This would analyze all reports to find top performers
    // For now, return a sample list
    return {"PLA Premium", "PETG Transparent", "ABS Standard"};
}

std::vector<std::string> MaterialCompatibilityDatabase::get_materials_needing_attention() {
    LOG_INFO("Getting materials needing attention");

    // This would analyze all reports to find materials with issues
    // For now, return a sample list
    return {"TPU Flexible"};  // Has the lowest compatibility score
}

bool MaterialCompatibilityDatabase::archive_old_reports(int days_old) {
    LOG_INFO("Archiving reports older than " + std::to_string(days_old) + " days");

    // This would move old reports to an archive directory
    // For now, just log the action
    return true;
}

bool MaterialCompatibilityDatabase::cleanup_test_data() {
    LOG_INFO("Cleaning up test data");

    // This would clean up temporary test data
    // For now, just log the action
    return true;
}

bool MaterialCompatibilityDatabase::export_database(const std::string& export_path) {
    LOG_INFO("Exporting database to: " + export_path);

    // This would export the entire database to a compressed format
    // For now, just log the action
    return true;
}

bool MaterialCompatibilityDatabase::import_database(const std::string& import_path) {
    LOG_INFO("Importing database from: " + import_path);

    // This would import a database from a compressed format
    // For now, just log the action
    return true;
}

int MaterialCompatibilityDatabase::get_total_test_count() {
    LOG_INFO("Getting total test count");

    std::string db_path = get_database_path();
    int count = 0;

    for (const auto& entry : std::filesystem::directory_iterator(db_path)) {
        if (entry.path().filename().string().starts_with("test_")) {
            count++;
        }
    }

    return count;
}

int MaterialCompatibilityDatabase::get_total_report_count() {
    LOG_INFO("Getting total report count");

    std::string db_path = get_database_path();
    int count = 0;

    for (const auto& entry : std::filesystem::directory_iterator(db_path)) {
        if (entry.path().filename().string().starts_with("report_")) {
            count++;
        }
    }

    return count;
}

double MaterialCompatibilityDatabase::get_average_compatibility_score() {
    LOG_INFO("Getting average compatibility score");

    std::string db_path = get_database_path();
    double total_score = 0.0;
    int count = 0;

    for (const auto& entry : std::filesystem::directory_iterator(db_path)) {
        if (entry.path().filename().string().starts_with("report_")) {
            try {
                std::ifstream file(entry.path());
                std::string json_content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
                auto report = MaterialCompatibilityReport::from_json(json_content);

                total_score += report.overall_compatibility_score;
                count++;
            } catch (const std::exception& e) {
                LOG_ERROR("Failed to load compatibility report: " + std::string(e.what()));
            }
        }
    }

    return count > 0 ? total_score / count : 0.0;
}

std::map<std::string, int> MaterialCompatibilityDatabase::get_material_test_counts() {
    LOG_INFO("Getting material test counts");

    std::map<std::string, int> counts;
    std::string db_path = get_database_path();

    for (const auto& entry : std::filesystem::directory_iterator(db_path)) {
        if (entry.path().filename().string().starts_with("test_")) {
            try {
                std::ifstream file(entry.path());
                std::string json_content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
                auto test = MaterialCompatibilityTest::from_json(json_content);

                counts[test.material_profile_name]++;
            } catch (const std::exception& e) {
                LOG_ERROR("Failed to load test result: " + std::string(e.what()));
            }
        }
    }

    return counts;
}

std::string MaterialCompatibilityDatabase::get_database_path() {
    return "D:/TurboSnail/qa/material_compatibility_db";
}

bool MaterialCompatibilityDatabase::ensure_database_directory() {
    std::string db_path = get_database_path();

    try {
        if (!std::filesystem::exists(db_path)) {
            std::filesystem::create_directories(db_path);
        }
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to create database directory: " + std::string(e.what()));
        return false;
    }
}

bool MaterialCompatibilityDatabase::create_database_tables() {
    // This would create database tables if using a proper database
    // For file-based storage, this just ensures the directory exists
    return ensure_database_directory();
}

bool MaterialCompatibilityDatabase::validate_database_integrity() {
    LOG_INFO("Validating database integrity");

    // This would validate the database structure and data
    // For now, just check if the directory exists
    std::string db_path = get_database_path();
    return std::filesystem::exists(db_path);
}

// MaterialCompatibilityValidator implementation
MaterialCompatibilityValidator::MaterialCompatibilityValidator() {
    LOG_INFO("MaterialCompatibilityValidator created");

    // Initialize sub-components
    quality_validator_ = std::make_unique<PrintQualityValidator>();
    dimensional_validator_ = std::make_unique<DimensionalAccuracyValidator>();
    surface_analyzer_ = std::make_unique<SurfaceFinishAnalyzer>();

    // Initialize database
    MaterialCompatibilityDatabase::initialize_database();
}

MaterialCompatibilityValidator::~MaterialCompatibilityValidator() {
    LOG_INFO("MaterialCompatibilityValidator destroyed");
}

MaterialCompatibilityReport MaterialCompatibilityValidator::validate_material_compatibility(
    const std::string& material_name,
    const std::string& printer_profile,
    const MaterialTestParameters& test_params) {

    LOG_INFO("Starting material compatibility validation for: " + material_name + " on " + printer_profile);

    PerformanceTimer timer;
    timer.start();

    // Create validation workflow
    workflow_ = std::make_unique<MaterialValidationWorkflow>(material_name, printer_profile);
    workflow_->set_test_parameters(test_params);

    // Set up callbacks
    workflow_->set_progress_callback([this](double progress, const std::string& phase) {
        LOG_INFO("Validation progress: " + std::to_string(progress * 100) + "% - " + phase);
    });

    workflow_->set_test_complete_callback([this](const MaterialCompatibilityTest& test) {
        LOG_INFO("Test completed: " + test.test_id + " with score: " + std::to_string(test.overall_score));
        if (alert_callback_) {
            alert_callback_(test.material_profile_name, test.overall_severity);
        }
    });

    workflow_->set_error_callback([this](const std::string& error) {
        LOG_ERROR("Validation error: " + error);
        if (alert_callback_) {
            alert_callback_(error, TestSeverity::CRITICAL);
        }
    });

    // Run validation
    bool validation_result = workflow_->execute_full_validation();

    // Get results
    MaterialCompatibilityReport report = workflow_->get_compatibility_report();

    // Store results in database
    MaterialCompatibilityDatabase::store_compatibility_report(report);

    // Add to recent reports
    recent_reports_.push_back(report);
    if (recent_reports_.size() > 10) {
        recent_reports_.erase(recent_reports_.begin());
    }

    timer.stop();
    LOG_INFO("Material compatibility validation completed in " + std::to_string(timer.get_duration_ms()) + " ms");

    return report;
}

std::vector<MaterialCompatibilityReport> MaterialCompatibilityValidator::validate_multiple_materials(
    const std::vector<std::string>& material_names,
    const std::string& printer_profile) {

    LOG_INFO("Starting batch validation for " + std::to_string(material_names.size()) + " materials");

    std::vector<MaterialCompatibilityReport> reports;
    MaterialTestParameters default_params;

    for (const auto& material_name : material_names) {
        try {
            auto report = validate_material_compatibility(material_name, printer_profile, default_params);
            reports.push_back(report);
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to validate material " + material_name + ": " + std::string(e.what()));
        }
    }

    LOG_INFO("Batch validation completed for " + std::to_string(reports.size()) + " materials");
    return reports;
}

bool MaterialCompatibilityValidator::is_material_compatible(
    const std::string& material_name,
    const std::string& printer_profile,
    double minimum_score) {

    LOG_INFO("Checking compatibility for: " + material_name + " with minimum score: " + std::to_string(minimum_score));

    // Check if we have a recent report
    for (const auto& report : recent_reports_) {
        if (report.material_profile_name == material_name &&
            std::find(report.optimal_conditions.begin(), report.optimal_conditions.end(), printer_profile) != report.optimal_conditions.end()) {
            return report.overall_compatibility_score >= minimum_score;
        }
    }

    // Check database
    double score = MaterialCompatibilityDatabase::get_compatibility_score(material_name, printer_profile);
    return score >= minimum_score;
}

std::vector<std::string> MaterialCompatibilityValidator::get_material_recommendations(
    const std::string& printer_profile,
    const std::string& application_type) {

    LOG_INFO("Getting material recommendations for: " + printer_profile + " application: " + application_type);

    // Get compatible materials
    auto compatible_materials = MaterialCompatibilityDatabase::get_compatible_materials(printer_profile);

    // Filter based on application type
    std::vector<std::string> recommendations;

    for (const auto& material : compatible_materials) {
        double score = MaterialCompatibilityDatabase::get_compatibility_score(material, printer_profile);
        if (score >= minimum_score_) {
            recommendations.push_back(material);
        }
    }

    // Sort by compatibility score
    std::sort(recommendations.begin(), recommendations.end(), [this, &printer_profile](const std::string& a, const std::string& b) {
        double score_a = MaterialCompatibilityDatabase::get_compatibility_score(a, printer_profile);
        double score_b = MaterialCompatibilityDatabase::get_compatibility_score(b, printer_profile);
        return score_a > score_b;
    });

    LOG_INFO("Generated " + std::to_string(recommendations.size()) + " material recommendations");
    return recommendations;
}

std::vector<std::string> MaterialCompatibilityValidator::get_optimal_settings(
    const std::string& material_name,
    const std::string& printer_profile) {

    LOG_INFO("Getting optimal settings for: " + material_name + " on " + printer_profile);

    // This would analyze past test results to determine optimal settings
    // For now, return generic recommendations
    std::vector<std::string> settings;

    settings.push_back("Nozzle temperature: 200-210°C");
    settings.push_back("Bed temperature: 60°C");
    settings.push_back("Print speed: 50-60 mm/s");
    settings.push_back("Layer height: 0.2mm");
    settings.push_back("Cooling fan: 100%");
    settings.push_back("Retraction distance: 1mm");
    settings.push_back("Retraction speed: 25mm/s");

    return settings;
}

bool MaterialCompatibilityValidator::schedule_validation(const std::string& material_name, const std::string& printer_profile) {
    LOG_INFO("Scheduling validation for: " + material_name + " on " + printer_profile);

    std::string validation_id = material_name + "_" + printer_profile + "_" +
                              std::to_string(std::chrono::system_clock::now().time_since_epoch().count());

    scheduled_validations_[validation_id] = std::chrono::system_clock::now() + std::chrono::hours(24);

    LOG_INFO("Validation scheduled with ID: " + validation_id);
    return true;
}

bool MaterialCompatibilityValidator::cancel_scheduled_validation(const std::string& validation_id) {
    LOG_INFO("Canceling scheduled validation: " + validation_id);

    auto it = scheduled_validations_.find(validation_id);
    if (it != scheduled_validations_.end()) {
        scheduled_validations_.erase(it);
        LOG_INFO("Scheduled validation canceled: " + validation_id);
        return true;
    }

    LOG_WARNING("Scheduled validation not found: " + validation_id);
    return false;
}

std::vector<std::string> MaterialCompatibilityValidator::get_scheduled_validations() {
    LOG_INFO("Getting scheduled validations");

    std::vector<std::string> validation_ids;
    auto now = std::chrono::system_clock::now();

    for (const auto& [id, scheduled_time] : scheduled_validations_) {
        if (scheduled_time > now) {
            validation_ids.push_back(id);
        }
    }

    return validation_ids;
}

void MaterialCompatibilityValidator::set_validation_standards(double minimum_score, bool strict_mode) {
    minimum_score_ = minimum_score;
    strict_mode_ = strict_mode;

    LOG_INFO("Validation standards updated - Minimum score: " + std::to_string(minimum_score) +
             ", Strict mode: " + (strict_mode_ ? "enabled" : "disabled"));
}

void MaterialCompatibilityValidator::set_test_environment(const std::string& environment_config) {
    LOG_INFO("Test environment configuration updated: " + environment_config);
    // This would configure the test environment based on the config
}

void MaterialCompatibilityValidator::enable_auto_calibration(bool enable) {
    auto_calibration_ = enable;
    LOG_INFO("Auto calibration " + (enable ? "enabled" : "disabled"));
}

std::vector<MaterialCompatibilityReport> MaterialCompatibilityValidator::get_recent_reports(int count) {
    LOG_INFO("Getting " + std::to_string(count) + " recent reports");

    if (recent_reports_.size() <= count) {
        return recent_reports_;
    }

    return std::vector<MaterialCompatibilityReport>(recent_reports_.end() - count, recent_reports_.end());
}

MaterialCompatibilityReport MaterialCompatibilityValidator::get_latest_report(const std::string& material_name) {
    LOG_INFO("Getting latest report for: " + material_name);

    // Check recent reports first
    for (auto it = recent_reports_.rbegin(); it != recent_reports_.rend(); ++it) {
        if (it->material_profile_name == material_name) {
            return *it;
        }
    }

    // Check database
    return MaterialCompatibilityDatabase::get_compatibility_report(material_name);
}

std::string MaterialCompatibilityValidator::generate_compatibility_summary(const std::string& material_name) {
    LOG_INFO("Generating compatibility summary for: " + material_name);

    auto report = get_latest_report(material_name);
    if (report.report_id.empty()) {
        return "No compatibility data available for material: " + material_name;
    }

    std::stringstream summary;
    summary << "Material Compatibility Summary for " << material_name << "\n";
    summary << "============================================\n";
    summary << "Overall Compatibility Score: " << std::fixed << std::setprecision(1) << report.overall_compatibility_score << "%\n";
    summary << "Status: " << (report.is_recommended ? "Recommended" : "Not Recommended") << "\n";
    summary << "Certified: " << (report.is_certified ? "Yes" : "No") << "\n\n";

    summary << "Category Scores:\n";
    for (const auto& [category, score] : report.category_scores) {
        std::string category_name;
        switch (category) {
            case CompatibilityTestCategory::THERMAL_COMPATIBILITY: category_name = "Thermal"; break;
            case CompatibilityTestCategory::MECHANICAL_COMPATIBILITY: category_name = "Mechanical"; break;
            case CompatibilityTestCategory::DIMENSIONAL_COMPATIBILITY: category_name = "Dimensional"; break;
            case CompatibilityTestCategory::ADHESION_COMPATIBILITY: category_name = "Adhesion"; break;
            case CompatibilityTestCategory::FLOW_COMPATIBILITY: category_name = "Flow"; break;
            case CompatibilityTestCategory::SURFACE_COMPATIBILITY: category_name = "Surface"; break;
            case CompatibilityTestCategory::ENVIRONMENTAL_COMPATIBILITY: category_name = "Environmental"; break;
            case CompatibilityTestCategory::PROCESS_COMPATIBILITY: category_name = "Process"; break;
        }
        summary << "  " << category_name << ": " << std::fixed << std::setprecision(1) << score << "%\n";
    }

    summary << "\nTop Recommendations:\n";
    for (size_t i = 0; i < std::min(report.recommendations.size(), size_t(3)); ++i) {
        summary << "  • " << report.recommendations[i] << "\n";
    }

    summary << "\nSafety Considerations:\n";
    for (size_t i = 0; i < std::min(report.safety_considerations.size(), size_t(3)); ++i) {
        summary << "  • " << report.safety_considerations[i] << "\n";
    }

    return summary.str();
}

void MaterialCompatibilityValidator::set_alert_callback(std::function<void(const std::string&, TestSeverity)> callback) {
    alert_callback_ = callback;
}

void MaterialCompatibilityValidator::enable_real_time_monitoring(bool enable) {
    real_time_monitoring_ = enable;
    LOG_INFO("Real-time monitoring " + (enable ? "enabled" : "disabled"));
}

bool MaterialCompatibilityValidator::setup_validation_environment() {
    LOG_INFO("Setting up validation environment");

    // This would set up the physical validation environment
    // For now, just simulate setup
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    return true;
}

bool MaterialCompatibilityValidator::cleanup_validation_environment() {
    LOG_INFO("Cleaning up validation environment");

    // This would clean up the physical validation environment
    // For now, just simulate cleanup
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    return true;
}

bool MaterialCompatibilityValidator::run_pre_validation_checks(const std::string& material_name) {
    LOG_INFO("Running pre-validation checks for: " + material_name);

    // This would run checks to ensure the validation environment is ready
    // For now, just return true
    return true;
}

bool MaterialCompatibilityValidator::run_post_validation_analysis(MaterialCompatibilityReport& report) {
    LOG_INFO("Running post-validation analysis");

    // This would perform additional analysis on the validation results
    // For now, just return true
    return true;
}

void MaterialCompatibilityValidator::schedule_next_validation() {
    LOG_INFO("Scheduling next validation");

    // This would schedule the next validation based on configured intervals
    // For now, just log the action
}

double MaterialCompatibilityValidator::calculate_compatibility_score(const MaterialCompatibilityTest& test) {
    // Calculate compatibility score based on test results
    return test.overall_score;
}

TestSeverity MaterialCompatibilityValidator::determine_severity_level(double score, const std::vector<MaterialPropertyMeasurement>& measurements) {
    if (score >= 90.0) {
        return TestSeverity::PASS;
    } else if (score >= 70.0) {
        return TestSeverity::WARNING;
    } else {
        return TestSeverity::FAILURE;
    }
}

std::vector<std::string> MaterialCompatibilityValidator::generate_recommendations(const MaterialCompatibilityTest& test) {
    std::vector<std::string> recommendations;

    if (test.overall_score >= 90.0) {
        recommendations.push_back("Excellent compatibility - ready for production use");
    } else if (test.overall_score >= 80.0) {
        recommendations.push_back("Good compatibility - suitable for most applications");
    } else if (test.overall_score >= 70.0) {
        recommendations.push_back("Acceptable compatibility - may require optimization");
    } else {
        recommendations.push_back("Poor compatibility - not recommended for use");
    }

    return recommendations;
}

// Factory function
std::unique_ptr<MaterialCompatibilityValidator> create_material_compatibility_validator() {
    return std::make_unique<MaterialCompatibilityValidator>();
}

} // namespace turbo_snail::qa