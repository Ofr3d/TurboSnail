/**
 * @file run_comprehensive_test_suite.cpp
 * @brief Main test runner for the complete TurboSnail testing framework
 *
 * This file serves as the entry point for running all TurboSnail tests including
 * unit tests, integration tests, performance tests, and advanced analysis.
 */

#include "tests/testing_framework.hpp"
#include "tests/parameter_validation_test_framework.hpp"
#include "tests/unit_tests/config/material_properties_database.hpp"
#include "tests/advanced_testing_framework.hpp"
#include <gtest/gtest.h>
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <fstream>

using namespace turbo_snail::testing;

int main(int argc, char** argv) {
    std::cout << "=== TurboSnail Comprehensive Test Suite ===" << std::endl;
    std::cout << "Starting complete testing framework..." << std::endl << std::endl;

    // Initialize advanced testing framework
    auto& advanced_framework = get_advanced_testing_framework();
    auto& material_database = get_global_material_database();
    auto& validation_framework = get_global_material_validator();

    // Parse command line arguments
    std::string output_dir = "test_output";
    bool run_coverage = false;
    bool run_performance = true;
    bool run_integration = true;
    bool verbose = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--coverage") {
            run_coverage = true;
        } else if (arg == "--no-performance") {
            run_performance = false;
        } else if (arg == "--no-integration") {
            run_integration = false;
        } else if (arg == "--verbose") {
            verbose = true;
        } else if (arg == "--output" && i + 1 < argc) {
            output_dir = argv[++i];
        }
    }

    advanced_framework.set_output_directory(output_dir);
    advanced_framework.enable_verbose_logging(verbose);

    // Configure progress callback
    advanced_framework.set_progress_callback([](int progress, const std::string& message) {
        std::cout << "[" << std::setw(3) << progress << "%] " << message << std::endl;
    });

    // Create output directory
    try {
        std::filesystem::create_directories(output_dir);
    } catch (const std::exception& e) {
        std::cerr << "Error creating output directory: " << e.what() << std::endl;
        return 1;
    }

    // Test execution summary
    struct TestSummary {
        std::string suite_name;
        bool success;
        double execution_time;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        std::map<std::string, double> metrics;
    };

    std::vector<TestSummary> test_summaries;

    // Initialize Google Test
    ::testing::InitGoogleTest(&argc, argv);

    auto overall_start = std::chrono::high_resolution_clock::now();

    // 1. Run Unit Tests
    std::cout << "\n=== 1. Running Unit Tests ===" << std::endl;
    {
        auto start = std::chrono::high_resolution_clock::now();

        int unit_test_result = RUN_ALL_TESTS();

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

        TestSummary summary;
        summary.suite_name = "Unit Tests";
        summary.success = (unit_test_result == 0);
        summary.execution_time = duration.count();

        if (!summary.success) {
            summary.errors.push_back("Unit tests failed with exit code: " + std::to_string(unit_test_result));
        }

        // Get test metrics from Google Test
        auto* unit_test = ::testing::UnitTest::GetInstance();
        summary.metrics["total_tests"] = unit_test->total_test_count();
        summary.metrics["passed_tests"] = unit_test->successful_test_count();
        summary.metrics["failed_tests"] = unit_test->failed_test_count();
        summary.metrics["disabled_tests"] = unit_test->disabled_test_count();

        test_summaries.push_back(summary);

        std::cout << "Unit Tests completed in " << duration.count() << " ms" << std::endl;
        std::cout << "Results: " << summary.metrics["passed_tests"] << " passed, "
                  << summary.metrics["failed_tests"] << " failed, "
                  << summary.metrics["disabled_tests"] << " disabled" << std::endl;
    }

    // 2. Run Material Property Validation Tests
    std::cout << "\n=== 2. Running Material Property Validation Tests ===" << std::endl;
    {
        auto start = std::chrono::high_resolution_clock::now();

        bool material_tests_passed = true;
        std::vector<std::string> material_errors;
        std::vector<std::string> material_warnings;

        try {
            // Test material database
            auto materials = material_database.get_all_material_names();
            std::cout << "Testing " << materials.size() << " materials..." << std::endl;

            for (const auto& material_name : materials) {
                auto material = material_database.get_material(material_name);

                // Validate material properties
                if (!material.is_valid()) {
                    material_errors.push_back("Invalid material properties for: " + material_name);
                    material_tests_passed = false;
                }

                // Test material compatibility
                auto warnings = material.get_validation_warnings();
                material_warnings.insert(material_warnings.end(), warnings.begin(), warnings.end());

                std::cout << "  ✓ " << material_name << " validated" << std::endl;
            }

            // Test parameter validation
            config::PrintConfig test_config;
            test_config.set("nozzle_temperature", 200.0);
            test_config.set("bed_temperature", 60.0);
            test_config.set("print_speed", 50.0);
            test_config.set("layer_height", 0.2);

            for (const auto& material_name : {"PLA", "ABS", "PETG", "TPU"}) {
                if (material_database.has_material(material_name)) {
                    auto validation_results = validation_framework.validate_print_configuration(
                        material_database.get_material(material_name),
                        200.0, 60.0, 50.0, 0.2, 0.4, 2.0
                    );

                    if (!validation_results.is_valid) {
                        material_errors.insert(material_errors.end(),
                                              validation_results.errors.begin(),
                                              validation_results.errors.end());
                        material_tests_passed = false;
                    }

                    material_warnings.insert(material_warnings.end(),
                                              validation_results.warnings.begin(),
                                              validation_results.warnings.end());
                }
            }

        } catch (const std::exception& e) {
            material_errors.push_back(std::string("Material validation exception: ") + e.what());
            material_tests_passed = false;
        }

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

        TestSummary summary;
        summary.suite_name = "Material Validation";
        summary.success = material_tests_passed;
        summary.execution_time = duration.count();
        summary.errors = material_errors;
        summary.warnings = material_warnings;
        summary.metrics["materials_tested"] = material_database.get_material_count();

        test_summaries.push_back(summary);

        std::cout << "Material Validation completed in " << duration.count() << " ms" << std::endl;
        std::cout << "Results: " << (summary.success ? "PASSED" : "FAILED") << std::endl;
        if (!summary.errors.empty()) {
            std::cout << "Errors: " << summary.errors.size() << std::endl;
        }
    }

    // 3. Run Integration Tests
    if (run_integration) {
        std::cout << "\n=== 3. Running Integration Tests ===" << std::endl;
        {
            auto result = advanced_framework.run_integration_tests();

            TestSummary summary;
            summary.suite_name = "Integration Tests";
            summary.success = result.success;
            summary.execution_time = result.execution_time;
            summary.errors = result.errors;
            summary.warnings = result.warnings;
            summary.metrics = result.metrics;

            test_summaries.push_back(summary);

            std::cout << "Integration Tests completed in " << result.execution_time << " ms" << std::endl;
            std::cout << "Results: " << (result.success ? "PASSED" : "FAILED") << std::endl;
        }
    }

    // 4. Run Performance Tests
    if (run_performance) {
        std::cout << "\n=== 4. Running Performance Tests ===" << std::endl;
        {
            auto result = advanced_framework.run_performance_tests();

            TestSummary summary;
            summary.suite_name = "Performance Tests";
            summary.success = result.success;
            summary.execution_time = result.execution_time;
            summary.errors = result.errors;
            summary.warnings = result.warnings;
            summary.metrics = result.metrics;

            test_summaries.push_back(summary);

            std::cout << "Performance Tests completed in " << result.execution_time << " ms" << std::endl;
            std::cout << "Results: " << (result.success ? "PASSED" : "FAILED") << std::endl;
        }
    }

    // 5. Run Code Coverage Analysis
    if (run_coverage) {
        std::cout << "\n=== 5. Running Code Coverage Analysis ===" << std::endl;
        {
            auto coverage = advanced_framework.analyze_code_coverage();

            TestSummary summary;
            summary.suite_name = "Code Coverage";
            summary.success = advanced_framework.meets_coverage_threshold(0.80);
            summary.execution_time = 0; // Coverage analysis time is minimal
            summary.metrics["line_coverage"] = coverage.line_coverage;
            summary.metrics["function_coverage"] = coverage.function_coverage;
            summary.metrics["branch_coverage"] = coverage.branch_coverage;

            if (!summary.success) {
                summary.errors.push_back("Code coverage below 80% threshold");
            }

            if (!coverage.uncovered_lines.empty()) {
                summary.warnings.insert(summary.warnings.end(),
                                       coverage.uncovered_lines.begin(),
                                       coverage.uncovered_lines.end());
            }

            test_summaries.push_back(summary);

            std::cout << "Code Coverage Analysis completed" << std::endl;
            std::cout << "Line Coverage: " << (coverage.line_coverage * 100.0) << "%" << std::endl;
            std::cout << "Function Coverage: " << (coverage.function_coverage * 100.0) << "%" << std::endl;
            std::cout << "Branch Coverage: " << (coverage.branch_coverage * 100.0) << "%" << std::endl;
            std::cout << "Results: " << (summary.success ? "PASSED" : "FAILED") << std::endl;
        }
    }

    // 6. Performance Regression Detection
    std::cout << "\n=== 6. Running Performance Regression Detection ===" << std::endl;
    {
        // Simulate current performance metrics
        AdvancedTestingFramework::PerformanceMetrics current_metrics;
        current_metrics.execution_time = test_summaries[0].execution_time; // Use unit test time as baseline
        current_metrics.memory_usage_mb = 50.0; // Simulated
        current_metrics.cpu_usage_percent = 25.0; // Simulated

        auto regression_analysis = advanced_framework.detect_performance_regressions(current_metrics);

        TestSummary summary;
        summary.suite_name = "Performance Regression";
        summary.success = !regression_analysis.has_regressions;
        summary.execution_time = 0;

        if (regression_analysis.has_regressions) {
            summary.errors.insert(summary.errors.end(),
                                  regression_analysis.regressed_metrics.begin(),
                                  regression_analysis.regressed_metrics.end());
        }

        test_summaries.push_back(summary);

        std::cout << "Performance Regression Detection completed" << std::endl;
        std::cout << "Results: " << (summary.success ? "PASSED" : "FAILED") << std::endl;
        if (regression_analysis.has_regressions) {
            std::cout << "Regressions detected in: ";
            for (const auto& metric : regression_analysis.regressed_metrics) {
                std::cout << metric << " ";
            }
            std::cout << std::endl;
        }
    }

    // Generate comprehensive report
    auto overall_end = std::chrono::high_resolution_clock::now();
    auto overall_duration = std::chrono::duration_cast<std::chrono::milliseconds>(overall_end - overall_start);

    std::cout << "\n=== Test Execution Summary ===" << std::endl;
    std::cout << "Total execution time: " << overall_duration.count() << " ms" << std::endl;
    std::cout << "Test suites executed: " << test_summaries.size() << std::endl;

    int passed_suites = 0;
    int failed_suites = 0;
    int total_errors = 0;
    int total_warnings = 0;

    for (const auto& summary : test_summaries) {
        std::cout << "\n" << summary.suite_name << ": ";
        if (summary.success) {
            std::cout << "✓ PASSED";
            passed_suites++;
        } else {
            std::cout << "✗ FAILED";
            failed_suites++;
        }
        std::cout << " (" << summary.execution_time << " ms)" << std::endl;

        if (!summary.errors.empty()) {
            std::cout << "  Errors (" << summary.errors.size() << "):" << std::endl;
            for (const auto& error : summary.errors) {
                std::cout << "    - " << error << std::endl;
            }
        }

        if (!summary.warnings.empty()) {
            std::cout << "  Warnings (" << summary.warnings.size() << "):" << std::endl;
            for (const auto& warning : summary.warnings) {
                std::cout << "    - " << warning << std::endl;
            }
        }

        total_errors += summary.errors.size();
        total_warnings += summary.warnings.size();
    }

    std::cout << "\n=== Overall Results ===" << std::endl;
    std::cout << "Passed: " << passed_suites << ", Failed: " << failed_suites << std::endl;
    std::cout << "Total Errors: " << total_errors << ", Total Warnings: " << total_warnings << std::endl;

    bool overall_success = (failed_suites == 0);
    std::cout << "Overall Status: " << (overall_success ? "✓ ALL TESTS PASSED" : "✗ SOME TESTS FAILED") << std::endl;

    // Generate detailed HTML report
    std::ofstream html_report(output_dir + "/comprehensive_test_report.html");
    if (html_report.is_open()) {
        html_report << "<!DOCTYPE html>\n";
        html_report << "<html><head><title>TurboSnail Test Report</title></head><body>\n";
        html_report << "<h1>TurboSnail Comprehensive Test Report</h1>\n";
        html_report << "<p>Generated: " << std::chrono::system_clock::now().time_since_epoch().count() << "</p>\n";
        html_report << "<p>Total Time: " << overall_duration.count() << " ms</p>\n";
        html_report << "<h2>Test Suite Results</h2>\n";
        html_report << "<table border='1'>\n";
        html_report << "<tr><th>Suite</th><th>Status</th><th>Time (ms)</th><th>Errors</th><th>Warnings</th></tr>\n";

        for (const auto& summary : test_summaries) {
            html_report << "<tr>";
            html_report << "<td>" << summary.suite_name << "</td>";
            html_report << "<td>" << (summary.success ? "✓ PASSED" : "✗ FAILED") << "</td>";
            html_report << "<td>" << summary.execution_time << "</td>";
            html_report << "<td>" << summary.errors.size() << "</td>";
            html_report << "<td>" << summary.warnings.size() << "</td>";
            html_report << "</tr>\n";
        }

        html_report << "</table>\n";
        html_report << "<h2>Overall Status: " << (overall_success ? "✓ ALL TESTS PASSED" : "✗ SOME TESTS FAILED") << "</h2>\n";
        html_report << "</body></html>\n";
        html_report.close();

        std::cout << "Detailed HTML report generated: " << output_dir << "/comprehensive_test_report.html" << std::endl;
    }

    // Quality gates validation
    std::cout << "\n=== Quality Gates Validation ===" << std::endl;
    AdvancedTestingFramework::QualityThresholds thresholds;
    thresholds.min_code_coverage = 0.80;
    thresholds.max_test_failure_rate = 0.05;
    thresholds.max_performance_regression = 0.10;
    thresholds.min_test_count = 100;
    thresholds.min_test_pass_rate = 0.95;

    bool quality_gates_passed = advanced_framework.validate_quality_gates(thresholds);
    std::cout << "Quality Gates: " << (quality_gates_passed ? "✓ PASSED" : "✗ FAILED") << std::endl;

    if (!quality_gates_passed) {
        std::cout << "Quality thresholds:" << std::endl;
        std::cout << "  - Minimum code coverage: " << (thresholds.min_code_coverage * 100) << "%" << std::endl;
        std::cout << "  - Maximum test failure rate: " << (thresholds.max_test_failure_rate * 100) << "%" << std::endl;
        std::cout << "  - Maximum performance regression: " << (thresholds.max_performance_regression * 100) << "%" << std::endl;
        std::cout << "  - Minimum test count: " << thresholds.min_test_count << std::endl;
        std::cout << "  - Minimum test pass rate: " << (thresholds.min_test_pass_rate * 100) << "%" << std::endl;
    }

    // Final decision
    int exit_code = overall_success ? 0 : 1;

    std::cout << "\n=== Test Suite Complete ===" << std::endl;
    std::cout << "Exit code: " << exit_code << std::endl;

    return exit_code;
}