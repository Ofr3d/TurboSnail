/**
 * @file testing_framework.cpp
 * @brief Implementation of the comprehensive testing framework
 */

#include "testing_framework.hpp"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <iomanip>
#include <ctime>
#include <sstream>

namespace turbo_snail {
namespace testing {

// TestSuite implementation
TestSuite::TestSuite() : performance_monitor_(nullptr), performance_monitoring_active_(false),
                        tests_passed_(0), tests_failed_(0), tests_skipped_(0),
                        total_execution_time_(0) {

    // Initialize performance monitor
    performance_monitor_ = new ui::PerformanceMonitor();

    // Register all test categories
    register_unit_tests();
    register_integration_tests();
    register_performance_tests();
    register_stress_tests();
    register_memory_tests();
    register_deployment_tests();
    register_end_to_end_tests();
}

TestSuite::~TestSuite() {
    if (performance_monitor_) {
        delete performance_monitor_;
    }
}

void TestSuite::register_test(const TestMetadata& metadata, std::function<TestExecutionResult()> test_func) {
    tests_.emplace_back(metadata, test_func);
}

void TestSuite::register_benchmark(const std::string& name, std::function<BenchmarkResult()> benchmark_func) {
    benchmarks_.emplace_back(name, benchmark_func);
}

bool TestSuite::run_all_tests(const TestConfig& config) {
    std::cout << "=== TurboSnail Test Suite Execution ===" << std::endl;
    std::cout << "Running comprehensive test suite..." << std::endl;

    auto start_time = std::chrono::steady_clock::now();

    if (config.run_unit_tests) {
        std::cout << "\n--- Running Unit Tests ---" << std::endl;
        run_tests_by_category(TestCategory::UNIT, config);
    }

    if (config.run_integration_tests) {
        std::cout << "\n--- Running Integration Tests ---" << std::endl;
        run_tests_by_category(TestCategory::INTEGRATION, config);
    }

    if (config.run_performance_tests) {
        std::cout << "\n--- Running Performance Tests ---" << std::endl;
        run_tests_by_category(TestCategory::PERFORMANCE, config);
    }

    if (config.run_stress_tests) {
        std::cout << "\n--- Running Stress Tests ---" << std::endl;
        run_tests_by_category(TestCategory::STRESS, config);
    }

    if (config.run_memory_tests) {
        std::cout << "\n--- Running Memory Tests ---" << std::endl;
        run_tests_by_category(TestCategory::MEMORY, config);
    }

    if (config.run_deployment_tests) {
        std::cout << "\n--- Running Deployment Tests ---" << std::endl;
        run_tests_by_category(TestCategory::DEPLOYMENT, config);
    }

    if (config.run_end_to_end_tests) {
        std::cout << "\n--- Running End-to-End Tests ---" << std::endl;
        run_tests_by_category(TestCategory::END_TO_END, config);
    }

    auto end_time = std::chrono::steady_clock::now();
    total_execution_time_ = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Generate report
    if (config.generate_report) {
        std::string report = generate_test_report();
        if (!config.report_file.empty()) {
            save_test_report(config.report_file);
            std::cout << "Test report saved to: " << config.report_file << std::endl;
        }
    }

    // Print summary
    std::cout << "\n=== Test Execution Summary ===" << std::endl;
    std::cout << "Total Tests: " << tests_.size() << std::endl;
    std::cout << "Passed: " << tests_passed_ << std::endl;
    std::cout << "Failed: " << tests_failed_ << std::endl;
    std::cout << "Skipped: " << tests_skipped_ << std::endl;
    std::cout << "Execution Time: " << total_execution_time_.count() << "ms" << std::endl;

    bool all_passed = (tests_failed_ == 0);
    std::cout << "Overall Result: " << (all_passed ? "PASSED" : "FAILED") << std::endl;

    return all_passed;
}

bool TestSuite::run_tests_by_category(TestCategory category, const TestConfig& config) {
    bool category_passed = true;

    for (auto& test_pair : tests_) {
        const auto& metadata = test_pair.first;
        auto& test_func = test_pair.second;

        if (metadata.category == category && metadata.enabled) {
            TestExecutionResult result = execute_test(metadata, test_func);

            {
                std::lock_guard<std::mutex> lock(results_mutex_);
                test_results_.push_back(result);

                if (result.result == TestResult::PASSED) {
                    tests_passed_++;
                } else if (result.result == TestResult::FAILED) {
                    tests_failed_++;
                    category_passed = false;
                } else if (result.result == TestResult::SKIPPED) {
                    tests_skipped_++;
                }
            }

            if (!config.continue_on_failure && result.result == TestResult::FAILED) {
                break;
            }
        }
    }

    return category_passed;
}

bool TestSuite::run_specific_test(const std::string& test_name, const TestConfig& config) {
    for (auto& test_pair : tests_) {
        const auto& metadata = test_pair.first;
        auto& test_func = test_pair.second;

        if (metadata.name == test_name && metadata.enabled) {
            TestExecutionResult result = execute_test(metadata, test_func);

            {
                std::lock_guard<std::mutex> lock(results_mutex_);
                test_results_.push_back(result);

                if (result.result == TestResult::PASSED) {
                    tests_passed_++;
                } else if (result.result == TestResult::FAILED) {
                    tests_failed_++;
                } else if (result.result == TestResult::SKIPPED) {
                    tests_skipped_++;
                }
            }

            return result.result == TestResult::PASSED;
        }
    }

    std::cout << "Test not found: " << test_name << std::endl;
    return false;
}

TestExecutionResult TestSuite::execute_test(const TestMetadata& metadata, std::function<TestExecutionResult()> test_func) {
    TestExecutionResult result;
    result.metadata = metadata;

    log_test_start(metadata);

    // Check dependencies
    if (!check_dependencies(metadata.dependencies)) {
        result.result = TestResult::SKIPPED;
        result.message = "Dependencies not met";
        return result;
    }

    auto start_time = std::chrono::steady_clock::now();

    try {
        start_test_profiling(metadata.name);
        result = test_func();
        end_test_profiling(metadata.name);

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        // Collect performance metrics
        auto metrics = collect_performance_metrics();
        result.memory_used_mb = static_cast<size_t>(metrics["memory_usage_mb"]);
        result.cpu_usage_percent = metrics["cpu_usage_percent"];
        result.performance_metrics_valid = true;

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception: ") + e.what();
        result.errors.push_back(result.message);

        auto end_time = std::chrono::steady_clock::now();
        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    }

    log_test_result(result);
    return result;
}

BenchmarkResult TestSuite::execute_benchmark(const std::string& name, std::function<BenchmarkResult()> benchmark_func) {
    BenchmarkResult result;
    result.benchmark_name = name;

    std::cout << "Running benchmark: " << name << std::endl;

    try {
        result = benchmark_func();
    } catch (const std::exception& e) {
        result.success = false;
        result.additional_metrics = std::string("Exception: ") + e.what();
    }

    {
        std::lock_guard<std::mutex> lock(results_mutex_);
        benchmark_results_.push_back(result);
    }

    return result;
}

bool TestSuite::check_dependencies(const std::vector<std::string>& dependencies) const {
    for (const auto& dependency : dependencies) {
        if (dependency == "gpu_support" && !validate_gpu_support()) {
            return false;
        } else if (dependency == "threading_support" && !validate_threading_support()) {
            return false;
        } else if (dependency == "memory_system" && !validate_memory_system()) {
            return false;
        } else if (dependency == "deployment_system" && !validate_deployment_system()) {
            return false;
        }
    }
    return true;
}

void TestSuite::start_performance_monitoring() {
    if (performance_monitor_) {
        performance_monitor_->start_real_time_monitoring();
        performance_monitoring_active_ = true;
    }
}

void TestSuite::stop_performance_monitoring() {
    if (performance_monitor_) {
        performance_monitor_->stop_real_time_monitoring();
        performance_monitoring_active_ = false;
    }
}

std::unordered_map<std::string, float> TestSuite::get_performance_metrics() const {
    return collect_performance_metrics();
}

std::string TestSuite::generate_test_report() const {
    return generate_html_report();
}

bool TestSuite::save_test_report(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    file << generate_html_report();
    file.close();
    return true;
}

// Validation methods
bool TestSuite::validate_gpu_support() const {
    try {
        gpu::GPUAccelerationManager gpu_manager;
        return gpu_manager.initialize();
    } catch (...) {
        return false;
    }
}

bool TestSuite::validate_threading_support() const {
    try {
        threading::ThreadPool pool;
        pool.start();
        pool.stop();
        return true;
    } catch (...) {
        return false;
    }
}

bool TestSuite::validate_memory_system() const {
    // Basic memory validation
    try {
        void* ptr = malloc(1024);
        if (ptr) {
            free(ptr);
            return true;
        }
        return false;
    } catch (...) {
        return false;
    }
}

bool TestSuite::validate_deployment_system() const {
    try {
        deployment::DeploymentManager manager;
        return true; // Basic validation
    } catch (...) {
        return false;
    }
}

// Test registration methods
void TestSuite::register_unit_tests() {
    // GPU tests
    register_test({ "GPU_Initialization", "Test GPU system initialization", TestCategory::UNIT, TestSeverity::CRITICAL },
                   GPUTests::test_gpu_initialization);

    register_test({ "GPU_Buffer_Management", "Test GPU buffer management", TestCategory::UNIT, TestSeverity::HIGH },
                   GPUTests::test_buffer_management);

    register_test({ "GPU_Compute_Operations", "Test GPU compute operations", TestCategory::UNIT, TestSeverity::HIGH },
                   GPUTests::test_compute_operations);

    // Threading tests
    register_test({ "Thread_Pool_Creation", "Test thread pool creation", TestCategory::UNIT, TestSeverity::CRITICAL },
                   ThreadingTests::test_thread_pool_creation);

    register_test({ "Task_Execution", "Test task execution", TestCategory::UNIT, TestSeverity::HIGH },
                   ThreadingTests::test_task_execution);

    register_test({ "Work_Stealing", "Test work stealing algorithm", TestCategory::UNIT, TestSeverity::MEDIUM },
                   ThreadingTests::test_work_stealing);

    // Optimization tests
    register_test({ "Optimization_Initialization", "Test optimization manager initialization", TestCategory::UNIT, TestSeverity::CRITICAL },
                   OptimizationTests::test_optimization_initialization);

    register_test({ "Resource_Allocation", "Test resource allocation", TestCategory::UNIT, TestSeverity::HIGH },
                   OptimizationTests::test_resource_allocation);
}

void TestSuite::register_integration_tests() {
    register_test({ "GPU_Threading_Integration", "Test GPU and threading integration", TestCategory::INTEGRATION, TestSeverity::HIGH },
                   IntegrationTests::test_gpu_threading_integration);

    register_test({ "Optimization_Pipeline_Integration", "Test optimization pipeline integration", TestCategory::INTEGRATION, TestSeverity::HIGH },
                   IntegrationTests::test_optimization_pipeline_integration);

    register_test({ "Memory_Management_Integration", "Test memory management integration", TestCategory::INTEGRATION, TestSeverity::MEDIUM },
                   IntegrationTests::test_memory_management_integration);
}

void TestSuite::register_performance_tests() {
    register_test({ "Mesh_Processing_Performance", "Test mesh processing performance", TestCategory::PERFORMANCE, TestSeverity::MEDIUM },
                   []() -> TestExecutionResult {
                       auto result = PerformanceBenchmarks::benchmark_mesh_processing();
                       TestExecutionResult test_result;
                       test_result.result = result.success ? TestResult::PASSED : TestResult::FAILED;
                       test_result.message = result.additional_metrics;
                       return test_result;
                   });

    register_test({ "Slicing_Performance", "Test slicing performance", TestCategory::PERFORMANCE, TestSeverity::MEDIUM },
                   []() -> TestExecutionResult {
                       auto result = PerformanceBenchmarks::benchmark_slicing_performance();
                       TestExecutionResult test_result;
                       test_result.result = result.success ? TestResult::PASSED : TestResult::FAILED;
                       test_result.message = result.additional_metrics;
                       return test_result;
                   });
}

void TestSuite::register_stress_tests() {
    register_test({ "High_Memory_Usage", "Test high memory usage scenarios", TestCategory::STRESS, TestSeverity::MEDIUM },
                   StressTests::test_high_memory_usage);

    register_test({ "Concurrent_Load", "Test concurrent load handling", TestCategory::STRESS, TestSeverity::MEDIUM },
                   StressTests::test_concurrent_load);

    register_test({ "Long_Running_Operations", "Test long running operations", TestCategory::STRESS, TestSeverity::LOW },
                   StressTests::test_long_running_operations);
}

void TestSuite::register_memory_tests() {
    register_test({ "Memory_Allocation", "Test memory allocation", TestCategory::MEMORY, TestSeverity::HIGH },
                   MemoryTests::test_memory_allocation);

    register_test({ "Memory_Deallocation", "Test memory deallocation", TestCategory::MEMORY, TestSeverity::HIGH },
                   MemoryTests::test_memory_deallocation);

    register_test({ "Memory_Leaks", "Test memory leak detection", TestCategory::MEMORY, TestSeverity::CRITICAL },
                   MemoryTests::test_memory_leaks);
}

void TestSuite::register_deployment_tests() {
    register_test({ "Build_System", "Test build system", TestCategory::DEPLOYMENT, TestSeverity::HIGH },
                   DeploymentTests::test_build_system);

    register_test({ "Package_Creation", "Test package creation", TestCategory::DEPLOYMENT, TestSeverity::MEDIUM },
                   DeploymentTests::test_package_creation);
}

void TestSuite::register_end_to_end_tests() {
    register_test({ "Complete_Slicing_Workflow", "Test complete slicing workflow", TestCategory::END_TO_END, TestSeverity::CRITICAL },
                   EndToEndTests::test_complete_slicing_workflow);

    register_test({ "Large_File_Processing", "Test large file processing", TestCategory::END_TO_END, TestSeverity::HIGH },
                   EndToEndTests::test_large_file_processing);
}

// Helper methods
void TestSuite::log_test_start(const TestMetadata& metadata) const {
    std::cout << "Starting test: " << metadata.name << std::endl;
    if (!metadata.description.empty()) {
        std::cout << "  Description: " << metadata.description << std::endl;
    }
}

void TestSuite::log_test_result(const TestExecutionResult& result) const {
    const char* result_str = "UNKNOWN";
    switch (result.result) {
        case TestResult::PASSED: result_str = "PASSED"; break;
        case TestResult::FAILED: result_str = "FAILED"; break;
        case TestResult::SKIPPED: result_str = "SKIPPED"; break;
        case TestResult::TIMEOUT: result_str = "TIMEOUT"; break;
        case TestResult::ERROR: result_str = "ERROR"; break;
    }

    std::cout << "Test " << result.metadata.name << ": " << result_str;
    std::cout << " (" << result.execution_time.count() << "ms)" << std::endl;

    if (!result.message.empty()) {
        std::cout << "  Message: " << result.message << std::endl;
    }

    if (!result.errors.empty()) {
        std::cout << "  Errors:" << std::endl;
        for (const auto& error : result.errors) {
            std::cout << "    - " << error << std::endl;
        }
    }
}

void TestSuite::start_test_profiling(const std::string& test_name) {
    if (performance_monitor_) {
        performance_monitor_->start_timer(test_name);
    }
}

void TestSuite::end_test_profiling(const std::string& test_name) {
    if (performance_monitor_) {
        performance_monitor_->end_timer(test_name);
    }
}

std::unordered_map<std::string, float> TestSuite::collect_performance_metrics() const {
    std::unordered_map<std::string, float> metrics;

    if (performance_monitor_) {
        metrics["cpu_usage_percent"] = TestUtils::measure_cpu_usage();
        metrics["memory_usage_mb"] = static_cast<float>(TestUtils::measure_memory_usage());
        metrics["gpu_usage_percent"] = TestUtils::measure_gpu_usage();
    }

    return metrics;
}

std::string TestSuite::generate_html_report() const {
    std::ostringstream html;

    html << "<!DOCTYPE html>" << std::endl;
    html << "<html><head><title>TurboSnail Test Report</title>" << std::endl;
    html << "<style>" << std::endl;
    html << "body { font-family: Arial, sans-serif; margin: 20px; }" << std::endl;
    html << ".header { background-color: #f0f0f0; padding: 20px; border-radius: 5px; }" << std::endl;
    html << ".test-result { margin: 10px 0; padding: 10px; border-radius: 3px; }" << std::endl;
    html << ".passed { background-color: #d4edda; color: #155724; }" << std::endl;
    html << ".failed { background-color: #f8d7da; color: #721c24; }" << std::endl;
    html << ".skipped { background-color: #fff3cd; color: #856404; }" << std::endl;
    html << ".summary { font-weight: bold; margin: 20px 0; }" << std::endl;
    html << "</style></head><body>" << std::endl;

    // Header
    html << "<div class='header'>" << std::endl;
    html << "<h1>TurboSnail Test Report</h1>" << std::endl;
    html << "<p>Generated: " << std::put_time(std::localtime(&(const time_t&)(std::time(nullptr))), "%Y-%m-%d %H:%M:%S") << "</p>" << std::endl;
    html << "</div>" << std::endl;

    // Summary
    html << "<div class='summary'>" << std::endl;
    html << "<h2>Test Summary</h2>" << std::endl;
    html << "<p>Total Tests: " << tests_.size() << "</p>" << std::endl;
    html << "<p>Passed: " << tests_passed_ << "</p>" << std::endl;
    html << "<p>Failed: " << tests_failed_ << "</p>" << std::endl;
    html << "<p>Skipped: " << tests_skipped_ << "</p>" << std::endl;
    html << "<p>Total Execution Time: " << total_execution_time_.count() << "ms</p>" << std::endl;
    html << "</div>" << std::endl;

    // Test results
    html << "<h2>Test Results</h2>" << std::endl;

    for (const auto& result : test_results_) {
        const char* css_class = "unknown";
        switch (result.result) {
            case TestResult::PASSED: css_class = "passed"; break;
            case TestResult::FAILED: css_class = "failed"; break;
            case TestResult::SKIPPED: css_class = "skipped"; break;
            case TestResult::TIMEOUT: css_class = "failed"; break;
            case TestResult::ERROR: css_class = "failed"; break;
        }

        html << "<div class='test-result " << css_class << "'>" << std::endl;
        html << "<h3>" << result.metadata.name << "</h3>" << std::endl;
        html << "<p><strong>Result:</strong> " << static_cast<int>(result.result) << "</p>" << std::endl;
        html << "<p><strong>Execution Time:</strong> " << result.execution_time.count() << "ms</p>" << std::endl;
        html << "<p><strong>Memory Used:</strong> " << result.memory_used_mb << "MB</p>" << std::endl;
        html << "<p><strong>CPU Usage:</strong> " << result.cpu_usage_percent << "%</p>" << std::endl;

        if (!result.message.empty()) {
            html << "<p><strong>Message:</strong> " << result.message << "</p>" << std::endl;
        }

        if (!result.errors.empty()) {
            html << "<p><strong>Errors:</strong></p>" << std::endl;
            html << "<ul>" << std::endl;
            for (const auto& error : result.errors) {
                html << "<li>" << error << "</li>" << std::endl;
            }
            html << "</ul>" << std::endl;
        }

        html << "</div>" << std::endl;
    }

    // Benchmark results
    if (!benchmark_results_.empty()) {
        html << "<h2>Benchmark Results</h2>" << std::endl;

        for (const auto& result : benchmark_results_) {
            html << "<div class='test-result'>" << std::endl;
            html << "<h3>" << result.benchmark_name << "</h3>" << std::endl;
            html << "<p><strong>Success:</strong> " << (result.success ? "Yes" : "No") << "</p>" << std::endl;
            html << "<p><strong>Execution Time:</strong> " << result.execution_time.count() << "ms</p>" << std::endl;
            html << "<p><strong>Operations/sec:</strong> " << result.operations_per_second << "</p>" << std::endl;
            html << "<p><strong>Memory Used:</strong> " << result.memory_used_mb << "MB</p>" << std::endl;
            html << "<p><strong>CPU Usage:</strong> " << result.cpu_usage_percent << "%</p>" << std::endl;
            html << "<p><strong>GPU Usage:</strong> " << result.gpu_usage_percent << "%</p>" << std::endl;

            if (!result.additional_metrics.empty()) {
                html << "<p><strong>Additional Metrics:</strong> " << result.additional_metrics << "</p>" << std::endl;
            }

            html << "</div>" << std::endl;
        }
    }

    html << "</body></html>" << std::endl;

    return html.str();
}

// Global test suite instance
TestSuite g_test_suite;

// Convenience functions
bool run_all_tests(const TestConfig& config) {
    return g_test_suite.run_all_tests(config);
}

bool run_performance_benchmarks(const TestConfig& config) {
    return g_test_suite.run_tests_by_category(TestCategory::PERFORMANCE, config);
}

bool validate_system_readiness() {
    TestSuite suite;
    return suite.validate_gpu_support() &&
           suite.validate_threading_support() &&
           suite.validate_memory_system() &&
           suite.validate_deployment_system();
}

std::string generate_test_report() {
    return g_test_suite.generate_test_report();
}

} // namespace testing
} // namespace turbo_snail