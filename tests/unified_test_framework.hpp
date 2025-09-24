/**
 * @file unified_test_framework.hpp
 * @brief Unified Testing Framework for TurboSnail Production Quality Assurance
 *
 * This framework consolidates all existing testing infrastructure and provides:
 * - Comprehensive unit test coverage (95%+ target)
 * - Automated performance regression detection
 * - G-code validation and printability verification
 * - Memory leak detection and validation
 * - Integration testing for all core components
 * - CI/CD pipeline integration
 *
 * Architecture: Unified framework with parallel execution,
 * comprehensive reporting, and production-quality validation.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <future>
#include <thread>
#include <mutex>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <regex>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>

// Third-party testing libraries
#include <gtest/gtest.h>
#include <benchmark/benchmark.h>

// TurboSnail core includes
#include "../engine/slicing_pipeline.hpp"
#include "../engine/layer_generator.hpp"
#include "../engine/mesh_operations.hpp"
#include "../engine/gpu_slicer.hpp"
#include "../input/multi_format_loader.hpp"
#include "../output/gcode_generator.hpp"
#include "../config/config_types.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

namespace turbo_snail {
namespace qa {

/**
 * @brief Test result categories for comprehensive reporting
 */
enum class TestCategory {
    UNIT_TESTS,           // Individual component testing
    INTEGRATION_TESTS,    // Component interaction testing
    PERFORMANCE_TESTS,    // Performance benchmarking
    STRESS_TESTS,        // Load and stress testing
    MEMORY_TESTS,        // Memory leak detection
    VALIDATION_TESTS,    // G-code and output validation
    REGRESSION_TESTS,    // Regression detection
    END_TO_END_TESTS     // Complete workflow testing
};

/**
 * @brief Test severity levels for prioritization
 */
enum class TestSeverity {
    LOW,                 // Non-critical, nice-to-have features
    MEDIUM,              // Important functionality
    HIGH,                // Critical functionality
    CRITICAL             // Blocking issues for production
};

/**
 * @brief Quality assurance metrics
 */
struct QAMetrics {
    size_t total_tests = 0;
    size_t passed_tests = 0;
    size_t failed_tests = 0;
    size_t skipped_tests = 0;
    double test_coverage_percent = 0.0;
    double performance_regression_threshold = 5.0; // 5% regression threshold
    double memory_leak_threshold_mb = 1.0; // 1MB leak threshold
    std::chrono::milliseconds total_execution_time{0};
    bool quality_gate_passed = false;
};

/**
 * @brief Test execution configuration
 */
struct TestConfig {
    bool enable_performance_regression = true;
    bool enable_memory_validation = true;
    bool enable_gcode_validation = true;
    bool enable_parallel_execution = true;
    size_t max_parallel_threads = std::thread::hardware_concurrency();
    std::chrono::seconds test_timeout{300}; // 5 minutes per test
    std::string baseline_performance_file = "baseline_performance.json";
    std::string output_directory = "test_results";
    bool generate_coverage_report = true;
    bool generate_html_report = true;
};

/**
 * @brief Comprehensive test result with detailed metrics
 */
struct TestResult {
    std::string test_name;
    std::string test_suite;
    TestCategory category;
    TestSeverity severity;
    bool passed;
    std::chrono::milliseconds execution_time{0};
    std::string error_message;
    std::vector<std::string> warnings;
    double memory_used_mb = 0.0;
    double cpu_usage_percent = 0.0;
    bool has_performance_regression = false;
    double performance_change_percent = 0.0;
    bool has_memory_leak = false;
    double memory_leak_mb = 0.0;
    std::chrono::system_clock::time_point timestamp;

    TestResult() : passed(true), memory_used_mb(0.0), cpu_usage_percent(0.0),
                   has_performance_regression(false), performance_change_percent(0.0),
                   has_memory_leak(false), memory_leak_mb(0.0),
                   timestamp(std::chrono::system_clock::now()) {}
};

/**
 * @brief Performance baseline data for regression detection
 */
struct PerformanceBaseline {
    std::string test_name;
    double mean_execution_time_ms;
    double std_deviation_ms;
    size_t sample_count;
    std::chrono::system_clock::time_point baseline_date;

    PerformanceBaseline() : mean_execution_time_ms(0.0), std_deviation_ms(0.0),
                           sample_count(0) {}
};

/**
 * @brief G-code validation result
 */
struct GCodeValidationResult {
    bool is_valid;
    bool is_printable;
    std::vector<std::string> syntax_errors;
    std::vector<std::string> warnings;
    double estimated_print_time_minutes;
    double estimated_filament_usage_mm;
    std::vector<std::string> layer_height_violations;
    std::vector<std::string> speed_violations;
    std::vector<std::string> temperature_violations;

    GCodeValidationResult() : is_valid(true), is_printable(true),
                             estimated_print_time_minutes(0.0),
                             estimated_filament_usage_mm(0.0) {}
};

/**
 * @brief Memory validation result
 */
struct MemoryValidationResult {
    bool has_leaks;
    double total_leaked_mb;
    std::vector<std::string> leak_locations;
    size_t peak_memory_usage_mb;
    size_t final_memory_usage_mb;
    std::vector<std::string> allocation_anomalies;

    MemoryValidationResult() : has_leaks(false), total_leaked_mb(0.0),
                               peak_memory_usage_mb(0), final_memory_usage_mb(0) {}
};

/**
 * @brief Unified Testing Framework for TurboSnail
 *
 * This class provides a comprehensive testing framework that consolidates
 * all existing test infrastructure and adds production-quality validation.
 */
class UnifiedTestFramework {
public:
    /**
     * @brief Constructor
     * @param config Test configuration
     */
    explicit UnifiedTestFramework(const TestConfig& config = TestConfig());

    /**
     * @brief Destructor
     */
    ~UnifiedTestFramework();

    /**
     * @brief Initialize the testing framework
     * @return true if initialization successful
     */
    bool initialize();

    /**
     * @brief Run all tests
     * @return Overall test results
     */
    QAMetrics run_all_tests();

    /**
     * @brief Run specific test category
     * @param category Test category to run
     * @return Test results for the category
     */
    std::vector<TestResult> run_test_category(TestCategory category);

    /**
     * @brief Run performance regression tests
     * @return Performance regression results
     */
    std::vector<TestResult> run_performance_regression_tests();

    /**
     * @brief Run memory validation tests
     * @return Memory validation results
     */
    std::vector<TestResult> run_memory_validation_tests();

    /**
     * @brief Run G-code validation tests
     * @return G-code validation results
     */
    std::vector<TestResult> run_gcode_validation_tests();

    /**
     * @brief Validate G-code output
     * @param gcode_content G-code content to validate
     * @return Validation result
     */
    GCodeValidationResult validate_gcode(const std::string& gcode_content);

    /**
     * @brief Detect memory leaks in a function
     * @param test_function Function to test for memory leaks
     * @return Memory validation result
     */
    template<typename Func>
    MemoryValidationResult detect_memory_leaks(Func test_function);

    /**
     * @brief Load performance baseline data
     * @param baseline_file Path to baseline file
     * @return true if loaded successfully
     */
    bool load_performance_baseline(const std::string& baseline_file);

    /**
     * @brief Save performance baseline data
     * @param baseline_file Path to baseline file
     * @return true if saved successfully
     */
    bool save_performance_baseline(const std::string& baseline_file);

    /**
     * @brief Generate comprehensive test report
     * @param metrics QA metrics
     * @return Report file path
     */
    std::string generate_test_report(const QAMetrics& metrics);

    /**
     * @brief Check if quality gates are passed
     * @param metrics QA metrics
     * @return true if all quality gates passed
     */
    bool check_quality_gates(const QAMetrics& metrics);

    /**
     * @brief Get test configuration
     * @return Test configuration
     */
    const TestConfig& get_config() const { return config_; }

    /**
     * @brief Set test configuration
     * @param config New test configuration
     */
    void set_config(const TestConfig& config) { config_ = config; }

private:
    TestConfig config_;
    std::unordered_map<std::string, PerformanceBaseline> performance_baselines_;
    std::vector<TestResult> test_results_;
    std::mutex results_mutex_;
    std::atomic<bool> initialized_{false};
    std::filesystem::path output_dir_;

    // Private helper methods
    void setup_test_environment();
    void cleanup_test_environment();
    void register_all_tests();
    std::vector<TestResult> run_unit_tests();
    std::vector<TestResult> run_integration_tests();
    std::vector<TestResult> run_performance_tests();
    std::vector<TestResult> run_stress_tests();
    std::vector<TestResult> run_validation_tests();
    std::vector<TestResult> run_regression_tests();
    std::vector<TestResult> run_end_to_end_tests();

    template<typename Func>
    TestResult execute_with_metrics(const std::string& name, TestCategory category,
                                   TestSeverity severity, Func test_func);

    bool detect_performance_regression(const std::string& test_name,
                                     double execution_time_ms);

    void save_test_result(const TestResult& result);
    void generate_html_report(const QAMetrics& metrics);
    void generate_xml_report(const QAMetrics& metrics);
    void generate_coverage_report();

    // Core algorithm test functions
    TestResult test_mesh_plane_intersection();
    TestResult test_layer_generation();
    TestResult test_perimeter_generation();
    TestResult test_infill_generation();
    TestResult test_support_generation();
    TestResult test_gcode_generation();
    TestResult test_memory_pool_operations();
    TestResult test_gpu_acceleration();
    TestResult test_file_loading();
    TestResult test_configuration_management();

    // Integration test functions
    TestResult test_end_to_end_slicing();
    TestResult test_multi_material_processing();
    TestResult test_batch_processing();
    TestResult test_error_handling();

    // Performance test functions
    TestResult test_large_mesh_performance();
    TestResult test_memory_efficiency();
    TestResult test_parallel_processing();
    TestResult test_cache_effectiveness();
};

/**
 * @brief Global test framework instance
 */
extern std::unique_ptr<UnifiedTestFramework> g_test_framework;

/**
 * @brief Initialize global test framework
 * @param config Test configuration
 * @return true if initialization successful
 */
bool initialize_test_framework(const TestConfig& config = TestConfig());

/**
 * @brief Get global test framework instance
 * @return Reference to global test framework
 */
UnifiedTestFramework& get_test_framework();

} // namespace qa
} // namespace turbo_snail

// Template implementations
namespace turbo_snail {
namespace qa {

template<typename Func>
MemoryValidationResult UnifiedTestFramework::detect_memory_leaks(Func test_function) {
    MemoryValidationResult result;

    // Get initial memory usage
    size_t initial_memory = 0; // TODO: Implement memory tracking

    try {
        test_function();

        // Get final memory usage
        size_t final_memory = 0; // TODO: Implement memory tracking

        result.final_memory_usage_mb = final_memory;
        result.peak_memory_usage_mb = std::max(initial_memory, final_memory);

        // Check for memory leaks
        if (final_memory > initial_memory) {
            result.has_leaks = true;
            result.total_leaked_mb = static_cast<double>(final_memory - initial_memory) / (1024 * 1024);
        }

    } catch (const std::exception& e) {
        result.has_leaks = true;
        result.leak_locations.push_back("Exception: " + std::string(e.what()));
    }

    return result;
}

template<typename Func>
TestResult UnifiedTestFramework::execute_with_metrics(const std::string& name,
                                                      TestCategory category,
                                                      TestSeverity severity,
                                                      Func test_func) {
    TestResult result;
    result.test_name = name;
    result.category = category;
    result.severity = severity;

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        test_func();
        result.passed = true;
    } catch (const std::exception& e) {
        result.passed = false;
        result.error_message = e.what();
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Check for performance regression
    if (config_.enable_performance_regression) {
        result.has_performance_regression = detect_performance_regression(
            name, result.execution_time.count());
    }

    return result;
}

} // namespace qa
} // namespace turbo_snail