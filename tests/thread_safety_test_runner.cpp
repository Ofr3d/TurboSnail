/**
 * @file thread_safety_test_runner.cpp
 * @brief Main Test Runner for Thread Safety and Error Handling
 *
 * This file provides a comprehensive test runner that executes all thread safety
 * and error handling tests to validate the system's robustness.
 */

#include "testing_framework.hpp"
#include "comprehensive_thread_safety_tests.hpp"
#include "../threading/global_threading_instances.hpp"
#include <iostream>
#include <iomanip>
#include <chrono>

namespace turbo_snail {
namespace testing {

class ThreadSafetyTestRunner {
public:
    struct TestResults {
        size_t total_tests = 0;
        size_t passed_tests = 0;
        size_t failed_tests = 0;
        size_t error_tests = 0;
        size_t warning_tests = 0;
        double total_execution_time_ms = 0.0;
        std::vector<TestExecutionResult> all_results;
    };

    TestResults run_all_thread_safety_tests() {
        TestResults results;
        ComprehensiveThreadSafetyTests test_suite;

        auto start_time = std::chrono::steady_clock::now();

        std::cout << "🧪 Starting Comprehensive Thread Safety Tests\n";
        std::cout << "==============================================\n\n";

        // Test 1: Thread-safe wrapper
        std::cout << "📋 Test 1: Thread-safe Wrapper\n";
        auto wrapper_result = test_suite.test_thread_safe_wrapper();
        results.all_results.push_back(wrapper_result);
        update_results(results, wrapper_result);
        print_test_result(wrapper_result, "Thread-safe Wrapper");

        // Test 2: Application state
        std::cout << "\n📋 Test 2: Thread-safe Application State\n";
        auto state_result = test_suite.test_thread_safe_application_state();
        results.all_results.push_back(state_result);
        update_results(results, state_result);
        print_test_result(state_result, "Application State");

        // Test 3: Exception handling
        std::cout << "\n📋 Test 3: Thread-safe Exception Handling\n";
        auto exception_result = test_suite.test_thread_safe_exception_handling();
        results.all_results.push_back(exception_result);
        update_results(results, exception_result);
        print_test_result(exception_result, "Exception Handling");

        // Test 4: Circuit breaker
        std::cout << "\n📋 Test 4: Circuit Breaker\n";
        auto circuit_result = test_suite.test_circuit_breaker();
        results.all_results.push_back(circuit_result);
        update_results(results, circuit_result);
        print_test_result(circuit_result, "Circuit Breaker");

        // Test 5: Retry mechanism
        std::cout << "\n📋 Test 5: Retry Mechanism\n";
        auto retry_result = test_suite.test_retry_mechanism();
        results.all_results.push_back(retry_result);
        update_results(results, retry_result);
        print_test_result(retry_result, "Retry Mechanism");

        // Test 6: Performance monitoring
        std::cout << "\n📋 Test 6: Performance Monitoring\n";
        auto perf_result = test_suite.test_performance_monitoring();
        results.all_results.push_back(perf_result);
        update_results(results, perf_result);
        print_test_result(perf_result, "Performance Monitoring");

        // Test 7: Stress test
        std::cout << "\n📋 Test 7: Thread Safety Stress Test\n";
        auto stress_result = test_suite.test_thread_safety_stress();
        results.all_results.push_back(stress_result);
        update_results(results, stress_result);
        print_test_result(stress_result, "Stress Test");

        // Test 8: Deadlock prevention
        std::cout << "\n📋 Test 8: Deadlock Prevention\n";
        auto deadlock_result = test_suite.test_deadlock_prevention();
        results.all_results.push_back(deadlock_result);
        update_results(results, deadlock_result);
        print_test_result(deadlock_result, "Deadlock Prevention");

        // Test 9: Resource cleanup
        std::cout << "\n📋 Test 9: Resource Cleanup\n";
        auto cleanup_result = test_suite.test_resource_cleanup();
        results.all_results.push_back(cleanup_result);
        update_results(results, cleanup_result);
        print_test_result(cleanup_result, "Resource Cleanup");

        // Calculate total execution time
        auto end_time = std::chrono::steady_clock::now();
        results.total_execution_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

        // Print summary
        print_test_summary(results);

        return results;
    }

    void run_performance_benchmarks() {
        std::cout << "\n🏃‍♂️ Thread Safety Performance Benchmarks\n";
        std::cout << "========================================\n\n";

        // Benchmark 1: Thread-safe wrapper overhead
        benchmark_thread_safe_wrapper();

        // Benchmark 2: Exception handling overhead
        benchmark_exception_handling();

        // Benchmark 3: Circuit breaker overhead
        benchmark_circuit_breaker();

        // Benchmark 4: Concurrent access performance
        benchmark_concurrent_access();
    }

private:
    void update_results(TestResults& results, const TestExecutionResult& test_result) {
        results.total_tests++;
        switch (test_result.result) {
            case TestResult::PASSED:
                results.passed_tests++;
                break;
            case TestResult::FAILED:
                results.failed_tests++;
                break;
            case TestResult::ERROR:
                results.error_tests++;
                break;
            case TestResult::WARNING:
                results.warning_tests++;
                break;
        }
    }

    void print_test_result(const TestExecutionResult& result, const std::string& test_name) {
        const char* result_symbol = "✅";
        const char* result_color = "";

        switch (result.result) {
            case TestResult::PASSED:
                result_symbol = "✅";
                break;
            case TestResult::FAILED:
                result_symbol = "❌";
                break;
            case TestResult::ERROR:
                result_symbol = "⚠️";
                break;
            case TestResult::WARNING:
                result_symbol = "⚡";
                break;
        }

        std::cout << result_symbol << " " << test_name << ": " << result.message << "\n";

        if (!result.errors.empty()) {
            std::cout << "   Errors:\n";
            for (const auto& error : result.errors) {
                std::cout << "     - " << error << "\n";
            }
        }
    }

    void print_test_summary(const TestResults& results) {
        std::cout << "\n📊 Thread Safety Test Summary\n";
        std::cout << "==============================\n";
        std::cout << "Total Tests: " << results.total_tests << "\n";
        std::cout << "Passed: " << results.passed_tests << "\n";
        std::cout << "Failed: " << results.failed_tests << "\n";
        std::cout << "Errors: " << results.error_tests << "\n";
        std::cout << "Warnings: " << results.warning_tests << "\n";
        std::cout << "Execution Time: " << std::fixed << std::setprecision(2) << results.total_execution_time_ms << " ms\n";

        double success_rate = (results.passed_tests * 100.0) / results.total_tests;
        std::cout << "Success Rate: " << std::fixed << std::setprecision(1) << success_rate << "%\n";

        if (results.failed_tests == 0 && results.error_tests == 0) {
            std::cout << "\n🎉 All thread safety tests passed!\n";
        } else {
            std::cout << "\n⚠️  Some tests failed or had errors - review results above\n";
        }
    }

    void benchmark_thread_safe_wrapper() {
        std::cout << "📊 Benchmark: Thread-safe Wrapper Overhead\n";

        // Test regular access
        auto start = std::chrono::steady_clock::now();
        int regular_value = 0;
        for (int i = 0; i < 100000; ++i) {
            regular_value += i;
        }
        auto regular_time = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();

        // Test thread-safe access
        threading::ThreadSafeWrapper<int> safe_value(0);
        start = std::chrono::steady_clock::now();
        for (int i = 0; i < 100000; ++i) {
            safe_value.with_lock([i](int& value) { value += i; });
        }
        auto safe_time = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();

        double overhead = (safe_time / regular_time - 1.0) * 100.0;
        std::cout << "   Regular access: " << regular_time << " ms\n";
        std::cout << "   Thread-safe access: " << safe_time << " ms\n";
        std::cout << "   Overhead: " << overhead << "%\n";
    }

    void benchmark_exception_handling() {
        std::cout << "📊 Benchmark: Exception Handling Overhead\n";

        // Test without exception handling
        auto start = std::chrono::steady_clock::now();
        int result = 0;
        for (int i = 0; i < 10000; ++i) {
            result += i * i; // Simple operation
        }
        auto regular_time = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();

        // Test with exception handling
        start = std::chrono::steady_clock::now();
        for (int i = 0; i < 10000; ++i) {
            try {
                result += i * i;
            } catch (...) {
                // Should not happen
            }
        }
        auto exception_time = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();

        double overhead = (exception_time / regular_time - 1.0) * 100.0;
        std::cout << "   Regular operation: " << regular_time << " ms\n";
        std::cout << "   With exception handling: " << exception_time << " ms\n";
        std::cout << "   Overhead: " << overhead << "%\n";
    }

    void benchmark_circuit_breaker() {
        std::cout << "📊 Benchmark: Circuit Breaker Overhead\n";

        threading::ThreadSafeCircuitBreaker breaker;

        // Test direct calls
        auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 10000; ++i) {
            volatile int result = i * i; // Prevent optimization
        }
        auto direct_time = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();

        // Test circuit breaker calls
        start = std::chrono::steady_clock::now();
        for (int i = 0; i < 10000; ++i) {
            breaker.execute("benchmark", [i]() -> int { return i * i; });
        }
        auto breaker_time = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();

        double overhead = (breaker_time / direct_time - 1.0) * 100.0;
        std::cout << "   Direct calls: " << direct_time << " ms\n";
        std::cout << "   Circuit breaker calls: " << breaker_time << " ms\n";
        std::cout << "   Overhead: " << overhead << "%\n";
    }

    void benchmark_concurrent_access() {
        std::cout << "📊 Benchmark: Concurrent Access Performance\n";

        threading::ThreadSafeWrapper<long long> counter(0);

        // Test with different numbers of threads
        for (int num_threads : {1, 2, 4, 8, 16}) {
            auto start = std::chrono::steady_clock::now();

            std::vector<std::thread> threads;
            for (int i = 0; i < num_threads; ++i) {
                threads.emplace_back([&counter]() {
                    for (int j = 0; j < 10000; ++j) {
                        counter.with_lock([](long long& value) { value++; });
                    }
                });
            }

            for (auto& thread : threads) {
                thread.join();
            }

            auto elapsed = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - start).count();

            std::cout << "   " << num_threads << " threads: " << elapsed << " ms\n";
        }
    }
};

} // namespace testing
} // namespace turbo_snail

// Main function
int main() {
    using namespace turbo_snail;
    using namespace turbo_snail::testing;

    // Initialize the threading system
    if (!threading::initialize_threading_system()) {
        std::cerr << "❌ Failed to initialize threading system\n";
        return 1;
    }

    std::cout << "🚀 TurboSnail Thread Safety Test Suite\n";
    std::cout << "=====================================\n\n";

    // Create test runner
    ThreadSafetyTestRunner runner;

    try {
        // Run all tests
        auto results = runner.run_all_thread_safety_tests();

        // Run benchmarks if tests passed
        if (results.failed_tests == 0 && results.error_tests == 0) {
            runner.run_performance_benchmarks();
        }

        // Get final system statistics
        std::cout << "\n📋 Final System Statistics\n";
        std::cout << "==========================\n";
        std::cout << threading::get_threading_system_stats();

        // Get performance report
        std::cout << "\n📋 Performance Report\n";
        std::cout << "====================\n";
        std::cout << threading::g_thread_safe_performance_monitor.generate_performance_report();

        // Determine exit code
        int exit_code = (results.failed_tests == 0 && results.error_tests == 0) ? 0 : 1;

        // Shutdown the system
        threading::shutdown_threading_system();

        return exit_code;

    } catch (const std::exception& e) {
        std::cerr << "❌ Fatal error in test runner: " << e.what() << "\n";
        threading::shutdown_threading_system();
        return 1;
    }
}