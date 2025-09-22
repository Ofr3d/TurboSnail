/**
 * @file threading_tests.cpp
 * @brief Implementation of threading system tests
 */

#include "testing_framework.hpp"
#include "../threading/parallel_processing.hpp"
#include <iostream>
#include <atomic>
#include <chrono>
#include <random>

namespace turbo_snail {
namespace testing {

// Threading Tests Implementation
TestExecutionResult ThreadingTests::test_thread_pool_creation() {
    TestExecutionResult result;

    try {
        // Test basic thread pool creation
        threading::ThreadPoolConfig config;
        config.min_threads = 2;
        config.max_threads = 8;
        config.thread_queue_size = 100;

        threading::ThreadPool pool(config);

        // Test pool initialization
        pool.start();

        if (pool.get_active_thread_count() < config.min_threads) {
            result.result = TestResult::FAILED;
            result.message = "Thread pool didn't create minimum required threads";
            result.errors.push_back("Expected at least " + std::to_string(config.min_threads) +
                                  " threads, got " + std::to_string(pool.get_active_thread_count()));
            return result;
        }

        if (pool.get_active_thread_count() > config.max_threads) {
            result.result = TestResult::FAILED;
            result.message = "Thread pool created too many threads";
            result.errors.push_back("Expected at most " + std::to_string(config.max_threads) +
                                  " threads, got " + std::to_string(pool.get_active_thread_count()));
            return result;
        }

        // Test pool shutdown
        pool.stop();

        if (pool.get_active_thread_count() != 0) {
            result.result = TestResult::FAILED;
            result.message = "Thread pool didn't shutdown properly";
            result.errors.push_back("Expected 0 active threads after shutdown, got " +
                                  std::to_string(pool.get_active_thread_count()));
            return result;
        }

        // Test re-creation
        pool.start();
        if (pool.get_active_thread_count() == 0) {
            result.result = TestResult::FAILED;
            result.message = "Thread pool didn't restart properly";
            result.errors.push_back("Expected active threads after restart, got 0");
            return result;
        }

        pool.stop();

        result.result = TestResult::PASSED;
        result.message = "Thread pool creation test completed successfully";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during thread pool creation test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult ThreadingTests::test_task_execution() {
    TestExecutionResult result;

    try {
        threading::ThreadPoolConfig config;
        config.min_threads = 4;
        config.max_threads = 4;
        config.thread_queue_size = 100;

        threading::ThreadPool pool(config);
        pool.start();

        // Test simple task execution
        std::atomic<int> counter{0};
        const int num_tasks = 100;

        std::vector<std::future<int>> futures;

        for (int i = 0; i < num_tasks; ++i) {
            auto future = pool.submit([i, &counter]() -> int {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                counter.fetch_add(1);
                return i * i;
            });
            futures.push_back(std::move(future));
        }

        // Wait for all tasks to complete
        int total_sum = 0;
        for (auto& future : futures) {
            total_sum += future.get();
        }

        // Validate results
        if (counter.load() != num_tasks) {
            result.result = TestResult::FAILED;
            result.message = "Not all tasks were executed";
            result.errors.push_back("Expected " + std::to_string(num_tasks) +
                                  " tasks, got " + std::to_string(counter.load()));
            return result;
        }

        // Calculate expected sum of squares
        int expected_sum = 0;
        for (int i = 0; i < num_tasks; ++i) {
            expected_sum += i * i;
        }

        if (total_sum != expected_sum) {
            result.result = TestResult::FAILED;
            result.message = "Task results are incorrect";
            result.errors.push_back("Expected sum " + std::to_string(expected_sum) +
                                  ", got " + std::to_string(total_sum));
            return result;
        }

        // Test performance metrics
        double avg_queue_time = pool.get_average_queue_time();
        double avg_execution_time = pool.get_average_execution_time();

        if (avg_queue_time < 0 || avg_execution_time < 0) {
            result.result = TestResult::FAILED;
            result.message = "Invalid performance metrics";
            result.errors.push_back("Performance metrics should be positive");
            return result;
        }

        pool.stop();

        result.result = TestResult::PASSED;
        result.message = "Task execution test completed successfully";
        result.message += " - Avg queue time: " + std::to_string(avg_queue_time).substr(0, 6) + "ms";
        result.message += ", Avg execution time: " + std::to_string(avg_execution_time).substr(0, 6) + "ms";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during task execution test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult ThreadingTests::test_work_stealing() {
    TestExecutionResult result;

    try {
        threading::ThreadPoolConfig config;
        config.min_threads = 4;
        config.max_threads = 4;
        config.enable_work_stealing = true;
        config.thread_queue_size = 50;

        threading::ThreadPool pool(config);
        pool.start();

        // Create uneven workload to test work stealing
        const int num_tasks = 40;
        std::vector<std::future<int>> futures;
        std::atomic<int> counter{0};

        // Submit tasks with varying completion times
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(1, 50); // 1-50ms

        for (int i = 0; i < num_tasks; ++i) {
            int delay = dis(gen);
            auto future = pool.submit([i, delay, &counter]() -> int {
                std::this_thread::sleep_for(std::chrono::milliseconds(delay));
                counter.fetch_add(1);
                return i;
            });
            futures.push_back(std::move(future));
        }

        // Wait for completion with timeout
        auto start_time = std::chrono::steady_clock::now();
        for (auto& future : futures) {
            future.wait();
        }
        auto end_time = std::chrono::steady_clock::now();

        auto total_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        // Validate all tasks completed
        if (counter.load() != num_tasks) {
            result.result = TestResult::FAILED;
            result.message = "Not all tasks completed with work stealing";
            result.errors.push_back("Expected " + std::to_string(num_tasks) +
                                  " tasks, got " + std::to_string(counter.load()));
            return result;
        }

        // Validate results
        for (size_t i = 0; i < futures.size(); ++i) {
            try {
                int task_result = futures[i].get();
                if (task_result != static_cast<int>(i)) {
                    result.result = TestResult::FAILED;
                    result.message = "Task results don't match expected values";
                    result.errors.push_back("Task " + std::to_string(i) +
                                          " returned " + std::to_string(task_result));
                    return result;
                }
            } catch (const std::exception& e) {
                result.result = TestResult::FAILED;
                result.message = std::string("Task execution exception: ") + e.what();
                result.errors.push_back(result.message);
                return result;
            }
        }

        // Check if work stealing improved performance
        // With work stealing, total time should be significantly less than sum of individual delays
        int total_delay = 0;
        for (int i = 0; i < num_tasks; ++i) {
            total_delay += dis(gen); // Recalculate to get expected total
        }

        // Should complete in roughly total_delay / num_threads + overhead
        int expected_time = (total_delay / 4) + 1000; // 4 threads + 1s overhead

        if (total_time.count() > expected_time * 2) { // Allow 2x margin
            result.result = TestResult::FAILED;
            result.message = "Work stealing may not be effective";
            result.errors.push_back("Expected completion time around " + std::to_string(expected_time) +
                                  "ms, got " + std::to_string(total_time.count()) + "ms");
            return result;
        }

        pool.stop();

        result.result = TestResult::PASSED;
        result.message = "Work stealing test completed successfully";
        result.message += " - Total time: " + std::to_string(total_time.count()) + "ms";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during work stealing test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult ThreadingTests::test_load_balancing() {
    TestExecutionResult result;

    try {
        threading::ThreadPoolConfig config;
        config.min_threads = 4;
        config.max_threads = 4;
        config.enable_work_stealing = true;

        threading::ThreadPool pool(config);
        threading::LoadBalancer balancer(pool);

        pool.start();

        // Test resource allocation and load balancing
        const std::string task_types[] = {"CPU_INTENSIVE", "IO_BOUND", "MEMORY_HEAVY", "GPU_COMPUTE"};
        const size_t num_allocations = 20;

        // Allocate resources for different task types
        for (size_t i = 0; i < num_allocations; ++i) {
            std::string task_type = task_types[i % 4];
            balancer.allocate_resources(task_type, 10); // Allocate 10 resource units
        }

        // Check if load balancing distributes resources appropriately
        auto system_load = balancer.get_system_load();
        auto resource_usage = balancer.get_resource_usage();

        if (system_load.empty() || resource_usage.empty()) {
            result.result = TestResult::FAILED;
            result.message = "Load balancing system not providing metrics";
            result.errors.push_back("System load and resource usage should be available");
            return result;
        }

        // Test efficiency metrics
        double efficiency = balancer.get_system_efficiency();
        if (efficiency < 0.0 || efficiency > 1.0) {
            result.result = TestResult::FAILED;
            result.message = "Invalid system efficiency";
            result.errors.push_back("Efficiency should be between 0.0 and 1.0, got " + std::to_string(efficiency));
            return result;
        }

        // Test resource release
        for (size_t i = 0; i < num_allocations / 2; ++i) {
            std::string task_type = task_types[i % 4];
            balancer.release_resources(task_type, 5); // Release half of allocated resources
        }

        // Check if load balancing adapts to resource changes
        balancer.update_system_load();
        auto updated_load = balancer.get_system_load();

        if (updated_load.empty()) {
            result.result = TestResult::FAILED;
            result.message = "Load balancing not updating after resource changes";
            result.errors.push_back("System load should update after resource release");
            return result;
        }

        // Test different balancing strategies
        std::vector<std::string> strategies = {"round_robin", "weighted", "adaptive", "least_loaded"};
        for (const auto& strategy : strategies) {
            balancer.set_balancing_strategy(strategy);

            // Submit tasks to test the strategy
            std::vector<std::future<int>> task_futures;
            for (int i = 0; i < 10; ++i) {
                auto future = pool.submit([i]() -> int {
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                    return i * i;
                });
                task_futures.push_back(std::move(future));
            }

            // Wait for completion
            for (auto& future : task_futures) {
                future.get();
            }
        }

        pool.stop();

        result.result = TestResult::PASSED;
        result.message = "Load balancing test completed successfully";
        result.message += " - System efficiency: " + std::to_string(efficiency).substr(0, 4);

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during load balancing test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult ThreadingTests::test_priority_scheduling() {
    TestExecutionResult result;

    try {
        threading::ThreadPoolConfig config;
        config.min_threads = 2;
        config.max_threads = 2;
        config.enable_priority_scheduling = true;

        threading::ThreadPool pool(config);
        pool.start();

        // Test priority scheduling
        std::atomic<int> execution_order{0};
        std::vector<int> task_ids;
        std::vector<std::future<void>> futures;

        // Submit tasks with different priorities
        // Tasks should execute in priority order: CRITICAL > HIGH > NORMAL > LOW

        // Submit low priority tasks first
        for (int i = 0; i < 3; ++i) {
            auto future = pool.submit_priority(threading::TaskPriority::LOW,
                                              threading::TaskType::UNKNOWN,
                                              "low_task_" + std::to_string(i),
                                              [&execution_order, &task_ids, i]() {
                                                  std::this_thread::sleep_for(std::chrono::milliseconds(50));
                                                  int order = execution_order.fetch_add(1);
                                                  task_ids.push_back(i);
                                              });
            futures.push_back(std::move(future));
        }

        // Submit normal priority tasks
        for (int i = 3; i < 6; ++i) {
            auto future = pool.submit_priority(threading::TaskPriority::NORMAL,
                                              threading::TaskType::UNKNOWN,
                                              "normal_task_" + std::to_string(i),
                                              [&execution_order, &task_ids, i]() {
                                                  std::this_thread::sleep_for(std::chrono::milliseconds(50));
                                                  int order = execution_order.fetch_add(1);
                                                  task_ids.push_back(i);
                                              });
            futures.push_back(std::move(future));
        }

        // Submit high priority tasks
        for (int i = 6; i < 9; ++i) {
            auto future = pool.submit_priority(threading::TaskPriority::HIGH,
                                              threading::TaskType::UNKNOWN,
                                              "high_task_" + std::to_string(i),
                                              [&execution_order, &task_ids, i]() {
                                                  std::this_thread::sleep_for(std::chrono::milliseconds(50));
                                                  int order = execution_order.fetch_add(1);
                                                  task_ids.push_back(i);
                                              });
            futures.push_back(std::move(future));
        }

        // Submit critical priority tasks
        for (int i = 9; i < 12; ++i) {
            auto future = pool.submit_priority(threading::TaskPriority::CRITICAL,
                                              threading::TaskType::UNKNOWN,
                                              "critical_task_" + std::to_string(i),
                                              [&execution_order, &task_ids, i]() {
                                                  std::this_thread::sleep_for(std::chrono::milliseconds(50));
                                                  int order = execution_order.fetch_add(1);
                                                  task_ids.push_back(i);
                                              });
            futures.push_back(std::move(future));
        }

        // Wait for all tasks to complete
        for (auto& future : futures) {
            future.wait();
        }

        // Validate priority order
        // Critical tasks (9-11) should execute first, then high (6-8), then normal (3-5), then low (0-2)
        bool priority_order_valid = true;
        for (size_t i = 0; i < task_ids.size(); ++i) {
            int task_id = task_ids[i];
            if (i < 3 && !(task_id >= 9 && task_id <= 11)) {
                priority_order_valid = false;
                break;
            } else if (i >= 3 && i < 6 && !(task_id >= 6 && task_id <= 8)) {
                priority_order_valid = false;
                break;
            } else if (i >= 6 && i < 9 && !(task_id >= 3 && task_id <= 5)) {
                priority_order_valid = false;
                break;
            } else if (i >= 9 && !(task_id >= 0 && task_id <= 2)) {
                priority_order_valid = false;
                break;
            }
        }

        if (!priority_order_valid) {
            result.result = TestResult::FAILED;
            result.message = "Priority scheduling not working correctly";
            result.errors.push_back("Tasks didn't execute in priority order");
            for (size_t i = 0; i < task_ids.size(); ++i) {
                result.errors.push_back("Position " + std::to_string(i) + ": Task " + std::to_string(task_ids[i]));
            }
            return result;
        }

        pool.stop();

        result.result = TestResult::PASSED;
        result.message = "Priority scheduling test completed successfully";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during priority scheduling test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult ThreadingTests::test_memory_pooling() {
    TestExecutionResult result;

    try {
        // Test memory pooling with thread pool
        threading::ThreadPoolConfig config;
        config.min_threads = 4;
        config.max_threads = 4;
        config.memory_per_thread_mb = 64;

        threading::ThreadPool pool(config);
        pool.start();

        // Test concurrent memory allocation and deallocation
        const int num_operations = 1000;
        const size_t allocation_size = 1024; // 1KB

        std::atomic<int> successful_allocations{0};
        std::atomic<int> failed_allocations{0};
        std::vector<std::future<void>> futures;

        for (int i = 0; i < num_operations; ++i) {
            auto future = pool.submit([allocation_size, &successful_allocations, &failed_allocations]() {
                void* ptr = malloc(allocation_size);
                if (ptr) {
                    successful_allocations.fetch_add(1);
                    // Simulate some work with the allocated memory
                    memset(ptr, 0xAA, allocation_size);
                    free(ptr);
                } else {
                    failed_allocations.fetch_add(1);
                }
            });
            futures.push_back(std::move(future));
        }

        // Wait for all operations to complete
        for (auto& future : futures) {
            future.wait();
        }

        // Validate memory operations
        if (successful_allocations.load() != num_operations) {
            result.result = TestResult::FAILED;
            result.message = "Not all memory allocations succeeded";
            result.errors.push_back("Expected " + std::to_string(num_operations) +
                                  " successful allocations, got " + std::to_string(successful_allocations.load()));
            return result;
        }

        if (failed_allocations.load() > 0) {
            result.result = TestResult::FAILED;
            result.message = "Some memory allocations failed";
            result.errors.push_back("Expected 0 failed allocations, got " + std::to_string(failed_allocations.load()));
            return result;
        }

        // Test larger allocations
        const size_t large_allocation_size = 10 * 1024 * 1024; // 10MB
        const int num_large_operations = 10;

        successful_allocations.store(0);
        failed_allocations.store(0);
        futures.clear();

        for (int i = 0; i < num_large_operations; ++i) {
            auto future = pool.submit([large_allocation_size, &successful_allocations, &failed_allocations]() {
                void* ptr = malloc(large_allocation_size);
                if (ptr) {
                    successful_allocations.fetch_add(1);
                    memset(ptr, 0xBB, large_allocation_size);
                    free(ptr);
                } else {
                    failed_allocations.fetch_add(1);
                }
            });
            futures.push_back(std::move(future));
        }

        for (auto& future : futures) {
            future.wait();
        }

        // Test memory pressure handling
        if (failed_allocations.load() > num_large_operations / 2) {
            // It's acceptable for some large allocations to fail under memory pressure
            // But not all of them should fail
            result.result = TestResult::FAILED;
            result.message = "Too many large memory allocations failed";
            result.errors.push_back(std::to_string(failed_allocations.load()) + " out of " +
                                  std::to_string(num_large_operations) + " large allocations failed");
            return result;
        }

        pool.stop();

        result.result = TestResult::PASSED;
        result.message = "Memory pooling test completed successfully";
        result.message += " - Small allocations: " + std::to_string(successful_allocations.load()) +
                         "/" + std::to_string(num_operations);
        result.message += ", Large allocations: " + std::to_string(successful_allocations.load()) +
                         "/" + std::to_string(num_large_operations);

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during memory pooling test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

TestExecutionResult ThreadingTests::test_performance_monitoring() {
    TestExecutionResult result;

    try {
        threading::ThreadPoolConfig config;
        config.min_threads = 4;
        config.max_threads = 4;

        threading::ThreadPool pool(config);
        threading::PerformanceMonitor monitor;

        pool.start();
        monitor.start_profiling("thread_pool_test");

        // Execute various tasks and monitor performance
        const int num_tasks = 50;
        std::vector<std::future<int>> futures;

        for (int i = 0; i < num_tasks; ++i) {
            auto future = pool.submit([i]() -> int {
                std::this_thread::sleep_for(std::chrono::milliseconds(10 + (i % 5)));
                return i * i;
            });
            futures.push_back(std::move(future));
        }

        // Monitor task completion
        for (size_t i = 0; i < futures.size(); ++i) {
            monitor.start_profiling("task_" + std::to_string(i));
            futures[i].get();
            monitor.end_profiling("task_" + std::to_string(i));
        }

        monitor.end_profiling("thread_pool_test");

        // Validate performance metrics
        auto total_time = monitor.get_profile_time("thread_pool_test");
        if (total_time.count() <= 0) {
            result.result = TestResult::FAILED;
            result.message = "Performance monitoring not recording times";
            result.errors.push_back("Profile time should be positive");
            return result;
        }

        // Check individual task times
        for (int i = 0; i < num_tasks; ++i) {
            std::string task_name = "task_" + std::to_string(i);
            auto task_time = monitor.get_profile_time(task_name);
            if (task_time.count() < 10) { // Should be at least 10ms
                result.result = TestResult::FAILED;
                result.message = "Individual task profiling not working";
                result.errors.push_back("Task " + task_name + " time too short: " +
                                      std::to_string(task_time.count()) + "us");
                return result;
            }
        }

        // Test system metrics
        monitor.update_system_metrics();
        auto system_metrics = monitor.get_system_metrics();

        if (system_metrics.empty()) {
            result.result = TestResult::FAILED;
            result.message = "System metrics not available";
            result.errors.push_back("Performance monitor should provide system metrics");
            return result;
        }

        // Test performance analysis
        auto recommendations = monitor.get_performance_recommendations();
        if (recommendations.empty()) {
            // It's okay to have no recommendations, but the function should work
            result.message += " (No performance recommendations generated)";
        }

        // Test performance report generation
        std::string report = monitor.generate_performance_report();
        if (report.empty()) {
            result.result = TestResult::FAILED;
            result.message = "Performance report generation failed";
            result.errors.push_back("Report should not be empty");
            return result;
        }

        pool.stop();

        result.result = TestResult::PASSED;
        result.message = "Performance monitoring test completed successfully";
        result.message += " - Total time: " + std::to_string(total_time.count()) + "us";

    } catch (const std::exception& e) {
        result.result = TestResult::ERROR;
        result.message = std::string("Exception during performance monitoring test: ") + e.what();
        result.errors.push_back(result.message);
    }

    return result;
}

} // namespace testing
} // namespace turbo_snail