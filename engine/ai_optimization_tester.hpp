/**
 * @file ai_optimization_tester.hpp
 * @brief AI Optimization Testing and Validation System
 *
 * Comprehensive testing and validation system for AI optimization features:
 * - Benchmark model testing with various test cases
 * - Performance comparison between AI and legacy optimization
 * - Quality assessment and validation
 * - Automated regression testing
 * - Statistical analysis and reporting
 */

#pragma once

#include <memory>
#include <vector>
#include <string>
#include <map>
#include <chrono>
#include <functional>
#include <variant>

#include "ai_toolpath_optimizer.hpp"
#include "smart_corner_optimizer.hpp"
#include "real_time_adaptation_system.hpp"
#include "ai_integration_layer.hpp"
#include "ai_performance_monitor.hpp"
#include "ai_config_manager.hpp"
#include "../output/gcode_generator.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace ai {

/**
 * @brief Test case types
 */
enum class TestCaseType {
    SPEED_OPTIMIZATION,        // Test speed optimization effectiveness
    QUALITY_IMPROVEMENT,       // Test quality improvement metrics
    CORNER_HANDLING,           // Test corner optimization
    RESOURCE_EFFICIENCY,       // Test resource usage optimization
    REAL_TIME_ADAPTATION,      // Test real-time adaptation capabilities
    INTEGRATION_TESTING,       // Test integration with existing pipeline
    REGRESSION_TESTING,        // Test for performance regressions
    STRESS_TESTING,           // Test under heavy load conditions
    BENCHMARK_COMPARISON,      // Compare with industry standards
    FEATURE_SPECIFIC          // Test specific AI features
};

/**
 * @brief Test benchmark models
 */
struct BenchmarkModel {
    std::string name;
    std::string filepath;
    size_t triangle_count;
    double bounding_box_volume;
    std::string description;
    std::vector<std::string> expected_characteristics;

    BenchmarkModel(const std::string& n, const std::string& fp, size_t tc, double bbv,
                   const std::string& desc = "")
        : name(n), filepath(fp), triangle_count(tc), bounding_box_volume(bbv), description(desc) {}
};

/**
 * @brief Test case definition
 */
struct TestCase {
    std::string test_name;
    TestCaseType test_type;
    std::vector<BenchmarkModel> test_models;
    std::string description;
    std::map<std::string, std::variant<int, double, bool, std::string>> test_parameters;

    // Success criteria
    double minimum_quality_improvement = 0.1;  // Minimum quality improvement (0-1)
    double minimum_speed_improvement = 0.1;   // Minimum speed improvement (0-1)
    double maximum_quality_degradation = 0.05; // Maximum allowed quality degradation (0-1)
    double maximum_time_increase = 0.2;        // Maximum allowed time increase (0-1)
    double minimum_reliability_score = 0.8;     // Minimum system reliability score (0-1)

    TestCase(const std::string& name, TestCaseType type, const std::string& desc = "")
        : test_name(name), test_type(type), description(desc) {}
};

/**
 * @brief Test result data
 */
struct TestResult {
    std::string test_name;
    TestCaseType test_type;
    std::string model_name;
    bool passed = false;
    double score = 0.0;  // Overall test score (0-1)
    std::chrono::system_clock::time_point test_start;
    std::chrono::system_clock::time_point test_end;
    double duration_seconds = 0.0;

    // Performance metrics
    double processing_time_ms = 0.0;
    double memory_usage_mb = 0.0;
    double cpu_utilization = 0.0;
    size_t segments_processed = 0;
    size_t optimizations_applied = 0;

    // Quality metrics
    double quality_improvement = 0.0;      // Quality improvement score (0-1)
    double speed_improvement = 0.0;        // Speed improvement score (0-1)
    double reliability_score = 0.0;         // System reliability score (0-1)
    double adaptation_effectiveness = 0.0; // Real-time adaptation effectiveness (0-1)

    // Comparison metrics
    double ai_vs_legacy_improvement = 0.0; // AI optimization vs legacy (0-1)
    double benchmark_comparison = 0.0;     // Comparison with industry benchmarks (0-1)

    // Detailed metrics
    std::map<std::string, double> detailed_metrics;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
    std::vector<std::string> recommendations;

    TestResult() = default;
    TestResult(const std::string& name, TestCaseType type, const std::string& model)
        : test_name(name), test_type(type), model_name(model) {}
};

/**
 * @brief Test suite configuration
 */
struct TestSuiteConfig {
    // Test selection
    std::vector<TestCaseType> enabled_test_types;
    std::vector<std::string> enabled_test_names;
    bool run_all_tests = false;

    // Test parameters
    int test_iterations = 3;                 // Number of iterations per test
    double timeout_seconds = 300.0;         // Test timeout
    bool enable_parallel_testing = true;     // Run tests in parallel
    int max_parallel_threads = 4;            // Maximum parallel threads

    // Validation criteria
    double overall_success_threshold = 0.8;  // Overall success threshold (0-1)
    bool strict_validation = true;           // Use strict validation rules
    bool enable_regression_detection = true;  // Detect performance regressions

    // Output settings
    bool generate_detailed_reports = true;    // Generate detailed test reports
    bool export_results_to_file = true;       // Export results to files
    std::string output_directory = "./ai_test_results/";
    std::string report_format = "json";       // "json", "csv", "html"

    TestSuiteConfig();
};

/**
 * @brief Test suite summary
 */
struct TestSuiteSummary {
    size_t total_tests = 0;
    size_t passed_tests = 0;
    size_t failed_tests = 0;
    size_t skipped_tests = 0;
    double overall_success_rate = 0.0;
    double average_test_score = 0.0;
    double total_execution_time = 0.0;

    // Performance summary
    double average_processing_time = 0.0;
    double peak_memory_usage = 0.0;
    double average_cpu_utilization = 0.0;

    // Test type breakdown
    std::map<TestCaseType, std::pair<size_t, size_t>> test_type_results; // {passed, total}

    // Model performance summary
    std::map<std::string, double> model_performance_scores;

    std::chrono::system_clock::time_point suite_start;
    std::chrono::system_clock::time_point suite_end;
};

/**
 * @brief AI Optimization Tester
 *
 * Comprehensive testing and validation system for AI optimization features.
 * Runs automated tests, validates improvements, and generates detailed reports.
 */
class AIOptimizationTester {
public:
    /**
     * @brief Get singleton instance
     */
    static AIOptimizationTester& instance();

    /**
     * @brief Initialize the AI optimization tester
     * @param config Test suite configuration
     * @return True if initialization successful
     */
    bool initialize(const TestSuiteConfig& config = TestSuiteConfig());

    /**
     * @brief Run complete test suite
     * @return Test suite summary
     */
    TestSuiteSummary run_complete_test_suite();

    /**
     * @brief Run specific test types
     * @param test_types Vector of test types to run
     * @return Test results for specified types
     */
    std::vector<TestResult> run_test_types(const std::vector<TestCaseType>& test_types);

    /**
     * @brief Run specific test by name
     * @param test_name Name of the test to run
     * @return Test result
     */
    TestResult run_specific_test(const std::string& test_name);

    /**
     * @brief Run benchmark comparison tests
     * @param benchmark_models List of benchmark models to test
     * @return Benchmark comparison results
     */
    std::vector<TestResult> run_benchmark_comparison(const std::vector<BenchmarkModel>& benchmark_models);

    /**
     * @brief Run regression tests to detect performance degradation
     * @return Regression test results
     */
    std::vector<TestResult> run_regression_tests();

    /**
     * @brief Validate AI optimization improvements
     * @param ai_optimizer AI optimizer to validate
     * @param test_models Test models to use
     * @return Validation results
     */
    std::vector<TestResult> validate_ai_optimization(
        std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
        const std::vector<BenchmarkModel>& test_models);

    /**
     * @brief Get test suite summary
     * @return Test suite summary
     */
    TestSuiteSummary get_summary() const;

    /**
     * @brief Export test results
     * @param filepath Output file path
     * @param format Export format ("json", "csv", "html")
     * @return True if export successful
     */
    bool export_results(const std::string& filepath, const std::string& format = "json") const;

    /**
     * @brief Generate detailed test report
     * @return Detailed test report string
     */
    std::string generate_test_report() const;

    /**
     * @brief Check for performance regressions
     * @param baseline_results Previous test results for comparison
     * @return Regression detection results
     */
    std::vector<TestResult> detect_regressions(const std::vector<TestResult>& baseline_results);

    /**
     * @brief Set test progress callback
     * @param callback Progress callback function
     */
    void set_progress_callback(std::function<void(double, const std::string&)> callback);

    /**
     * @brief Add custom test case
     * @param test_case Custom test case to add
     */
    void add_custom_test_case(const TestCase& test_case);

    /**
     * @brief Get available test cases
     * @return List of available test cases
     */
    std::vector<TestCase> get_available_test_cases() const;

private:
    AIOptimizationTester();
    ~AIOptimizationTester();

    // Test execution methods
    std::vector<TestResult> execute_test_case(const TestCase& test_case);
    TestResult execute_single_test(const TestCase& test_case, const BenchmarkModel& model);

    // Specific test methods
    TestResult test_speed_optimization(const TestCase& test, const BenchmarkModel& model);
    TestResult test_quality_improvement(const TestCase& test, const BenchmarkModel& model);
    TestResult test_corner_handling(const TestCase& test, const BenchmarkModel& model);
    TestResult test_resource_efficiency(const TestCase& test, const BenchmarkModel& model);
    TestResult test_real_time_adaptation(const TestCase& test, const BenchmarkModel& model);
    TestResult test_integration_pipeline(const TestCase& test, const BenchmarkModel& model);
    TestResult test_regression_detection(const TestCase& test, const BenchmarkModel& model);
    TestResult test_stress_conditions(const TestCase& test, const BenchmarkModel& model);
    TestResult test_benchmark_comparison(const TestCase& test, const BenchmarkModel& model);
    TestResult test_feature_specific(const TestCase& test, const BenchmarkModel& model);

    // Test validation methods
    bool validate_test_result(const TestResult& result, const TestCase& test_case) const;
    bool validate_performance_metrics(const TestResult& result) const;
    bool validate_quality_metrics(const TestResult& result) const;
    bool validate_resource_usage(const TestResult& result) const;

    // Benchmark management
    void initialize_benchmark_models();
    void initialize_test_cases();
    BenchmarkModel load_benchmark_model(const std::string& model_name) const;

    // Data analysis methods
    double calculate_test_score(const TestResult& result) const;
    std::vector<std::string> generate_recommendations(const TestResult& result) const;
    double calculate_improvement_percentage(double baseline, double improved) const;

    // Report generation methods
    std::string generate_json_report() const;
    std::string generate_csv_report() const;
    std::string generate_html_report() const;

    // Utility methods
    void update_progress(double progress, const std::string& message);
    void log_test_start(const TestCase& test);
    void log_test_result(const TestResult& result);
    std::string test_type_to_string(TestCaseType type) const;
    std::string format_duration(double seconds) const;

    // Member variables
    TestSuiteConfig config_;
    TestSuiteSummary summary_;
    std::vector<TestCase> test_cases_;
    std::vector<BenchmarkModel> benchmark_models_;
    std::vector<TestResult> test_results_;

    // System references
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer_;
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer_;
    std::shared_ptr<RealTimeAdaptationSystem> adaptation_system_;
    std::shared_ptr<AIIntegrationLayer> integration_layer_;
    std::shared_ptr<AIConfigManager> config_manager_;

    // Test state
    bool is_initialized_;
    bool is_running_;
    size_t current_test_index_;
    size_t total_tests_;

    // Callbacks
    std::function<void(double, const std::string&)> progress_callback_;

    // Thread safety
    mutable std::mutex test_mutex_;
    mutable std::mutex results_mutex_;
};

/**
 * @brief Predefined test suite configurations
 */
namespace test_configs {

    /**
     * @brief Quick test suite (essential tests only)
     */
    extern TestSuiteConfig QUICK_TEST_SUITE;

    /**
     * @brief Comprehensive test suite (all tests)
     */
    extern TestSuiteConfig COMPREHENSIVE_TEST_SUITE;

    /**
     * @brief Performance-focused test suite
     */
    extern TestSuiteConfig PERFORMANCE_TEST_SUITE;

    /**
     * @brief Quality-focused test suite
     */
    extern TestSuiteConfig QUALITY_TEST_SUITE;

    /**
     * @brief Regression test suite
     */
    extern TestSuiteConfig REGRESSION_TEST_SUITE;
}

/**
 * @brief Benchmark model definitions
 */
namespace benchmark_models {

    // Standard test models
    extern BenchmarkModel BENCHY_3D;
    extern BenchmarkModel CALIBRATION_CUBE;
    extern BenchmarkModel COMPLEX_GEOMETRY;
    extern BenchmarkModel TECHNICAL_PART;
    extern BenchmarkModel ARTISTIC_MODEL;

    // Large models for stress testing
    extern BenchmarkModel LARGE_ASSEMBLY;
    extern BenchmarkModel DETAILED_SCULPTURE;
    extern BenchmarkModel ENGINEERING_MODEL;

    // Get all available benchmark models
    std::vector<BenchmarkModel> get_all_benchmark_models();
    std::vector<BenchmarkModel> get_standard_benchmark_models();
    std::vector<BenchmarkModel> get_stress_test_models();
}

/**
 * @brief Initialize AI optimization testing system
 */
void initialize_ai_optimization_tester();
void shutdown_ai_optimization_tester();

} // namespace ai
} // namespace turbo_snail