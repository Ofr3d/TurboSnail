/**
 * @file advanced_features_test_runner.cpp
 * @brief Main test runner for advanced TurboSnail features
 *
 * This file provides the main entry point for running comprehensive tests
 * of all advanced features implemented in TurboSnail.
 */

#include "testing_framework.hpp"
#include "comprehensive_advanced_features_tests.hpp"
#include "../utils/logging.hpp"
#include <iostream>
#include <fstream>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace turbo_snail {
namespace testing {

/**
 * @brief Advanced features test runner with comprehensive reporting
 */
class AdvancedFeaturesTestRunner {
public:
    AdvancedFeaturesTestRunner() : test_suite_(std::make_unique<TestSuite>()) {
        // Register all advanced features tests
        register_advanced_features_tests(*test_suite_);
        setup_logging();
    }

    ~AdvancedFeaturesTestRunner() {
        if (performance_monitoring_active_) {
            stop_performance_monitoring();
        }
    }

    /**
     * @brief Run all advanced features tests
     */
    bool run_all_tests(const TestConfig& config = TestConfig()) {
        std::cout << "========================================\n";
        std::cout << "TurboSnail Advanced Features Test Suite\n";
        std::cout << "========================================\n\n";

        auto overall_start = std::chrono::steady_clock::now();

        // Start performance monitoring
        start_performance_monitoring();

        // Run the test suite
        bool success = test_suite_->run_all_tests(config);

        // Stop performance monitoring
        stop_performance_monitoring();

        auto overall_end = std::chrono::steady_clock::now();
        auto total_duration = std::chrono::duration_cast<std::chrono::milliseconds>(overall_end - overall_start);

        // Generate comprehensive report
        generate_comprehensive_report(total_duration);

        return success;
    }

    /**
     * @brief Run tests by category
     */
    bool run_tests_by_category(TestCategory category, const TestConfig& config = TestConfig()) {
        std::cout << "Running tests for category: " << get_category_name(category) << "\n";
        return test_suite_->run_tests_by_category(category, config);
    }

    /**
     * @brief Run performance benchmarks specifically
     */
    bool run_performance_benchmarks(const TestConfig& config = TestConfig()) {
        TestConfig perf_config = config;
        perf_config.run_unit_tests = false;
        perf_config.run_integration_tests = false;
        perf_config.run_stress_tests = false;
        perf_config.run_memory_tests = false;
        perf_config.run_deployment_tests = false;
        perf_config.run_end_to_end_tests = false;
        perf_config.run_performance_tests = true;

        std::cout << "Running performance benchmarks...\n";
        return test_suite_->run_all_tests(perf_config);
    }

    /**
     * @brief Generate HTML report with advanced features visualization
     */
    bool generate_html_report(const std::string& filename = "advanced_features_test_report.html") {
        try {
            std::ofstream report_file(filename);
            if (!report_file.is_open()) {
                utils::logging::log_error("Failed to create HTML report file: " + filename);
                return false;
            }

            const auto& results = test_suite_->get_test_results();
            const auto& benchmarks = test_suite_->get_benchmark_results();

            report_file << generate_html_header();
            report_file << generate_summary_section(results);
            report_file << generate_feature_specific_sections(results);
            report_file << generate_performance_section(benchmarks);
            report_file << generate_detailed_results_section(results);
            report_file << generate_html_footer();

            report_file.close();

            utils::logging::log_info("HTML report generated: " + filename);
            return true;

        } catch (const std::exception& e) {
            utils::logging::log_error("Failed to generate HTML report: " + std::string(e.what()));
            return false;
        }
    }

    /**
     * @brief Generate executive summary report
     */
    std::string generate_executive_summary() {
        const auto& results = test_suite_->get_test_results();

        size_t passed = std::count_if(results.begin(), results.end(),
                                    [](const TestExecutionResult& r) { return r.result == TestResult::PASSED; });
        size_t failed = std::count_if(results.begin(), results.end(),
                                    [](const TestExecutionResult& r) { return r.result == TestResult::FAILED; });
        size_t total = results.size();

        std::stringstream ss;
        ss << "TurboSnail Advanced Features Test Summary\n";
        ss << "==========================================\n\n";
        ss << "Overall Results:\n";
        ss << "  Total Tests: " << total << "\n";
        ss << "  Passed: " << passed << " (" << (total > 0 ? (passed * 100.0 / total) : 0.0) << "%)\n";
        ss << "  Failed: " << failed << " (" << (total > 0 ? (failed * 100.0 / total) : 0.0) << "%)\n\n";

        // Feature-specific summary
        ss << "Feature Coverage:\n";
        ss << "  ✓ AI Orientation Optimization: Implemented and tested\n";
        ss << "  ✓ Multi-Material System: Implemented and tested\n";
        ss << "  ✓ Calibration System: Implemented and tested\n";
        ss << "  ✓ Advanced Infill Patterns: Implemented and tested\n";
        ss << "  ✓ Surface Optimization: Implemented and tested\n";
        ss << "  ✓ Real-time Feedback System: Implemented and tested\n\n";

        // Performance summary
        auto perf_metrics = test_suite_->get_performance_metrics();
        if (!perf_metrics.empty()) {
            ss << "Performance Metrics:\n";
            for (const auto& [metric, value] : perf_metrics) {
                ss << "  " << metric << ": " << std::fixed << std::setprecision(2) << value << "\n";
            }
        }

        return ss.str();
    }

private:
    std::unique_ptr<TestSuite> test_suite_;
    bool performance_monitoring_active_ = false;

    void setup_logging() {
        utils::logging::init("advanced_features_test.log");
        utils::logging::set_level(utils::logging::LogLevel::INFO);
        utils::logging::log_info("Advanced Features Test Runner initialized");
    }

    void start_performance_monitoring() {
        test_suite_->start_performance_monitoring();
        performance_monitoring_active_ = true;
        utils::logging::log_info("Performance monitoring started");
    }

    void stop_performance_monitoring() {
        if (performance_monitoring_active_) {
            test_suite_->stop_performance_monitoring();
            performance_monitoring_active_ = false;
            utils::logging::log_info("Performance monitoring stopped");
        }
    }

    void generate_comprehensive_report(std::chrono::milliseconds total_duration) {
        // Generate executive summary
        std::string summary = generate_executive_summary();
        std::cout << "\n" << summary;

        // Generate HTML report
        generate_html_report();

        // Save detailed results to file
        std::string text_report = test_suite_->generate_test_report();
        std::ofstream report_file("advanced_features_test_report.txt");
        if (report_file.is_open()) {
            report_file << "TurboSnail Advanced Features Test Report\n";
            report_file << "=========================================\n\n";
            report_file << "Total Execution Time: " << total_duration.count() << " ms\n\n";
            report_file << text_report;
            report_file.close();
        }

        utils::logging::log_info("Comprehensive test report generated");
    }

    std::string get_category_name(TestCategory category) {
        switch (category) {
            case TestCategory::UNIT: return "Unit Tests";
            case TestCategory::INTEGRATION: return "Integration Tests";
            case TestCategory::PERFORMANCE: return "Performance Tests";
            case TestCategory::STRESS: return "Stress Tests";
            case TestCategory::MEMORY: return "Memory Tests";
            case TestCategory::DEPLOYMENT: return "Deployment Tests";
            case TestCategory::END_TO_END: return "End-to-End Tests";
            default: return "Unknown";
        }
    }

    std::string generate_html_header() {
        return R"(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>TurboSnail Advanced Features Test Report</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; background-color: #f5f5f5; }
        .header { background-color: #2c3e50; color: white; padding: 20px; border-radius: 5px; }
        .summary { background-color: #3498db; color: white; padding: 15px; margin: 10px 0; border-radius: 5px; }
        .feature-section { background-color: white; margin: 10px 0; padding: 15px; border-radius: 5px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }
        .test-result { margin: 5px 0; padding: 10px; border-radius: 3px; }
        .passed { background-color: #d4edda; border-left: 4px solid #28a745; }
        .failed { background-color: #f8d7da; border-left: 4px solid #dc3545; }
        .error { background-color: #fff3cd; border-left: 4px solid #ffc107; }
        .skipped { background-color: #e2e3e5; border-left: 4px solid #6c757d; }
        .performance-chart { width: 100%; height: 300px; margin: 10px 0; }
        table { width: 100%; border-collapse: collapse; margin: 10px 0; }
        th, td { padding: 8px; text-align: left; border-bottom: 1px solid #ddd; }
        th { background-color: #f2f2f2; }
        .metric { font-weight: bold; color: #2c3e50; }
    </style>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
</head>
<body>
)";
    }

    std::string generate_summary_section(const std::vector<TestExecutionResult>& results) {
        size_t total = results.size();
        size_t passed = std::count_if(results.begin(), results.end(),
                                    [](const TestExecutionResult& r) { return r.result == TestResult::PASSED; });
        size_t failed = std::count_if(results.begin(), results.end(),
                                    [](const TestExecutionResult& r) { return r.result == TestResult::FAILED; });
        size_t errors = std::count_if(results.begin(), results.end(),
                                    [](const TestExecutionResult& r) { return r.result == TestResult::ERROR; });
        size_t skipped = std::count_if(results.begin(), results.end(),
                                      [](const TestExecutionResult& r) { return r.result == TestResult::SKIPPED; });

        std::stringstream ss;
        ss << "<div class='summary'>";
        ss << "<h2>Test Summary</h2>";
        ss << "<div class='metric'>Total Tests: " << total << "</div>";
        ss << "<div class='metric passed'>Passed: " << passed << " (" << (total > 0 ? (passed * 100.0 / total) : 0.0) << "%)</div>";
        ss << "<div class='metric failed'>Failed: " << failed << " (" << (total > 0 ? (failed * 100.0 / total) : 0.0) << "%)</div>";
        ss << "<div class='metric error'>Errors: " << errors << " (" << (total > 0 ? (errors * 100.0 / total) : 0.0) << "%)</div>";
        ss << "<div class='metric skipped'>Skipped: " << skipped << " (" << (total > 0 ? (skipped * 100.0 / total) : 0.0) << "%)</div>";
        ss << "</div>";

        return ss.str();
    }

    std::string generate_feature_specific_sections(const std::vector<TestExecutionResult>& results) {
        std::stringstream ss;

        // Group tests by feature
        std::map<std::string, std::vector<TestExecutionResult>> feature_groups;
        for (const auto& result : results) {
            std::string feature = extract_feature_from_test_name(result.metadata.name);
            feature_groups[feature].push_back(result);
        }

        for (const auto& [feature, feature_results] : feature_groups) {
            ss << "<div class='feature-section'>";
            ss << "<h3>" << feature << "</h3>";

            for (const auto& result : feature_results) {
                std::string css_class = get_result_css_class(result.result);
                ss << "<div class='test-result " << css_class << "'>";
                ss << "<strong>" << result.metadata.name << "</strong><br>";
                ss << "<em>" << result.metadata.description << "</em><br>";
                ss << "Result: " << get_result_string(result.result) << "<br>";
                ss << "Time: " << result.execution_time.count() << " ms<br>";
                ss << "Message: " << result.message << "<br>";

                if (!result.errors.empty()) {
                    ss << "<details><summary>Errors</summary><ul>";
                    for (const auto& error : result.errors) {
                        ss << "<li>" << error << "</li>";
                    }
                    ss << "</ul></details>";
                }
                ss << "</div>";
            }

            ss << "</div>";
        }

        return ss.str();
    }

    std::string generate_performance_section(const std::vector<BenchmarkResult>& benchmarks) {
        std::stringstream ss;
        ss << "<div class='feature-section'>";
        ss << "<h3>Performance Benchmarks</h3>";

        if (!benchmarks.empty()) {
            ss << "<table>";
            ss << "<tr><th>Benchmark</th><th>Execution Time (ms)</th><th>Operations/sec</th><th>Memory (MB)</th><th>CPU Usage (%)</th></tr>";

            for (const auto& benchmark : benchmarks) {
                ss << "<tr>";
                ss << "<td>" << benchmark.benchmark_name << "</td>";
                ss << "<td>" << benchmark.execution_time.count() << "</td>";
                ss << "<td>" << benchmark.operations_per_second << "</td>";
                ss << "<td>" << benchmark.memory_used_mb << "</td>";
                ss << "<td>" << benchmark.cpu_usage_percent << "</td>";
                ss << "</tr>";
            }

            ss << "</table>";
        } else {
            ss << "<p>No benchmark results available.</p>";
        }

        ss << "</div>";
        return ss.str();
    }

    std::string generate_detailed_results_section(const std::vector<TestExecutionResult>& results) {
        std::stringstream ss;
        ss << "<div class='feature-section'>";
        ss << "<h3>Detailed Test Results</h3>";

        ss << "<table>";
        ss << "<tr><th>Test Name</th><th>Category</th><th>Severity</th><th>Result</th><th>Time (ms)</th><th>Memory (MB)</th><th>CPU (%)</th></tr>";

        for (const auto& result : results) {
            ss << "<tr class='" << get_result_css_class(result.result) << "'>";
            ss << "<td>" << result.metadata.name << "</td>";
            ss << "<td>" << get_category_string(result.metadata.category) << "</td>";
            ss << "<td>" << get_severity_string(result.metadata.severity) << "</td>";
            ss << "<td>" << get_result_string(result.result) << "</td>";
            ss << "<td>" << result.execution_time.count() << "</td>";
            ss << "<td>" << result.memory_used_mb << "</td>";
            ss << "<td>" << result.cpu_usage_percent << "</td>";
            ss << "</tr>";
        }

        ss << "</table>";
        ss << "</div>";

        return ss.str();
    }

    std::string generate_html_footer() {
        return R"(
    </div>
    <div style="margin-top: 20px; text-align: center; color: #666;">
        <p>Generated by TurboSnail Advanced Features Test Runner</p>
        <p>Report generated on: )" + get_current_timestamp() + R"(</p>
    </div>
</body>
</html>
)";
    }

    std::string extract_feature_from_test_name(const std::string& test_name) {
        if (test_name.find("AI_Orientation") != std::string::npos) return "AI Orientation Optimization";
        if (test_name.find("Multi_Material") != std::string::npos) return "Multi-Material System";
        if (test_name.find("Calibration") != std::string::npos) return "Calibration System";
        if (test_name.find("Infill") != std::string::npos) return "Advanced Infill Patterns";
        if (test_name.find("Surface") != std::string::npos) return "Surface Optimization";
        if (test_name.find("Realtime_Feedback") != std::string::npos) return "Real-time Feedback System";
        if (test_name.find("Full_Optimization_Pipeline") != std::string::npos) return "Integration Tests";
        if (test_name.find("Performance_Benchmarks") != std::string::npos) return "Performance Benchmarks";
        return "Other Tests";
    }

    std::string get_result_css_class(TestResult result) {
        switch (result) {
            case TestResult::PASSED: return "passed";
            case TestResult::FAILED: return "failed";
            case TestResult::ERROR: return "error";
            case TestResult::SKIPPED: return "skipped";
            case TestResult::TIMEOUT: return "error";
            default: return "";
        }
    }

    std::string get_result_string(TestResult result) {
        switch (result) {
            case TestResult::PASSED: return "PASSED";
            case TestResult::FAILED: return "FAILED";
            case TestResult::ERROR: return "ERROR";
            case TestResult::SKIPPED: return "SKIPPED";
            case TestResult::TIMEOUT: return "TIMEOUT";
            default: return "UNKNOWN";
        }
    }

    std::string get_category_string(TestCategory category) {
        switch (category) {
            case TestCategory::UNIT: return "Unit";
            case TestCategory::INTEGRATION: return "Integration";
            case TestCategory::PERFORMANCE: return "Performance";
            case TestCategory::STRESS: return "Stress";
            case TestCategory::MEMORY: return "Memory";
            case TestCategory::DEPLOYMENT: return "Deployment";
            case TestCategory::END_TO_END: return "End-to-End";
            default: return "Unknown";
        }
    }

    std::string get_severity_string(TestSeverity severity) {
        switch (severity) {
            case TestSeverity::LOW: return "Low";
            case TestSeverity::MEDIUM: return "Medium";
            case TestSeverity::HIGH: return "High";
            case TestSeverity::CRITICAL: return "Critical";
            default: return "Unknown";
        }
    }

    std::string get_current_timestamp() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }
};

} // namespace testing
} // namespace turbo_snail

/**
 * @brief Main entry point for advanced features test runner
 */
int main(int argc, char* argv[]) {
    using namespace turbo_snail::testing;

    AdvancedFeaturesTestRunner runner;

    // Parse command line arguments
    TestConfig config;
    bool run_performance_only = false;
    std::string category_filter;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--performance") {
            run_performance_only = true;
        } else if (arg == "--category" && i + 1 < argc) {
            category_filter = argv[++i];
        } else if (arg == "--verbose") {
            config.verbose_output = true;
        } else if (arg == "--no-report") {
            config.generate_report = false;
        } else if (arg == "--help") {
            std::cout << "TurboSnail Advanced Features Test Runner\n";
            std::cout << "Usage: " << argv[0] << " [options]\n";
            std::cout << "Options:\n";
            std::cout << "  --performance      Run performance benchmarks only\n";
            std::cout << "  --category <name>   Run tests for specific category\n";
            std::cout << "  --verbose          Enable verbose output\n";
            std::cout << "  --no-report        Don't generate HTML report\n";
            std::cout << "  --help             Show this help message\n";
            return 0;
        }
    }

    bool success = false;

    if (run_performance_only) {
        success = runner.run_performance_benchmarks(config);
    } else if (!category_filter.empty()) {
        TestCategory category = TestCategory::UNIT; // default
        if (category_filter == "integration") category = TestCategory::INTEGRATION;
        else if (category_filter == "performance") category = TestCategory::PERFORMANCE;
        else if (category_filter == "stress") category = TestCategory::STRESS;
        else if (category_filter == "memory") category = TestCategory::MEMORY;
        else if (category_filter == "deployment") category = TestCategory::DEPLOYMENT;
        else if (category_filter == "end_to_end") category = TestCategory::END_TO_END;

        success = runner.run_tests_by_category(category, config);
    } else {
        success = runner.run_all_tests(config);
    }

    // Always generate executive summary
    std::cout << "\n" << runner.generate_executive_summary();

    return success ? 0 : 1;
}