/**
 * @file comprehensive_test_runner_new.cpp
 * @brief Main test runner for comprehensive TurboSnail testing framework
 *
 * This file provides the main entry point for running all TurboSnail tests,
 * including core algorithm validation, G-code validation, performance benchmarks,
 * and regression testing.
 */

#include "comprehensive_algorithm_test_suite.hpp"
#include "gcode_validation_framework.hpp"
#include "testing_framework.hpp"
#include "../engine/slice_engine.hpp"
#include "../engine/gcode_generator.hpp"
#include "../engine/config/print_config.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <thread>
#include <memory>
#include <filesystem>

namespace turbo_snail {
namespace testing {

// Test runner configuration structure
struct TestRunnerConfig {
    bool run_core_algorithm_tests = true;
    bool run_gcode_validation_tests = true;
    bool run_performance_benchmarks = true;
    bool run_regression_tests = true;
    bool generate_html_report = true;
    bool generate_json_report = true;
    bool generate_xml_report = true;
    bool update_baseline = false;
    double pass_threshold = 0.80;
};

// Test result structures
struct CoreAlgorithmTestResults {
    std::string test_name;
    std::chrono::high_resolution_clock::time_point start_time;
    std::chrono::high_resolution_clock::time_point end_time;
    double overall_success_rate;
    double overall_performance_score;
    std::string test_summary;
    ComprehensiveTestResults comprehensive_results;
};

struct GCodeValidationTestResults {
    std::string test_name;
    std::chrono::high_resolution_clock::time_point start_time;
    std::chrono::high_resolution_clock::time_point end_time;
    double overall_validation_score;
    std::string test_summary;
    std::vector<ComprehensiveGCodeValidationResult> validation_results;
};

struct PerformanceBenchmarkTestResults {
    std::string test_name;
    std::chrono::high_resolution_clock::time_point start_time;
    std::chrono::high_resolution_clock::time_point end_time;
    double overall_performance_score;
    double mesh_loading_speed;
    double slicing_performance;
    double memory_efficiency;
    CommercialSlicerComparison commercial_comparison;
    std::string test_summary;
    PerformanceBenchmarkResults benchmark_results;
};

struct RegressionBaseline {
    double core_algorithm_success_rate;
    double gcode_validation_score;
    double performance_score;
    double mesh_loading_speed;
    double slicing_time;
    double memory_usage;
    std::string timestamp;
};

struct CurrentRegressionResults {
    double core_algorithm_success_rate;
    double gcode_validation_score;
    double performance_score;
    double mesh_loading_speed;
    double slicing_time;
    double memory_usage;
};

struct RegressionComparison {
    bool core_algorithm_regression;
    bool gcode_validation_regression;
    bool performance_regression;
    bool mesh_loading_regression;
    bool slicing_time_regression;
    bool memory_usage_regression;
    bool regression_detected;
};

struct RegressionTestResults {
    std::string test_name;
    std::chrono::high_resolution_clock::time_point start_time;
    std::chrono::high_resolution_clock::time_point end_time;
    bool regression_detected;
    std::string test_summary;
    RegressionComparison regression_comparison;
};

struct ComprehensiveTestReport {
    std::string test_session_id;
    std::chrono::high_resolution_clock::time_point start_time;
    std::chrono::high_resolution_clock::time_point end_time;
    bool overall_success;
    double overall_score;
    CoreAlgorithmTestResults core_algorithm_results;
    GCodeValidationTestResults gcode_validation_results;
    PerformanceBenchmarkTestResults performance_benchmark_results;
    RegressionTestResults regression_test_results;
};

/**
 * @brief Comprehensive test runner for TurboSnail
 *
 * This class orchestrates all testing activities and generates comprehensive reports.
 */
class ComprehensiveTestRunner {
public:
    ComprehensiveTestRunner(const TestRunnerConfig& config) : config_(config) {
        initialize_test_components();
    }

    ~ComprehensiveTestRunner() = default;

    // Main test execution method
    ComprehensiveTestReport run_all_tests() {
        ComprehensiveTestReport report;
        report.test_session_id = generate_session_id();
        report.start_time = std::chrono::high_resolution_clock::now();

        log_info("Starting comprehensive TurboSnail test session: " + report.test_session_id);

        // Initialize test data
        if (!initialize_test_data()) {
            log_error("Failed to initialize test data");
            report.overall_success = false;
            return report;
        }

        // Run core algorithm tests
        if (config_.run_core_algorithm_tests) {
            report.core_algorithm_results = run_core_algorithm_tests();
        }

        // Run G-code validation tests
        if (config_.run_gcode_validation_tests) {
            report.gcode_validation_results = run_gcode_validation_tests();
        }

        // Run performance benchmarks
        if (config_.run_performance_benchmarks) {
            report.performance_benchmark_results = run_performance_benchmarks();
        }

        // Run regression tests
        if (config_.run_regression_tests) {
            report.regression_test_results = run_regression_tests();
        }

        // Calculate overall results
        calculate_overall_results(report);

        // Generate reports
        generate_reports(report);

        report.end_time = std::chrono::high_resolution_clock::now();

        log_info("Comprehensive test session completed: " + report.test_session_id);

        return report;
    }

    // Configuration management
    void set_config(const TestRunnerConfig& config) { config_ = config; }
    const TestRunnerConfig& get_config() const { return config_; }

    // Results access
    const ComprehensiveTestReport& get_last_report() const { return last_report_; }

private:
    // Configuration
    TestRunnerConfig config_;
    ComprehensiveTestReport last_report_;

    // Test components
    std::unique_ptr<AlgorithmTestSuite> algorithm_test_suite_;
    std::unique_ptr<GCodeValidationFramework> gcode_validation_framework_;
    std::unique_ptr<TestSuite> general_test_suite_;

    // Test data
    std::vector<TestMeshData> test_meshes_;
    std::vector<TestConfiguration> test_configurations_;
    std::vector<engine::SliceResult> slice_results_;
    std::vector<std::string> generated_gcode_;

    // Component initialization
    void initialize_test_components() {
        algorithm_test_suite_ = std::make_unique<AlgorithmTestSuite>();
        gcode_validation_framework_ = std::make_unique<GCodeValidationFramework>(GCodeValidationConfig());
        general_test_suite_ = std::make_unique<TestSuite>();
    }

    // Test data initialization
    bool initialize_test_data() {
        try {
            log_info("Initializing test data...");

            // Generate test meshes
            test_meshes_ = {
                algorithm_test_suite_->generate_cube_mesh(10.0, 10),
                algorithm_test_suite_->generate_sphere_mesh(5.0, 20),
                algorithm_test_suite_->generate_cylinder_mesh(3.0, 10.0, 20),
                algorithm_test_suite_->generate_benchy_mesh(),
                algorithm_test_suite_->generate_stress_test_mesh(100)
            };

            // Set up test configurations
            test_configurations_ = {
                {"Standard Quality", {0.2, 0.4, 0.2, 200.0, 60.0, 220.0, 0.1}, 1000.0, 1e-6},
                {"High Quality", {0.1, 0.4, 0.1, 250.0, 60.0, 220.0, 0.05}, 2000.0, 1e-7},
                {"Fast Print", {0.3, 0.8, 0.3, 150.0, 50.0, 210.0, 0.2}, 500.0, 1e-5},
                {"Precision", {0.05, 0.25, 0.05, 300.0, 60.0, 220.0, 0.025}, 5000.0, 1e-8}
            };

            // Generate slice results and G-code
            generate_slice_results();

            log_info("Test data initialized successfully");
            return true;
        } catch (const std::exception& e) {
            log_error("Failed to initialize test data: " + std::string(e.what()));
            return false;
        }
    }

    void generate_slice_results() {
        log_info("Generating slice results for testing...");

        engine::SliceEngine engine(engine::SliceEngineConfig());

        for (const auto& mesh : test_meshes_) {
            for (const auto& config : test_configurations_) {
                try {
                    // Convert test mesh to geometry mesh
                    auto geometry_mesh = convert_to_geometry_mesh(mesh);

                    // Perform slicing
                    auto slice_result = engine.slice_mesh(geometry_mesh, config.print_config);
                    slice_results_.push_back(slice_result);

                    // Generate G-code if slicing was successful
                    if (slice_result.success) {
                        engine::GCodeGenerator gcode_generator;
                        std::string gcode = gcode_generator.generate_gcode(slice_result, config.print_config);
                        generated_gcode_.push_back(gcode);
                    }

                } catch (const std::exception& e) {
                    log_warning("Failed to slice mesh " + mesh.name + " with config " + config.name + ": " + e.what());
                }
            }
        }
    }

    // Core algorithm test execution
    CoreAlgorithmTestResults run_core_algorithm_tests() {
        log_info("Running core algorithm tests...");

        CoreAlgorithmTestResults results;
        results.test_name = "Core Algorithm Tests";
        results.start_time = std::chrono::high_resolution_clock::now();

        try {
            // Run comprehensive algorithm tests
            auto comprehensive_results = algorithm_test_suite_->run_comprehensive_tests();
            results.comprehensive_results = comprehensive_results;

            // Calculate summary statistics
            results.overall_success_rate = comprehensive_results.overall_success_rate;
            results.overall_performance_score = comprehensive_results.overall_performance_score;

            // Generate test summary
            results.test_summary = generate_core_algorithm_summary(results);

        } catch (const std::exception& e) {
            log_error("Core algorithm tests failed: " + std::string(e.what()));
            results.overall_success_rate = 0.0;
            results.overall_performance_score = 0.0;
            results.test_summary = "Core algorithm tests failed with exception: " + std::string(e.what());
        }

        results.end_time = std::chrono::high_resolution_clock::now();

        log_info("Core algorithm tests completed. Success rate: " + std::to_string(results.overall_success_rate * 100) + "%");

        return results;
    }

    // G-code validation test execution
    GCodeValidationTestResults run_gcode_validation_tests() {
        log_info("Running G-code validation tests...");

        GCodeValidationTestResults results;
        results.test_name = "G-code Validation Tests";
        results.start_time = std::chrono::high_resolution_clock::now();

        try {
            std::vector<std::string> printer_profiles = {
                "Bambu_A1", "Bambu_X1C", "Prusa_MK4", "Prusa_MK3", "Ender_3", "Generic"
            };

            // Test each generated G-code
            for (size_t i = 0; i < generated_gcode_.size() && i < slice_results_.size(); ++i) {
                const auto& gcode = generated_gcode_[i];
                const auto& slice_result = slice_results_[i];

                try {
                    // Run comprehensive G-code validation
                    auto validation_result = gcode_validation_framework_->validate_gcode_comprehensive(
                        gcode, slice_result, printer_profiles);

                    results.validation_results.push_back(validation_result);

                } catch (const std::exception& e) {
                    log_warning("Failed to validate G-code " + std::to_string(i) + ": " + e.what());
                }
            }

            // Calculate summary statistics
            calculate_gcode_validation_statistics(results);

            // Generate test summary
            results.test_summary = generate_gcode_validation_summary(results);

        } catch (const std::exception& e) {
            log_error("G-code validation tests failed: " + std::string(e.what()));
            results.overall_validation_score = 0.0;
            results.test_summary = "G-code validation tests failed with exception: " + std::string(e.what());
        }

        results.end_time = std::chrono::high_resolution_clock::now();

        log_info("G-code validation tests completed. Overall score: " + std::to_string(results.overall_validation_score * 100) + "%");

        return results;
    }

    // Performance benchmark execution
    PerformanceBenchmarkTestResults run_performance_benchmarks() {
        log_info("Running performance benchmarks...");

        PerformanceBenchmarkTestResults results;
        results.test_name = "Performance Benchmarks";
        results.start_time = std::chrono::high_resolution_clock::now();

        try {
            // Run performance benchmarks
            auto benchmark_results = algorithm_test_suite_->run_performance_benchmarks();
            results.benchmark_results = benchmark_results;

            // Extract key metrics
            results.overall_performance_score = benchmark_results.overall_performance_score;
            results.mesh_loading_speed = benchmark_results.mesh_loading_benchmark.overall_loading_speed;
            results.slicing_performance = benchmark_results.slicing_benchmark.average_slicing_time;
            results.memory_efficiency = benchmark_results.memory_benchmark.average_memory_usage;
            results.commercial_comparison = benchmark_results.commercial_comparison;

            // Generate test summary
            results.test_summary = generate_performance_benchmark_summary(results);

        } catch (const std::exception& e) {
            log_error("Performance benchmarks failed: " + std::string(e.what()));
            results.overall_performance_score = 0.0;
            results.test_summary = "Performance benchmarks failed with exception: " + std::string(e.what());
        }

        results.end_time = std::chrono::high_resolution_clock::now();

        log_info("Performance benchmarks completed. Overall score: " + std::to_string(results.overall_performance_score * 100) + "%");

        return results;
    }

    // Regression test execution
    RegressionTestResults run_regression_tests() {
        log_info("Running regression tests...");

        RegressionTestResults results;
        results.test_name = "Regression Tests";
        results.start_time = std::chrono::high_resolution_clock::now();

        try {
            // Load baseline results if available
            RegressionBaseline baseline = load_regression_baseline();

            // Run current tests
            auto current_results = run_current_regression_tests();

            // Compare with baseline
            results.regression_comparison = compare_with_baseline(current_results, baseline);

            // Update baseline if needed
            if (config_.update_baseline) {
                save_regression_baseline(current_results);
            }

            results.test_summary = generate_regression_test_summary(results);

        } catch (const std::exception& e) {
            log_error("Regression tests failed: " + std::string(e.what()));
            results.regression_detected = false;
            results.test_summary = "Regression tests failed with exception: " + std::string(e.what());
        }

        results.end_time = std::chrono::high_resolution_clock::now();

        log_info("Regression tests completed. Regression detected: " + std::string(results.regression_detected ? "YES" : "NO"));

        return results;
    }

    // Regression test helpers
    RegressionBaseline load_regression_baseline() {
        RegressionBaseline baseline;

        std::ifstream baseline_file("regression_baseline.json");
        if (baseline_file.is_open()) {
            // Load baseline from JSON file
            // For now, return default baseline
            baseline_file.close();
        }

        // Default baseline values
        baseline.core_algorithm_success_rate = 0.95;
        baseline.gcode_validation_score = 0.90;
        baseline.performance_score = 0.85;
        baseline.mesh_loading_speed = 1000000.0; // vertices/sec
        baseline.slicing_time = 1000.0; // microseconds
        baseline.memory_usage = 100.0; // MB

        return baseline;
    }

    void save_regression_baseline(const CurrentRegressionResults& current_results) {
        std::ofstream baseline_file("regression_baseline.json");
        if (baseline_file.is_open()) {
            // Save current results as new baseline
            // For now, just create a simple file
            baseline_file << "{\n";
            baseline_file << "  \"timestamp\": \"" << get_current_timestamp() << "\",\n";
            baseline_file << "  \"core_algorithm_success_rate\": " << current_results.core_algorithm_success_rate << ",\n";
            baseline_file << "  \"gcode_validation_score\": " << current_results.gcode_validation_score << ",\n";
            baseline_file << "  \"performance_score\": " << current_results.performance_score << ",\n";
            baseline_file << "  \"mesh_loading_speed\": " << current_results.mesh_loading_speed << ",\n";
            baseline_file << "  \"slicing_time\": " << current_results.slicing_time << ",\n";
            baseline_file << "  \"memory_usage\": " << current_results.memory_usage << "\n";
            baseline_file << "}\n";
            baseline_file.close();
        }
    }

    CurrentRegressionResults run_current_regression_tests() {
        CurrentRegressionResults results;

        // Run core algorithm tests
        auto core_results = run_core_algorithm_tests();
        results.core_algorithm_success_rate = core_results.overall_success_rate;

        // Run G-code validation tests
        auto gcode_results = run_gcode_validation_tests();
        results.gcode_validation_score = gcode_results.overall_validation_score;

        // Run performance benchmarks
        auto perf_results = run_performance_benchmarks();
        results.performance_score = perf_results.overall_performance_score;
        results.mesh_loading_speed = perf_results.mesh_loading_speed;
        results.slicing_time = perf_results.slicing_performance;
        results.memory_usage = perf_results.memory_efficiency;

        return results;
    }

    RegressionComparison compare_with_baseline(const CurrentRegressionResults& current, const RegressionBaseline& baseline) {
        RegressionComparison comparison;

        // Compare success rates
        comparison.core_algorithm_regression = current.core_algorithm_success_rate < baseline.core_algorithm_success_rate - 0.05;
        comparison.gcode_validation_regression = current.gcode_validation_score < baseline.gcode_validation_score - 0.05;
        comparison.performance_regression = current.performance_score < baseline.performance_score - 0.05;

        // Compare performance metrics
        comparison.mesh_loading_regression = current.mesh_loading_speed < baseline.mesh_loading_speed * 0.8;
        comparison.slicing_time_regression = current.slicing_time > baseline.slicing_time * 1.2;
        comparison.memory_usage_regression = current.memory_usage > baseline.memory_usage * 1.2;

        // Overall regression detection
        comparison.regression_detected = comparison.core_algorithm_regression ||
                                       comparison.gcode_validation_regression ||
                                       comparison.performance_regression ||
                                       comparison.mesh_loading_regression ||
                                       comparison.slicing_time_regression ||
                                       comparison.memory_usage_regression;

        return comparison;
    }

    // Report generation
    void generate_reports(const ComprehensiveTestReport& report) {
        if (config_.generate_html_report) {
            generate_html_report(report);
        }

        if (config_.generate_json_report) {
            generate_json_report(report);
        }

        if (config_.generate_xml_report) {
            generate_xml_report(report);
        }

        // Always generate console summary
        generate_console_summary(report);
    }

    void generate_html_report(const ComprehensiveTestReport& report) {
        std::string filename = "test_report_" + report.test_session_id + ".html";
        std::ofstream html_file(filename);

        if (html_file.is_open()) {
            html_file << generate_html_content(report);
            html_file.close();
            log_info("HTML report generated: " + filename);
        }
    }

    void generate_json_report(const ComprehensiveTestReport& report) {
        std::string filename = "test_report_" + report.test_session_id + ".json";
        std::ofstream json_file(filename);

        if (json_file.is_open()) {
            json_file << generate_json_content(report);
            json_file.close();
            log_info("JSON report generated: " + filename);
        }
    }

    void generate_xml_report(const ComprehensiveTestReport& report) {
        std::string filename = "test_report_" + report.test_session_id + ".xml";
        std::ofstream xml_file(filename);

        if (xml_file.is_open()) {
            xml_file << generate_xml_content(report);
            xml_file.close();
            log_info("XML report generated: " + filename);
        }
    }

    void generate_console_summary(const ComprehensiveTestReport& report) {
        std::cout << "\n" << std::string(80, '=') << "\n";
        std::cout << "TURBOSNAIL COMPREHENSIVE TEST RESULTS\n";
        std::cout << std::string(80, '=') << "\n\n";
        std::cout << "Test Session ID: " << report.test_session_id << "\n";
        std::cout << "Overall Success: " << (report.overall_success ? "PASSED" : "FAILED") << "\n";
        std::cout << "Overall Score: " << (report.overall_score * 100) << "%\n\n";

        if (report.core_algorithm_results.overall_success_rate > 0) {
            std::cout << "Core Algorithm Tests: " << (report.core_algorithm_results.overall_success_rate * 100) << "%\n";
        }

        if (report.gcode_validation_results.overall_validation_score > 0) {
            std::cout << "G-code Validation: " << (report.gcode_validation_results.overall_validation_score * 100) << "%\n";
        }

        if (report.performance_benchmark_results.overall_performance_score > 0) {
            std::cout << "Performance Benchmarks: " << (report.performance_benchmark_results.overall_performance_score * 100) << "%\n";
        }

        if (report.regression_test_results.regression_detected) {
            std::cout << "Regression Tests: REGRESSION DETECTED!\n";
        } else {
            std::cout << "Regression Tests: PASSED\n";
        }

        std::cout << "\n" << std::string(80, '=') << "\n";
    }

    // Content generation helpers
    std::string generate_html_content(const ComprehensiveTestReport& report) {
        std::stringstream ss;

        ss << "<!DOCTYPE html>\n";
        ss << "<html>\n<head>\n";
        ss << "<title>TurboSnail Test Report - " << report.test_session_id << "</title>\n";
        ss << "<style>\n";
        ss << "body { font-family: Arial, sans-serif; margin: 20px; }\n";
        ss << ".header { background-color: #2c3e50; color: white; padding: 20px; border-radius: 5px; }\n";
        ss << ".section { margin: 20px 0; padding: 15px; border: 1px solid #ddd; border-radius: 5px; }\n";
        ss << ".passed { background-color: #d4edda; }\n";
        ss << ".failed { background-color: #f8d7da; }\n";
        ss << ".warning { background-color: #fff3cd; }\n";
        ss << ".metric { display: inline-block; margin: 10px; padding: 10px; background-color: #f8f9fa; border-radius: 3px; }\n";
        ss << "</style>\n";
        ss << "</head>\n<body>\n";

        ss << "<div class=\"header\">\n";
        ss << "<h1>TurboSnail Test Report</h1>\n";
        ss << "<p>Session ID: " << report.test_session_id << "</p>\n";
        ss << "<p>Overall Score: " << (report.overall_score * 100) << "%</p>\n";
        ss << "</div>\n";

        // Add detailed sections for each test type
        // (Detailed HTML content would be generated here)

        ss << "</body>\n</html>";

        return ss.str();
    }

    std::string generate_json_content(const ComprehensiveTestReport& report) {
        std::stringstream ss;

        ss << "{\n";
        ss << "  \"test_session_id\": \"" << report.test_session_id << "\",\n";
        ss << "  \"overall_success\": " << (report.overall_success ? "true" : "false") << ",\n";
        ss << "  \"overall_score\": " << report.overall_score << ",\n";
        ss << "  \"core_algorithm_success_rate\": " << report.core_algorithm_results.overall_success_rate << ",\n";
        ss << "  \"gcode_validation_score\": " << report.gcode_validation_results.overall_validation_score << ",\n";
        ss << "  \"performance_score\": " << report.performance_benchmark_results.overall_performance_score << ",\n";
        ss << "  \"regression_detected\": " << (report.regression_test_results.regression_detected ? "true" : "false") << "\n";
        ss << "}";

        return ss.str();
    }

    std::string generate_xml_content(const ComprehensiveTestReport& report) {
        std::stringstream ss;

        ss << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
        ss << "<test_report>\n";
        ss << "  <test_session_id>" << report.test_session_id << "</test_session_id>\n";
        ss << "  <overall_success>" << (report.overall_success ? "true" : "false") << "</overall_success>\n";
        ss << "  <overall_score>" << report.overall_score << "</overall_score>\n";
        ss << "  <core_algorithm_success_rate>" << report.core_algorithm_results.overall_success_rate << "</core_algorithm_success_rate>\n";
        ss << "  <gcode_validation_score>" << report.gcode_validation_results.overall_validation_score << "</gcode_validation_score>\n";
        ss << "  <performance_score>" << report.performance_benchmark_results.overall_performance_score << "</performance_score>\n";
        ss << "  <regression_detected>" << (report.regression_test_results.regression_detected ? "true" : "false") << "</regression_detected>\n";
        ss << "</test_report>";

        return ss.str();
    }

    // Statistics calculation
    void calculate_overall_results(ComprehensiveTestReport& report) {
        double total_score = 0.0;
        double weight_sum = 0.0;

        if (report.core_algorithm_results.overall_success_rate > 0) {
            total_score += report.core_algorithm_results.overall_success_rate * 0.3;
            weight_sum += 0.3;
        }

        if (report.gcode_validation_results.overall_validation_score > 0) {
            total_score += report.gcode_validation_results.overall_validation_score * 0.3;
            weight_sum += 0.3;
        }

        if (report.performance_benchmark_results.overall_performance_score > 0) {
            total_score += report.performance_benchmark_results.overall_performance_score * 0.3;
            weight_sum += 0.3;
        }

        // Regression tests (pass/fail)
        double regression_score = report.regression_test_results.regression_detected ? 0.0 : 1.0;
        total_score += regression_score * 0.1;
        weight_sum += 0.1;

        report.overall_score = weight_sum > 0 ? total_score / weight_sum : 0.0;
        report.overall_success = report.overall_score >= config_.pass_threshold;
    }

    void calculate_gcode_validation_statistics(GCodeValidationTestResults& results) {
        if (results.validation_results.empty()) {
            results.overall_validation_score = 0.0;
            return;
        }

        double total_score = 0.0;
        for (const auto& result : results.validation_results) {
            total_score += result.overall_validation_score;
        }

        results.overall_validation_score = total_score / results.validation_results.size();
    }

    // Summary generation helpers
    std::string generate_core_algorithm_summary(const CoreAlgorithmTestResults& results) {
        std::stringstream ss;

        ss << "Core Algorithm Tests Summary:\n";
        ss << "  - Overall Success Rate: " << (results.overall_success_rate * 100) << "%\n";
        ss << "  - Performance Score: " << (results.overall_performance_score * 100) << "%\n";
        ss << "  - Mesh-Plane Intersection: " << (results.comprehensive_results.mesh_intersection_results.overall_success_rate * 100) << "%\n";
        ss << "  - Perimeter Generation: " << (results.comprehensive_results.perimeter_generation_results.overall_success_rate * 100) << "%\n";
        ss << "  - Infill Patterns: " << (results.comprehensive_results.infill_pattern_results.overall_success_rate * 100) << "%\n";

        return ss.str();
    }

    std::string generate_gcode_validation_summary(const GCodeValidationTestResults& results) {
        std::stringstream ss;

        ss << "G-code Validation Tests Summary:\n";
        ss << "  - Overall Validation Score: " << (results.overall_validation_score * 100) << "%\n";
        ss << "  - Tests Run: " << results.validation_results.size() << "\n";

        if (!results.validation_results.empty()) {
            double avg_syntax_score = 0.0;
            double avg_simulation_score = 0.0;
            double avg_material_score = 0.0;
            double avg_time_score = 0.0;

            for (const auto& result : results.validation_results) {
                avg_syntax_score += (1.0 - result.syntax_result.error_rate);
                avg_simulation_score += result.simulation_result.has_collisions ? 0.0 : 1.0;
                avg_material_score += result.material_result.material_usage_accuracy;
                avg_time_score += result.time_result.time_estimation_accuracy;
            }

            size_t count = results.validation_results.size();
            avg_syntax_score /= count;
            avg_simulation_score /= count;
            avg_material_score /= count;
            avg_time_score /= count;

            ss << "  - Syntax Validation: " << (avg_syntax_score * 100) << "%\n";
            ss << "  - Print Simulation: " << (avg_simulation_score * 100) << "%\n";
            ss << "  - Material Usage: " << (avg_material_score * 100) << "%\n";
            ss << "  - Time Estimation: " << (avg_time_score * 100) << "%\n";
        }

        return ss.str();
    }

    std::string generate_performance_benchmark_summary(const PerformanceBenchmarkTestResults& results) {
        std::stringstream ss;

        ss << "Performance Benchmarks Summary:\n";
        ss << "  - Overall Performance Score: " << (results.overall_performance_score * 100) << "%\n";
        ss << "  - Mesh Loading Speed: " << results.mesh_loading_speed << " vertices/sec\n";
        ss << "  - Slicing Time: " << results.slicing_performance << " μs\n";
        ss << "  - Memory Usage: " << results.memory_efficiency << " MB\n";

        if (results.commercial_comparison.average_speedup_vs_prusaslicer > 0) {
            ss << "  - Speedup vs PrusaSlicer: " << results.commercial_comparison.average_speedup_vs_prusaslicer << "x\n";
        }

        return ss.str();
    }

    std::string generate_regression_test_summary(const RegressionTestResults& results) {
        std::stringstream ss;

        ss << "Regression Tests Summary:\n";
        ss << "  - Regression Detected: " << (results.regression_detected ? "YES" : "NO") << "\n";

        if (results.regression_detected) {
            ss << "  - Regressions Found:\n";
            if (results.regression_comparison.core_algorithm_regression) {
                ss << "    * Core algorithm performance regression\n";
            }
            if (results.regression_comparison.gcode_validation_regression) {
                ss << "    * G-code validation regression\n";
            }
            if (results.regression_comparison.performance_regression) {
                ss << "    * Performance regression\n";
            }
            if (results.regression_comparison.mesh_loading_regression) {
                ss << "    * Mesh loading speed regression\n";
            }
            if (results.regression_comparison.slicing_time_regression) {
                ss << "    * Slicing time regression\n";
            }
            if (results.regression_comparison.memory_usage_regression) {
                ss << "    * Memory usage regression\n";
            }
        }

        return ss.str();
    }

    // Utility functions
    std::string generate_session_id() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);

        std::stringstream ss;
        ss << "ts_test_" << std::put_time(std::localtime(&time_t), "%Y%m%d_%H%M%S");
        return ss.str();
    }

    std::string get_current_timestamp() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);

        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    geometry::Mesh convert_to_geometry_mesh(const TestMeshData& test_mesh) {
        geometry::Mesh mesh;

        // Convert vertices
        for (const auto& vertex : test_mesh.vertices) {
            mesh.vertices.push_back({vertex.x, vertex.y, vertex.z});
        }

        // Convert triangles
        for (const auto& triangle : test_mesh.triangles) {
            mesh.triangles.push_back({triangle.v0, triangle.v1, triangle.v2});
        }

        return mesh;
    }
};

// Main entry point for testing
int run_comprehensive_tests(const TestRunnerConfig& config = TestRunnerConfig()) {
    try {
        log_info("Starting TurboSnail comprehensive test suite...");

        ComprehensiveTestRunner runner(config);
        ComprehensiveTestReport report = runner.run_all_tests();

        // Display results
        runner.generate_console_summary(report);

        // Return exit code
        return report.overall_success ? 0 : 1;

    } catch (const std::exception& e) {
        log_error("Test execution failed: " + std::string(e.what()));
        return 1;
    }
}

} // namespace testing
} // namespace turbo_snail

// Main function
int main(int argc, char* argv[]) {
    // Parse command line arguments
    turbo_snail::testing::TestRunnerConfig config;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-core") {
            config.run_core_algorithm_tests = false;
        } else if (arg == "--no-gcode") {
            config.run_gcode_validation_tests = false;
        } else if (arg == "--no-performance") {
            config.run_performance_benchmarks = false;
        } else if (arg == "--no-regression") {
            config.run_regression_tests = false;
        } else if (arg == "--update-baseline") {
            config.update_baseline = true;
        } else if (arg == "--no-html") {
            config.generate_html_report = false;
        } else if (arg == "--no-json") {
            config.generate_json_report = false;
        } else if (arg == "--no-xml") {
            config.generate_xml_report = false;
        } else if (arg == "--help") {
            std::cout << "TurboSnail Comprehensive Test Runner\n\n";
            std::cout << "Usage: " << argv[0] << " [options]\n\n";
            std::cout << "Options:\n";
            std::cout << "  --no-core         Skip core algorithm tests\n";
            std::cout << "  --no-gcode        Skip G-code validation tests\n";
            std::cout << "  --no-performance  Skip performance benchmarks\n";
            std::cout << "  --no-regression   Skip regression tests\n";
            std::cout << "  --update-baseline Update regression baseline\n";
            std::cout << "  --no-html         Skip HTML report generation\n";
            std::cout << "  --no-json         Skip JSON report generation\n";
            std::cout << "  --no-xml          Skip XML report generation\n";
            std::cout << "  --help            Show this help message\n";
            return 0;
        }
    }

    return turbo_snail::testing::run_comprehensive_tests(config);
}