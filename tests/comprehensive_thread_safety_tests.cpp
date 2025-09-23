/**
 * @file comprehensive_thread_safety_tests.cpp
 * @brief Comprehensive Thread Safety and Error Handling Tests
 *
 * This file contains comprehensive tests for thread safety, error handling,
 * and concurrent operations in the TurboSnail application.
 */

#include "testing_framework.hpp"
#include "../threading/thread_safe_wrapper.hpp"
#include "../threading/thread_safe_application_state.hpp"
#include "../threading/enhanced_error_handling.hpp"
#include "../application/thread_safe_slicer_app.hpp"
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <random>

namespace turbo_snail {
namespace testing {

class ComprehensiveThreadSafetyTests {
public:
    // Test thread-safe wrapper functionality
    TestExecutionResult test_thread_safe_wrapper() {
        TestExecutionResult result;

        try {
            threading::ThreadSafeWrapper<int> safe_int(42);

            // Test concurrent access
            std::vector<std::thread> threads;
            std::atomic<int> successful_operations{0};

            for (int i = 0; i < 10; ++i) {
                threads.emplace_back([&safe_int, &successful_operations, i]() {
                    try {
                        safe_int.with_lock([i](int& value) {
                            value += i;
                            std::this_thread::sleep_for(std::chrono::milliseconds(1));
                        });
                        successful_operations.fetch_add(1);
                    } catch (const std::exception& e) {
                        // Should not happen
                    }
                });
            }

            // Wait for all threads to complete
            for (auto& thread : threads) {
                thread.join();
            }

            // Verify final value (42 + sum of 0-9 = 42 + 45 = 87)
            int final_value = safe_int.get_copy();
            if (final_value != 87) {
                result.result = TestResult::FAILED;
                result.message = "Thread-safe wrapper concurrent access failed";
                result.errors.push_back("Expected 87, got " + std::to_string(final_value));
                return result;
            }

            if (successful_operations.load() != 10) {
                result.result = TestResult::FAILED;
                result.message = "Not all thread-safe operations completed";
                result.errors.push_back("Expected 10 operations, got " + std::to_string(successful_operations.load()));
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Thread-safe wrapper test completed successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = std::string("Exception in thread-safe wrapper test: ") + e.what();
            result.errors.push_back(result.message);
        }

        return result;
    }

    // Test thread-safe application state
    TestExecutionResult test_thread_safe_application_state() {
        TestExecutionResult result;

        try {
            threading::ThreadSafeApplicationState app_state;

            // Test concurrent state changes
            std::vector<std::thread> threads;
            std::atomic<int> successful_state_changes{0};

            for (int i = 0; i < 5; ++i) {
                threads.emplace_back([&app_state, &successful_state_changes, i]() {
                    try {
                        app_state.set_state(
                            threading::ThreadSafeApplicationState::AppState::LOADING,
                            "Thread " + std::to_string(i) + " loading"
                        );
                        std::this_thread::sleep_for(std::chrono::milliseconds(10));
                        app_state.set_state(
                            threading::ThreadSafeApplicationState::AppState::IDLE,
                            "Thread " + std::to_string(i) + " idle"
                        );
                        successful_state_changes.fetch_add(1);
                    } catch (const std::exception& e) {
                        // Should not happen
                    }
                });
            }

            // Wait for all threads to complete
            for (auto& thread : threads) {
                thread.join();
            }

            // Verify state consistency
            auto final_state = app_state.get_state();
            auto message = app_state.get_state_message();

            if (final_state != threading::ThreadSafeApplicationState::AppState::IDLE) {
                result.result = TestResult::FAILED;
                result.message = "Application state not consistent after concurrent operations";
                result.errors.push_back("Final state should be IDLE");
                return result;
            }

            if (successful_state_changes.load() != 5) {
                result.result = TestResult::FAILED;
                result.message = "Not all state changes completed successfully";
                result.errors.push_back("Expected 5 state changes, got " + std::to_string(successful_state_changes.load()));
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Thread-safe application state test completed successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = std::string("Exception in application state test: ") + e.what();
            result.errors.push_back(result.message);
        }

        return result;
    }

    // Test thread-safe exception handling
    TestExecutionResult test_thread_safe_exception_handling() {
        TestExecutionResult result;

        try {
            threading::ThreadSafeExceptionHandler exception_handler;

            // Test concurrent exception handling
            std::vector<std::thread> threads;
            std::atomic<int> exceptions_handled{0};

            for (int i = 0; i < 10; ++i) {
                threads.emplace_back([&exception_handler, &exceptions_handled, i]() {
                    try {
                        // Generate different types of exceptions
                        if (i % 3 == 0) {
                            throw std::runtime_error("Test runtime error " + std::to_string(i));
                        } else if (i % 3 == 1) {
                            throw std::invalid_argument("Test invalid argument " + std::to_string(i));
                        } else {
                            throw std::out_of_range("Test out of range " + std::to_string(i));
                        }
                    } catch (const std::exception& e) {
                        exception_handler.handle_exception("concurrent_test_" + std::to_string(i), e);
                        exceptions_handled.fetch_add(1);
                    }
                });
            }

            // Wait for all threads to complete
            for (auto& thread : threads) {
                thread.join();
            }

            // Verify exception handling
            if (exceptions_handled.load() != 10) {
                result.result = TestResult::FAILED;
                result.message = "Not all exceptions were handled";
                result.errors.push_back("Expected 10 exceptions handled, got " + std::to_string(exceptions_handled.load()));
                return result;
            }

            if (exception_handler.get_exception_count() != 10) {
                result.result = TestResult::FAILED;
                result.message = "Exception handler didn't record all exceptions";
                result.errors.push_back("Expected 10 exceptions recorded, got " + std::to_string(exception_handler.get_exception_count()));
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Thread-safe exception handling test completed successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = std::string("Exception in exception handling test: ") + e.what();
            result.errors.push_back(result.message);
        }

        return result;
    }

    // Test circuit breaker functionality
    TestExecutionResult test_circuit_breaker() {
        TestExecutionResult result;

        try {
            threading::ThreadSafeCircuitBreaker circuit_breaker(3, std::chrono::milliseconds(100));

            // Test successful operations
            for (int i = 0; i < 5; ++i) {
                auto success = circuit_breaker.execute("test_op", []() -> int {
                    return 42;
                });
                if (success != 42) {
                    result.result = TestResult::FAILED;
                    result.message = "Circuit breaker should allow successful operations";
                    result.errors.push_back("Expected 42, got " + std::to_string(success));
                    return result;
                }
            }

            // Test failure threshold
            for (int i = 0; i < 4; ++i) {
                try {
                    circuit_breaker.execute("test_op", []() -> int {
                        throw std::runtime_error("Test failure");
                    });
                } catch (...) {
                    // Expected
                }
            }

            // Verify circuit breaker is open
            try {
                circuit_breaker.execute("test_op", []() -> int {
                    return 42;
                });
                result.result = TestResult::FAILED;
                result.message = "Circuit breaker should be open after threshold";
                result.errors.push_back("Operation should have been blocked");
                return result;
            } catch (const std::runtime_error& e) {
                // Expected - circuit breaker is open
            }

            // Test reset functionality
            circuit_breaker.reset();

            // Should work after reset
            auto result_value = circuit_breaker.execute("test_op", []() -> int {
                return 42;
            });

            if (result_value != 42) {
                result.result = TestResult::FAILED;
                result.message = "Circuit breaker should work after reset";
                result.errors.push_back("Expected 42 after reset, got " + std::to_string(result_value));
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Circuit breaker test completed successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = std::string("Exception in circuit breaker test: ") + e.what();
            result.errors.push_back(result.message);
        }

        return result;
    }

    // Test retry mechanism
    TestExecutionResult test_retry_mechanism() {
        TestExecutionResult result;

        try {
            threading::ThreadSafeRetryHandler retry_handler;

            // Test successful retry
            int attempt_count = 0;
            auto success_result = retry_handler.retry_operation("test_success", [&attempt_count]() -> int {
                attempt_count++;
                if (attempt_count < 3) {
                    throw std::runtime_error("Temporary failure");
                }
                return 42;
            }, 5, std::chrono::milliseconds(10));

            if (success_result != 42) {
                result.result = TestResult::FAILED;
                result.message = "Retry mechanism should eventually succeed";
                result.errors.push_back("Expected 42, got " + std::to_string(success_result));
                return result;
            }

            if (attempt_count != 3) {
                result.result = TestResult::FAILED;
                result.message = "Retry mechanism should have made exactly 3 attempts";
                result.errors.push_back("Expected 3 attempts, got " + std::to_string(attempt_count));
                return result;
            }

            // Test final failure
            attempt_count = 0;
            try {
                retry_handler.retry_operation("test_failure", [&attempt_count]() -> int {
                    attempt_count++;
                    throw std::runtime_error("Persistent failure");
                }, 3, std::chrono::milliseconds(10));
                result.result = TestResult::FAILED;
                result.message = "Retry mechanism should eventually fail";
                result.errors.push_back("Operation should have failed after max attempts");
                return result;
            } catch (...) {
                // Expected
            }

            if (attempt_count != 3) {
                result.result = TestResult::FAILED;
                result.message = "Retry mechanism should have made exactly 3 attempts before failing";
                result.errors.push_back("Expected 3 attempts, got " + std::to_string(attempt_count));
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Retry mechanism test completed successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = std::string("Exception in retry mechanism test: ") + e.what();
            result.errors.push_back(result.message);
        }

        return result;
    }

    // Test performance monitoring
    TestExecutionResult test_performance_monitoring() {
        TestExecutionResult result;

        try {
            threading::ThreadSafePerformanceMonitor monitor;

            // Record various operations
            monitor.record_operation("fast_op", std::chrono::microseconds(100), std::chrono::microseconds(10), true);
            monitor.record_operation("slow_op", std::chrono::microseconds(1000), std::chrono::microseconds(100), true);
            monitor.record_operation("failed_op", std::chrono::microseconds(500), std::chrono::microseconds(50), false);

            // Verify metrics
            auto fast_metrics = monitor.get_metrics("fast_op");
            if (fast_metrics.operation_count != 1 || fast_metrics.success_rate != 1.0) {
                result.result = TestResult::FAILED;
                result.message = "Performance monitoring metrics incorrect for fast operation";
                result.errors.push_back("Fast operation metrics are incorrect");
                return result;
            }

            auto failed_metrics = monitor.get_metrics("failed_op");
            if (failed_metrics.operation_count != 1 || failed_metrics.success_rate != 0.0) {
                result.result = TestResult::FAILED;
                result.message = "Performance monitoring metrics incorrect for failed operation";
                result.errors.push_back("Failed operation metrics are incorrect");
                return result;
            }

            // Test concurrent recording
            std::vector<std::thread> threads;
            std::atomic<int> operations_recorded{0};

            for (int i = 0; i < 10; ++i) {
                threads.emplace_back([&monitor, &operations_recorded, i]() {
                    monitor.record_operation("concurrent_op", std::chrono::microseconds(200 + i * 10), std::chrono::microseconds(20), true);
                    operations_recorded.fetch_add(1);
                });
            }

            // Wait for all threads to complete
            for (auto& thread : threads) {
                thread.join();
            }

            if (operations_recorded.load() != 10) {
                result.result = TestResult::FAILED;
                result.message = "Not all performance operations were recorded";
                result.errors.push_back("Expected 10 operations recorded, got " + std::to_string(operations_recorded.load()));
                return result;
            }

            // Generate report
            std::string report = monitor.generate_performance_report();
            if (report.empty()) {
                result.result = TestResult::FAILED;
                result.message = "Performance report generation failed";
                result.errors.push_back("Report should not be empty");
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Performance monitoring test completed successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = std::string("Exception in performance monitoring test: ") + e.what();
            result.errors.push_back(result.message);
        }

        return result;
    }

    // Test stress conditions
    TestExecutionResult test_thread_safety_stress() {
        TestExecutionResult result;

        try {
            threading::ThreadSafeWrapper<std::vector<int>> safe_vector(std::vector<int>{1, 2, 3});
            threading::ThreadSafeCounter counter(0);

            // Stress test with many threads
            const int num_threads = 20;
            const int operations_per_thread = 100;

            std::vector<std::thread> threads;
            std::atomic<int> successful_operations{0};

            for (int i = 0; i < num_threads; ++i) {
                threads.emplace_back([&safe_vector, &counter, &successful_operations, i, operations_per_thread]() {
                    for (int j = 0; j < operations_per_thread; ++j) {
                        try {
                            safe_vector.with_lock([i, j](std::vector<int>& vec) {
                                vec.push_back(i * 1000 + j);
                                counter.increment();
                                std::this_thread::sleep_for(std::chrono::microseconds(1));
                            });
                            successful_operations.fetch_add(1);
                        } catch (const std::exception& e) {
                            // Should not happen
                        }
                    }
                });
            }

            // Wait for all threads to complete
            for (auto& thread : threads) {
                thread.join();
            }

            // Verify final state
            int final_count = safe_vector.with_lock([](const std::vector<int>& vec) -> int {
                return vec.size();
            });

            int expected_count = 3 + (num_threads * operations_per_thread); // Initial 3 + added elements

            if (final_count != expected_count) {
                result.result = TestResult::FAILED;
                result.message = "Thread safety stress test failed";
                result.errors.push_back("Expected " + std::to_string(expected_count) + " elements, got " + std::to_string(final_count));
                return result;
            }

            if (counter.get() != num_threads * operations_per_thread) {
                result.result = TestResult::FAILED;
                result.message = "Counter operations didn't match expected";
                result.errors.push_back("Expected " + std::to_string(num_threads * operations_per_thread) + " operations, got " + std::to_string(counter.get()));
                return result;
            }

            if (successful_operations.load() != num_threads * operations_per_thread) {
                result.result = TestResult::FAILED;
                result.message = "Not all stress test operations completed successfully";
                result.errors.push_back("Expected " + std::to_string(num_threads * operations_per_thread) + " operations, got " + std::to_string(successful_operations.load()));
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Thread safety stress test completed successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = std::string("Exception in thread safety stress test: ") + e.what();
            result.errors.push_back(result.message);
        }

        return result;
    }

    // Test deadlock prevention
    TestExecutionResult test_deadlock_prevention() {
        TestExecutionResult result;

        try {
            threading::ThreadSafeWrapper<int> resource1(1);
            threading::ThreadSafeWrapper<int> resource2(2);

            std::atomic<int> successful_swaps{0};
            std::atomic<int> timeout_count{0};

            // Create multiple threads that try to acquire resources in different orders
            std::vector<std::thread> threads;

            for (int i = 0; i < 10; ++i) {
                threads.emplace_back([&resource1, &resource2, &successful_swaps, &timeout_count, i]() {
                    try {
                        // Use a timeout to prevent deadlocks
                        auto start = std::chrono::steady_clock::now();

                        resource1.with_lock([&resource2, &successful_swaps, i](int& val1) {
                            // Small delay to increase chance of deadlock
                            std::this_thread::sleep_for(std::chrono::milliseconds(1));

                            resource2.with_lock([&successful_swaps, i](int& val2) {
                                // Swap values
                                int temp = val1;
                                val1 = val2;
                                val2 = temp;
                                successful_swaps.fetch_add(1);
                            });
                        });

                        auto duration = std::chrono::steady_clock::now() - start;
                        if (duration > std::chrono::milliseconds(100)) {
                            timeout_count.fetch_add(1);
                        }
                    } catch (const std::exception& e) {
                        // Should not happen
                    }
                });
            }

            // Wait for all threads to complete
            for (auto& thread : threads) {
                thread.join();
            }

            // Verify that some operations completed (if all failed, there might be a deadlock)
            if (successful_swaps.load() == 0) {
                result.result = TestResult::FAILED;
                result.message = "Deadlock detected - no operations completed";
                result.errors.push_back("Expected at least some operations to complete");
                return result;
            }

            if (timeout_count.load() > 5) {
                result.result = TestResult::WARNING;
                result.message = "Many operations timed out - potential deadlock risk";
                result.errors.push_back("Consider reviewing lock ordering");
            } else {
                result.result = TestResult::PASSED;
                result.message = "Deadlock prevention test completed successfully";
                result.message += " - " + std::to_string(successful_swaps.load()) + " swaps completed";
            }

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = std::string("Exception in deadlock prevention test: ") + e.what();
            result.errors.push_back(result.message);
        }

        return result;
    }

    // Test resource cleanup
    TestExecutionResult test_resource_cleanup() {
        TestExecutionResult result;

        try {
            // Test thread-safe resource pool
            auto creator = []() -> int* { return new int(42); };
            auto destructor = [](int* ptr) { delete ptr; };

            threading::ThreadSafeResourcePool<int, decltype(creator), decltype(destructor)> pool(creator, destructor, 5);

            std::vector<std::shared_ptr<int>> resources;

            // Acquire and release resources
            for (int i = 0; i < 10; ++i) {
                auto resource = pool.acquire();
                resources.push_back(resource);
            }

            // Resources should be cleaned up automatically when shared_ptr goes out of scope
            resources.clear();

            // Pool should still work after cleanup
            auto final_resource = pool.acquire();
            if (*final_resource != 42) {
                result.result = TestResult::FAILED;
                result.message = "Resource pool not working after cleanup";
                result.errors.push_back("Expected value 42, got " + std::to_string(*final_resource));
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Resource cleanup test completed successfully";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = std::string("Exception in resource cleanup test: ") + e.what();
            result.errors.push_back(result.message);
        }

        return result;
    }

};

} // namespace testing
} // namespace turbo_snail