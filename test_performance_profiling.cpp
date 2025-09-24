/**
 * @file test_performance_profiling.cpp
 * @brief Test program for performance profiling and benchmarking framework
 */

#include "engine/performance/performance_profiler.hpp"
#include "engine/algorithms/advanced_layer_generator.hpp"
#include "geometry/geometry_types.hpp"
#include "config/gcode/print_config.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"
#include <iostream>
#include <vector>
#include <random>
#include <thread>
#include <future>
#include <chrono>

using namespace turbo_snail;

// Test basic performance profiling
void test_basic_profiling() {
    auto& logger = utils::Logger::instance();
    logger.info("📊 Testing Basic Performance Profiling");

    auto& profiler = performance::PerformanceProfiler::instance();
    profiler.set_enabled(true);
    profiler.start_profiling();

    // Simulate some operations with profiling
    for (int i = 0; i < 10; ++i) {
        std::string op_name = "test_operation_" + std::to_string(i);

        profiler.begin_operation(op_name);

        // Simulate some work
        std::this_thread::sleep_for(std::chrono::milliseconds(10 + i * 2));

        profiler.end_operation(op_name);
    }

    // Test memory tracking
    for (int i = 0; i < 5; ++i) {
        size_t alloc_size = 1024 * (i + 1); // 1KB, 2KB, 3KB, 4KB, 5KB
        void* ptr = performance::MemoryTracker::track_allocation(alloc_size, "test_pool");

        // Simulate some memory usage
        std::this_thread::sleep_for(std::chrono::milliseconds(5));

        performance::MemoryTracker::track_deallocation(ptr, "test_pool");
    }

    // Test cache performance tracking
    for (int i = 0; i < 20; ++i) {
        std::string cache_name = "test_cache_" + std::to_string(i % 3);
        bool hit = (i % 4) != 0; // 75% hit rate
        profiler.record_cache_event(cache_name, hit);
    }

    profiler.stop_profiling();

    // Print performance report
    logger.info("📋 Basic Profiling Results:");
    auto mem_summary = profiler.get_memory_summary();
    logger.info("   - Total allocated: " + std::to_string(mem_summary.total_allocated / 1024) + " KB");
    logger.info("   - Current usage: " + std::to_string(mem_summary.current_usage / 1024) + " KB");
    logger.info("   - Peak usage: " + std::to_string(mem_summary.peak_usage / 1024) + " KB");

    auto bottlenecks = profiler.get_bottlenecks(3);
    logger.info("   - Top bottlenecks:");
    for (const auto& bottleneck : bottlenecks) {
        logger.info("     * " + bottleneck.operation_name + ": " + std::to_string(bottleneck.duration_ms) + "ms");
    }
}

// Test advanced benchmarking
void test_advanced_benchmarking() {
    auto& logger = utils::Logger::instance();
    logger.info("🏃 Testing Advanced Benchmarking");

    // Create performance profiler for benchmarking
    performance::PerformanceProfiler profiler;

    // Test different benchmark configurations
    auto fast_config = performance::create_fast_benchmark_config();
    auto standard_config = performance::create_standard_benchmark_config();
    auto thorough_config = performance::create_thorough_benchmark_config();

    // Define test operations
    auto cpu_intensive_op = []() {
        // CPU-intensive operation
        volatile int sum = 0;
        for (int i = 0; i < 1000000; ++i) {
            sum += i * i;
        }
        return sum;
    };

    auto memory_intensive_op = []() {
        // Memory-intensive operation
        std::vector<int> data(10000);
        for (size_t i = 0; i < data.size(); ++i) {
            data[i] = static_cast<int>(i);
        }
        std::sort(data.begin(), data.end());
        return data.size();
    };

    auto mixed_op = []() {
        // Mixed CPU and memory operation
        std::vector<int> data(5000);
        volatile int sum = 0;
        for (size_t i = 0; i < data.size(); ++i) {
            data[i] = static_cast<int>(i);
            sum += data[i] * data[i];
        }
        std::sort(data.begin(), data.end());
        return sum;
    };

    // Run individual benchmarks
    logger.info("📊 Running CPU-intensive benchmark (fast config)");
    auto cpu_result_fast = profiler.benchmark("cpu_fast", "cpu_intensive", cpu_intensive_op, fast_config);

    logger.info("📊 Running CPU-intensive benchmark (standard config)");
    auto cpu_result_standard = profiler.benchmark("cpu_standard", "cpu_intensive", cpu_intensive_op, standard_config);

    logger.info("📊 Running memory-intensive benchmark");
    auto memory_result = profiler.benchmark("memory_test", "memory_intensive", memory_intensive_op, standard_config);

    logger.info("📊 Running mixed operation benchmark");
    auto mixed_result = profiler.benchmark("mixed_test", "mixed_operation", mixed_op, standard_config);

    // Run benchmark comparison
    logger.info("⚖️ Running benchmark comparison");
    std::vector<std::pair<std::string, std::function<int()>>> operations = {
        {"cpu_intensive", cpu_intensive_op},
        {"memory_intensive", memory_intensive_op},
        {"mixed_operation", mixed_op}
    };

    auto comparison_results = profiler.benchmark_comparison("operation_comparison", operations, standard_config);

    // Print benchmark results
    logger.info("📋 Benchmark Results Summary:");
    logger.info("   CPU-intensive (fast): " + std::to_string(cpu_result_fast.avg_time_ms) + "ms, score: " + std::to_string(cpu_result_fast.overall_score));
    logger.info("   CPU-intensive (standard): " + std::to_string(cpu_result_standard.avg_time_ms) + "ms, score: " + std::to_string(cpu_result_standard.overall_score));
    logger.info("   Memory-intensive: " + std::to_string(memory_result.avg_time_ms) + "ms, score: " + std::to_string(memory_result.overall_score));
    logger.info("   Mixed operation: " + std::to_string(mixed_result.avg_time_ms) + "ms, score: " + std::to_string(mixed_result.overall_score));

    // Check for regressions
    if (cpu_result_fast.regression_detected) {
        logger.warn("⚠️ Regression detected in CPU fast benchmark: " + std::to_string(cpu_result_fast.performance_change_percent) + "% change");
    }
}

// Test memory-specific benchmarking
void test_memory_benchmarking() {
    auto& logger = utils::Logger::instance();
    logger.info("💾 Testing Memory-Specific Benchmarking");

    performance::PerformanceProfiler profiler;
    auto memory_config = performance::create_memory_benchmark_config();

    // Test different allocation patterns
    auto small_alloc_op = []() {
        std::vector<void*> ptrs;
        for (int i = 0; i < 100; ++i) {
            ptrs.push_back(std::malloc(1024)); // 1KB allocations
        }
        for (void* ptr : ptrs) {
            std::free(ptr);
        }
        return ptrs.size();
    };

    auto large_alloc_op = []() {
        std::vector<void*> ptrs;
        for (int i = 0; i < 10; ++i) {
            ptrs.push_back(std::malloc(1024 * 1024)); // 1MB allocations
        }
        for (void* ptr : ptrs) {
            std::free(ptr);
        }
        return ptrs.size();
    };

    auto mixed_alloc_op = []() {
        std::vector<void*> ptrs;
        for (int i = 0; i < 50; ++i) {
            size_t size = 1024 * (1 + (i % 10)); // Variable sizes from 1KB to 10KB
            ptrs.push_back(std::malloc(size));
        }
        for (void* ptr : ptrs) {
            std::free(ptr);
        }
        return ptrs.size();
    };

    // Run memory benchmarks
    logger.info("📊 Running small allocation benchmark");
    auto small_result = profiler.benchmark("small_alloc", "memory_alloc_small", small_alloc_op, memory_config);

    logger.info("📊 Running large allocation benchmark");
    auto large_result = profiler.benchmark("large_alloc", "memory_alloc_large", large_alloc_op, memory_config);

    logger.info("📊 Running mixed allocation benchmark");
    auto mixed_result = profiler.benchmark("mixed_alloc", "memory_alloc_mixed", mixed_alloc_op, memory_config);

    logger.info("📋 Memory Benchmark Results:");
    logger.info("   Small allocations: " + std::to_string(small_result.avg_time_ms) + "ms, throughput: " + std::to_string(small_result.throughput_per_sec) + " ops/sec");
    logger.info("   Large allocations: " + std::to_string(large_result.avg_time_ms) + "ms, throughput: " + std::to_string(large_result.throughput_per_sec) + " ops/sec");
    logger.info("   Mixed allocations: " + std::to_string(mixed_result.avg_time_ms) + "ms, throughput: " + std::to_string(mixed_result.throughput_per_sec) + " ops/sec");
}

// Test real-time performance monitoring
void test_real_time_monitoring() {
    auto& logger = utils::Logger::instance();
    logger.info("📈 Testing Real-Time Performance Monitoring");

    performance::PerformanceProfiler profiler;

    // Set up monitoring callback
    profiler.set_monitoring_callback([](const performance::PerformanceProfile& profile) {
        auto& logger = utils::Logger::instance();
        logger.debug("🔄 Real-time update: " + std::to_string(profile.total_operations) + " operations, " +
                     std::to_string(profile.total_time_ms) + "ms total time");
    });

    // Start monitoring
    profiler.start_monitoring(500); // 500ms interval

    // Simulate work while monitoring
    for (int i = 0; i < 20; ++i) {
        std::string op_name = "monitored_op_" + std::to_string(i);

        profiler.start_operation(op_name);

        // Variable work load
        std::this_thread::sleep_for(std::chrono::milliseconds(50 + (i % 10) * 10));

        profiler.end_operation(op_name);

        // Track some memory allocations
        if (i % 3 == 0) {
            void* ptr = std::malloc(1024 * 10); // 10KB
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            std::free(ptr);
        }
    }

    // Stop monitoring
    profiler.stop_monitoring();

    logger.info("✅ Real-time monitoring completed");

    // Get final profile
    auto profile = profiler.get_profile("real_time_monitoring");
    logger.info("📊 Monitoring Summary:");
    logger.info("   - Total operations: " + std::to_string(profile.total_operations));
    logger.info("   - Total time: " + std::to_string(profile.total_time_ms) + "ms");
    logger.info("   - Peak memory: " + std::to_string(profile.peak_memory_usage / 1024) + "KB");
}

// Test regression detection
void test_regression_detection() {
    auto& logger = utils::Logger::instance();
    logger.info("🔍 Testing Performance Regression Detection");

    performance::PerformanceProfiler profiler;

    // Configure regression detection
    auto regression_config = performance::create_standard_regression_config();
    profiler.configure_regression_detection(regression_config);

    // Create baseline performance
    logger.info("📊 Establishing performance baseline");

    auto baseline_op = []() {
        volatile int sum = 0;
        for (int i = 0; i < 500000; ++i) {
            sum += i;
        }
        return sum;
    };

    // Run baseline benchmarks
    profiler.benchmark("regression_baseline", "baseline_op", baseline_op, performance::create_standard_benchmark_config());

    // Save baseline
    profiler.save_baseline("test_baseline");

    // Simulate degraded performance
    auto degraded_op = []() {
        volatile int sum = 0;
        for (int i = 0; i < 1000000; ++i) { // Double the work
            sum += i;
            // Add some extra work
            for (int j = 0; j < 100; ++j) {
                sum += j;
            }
        }
        return sum;
    };

    // Run degraded benchmark
    logger.info("📊 Testing with degraded performance");
    profiler.benchmark("regression_test", "degraded_op", degraded_op, performance::create_standard_benchmark_config());

    // Detect regressions
    bool regression_detected = profiler.detect_regressions("test_baseline", "regression_test");

    if (regression_detected) {
        logger.warn("⚠️ Performance regression detected!");
        auto report = profiler.get_regression_report();
        for (const auto& issue : report) {
            logger.warn("   - " + issue);
        }
    } else {
        logger.info("✅ No performance regressions detected");
    }
}

// Test export functionality
void test_export_functionality() {
    auto& logger = utils::Logger::instance();
    logger.info("💾 Testing Export Functionality");

    performance::PerformanceProfiler profiler;

    // Generate some test data
    auto test_op = []() {
        volatile int sum = 0;
        for (int i = 0; i < 100000; ++i) {
            sum += i * i;
        }
        return sum;
    };

    // Run multiple benchmarks
    for (int i = 0; i < 5; ++i) {
        std::string benchmark_name = "export_test_" + std::to_string(i);
        profiler.benchmark(benchmark_name, "test_operation", test_op, performance::create_standard_benchmark_config());
    }

    // Test different export formats
    logger.info("📤 Exporting performance data...");

    try {
        profiler.export_performance_data("performance_data.csv");
        logger.info("✅ CSV export successful");

        profiler.export_performance_data("performance_data.json");
        logger.info("✅ JSON export successful");

        profiler.export_performance_data("performance_data.xml");
        logger.info("✅ XML export successful");

    } catch (const std::exception& e) {
        logger.error("❌ Export failed: " + std::string(e.what()));
    }
}

// Test performance analysis features
void test_performance_analysis() {
    auto& logger = utils::Logger::instance();
    logger.info("🔬 Testing Performance Analysis Features");

    performance::PerformanceProfiler profiler;

    // Create operations with different performance characteristics
    auto fast_op = []() {
        volatile int sum = 0;
        for (int i = 0; i < 10000; ++i) {
            sum += i;
        }
        return sum;
    };

    auto slow_op = []() {
        volatile int sum = 0;
        for (int i = 0; i < 1000000; ++i) {
            sum += i * i;
        }
        return sum;
    };

    auto memory_heavy_op = []() {
        std::vector<int> data(100000);
        for (size_t i = 0; i < data.size(); ++i) {
            data[i] = static_cast<int>(i);
        }
        std::sort(data.begin(), data.end());
        return data.size();
    };

    // Run operations multiple times to gather statistics
    for (int i = 0; i < 10; ++i) {
        profiler.start_operation("fast_operation");
        fast_op();
        profiler.end_operation("fast_operation");

        profiler.start_operation("slow_operation");
        slow_op();
        profiler.end_operation("slow_operation");

        profiler.start_operation("memory_heavy_operation");
        memory_heavy_op();
        profiler.end_operation("memory_heavy_operation");

        // Track memory usage
        void* ptr = std::malloc(1024 * 100); // 100KB
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        std::free(ptr);
    }

    // Analyze performance
    logger.info("📊 Analyzing performance data...");
    profiler.analyze_performance();

    // Get performance recommendations
    auto recommendations = profiler.get_performance_recommendations();
    if (!recommendations.empty()) {
        logger.info("💡 Performance Recommendations:");
        for (const auto& rec : recommendations) {
            logger.info("   - " + rec);
        }
    }

    // Calculate system metrics
    double throughput = profiler.calculate_system_throughput();
    double utilization = profiler.calculate_resource_utilization();

    logger.info("📈 System Performance Metrics:");
    logger.info("   - System throughput: " + std::to_string(throughput) + " operations/sec");
    logger.info("   - Resource utilization: " + std::to_string(utilization * 100.0) + "%");

    // Print detailed performance report
    profiler.print_performance_report();
}

int main() {
    auto& logger = utils::Logger::instance();
    logger.set_level(utils::LogLevel::INFO);

    logger.info("🚀 TurboSnail Performance Profiling Test");
    logger.info("========================================");

    try {
        // Test basic profiling
        test_basic_profiling();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test advanced benchmarking
        test_advanced_benchmarking();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test memory benchmarking
        test_memory_benchmarking();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test real-time monitoring
        test_real_time_monitoring();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test regression detection
        test_regression_detection();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test export functionality
        test_export_functionality();

        logger.info("\n" + std::string(60, '=') + "\n");

        // Test performance analysis
        test_performance_analysis();

        logger.info("\n✅ All performance profiling tests completed successfully!");

    } catch (const std::exception& e) {
        logger.error("❌ Performance profiling test failed with exception: " + std::string(e.what()));
        return 1;
    }

    return 0;
}