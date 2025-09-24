/**
 * @file advanced_testing_framework.cpp
 * @brief Implementation of advanced testing framework with code coverage and CI
 */

#include "advanced_testing_framework.hpp"
#include <algorithm>
#include <chrono>
#include <thread>
#include <random>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <filesystem>

namespace turbo_snail {
namespace testing {

// AdvancedTestingFramework implementation
AdvancedTestingFramework::AdvancedTestingFramework()
    : verbose_logging_(false) {
    output_directory_ = "test_output";
    initialize_test_suites();
}

AdvancedTestingFramework::~AdvancedTestingFramework() {
    cleanup_test_data();
}

void AdvancedTestingFramework::initialize_test_suites() {
    // Register core test suites
    register_test_suite("unit_tests", [this]() -> TestExecutionResult {
        TestExecutionResult result;
        result.success = true;
        result.execution_time = 0.0;

        try {
            auto start = std::chrono::high_resolution_clock::now();

            // Execute unit tests using Google Test
            int argc = 1;
            char* argv[] = {const_cast<char*>("test_executable")};
            ::testing::InitGoogleTest(&argc, argv);

            int test_result = RUN_ALL_TESTS();
            result.success = (test_result == 0);

            auto end = std::chrono::high_resolution_clock::now();
            result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

            if (!result.success) {
                result.errors.push_back("Unit tests failed");
            }

            result.metrics["unit_test_count"] = static_cast<double>(::testing::UnitTest::GetInstance()->total_test_count());
            result.metrics["unit_test_passed"] = static_cast<double>(::testing::UnitTest::GetInstance()->successful_test_count());
            result.metrics["unit_test_failed"] = static_cast<double>(::testing::UnitTest::GetInstance()->failed_test_count());

        } catch (const std::exception& e) {
            result.success = false;
            result.errors.push_back(std::string("Unit test execution failed: ") + e.what());
        }

        return result;
    });

    register_test_suite("performance_tests", [this]() -> TestExecutionResult {
        TestExecutionResult result;
        result.success = true;
        result.execution_time = 0.0;

        try {
            auto start = std::chrono::high_resolution_clock::now();

            // Run performance benchmarks
            auto benchmarks = run_benchmarks();

            auto end = std::chrono::high_resolution_clock::now();
            result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

            result.metrics["benchmark_count"] = static_cast<double>(benchmarks.size());
            double total_time = 0.0;
            for (const auto& benchmark : benchmarks) {
                total_time += benchmark.execution_time;
            }
            result.metrics["total_benchmark_time"] = total_time;
            result.metrics["average_benchmark_time"] = total_time / benchmarks.size();

            // Save benchmark results
            save_benchmark_results(benchmarks, output_directory_ + "/benchmark_results.json");

        } catch (const std::exception& e) {
            result.success = false;
            result.errors.push_back(std::string("Performance test execution failed: ") + e.what());
        }

        return result;
    });

    register_test_suite("integration_tests", [this]() -> TestExecutionResult {
        return run_integration_tests();
    });

    register_test_suite("compatibility_tests", [this]() -> TestExecutionResult {
        return run_compatibility_tests();
    });
}

AdvancedTestingFramework::TestExecutionResult AdvancedTestingFramework::run_test_suite(const std::string& suite_name) {
    auto it = test_suites_.find(suite_name);
    if (it == test_suites_.end()) {
        TestExecutionResult result;
        result.success = false;
        result.errors.push_back("Test suite not found: " + suite_name);
        return result;
    }

    if (progress_callback_) {
        progress_callback_(0, "Running test suite: " + suite_name);
    }

    auto result = it->second();

    if (progress_callback_) {
        progress_callback_(100, "Completed test suite: " + suite_name);
    }

    return result;
}

AdvancedTestingFramework::TestExecutionResult AdvancedTestingFramework::run_all_tests() {
    TestExecutionResult combined_result;
    combined_result.success = true;
    combined_result.execution_time = 0.0;

    int total_suites = test_suites_.size();
    int completed_suites = 0;

    for (const auto& [suite_name, suite_func] : test_suites_) {
        if (progress_callback_) {
            int progress = static_cast<int>((completed_suites * 100) / total_suites);
            progress_callback_(progress, "Running " + suite_name);
        }

        auto suite_result = suite_func();
        combined_result.execution_time += suite_result.execution_time;

        if (!suite_result.success) {
            combined_result.success = false;
            combined_result.errors.insert(combined_result.errors.end(),
                                        suite_result.errors.begin(), suite_result.errors.end());
        }

        combined_result.warnings.insert(combined_result.warnings.end(),
                                      suite_result.warnings.begin(), suite_result.warnings.end());

        // Merge metrics
        for (const auto& [key, value] : suite_result.metrics) {
            combined_result.metrics[key] = value;
        }

        completed_suites++;
    }

    if (progress_callback_) {
        progress_callback_(100, "All test suites completed");
    }

    return combined_result;
}

AdvancedTestingFramework::CoverageData AdvancedTestingFramework::analyze_code_coverage() {
    CoverageData coverage;
    coverage.line_coverage = 0.0;
    coverage.function_coverage = 0.0;
    coverage.branch_coverage = 0.0;

    try {
        // This would integrate with actual coverage tools like gcov, lcov, etc.
        // For now, we'll simulate coverage analysis

        std::string coverage_file = output_directory_ + "/coverage.info";
        if (file_exists(coverage_file)) {
            // Parse coverage file and calculate metrics
            coverage.file_coverage = calculate_file_coverage(coverage_file);

            // Calculate overall coverage
            double total_lines = 0.0;
            double covered_lines = 0.0;

            for (const auto& [file, file_coverage] : coverage.file_coverage) {
                total_lines += 100.0; // Assume 100 lines per file for simulation
                covered_lines += file_coverage * 100.0;
            }

            if (total_lines > 0) {
                coverage.line_coverage = covered_lines / total_lines;
            }

            // Simulate function and branch coverage
            coverage.function_coverage = coverage.line_coverage * 0.95;
            coverage.branch_coverage = coverage.line_coverage * 0.85;

            // Find uncovered areas
            if (coverage.line_coverage < 1.0) {
                coverage.uncovered_lines.push_back("Some lines in core algorithms");
            }

            if (coverage.function_coverage < 1.0) {
                coverage.partially_covered_functions.push_back("Some utility functions");
            }
        } else {
            coverage.warnings.push_back("Coverage file not found: " + coverage_file);
        }

    } catch (const std::exception& e) {
        coverage.warnings.push_back(std::string("Coverage analysis failed: ") + e.what());
    }

    return coverage;
}

bool AdvancedTestingFramework::meets_coverage_threshold(double threshold) {
    auto coverage = analyze_code_coverage();
    return coverage.line_coverage >= threshold;
}

std::string AdvancedTestingFramework::generate_coverage_report() {
    std::ostringstream report;

    auto coverage = analyze_code_coverage();

    report << "=== Code Coverage Report ===\n\n";
    report << "Line Coverage: " << (coverage.line_coverage * 100.0) << "%\n";
    report << "Function Coverage: " << (coverage.function_coverage * 100.0) << "%\n";
    report << "Branch Coverage: " << (coverage.branch_coverage * 100.0) << "%\n\n";

    if (!coverage.file_coverage.empty()) {
        report << "File-by-file coverage:\n";
        for (const auto& [file, file_coverage] : coverage.file_coverage) {
            report << "  " << file << ": " << (file_coverage * 100.0) << "%\n";
        }
        report << "\n";
    }

    if (!coverage.uncovered_lines.empty()) {
        report << "Uncovered areas:\n";
        for (const auto& line : coverage.uncovered_lines) {
            report << "  - " << line << "\n";
        }
        report << "\n";
    }

    if (!coverage.partially_covered_functions.empty()) {
        report << "Partially covered functions:\n";
        for (const auto& func : coverage.partially_covered_functions) {
            report << "  - " << func << "\n";
        }
        report << "\n";
    }

    return report.str();
}

AdvancedTestingFramework::RegressionAnalysis AdvancedTestingFramework::detect_performance_regressions(
    const PerformanceMetrics& current_metrics, const std::string& baseline_file) {
    RegressionAnalysis analysis;
    analysis.has_regressions = false;

    try {
        PerformanceMetrics baseline_metrics;
        if (!baseline_file.empty()) {
            baseline_metrics = load_performance_baseline(baseline_file);
        } else {
            baseline_metrics = load_performance_baseline();
        }

        // Compare execution time
        double time_change = calculate_performance_change(current_metrics.execution_time, baseline_metrics.execution_time);
        if (is_significant_regression(time_change, 0.1)) { // 10% threshold
            analysis.has_regressions = true;
            analysis.regressed_metrics.push_back("execution_time");
            analysis.performance_changes["execution_time"] = time_change;
        }

        // Compare memory usage
        double memory_change = calculate_performance_change(current_metrics.memory_usage_mb, baseline_metrics.memory_usage_mb);
        if (is_significant_regression(memory_change, 0.1)) { // 10% threshold
            analysis.has_regressions = true;
            analysis.regressed_metrics.push_back("memory_usage");
            analysis.performance_changes["memory_usage"] = memory_change;
        }

        // Check for improvements
        if (time_change < -0.05) { // 5% improvement threshold
            analysis.improved_metrics.push_back("execution_time");
        }

        if (memory_change < -0.05) { // 5% improvement threshold
            analysis.improved_metrics.push_back("memory_usage");
        }

        // Generate summary
        std::ostringstream summary;
        summary << "Performance regression analysis:\n";
        if (analysis.has_regressions) {
            summary << "  Regressions detected in " << analysis.regressed_metrics.size() << " metrics\n";
            for (const auto& metric : analysis.regressed_metrics) {
                summary << "  - " << metric << ": " << format_performance_change(analysis.performance_changes[metric]) << "\n";
            }
        } else {
            summary << "  No significant regressions detected\n";
        }

        if (!analysis.improved_metrics.empty()) {
            summary << "  Improvements in " << analysis.improved_metrics.size() << " metrics\n";
        }

        analysis.analysis_summary = summary.str();

    } catch (const std::exception& e) {
        analysis.analysis_summary = std::string("Regression analysis failed: ") + e.what();
    }

    return analysis;
}

void AdvancedTestingFramework::save_performance_baseline(const PerformanceMetrics& metrics, const std::string& filename) {
    std::string actual_filename = filename.empty() ? output_directory_ + "/performance_baseline.json" : filename;

    std::ostringstream json;
    json << "{\n";
    json << "  \"timestamp\": \"" << generate_timestamp() << "\",\n";
    json << "  \"execution_time\": " << metrics.execution_time << ",\n";
    json << "  \"memory_usage_mb\": " << metrics.memory_usage_mb << ",\n";
    json << "  \"cpu_usage_percent\": " << metrics.cpu_usage_percent << ",\n";
    json << "  \"disk_io_mb\": " << metrics.disk_io_mb << ",\n";
    json << "  \"subtask_metrics\": {\n";

    bool first = true;
    for (const auto& [key, value] : metrics.subtask_metrics) {
        if (!first) json << ",\n";
        json << "    \"" << key << "\": " << value;
        first = false;
    }
    json << "\n  }\n";
    json << "}";

    write_file(actual_filename, json.str());
}

AdvancedTestingFramework::PerformanceMetrics AdvancedTestingFramework::load_performance_baseline(const std::string& filename) {
    std::string actual_filename = filename.empty() ? output_directory_ + "/performance_baseline.json" : filename;

    PerformanceMetrics metrics;
    metrics.execution_time = 0.0;
    metrics.memory_usage_mb = 0.0;
    metrics.cpu_usage_percent = 0.0;
    metrics.disk_io_mb = 0.0;

    try {
        std::string content = read_file(actual_filename);
        // Parse JSON (simplified - in practice, use a JSON parser)
        if (content.find("\"execution_time\"") != std::string::npos) {
            // Extract execution time (simplified parsing)
            size_t start = content.find("\"execution_time\"") + 18;
            size_t end = content.find(",", start);
            std::string time_str = content.substr(start, end - start);
            metrics.execution_time = std::stod(time_str);
        }
        // Similar parsing for other metrics...

    } catch (const std::exception& e) {
        // Return default metrics if file doesn't exist or parsing fails
    }

    return metrics;
}

bool AdvancedTestingFramework::validate_quality_gates(const QualityThresholds& thresholds) {
    bool all_gates_passed = true;

    // Check code coverage
    auto coverage = analyze_code_coverage();
    if (!validate_coverage_threshold(coverage.line_coverage, thresholds.min_code_coverage)) {
        all_gates_passed = false;
    }

    // Check test failure rate
    auto test_result = run_all_tests();
    double failure_rate = 1.0 - (test_result.metrics["unit_test_passed"] / test_result.metrics["unit_test_count"]);
    if (!validate_test_failure_rate(failure_rate, thresholds.max_test_failure_rate)) {
        all_gates_passed = false;
    }

    // Check performance regressions
    auto current_metrics = PerformanceMetrics();
    current_metrics.execution_time = test_result.execution_time;
    auto regression_analysis = detect_performance_regressions(current_metrics);

    if (regression_analysis.has_regressions) {
        for (const auto& metric : regression_analysis.regressed_metrics) {
            double regression = regression_analysis.performance_changes[metric];
            if (!validate_performance_threshold(regression, thresholds.max_performance_regression)) {
                all_gates_passed = false;
                break;
            }
        }
    }

    return all_gates_passed;
}

AdvancedTestingFramework::CIResult AdvancedTestingFramework::run_ci_pipeline(const CIConfig& config) {
    CIResult result;
    result.success = true;

    try {
        std::string build_id = generate_unique_id();
        result.report_html = generate_html_report_header();
        result.report_xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<testsuites>\n";

        // Run specified test suites
        for (const auto& suite_name : config.test_suites) {
            if (progress_callback_) {
                progress_callback_(0, "CI Pipeline: Running " + suite_name);
            }

            auto suite_result = run_test_suite(suite_name);
            result.suite_results[suite_name] = suite_result;

            if (!suite_result.success) {
                result.success = false;
            }

            result.report_xml += generate_xml_test_suite(suite_result);
        }

        // Run coverage analysis if requested
        if (config.run_coverage_analysis) {
            auto coverage = analyze_code_coverage();
            result.coverage_data = coverage;

            // Check coverage threshold
            if (!meets_coverage_threshold(0.80)) { // 80% threshold
                result.success = false;
                result.report_html += "<div class=\"warning\">Code coverage below threshold</div>";
            }
        }

        // Run performance tests if requested
        if (config.run_performance_tests) {
            auto perf_result = run_performance_tests();
            result.suite_results["performance"] = perf_result;

            // Check for regressions
            PerformanceMetrics current_metrics;
            current_metrics.execution_time = perf_result.execution_time;
            auto regression_analysis = detect_performance_regressions(current_metrics);
            result.regression_analysis = regression_analysis;

            if (regression_analysis.has_regressions) {
                result.success = false;
            }
        }

        // Generate reports
        result.report_html += generate_html_report_footer();
        result.report_xml += "</testsuites>";

        // Save artifacts
        if (!config.output_directory.empty()) {
            std::filesystem::create_directories(config.output_directory);
            write_file(config.output_directory + "/report.html", result.report_html);
            write_file(config.output_directory + "/report.xml", result.report_xml);
            result.artifacts.push_back(config.output_directory + "/report.html");
            result.artifacts.push_back(config.output_directory + "/report.xml");
        }

        result.build_status = result.success ? "SUCCESS" : "FAILURE";

    } catch (const std::exception& e) {
        result.success = false;
        result.build_status = "ERROR";
        result.report_html = std::string("<div class=\"error\">CI Pipeline error: ") + e.what() + "</div>";
    }

    return result;
}

AdvancedTestingFramework::TestAnalysis AdvancedTestingFramework::analyze_test_results() {
    TestAnalysis analysis;

    // This would analyze test results from various sources
    // For now, we'll simulate the analysis

    analysis.total_tests = 150;
    analysis.passed_tests = 145;
    analysis.failed_tests = 3;
    analysis.skipped_tests = 2;
    analysis.pass_rate = static_cast<double>(analysis.passed_tests) / analysis.total_tests;
    analysis.average_execution_time = 45.5;

    // Simulate failing tests
    analysis.failing_tests = {"TestMaterialValidation", "TestGeometricAccuracy", "TestMemoryLeak"};

    // Simulate slow tests
    analysis.slow_tests = {"LargeModelSlicingTest", "ComplexGeometryTest", "PerformanceRegressionTest"};

    // Simulate flaky tests
    analysis.flaky_tests = {"NetworkDependentTest", "TimingSensitiveTest"};

    return analysis;
}

std::vector<AdvancedTestingFramework::BenchmarkResult> AdvancedTestingFramework::run_benchmarks() {
    std::vector<BenchmarkResult> benchmarks;

    // Simulate benchmark execution
    std::vector<std::string> benchmark_names = {
        "MeshLoading", "SlicingAlgorithm", "GCodeGeneration", "MemoryUsage", "DiskIO"
    };

    for (const auto& name : benchmark_names) {
        BenchmarkResult result;
        result.benchmark_name = name;

        // Simulate execution with random variation
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<double> time_dist(10.0, 100.0);
        std::uniform_real_distribution<double> memory_dist(1.0, 50.0);

        result.execution_time = time_dist(gen);
        result.memory_usage = memory_dist(gen);
        result.throughput = 1000.0 / result.execution_time;

        benchmarks.push_back(result);
    }

    return benchmarks;
}

// Implementation of utility methods
void AdvancedTestingFramework::register_test_suite(const std::string& name,
                                                  std::function<TestExecutionResult()> suite_func) {
    test_suites_[name] = suite_func;
}

std::string AdvancedTestingFramework::generate_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string AdvancedTestingFramework::generate_unique_id() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<uint64_t> dist;
    return std::to_string(dist(gen));
}

bool AdvancedTestingFramework::create_directory(const std::string& path) {
    try {
        return std::filesystem::create_directories(path);
    } catch (const std::filesystem::filesystem_error&) {
        return false;
    }
}

std::string AdvancedTestingFramework::execute_command(const std::string& command) {
    std::ostringstream result;
    FILE* pipe = _popen(command.c_str(), "r");
    if (pipe) {
        char buffer[128];
        while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            result << buffer;
        }
        _pclose(pipe);
    }
    return result.str();
}

bool AdvancedTestingFramework::file_exists(const std::string& filename) {
    return std::filesystem::exists(filename);
}

std::string AdvancedTestingFramework::read_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
    return std::string((std::istreambuf_iterator<char>(file)),
                      std::istreambuf_iterator<char>());
}

void AdvancedTestingFramework::write_file(const std::string& filename, const std::string& content) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot write file: " + filename);
    }
    file << content;
}

std::string AdvancedTestingFramework::generate_html_report_header() {
    return R"(
<!DOCTYPE html>
<html>
<head>
    <title>TurboSnail Test Report</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        .header { background-color: #f0f0f0; padding: 20px; border-radius: 5px; }
        .success { background-color: #d4edda; color: #155724; }
        .failure { background-color: #f8d7da; color: #721c24; }
        .warning { background-color: #fff3cd; color: #856404; }
        .metrics { display: flex; flex-wrap: wrap; gap: 20px; margin: 20px 0; }
        .metric { background-color: #f8f9fa; padding: 15px; border-radius: 5px; min-width: 200px; }
        .metric h3 { margin: 0 0 10px 0; }
        .metric .value { font-size: 24px; font-weight: bold; }
    </style>
</head>
<body>
    <div class="header">
        <h1>TurboSnail Test Report</h1>
        <p>Generated on: )" + generate_timestamp() + R"(</p>
    </div>
)";
}

std::string AdvancedTestingFramework::generate_html_report_footer() {
    return R"(
</body>
</html>
)";
}

std::string AdvancedTestingFramework::generate_xml_test_suite(const TestExecutionResult& result) {
    std::ostringstream xml;
    xml << "  <testsuite>\n";
    xml << "    <testcase name=\"suite\" time=\"" << result.execution_time << "\"";
    if (result.success) {
        xml << "/>\n";
    } else {
        xml << ">\n";
        xml << "      <failure message=\"Test suite failed\">\n";
        for (const auto& error : result.errors) {
            xml << "        " << error << "\n";
        }
        xml << "      </failure>\n";
        xml << "    </testcase>\n";
    }
    xml << "  </testsuite>\n";
    return xml.str();
}

std::map<std::string, double> AdvancedTestingFramework::calculate_file_coverage(const std::string& coverage_file) {
    std::map<std::string, double> file_coverage;

    // This would parse the actual coverage file format (lcov, gcov, etc.)
    // For simulation, we'll return some example values
    file_coverage["src/engine/slice_engine.cpp"] = 0.85;
    file_coverage["src/io/mesh_loader.cpp"] = 0.92;
    file_coverage["src/config/print_config.cpp"] = 0.78;
    file_coverage["tests/unit_tests/engine/test_slicing_algorithms.cpp"] = 0.95;

    return file_coverage;
}

double AdvancedTestingFramework::calculate_performance_change(double current, double baseline) {
    if (baseline == 0.0) return 0.0;
    return (current - baseline) / baseline;
}

std::string AdvancedTestingFramework::format_performance_change(double change) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    if (change > 0) {
        oss << "+" << (change * 100.0) << "%";
    } else {
        oss << (change * 100.0) << "%";
    }
    return oss.str();
}

bool AdvancedTestingFramework::is_significant_regression(double change, double threshold) {
    return change > threshold;
}

bool AdvancedTestingFramework::validate_coverage_threshold(double coverage, double threshold) {
    return coverage >= threshold;
}

bool AdvancedTestingFramework::validate_performance_threshold(double regression, double threshold) {
    return regression <= threshold;
}

bool AdvancedTestingFramework::validate_test_failure_rate(double failure_rate, double threshold) {
    return failure_rate <= threshold;
}

// Global instances
AdvancedTestingFramework& get_advanced_testing_framework() {
    static AdvancedTestingFramework instance;
    return instance;
}

CIServerIntegration& get_ci_server_integration() {
    static CIServerIntegration instance;
    return instance;
}

TestDataGenerator& get_test_data_generator() {
    static TestDataGenerator instance;
    return instance;
}

TestResultAnalyzer& get_test_result_analyzer() {
    static TestResultAnalyzer instance;
    return instance;
}

// CIServerIntegration implementation
CIServerIntegration::CIServerIntegration() {
}

CIServerIntegration::~CIServerIntegration() {
}

void CIServerIntegration::configure_platform(const CIPlatform& platform) {
    platform_config_ = platform;
    api_base_url_ = platform.api_url;
    auth_token_ = platform.auth_token;
}

void CIServerIntegration::trigger_build(const std::string& branch, const std::string& commit_hash) {
    // This would make an actual API call to trigger a build
    // For simulation, we'll just log the action
    std::ostringstream message;
    message << "Triggering build for branch: " << branch << ", commit: " << commit_hash;
    send_notification(message.str(), "info");
}

void CIServerIntegration::send_notification(const std::string& message, const std::string& level) {
    // This would integrate with notification systems like Slack, email, etc.
    // For simulation, we'll just write to a log file
    std::ofstream log_file("ci_notifications.log", std::ios::app);
    if (log_file.is_open()) {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        log_file << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        log_file << " [" << level << "] " << message << std::endl;
    }
}

// TestDataGenerator implementation
TestDataGenerator::TestDataGenerator() {
    initialize_generators();
}

TestDataGenerator::~TestDataGenerator() {
}

void TestDataGenerator::initialize_generators() {
    // Register mesh generators
    register_mesh_generator("cube", [](const std::map<std::string, double>& params) -> MeshData {
        double size = params.count("size") ? params.at("size") : 10.0;
        // Generate cube mesh (simplified)
        MeshData mesh;
        // ... cube generation code
        return mesh;
    });

    register_mesh_generator("sphere", [](const std::map<std::string, double>& params) -> MeshData {
        double radius = params.count("radius") ? params.at("radius") : 10.0;
        // Generate sphere mesh (simplified)
        MeshData mesh;
        // ... sphere generation code
        return mesh;
    });

    // Register config generators
    register_config_generator("standard", []() -> config::PrintConfig {
        config::PrintConfig config;
        config.set("layer_height", 0.2);
        config.set("nozzle_diameter", 0.4);
        config.set("print_speed", 50.0);
        return config;
    });

    register_config_generator("fine", []() -> config::PrintConfig {
        config::PrintConfig config;
        config.set("layer_height", 0.1);
        config.set("nozzle_diameter", 0.25);
        config.set("print_speed", 30.0);
        return config;
    });
}

void TestDataGenerator::register_mesh_generator(const std::string& type,
                                               std::function<MeshData(const std::map<std::string, double>&)> generator) {
    mesh_generators_[type] = generator;
}

void TestDataGenerator::register_config_generator(const std::string& type,
                                                 std::function<config::PrintConfig()> generator) {
    config_generators_[type] = generator;
}

// TestResultAnalyzer implementation
TestResultAnalyzer::TestResultAnalyzer() {
}

TestResultAnalyzer::~TestResultAnalyzer() {
}

std::vector<TestResultAnalyzer::TestTrend> TestResultAnalyzer::analyze_trends(
    const std::vector<AdvancedTestingFramework::TestExecutionResult>& results) {
    std::vector<TestTrend> trends;

    // Analyze execution time trend
    std::vector<double> execution_times;
    for (const auto& result : results) {
        execution_times.push_back(result.execution_time);
    }

    if (!execution_times.empty()) {
        TestTrend time_trend = analyze_single_trend("execution_time", execution_times);
        trends.push_back(time_trend);
    }

    // Analyze test pass rate trend
    std::vector<double> pass_rates;
    for (const auto& result : results) {
        double total = result.metrics["unit_test_count"];
        double passed = result.metrics["unit_test_passed"];
        pass_rates.push_back(total > 0 ? passed / total : 0.0);
    }

    if (!pass_rates.empty()) {
        TestTrend pass_rate_trend = analyze_single_trend("pass_rate", pass_rates);
        trends.push_back(pass_rate_trend);
    }

    return trends;
}

TestResultAnalyzer::TestTrend TestResultAnalyzer::analyze_single_trend(
    const std::string& metric_name, const std::vector<double>& values) {
    TestTrend trend;
    trend.metric_name = metric_name;
    trend.historical_values = values;

    if (!values.empty()) {
        trend.current_value = values.back();
        trend.trend_slope = calculate_trend_slope(values);
        trend.trend_direction = classify_trend_direction(trend.trend_slope);

        // Generate recommendation based on trend
        if (trend.trend_direction == "declining") {
            trend.recommendation = "Investigate causes of declining " + metric_name;
        } else if (trend.trend_direction == "improving") {
            trend.recommendation = "Continue current practices for " + metric_name;
        } else {
            trend.recommendation = metric_name + " is stable";
        }
    }

    return trend;
}

double TestResultAnalyzer::calculate_trend_slope(const std::vector<double>& values) {
    if (values.size() < 2) return 0.0;

    // Simple linear regression slope calculation
    double sum_x = 0.0, sum_y = 0.0, sum_xy = 0.0, sum_x2 = 0.0;
    int n = values.size();

    for (int i = 0; i < n; ++i) {
        sum_x += i;
        sum_y += values[i];
        sum_xy += i * values[i];
        sum_x2 += i * i;
    }

    double denominator = n * sum_x2 - sum_x * sum_x;
    if (denominator == 0.0) return 0.0;

    return (n * sum_xy - sum_x * sum_y) / denominator;
}

std::string TestResultAnalyzer::classify_trend_direction(double slope) {
    double threshold = 0.01; // Minimum significant slope

    if (slope > threshold) {
        return "improving";
    } else if (slope < -threshold) {
        return "declining";
    } else {
        return "stable";
    }
}

} // namespace testing
} // namespace turbo_snail