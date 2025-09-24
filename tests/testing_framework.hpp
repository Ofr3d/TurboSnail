/**
 * @file testing_framework.hpp
 * @brief Comprehensive testing framework for TurboSnail optimization systems
 *
 * This module provides unit tests, integration tests, performance benchmarks,
 * and validation procedures for all optimization components.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <future>
#include <iomanip>
#include <sstream>

// Include all optimization systems
#include "../gpu/gpu_acceleration.hpp"
#include "../threading/parallel_processing.hpp"
#include "../optimization/integrated_optimization_manager.hpp"
#include "../deployment/deployment_manager.hpp"
#include "../ui/performance_monitoring.hpp"
#include "mesh_repair.hpp"

namespace turbo_snail {
namespace testing {

/**
 * @brief Test result types
 */
enum class TestResult {
    PASSED,          // Test completed successfully
    FAILED,          // Test failed with errors
    SKIPPED,         // Test was skipped (missing dependencies)
    TIMEOUT,         // Test timed out
    ERROR           // Test encountered an unexpected error
};

/**
 * @brief Test categories
 */
enum class TestCategory {
    UNIT,            // Unit tests for individual components
    INTEGRATION,     // Integration tests for component interaction
    PERFORMANCE,     // Performance benchmarks and validation
    STRESS,          // Stress testing and load testing
    MEMORY,          // Memory leak detection and validation
    DEPLOYMENT,      // Deployment and packaging tests
    END_TO_END       // Complete workflow testing
};

/**
 * @brief Test severity levels
 */
enum class TestSeverity {
    LOW,             // Non-critical functionality
    MEDIUM,          // Important but not blocking
    HIGH,            // Critical functionality
    CRITICAL         // Blocking issues
};

/**
 * @brief Test execution metadata
 */
struct TestMetadata {
    std::string name;
    std::string description;
    TestCategory category;
    TestSeverity severity;
    std::chrono::milliseconds timeout;
    std::vector<std::string> dependencies;
    bool enabled;

    TestMetadata() : category(TestCategory::UNIT), severity(TestSeverity::MEDIUM),
                    timeout(std::chrono::milliseconds(5000)), enabled(true) {}
};

/**
 * @brief Test execution result
 */
struct TestExecutionResult {
    TestMetadata metadata;
    TestResult result;
    std::chrono::milliseconds execution_time;
    std::string message;
    std::vector<std::string> errors;
    size_t memory_used_mb;
    float cpu_usage_percent;
    bool performance_metrics_valid;

    TestExecutionResult() : result(TestResult::PASSED), execution_time(0),
                           memory_used_mb(0), cpu_usage_percent(0.0f),
                           performance_metrics_valid(false) {}
};

/**
 * @brief Performance benchmark results
 */
struct BenchmarkResult {
    std::string benchmark_name;
    std::chrono::milliseconds execution_time;
    size_t operations_per_second;
    size_t memory_used_mb;
    float cpu_usage_percent;
    float gpu_usage_percent;
    bool success;
    std::string additional_metrics;

    BenchmarkResult() : execution_time(0), operations_per_second(0),
                       memory_used_mb(0), cpu_usage_percent(0.0f),
                       gpu_usage_percent(0.0f), success(false) {}
};

/**
 * @brief Test suite configuration
 */
struct TestConfig {
    bool run_unit_tests;
    bool run_integration_tests;
    bool run_performance_tests;
    bool run_stress_tests;
    bool run_memory_tests;
    bool run_deployment_tests;
    bool run_end_to_end_tests;

    std::chrono::milliseconds global_timeout;
    size_t max_concurrent_tests;
    bool continue_on_failure;
    bool generate_report;
    std::string report_file;
    bool verbose_output;

    TestConfig() : run_unit_tests(true), run_integration_tests(true),
                   run_performance_tests(true), run_stress_tests(true),
                   run_memory_tests(true), run_deployment_tests(true),
                   run_end_to_end_tests(true), global_timeout(std::chrono::milliseconds(300000)),
                   max_concurrent_tests(4), continue_on_failure(false),
                   generate_report(true), report_file("test_report.html"),
                   verbose_output(false) {}
};

/**
 * @brief Comprehensive test suite for TurboSnail
 */
class TestSuite {
public:
    TestSuite();
    ~TestSuite();

    // Test execution
    bool run_all_tests(const TestConfig& config = TestConfig());
    bool run_tests_by_category(TestCategory category, const TestConfig& config = TestConfig());
    bool run_specific_test(const std::string& test_name, const TestConfig& config = TestConfig());

    // Test registration
    void register_test(const TestMetadata& metadata, std::function<TestExecutionResult()> test_func);
    void register_benchmark(const std::string& name, std::function<BenchmarkResult()> benchmark_func);

    // Results and reporting
    const std::vector<TestExecutionResult>& get_test_results() const { return test_results_; }
    const std::vector<BenchmarkResult>& get_benchmark_results() const { return benchmark_results_; }
    std::string generate_test_report() const;
    bool save_test_report(const std::string& filename) const;

    // Performance monitoring
    void start_performance_monitoring();
    void stop_performance_monitoring();
    std::unordered_map<std::string, float> get_performance_metrics() const;

    // Test utilities
    bool validate_gpu_support() const;
    bool validate_threading_support() const;
    bool validate_memory_system() const;
    bool validate_deployment_system() const;

private:
    // Test storage
    std::vector<std::pair<TestMetadata, std::function<TestExecutionResult()>>> tests_;
    std::vector<std::pair<std::string, std::function<BenchmarkResult()>>> benchmarks_;
    std::vector<TestExecutionResult> test_results_;
    std::vector<BenchmarkResult> benchmark_results_;

    // Performance monitoring
    ui::PerformanceMonitor* performance_monitor_;
    bool performance_monitoring_active_;

    // Test execution
    mutable std::mutex results_mutex_;
    size_t tests_passed_;
    size_t tests_failed_;
    size_t tests_skipped_;
    std::chrono::milliseconds total_execution_time_;

    // Test registration methods
    void register_unit_tests();
    void register_integration_tests();
    void register_performance_tests();
    void register_stress_tests();
    void register_memory_tests();
    void register_deployment_tests();
    void register_end_to_end_tests();

    // Test execution helpers
    TestExecutionResult execute_test(const TestMetadata& metadata, std::function<TestExecutionResult()> test_func);
    BenchmarkResult execute_benchmark(const std::string& name, std::function<BenchmarkResult()> benchmark_func);
    bool check_dependencies(const std::vector<std::string>& dependencies) const;
    void log_test_start(const TestMetadata& metadata) const;
    void log_test_result(const TestExecutionResult& result) const;

    // Performance monitoring
    void start_test_profiling(const std::string& test_name);
    void end_test_profiling(const std::string& test_name);
    std::unordered_map<std::string, float> collect_performance_metrics() const;

    // Report generation
    std::string generate_html_report() const;
    std::string generate_json_report() const;
    std::string generate_text_report() const;
};

/**
 * @brief Unit tests for GPU acceleration system
 */
class GPUTests {
public:
    static TestExecutionResult test_gpu_initialization();
    static TestExecutionResult test_buffer_management();
    static TestExecutionResult test_compute_operations();
    static TestExecutionResult test_memory_transfer();
    static TestExecutionResult test_shader_compilation();
    static TestExecutionResult test_gpu_fallback();
};

/**
 * @brief Unit tests for threading system
 */
class ThreadingTests {
public:
    static TestExecutionResult test_thread_pool_creation();
    static TestExecutionResult test_task_execution();
    static TestExecutionResult test_work_stealing();
    static TestExecutionResult test_load_balancing();
    static TestExecutionResult test_priority_scheduling();
    static TestExecutionResult test_memory_pooling();
    static TestExecutionResult test_performance_monitoring();
};

/**
 * @brief Unit tests for optimization manager
 */
class OptimizationTests {
public:
    static TestExecutionResult test_optimization_initialization();
    static TestExecutionResult test_resource_allocation();
    static TestExecutionResult test_adaptive_optimization();
    static TestExecutionResult test_pipeline_execution();
    static TestExecutionResult test_performance_metrics();
    static TestExecutionResult test_error_handling();
};

/**
 * @brief Integration tests for system interaction
 */
class IntegrationTests {
public:
    static TestExecutionResult test_gpu_threading_integration();
    static TestExecutionResult test_optimization_pipeline_integration();
    static TestExecutionResult test_memory_management_integration();
    static TestExecutionResult test_performance_monitoring_integration();
    static TestExecutionResult test_deployment_integration();
};

// Include comprehensive performance benchmarks
#include "comprehensive_performance_benchmarks.hpp"

/**
 * @brief Performance benchmarks
 */
class PerformanceBenchmarks {
public:
    static BenchmarkResult benchmark_mesh_processing();
    static BenchmarkResult benchmark_slicing_performance();
    static BenchmarkResult benchmark_memory_usage();
    static BenchmarkResult benchmark_concurrent_operations();
    static BenchmarkResult benchmark_gpu_acceleration();
    static BenchmarkResult benchmark_load_balancing();

    // Comprehensive validation benchmarks
    static BenchmarkResult benchmark_theoretical_performance_validation();
    static BenchmarkResult benchmark_industry_standard_comparison();
    static BenchmarkResult benchmark_algorithmic_efficiency();
    static BenchmarkResult benchmark_real_world_performance();
};

/**
 * @brief Stress tests
 */
class StressTests {
public:
    static TestExecutionResult test_high_memory_usage();
    static TestExecutionResult test_concurrent_load();
    static TestExecutionResult test_long_running_operations();
    static TestExecutionResult test_resource_exhaustion();
    static TestExecutionResult test_error_recovery();
};

/**
 * @brief Memory leak detection tests
 */
class MemoryTests {
public:
    static TestExecutionResult test_memory_allocation();
    static TestExecutionResult test_memory_deallocation();
    static TestExecutionResult test_memory_pooling();
    static TestExecutionResult test_memory_leaks();
    static TestExecutionResult test_memory_fragmentation();
};

/**
 * @brief Deployment and packaging tests
 */
class DeploymentTests {
public:
    static TestExecutionResult test_build_system();
    static TestExecutionResult test_package_creation();
    static TestExecutionResult test_deployment_procedures();
    static TestExecutionResult test_update_system();
    static TestExecutionResult test_code_signing();
};

/**
 * @brief End-to-end workflow tests
 */
class EndToEndTests {
public:
    static TestExecutionResult test_complete_slicing_workflow();
    static TestExecutionResult test_large_file_processing();
    static TestExecutionResult test_multi_format_support();
    static TestExecutionResult test_error_handling_workflow();
    static TestExecutionResult test_performance_monitoring_workflow();
};

/**
 * @brief Test utilities and helpers
 */
class TestUtils {
public:
    // Test data generation
    static std::vector<float> generate_test_mesh_data(size_t triangle_count);
    static std::vector<std::string> generate_test_files(size_t file_count);
    static std::string generate_test_gcode(size_t line_count);

    // Performance measurement
    static std::chrono::milliseconds measure_execution_time(std::function<void()> func);
    static size_t measure_memory_usage();
    static float measure_cpu_usage();
    static float measure_gpu_usage();

    // Validation helpers
    static bool validate_mesh_data(const std::vector<float>& mesh_data);
    static bool validate_gcode_output(const std::string& gcode);
    static bool validate_performance_metrics(const std::unordered_map<std::string, float>& metrics);

    // File operations
    static bool create_test_file(const std::string& filename, size_t size_mb);
    static bool cleanup_test_files(const std::vector<std::string>& files);
    static std::string get_test_directory();

    // Assertion helpers
    static void assert_equal(double expected, double actual, double tolerance = 1e-6, const std::string& message = "");
    static void assert_true(bool condition, const std::string& message = "");
    static void assert_false(bool condition, const std::string& message = "");
    static void assert_null(void* ptr, const std::string& message = "");
    static void assert_not_null(void* ptr, const std::string& message = "");

private:
    static std::string test_directory_;
    static std::vector<std::string> created_files_;
};

/**
 * @brief Global test suite instance
 */
extern TestSuite g_test_suite;

/**
 * @brief Convenience functions for test execution
 */
bool run_all_tests(const TestConfig& config = TestConfig());
bool run_performance_benchmarks(const TestConfig& config = TestConfig());
bool validate_system_readiness();
std::string generate_test_report();

} // namespace testing
} // namespace turbo_snail