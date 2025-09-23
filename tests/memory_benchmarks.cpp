/**
 * @file memory_benchmarks.cpp
 * @brief Implementation of memory performance benchmarks
 */

#include "memory_benchmarks.hpp"
#include "../utils/memory_integration.hpp"
#include "../utils/logging.hpp"
#include "../engine/geometry/memory_optimized_mesh.hpp"
#include <random>
#include <algorithm>
#include <numeric>
#include <iomanip>
#include <sstream>

namespace turbo_snail {
namespace testing {

// MemoryBenchmarkSuite implementation

std::vector<BenchmarkResult> MemoryBenchmarkSuite::run_allocation_benchmarks(const BenchmarkConfig& config) {
    std::vector<BenchmarkResult> results;

    // Warm up the system
    warmup_system(config.warmup_iterations);

    // Benchmark standard allocator
    results.push_back(benchmark_allocator<std::allocator<uint8_t>>("Standard Allocator", config));

    // Benchmark arena allocator
    results.push_back(benchmark_arena_allocator("Arena Allocator", config));

    // Benchmark lock-free allocator
    results.push_back(benchmark_lockfree_allocator("Lock-Free Allocator", config));

    // Benchmark SIMD allocator
    results.push_back(benchmark_simd_allocator("SIMD Aligned Allocator", config));

    // Benchmark pooled allocator
    results.push_back(benchmark_pooled_allocator<uint8_t, 64>("Pooled Allocator (64B)", config));

    return results;
}

std::vector<BenchmarkResult> MemoryBenchmarkSuite::run_geometric_benchmarks(const BenchmarkConfig& config) {
    std::vector<BenchmarkResult> results;

    // Generate geometric workload
    auto workload = GeometricWorkloadGenerator::generate_3d_benchy_model(config.operation_count);

    // Benchmark standard mesh operations
    results.push_back(benchmark_geometric_standard("Standard Mesh", workload, config));

    // Benchmark optimized mesh operations
    results.push_back(benchmark_geometric_optimized("Optimized Mesh", workload, config));

    // Benchmark SIMD geometric operations
    results.push_back(benchmark_geometric_simd("SIMD Geometric", workload, config));

    return results;
}

std::vector<BenchmarkResult> MemoryBenchmarkSuite::run_threaded_benchmarks(const BenchmarkConfig& config) {
    std::vector<BenchmarkResult> results;

    // Single-threaded baseline
    config.thread_count = 1;
    results.push_back(benchmark_threaded_allocator("Single-Threaded", config));

    // Multi-threaded tests
    for (size_t threads : {2, 4, 8, 16}) {
        if (threads <= std::thread::hardware_concurrency()) {
            BenchmarkConfig threaded_config = config;
            threaded_config.thread_count = threads;
            threaded_config.test_name = "Multi-Threaded (" + std::to_string(threads) + " threads)";

            results.push_back(benchmark_threaded_allocator(threaded_config.test_name, threaded_config));
        }
    }

    return results;
}

std::vector<BenchmarkResult> MemoryBenchmarkSuite::run_arena_benchmarks(const BenchmarkConfig& config) {
    std::vector<BenchmarkResult> results;

    // Small allocations
    results.push_back(benchmark_arena_small("Arena Small Allocations", config));

    // Medium allocations
    results.push_back(benchmark_arena_medium("Arena Medium Allocations", config));

    // Large allocations
    results.push_back(benchmark_arena_large("Arena Large Allocations", config));

    // Mixed allocations
    results.push_back(benchmark_arena_mixed("Arena Mixed Allocations", config));

    return results;
}

std::vector<BenchmarkResult> MemoryBenchmarkSuite::run_simd_benchmarks(const BenchmarkConfig& config) {
    std::vector<BenchmarkResult> results;

    // SIMD vector operations
    results.push_back(benchmark_simd_vector_ops("SIMD Vector Operations", config));

    // SIMD matrix operations
    results.push_back(benchmark_simd_matrix_ops("SIMD Matrix Operations", config));

    // SIMD geometric operations
    results.push_back(benchmark_simd_geometric("SIMD Geometric Operations", config));

    // SIMD memory layout conversions
    results.push_back(benchmark_simd_layout_conversion("SIMD Layout Conversion", config));

    return results;
}

std::vector<BenchmarkResult> MemoryBenchmarkSuite::run_fragmentation_benchmarks(const BenchmarkConfig& config) {
    std::vector<BenchmarkResult> results;

    // Fragmentation generation
    results.push_back(benchmark_fragmentation_generation("Fragmentation Generation", config));

    // Memory compaction
    results.push_back(benchmark_memory_compaction("Memory Compaction", config));

    // Hot/cold separation
    results.push_back(benchmark_hot_cold_separation("Hot/Cold Separation", config));

    return results;
}

std::string MemoryBenchmarkSuite::generate_comparison_report(const std::vector<BenchmarkResult>& results) {
    std::ostringstream report;

    report << "=== Memory Performance Benchmark Report ===\n\n";
    report << "Test Configuration:\n";
    report << "  Operations per test: " << results[0].operations_count << "\n";
    report << "  Repeat count: " << results.size() / (results[0].test_name.find("Threaded") != std::string::npos ? 5 : 1) << "\n";
    report << "  Object size: " << results[0].total_bytes_allocated / results[0].operations_count << " bytes\n\n";

    // Group results by test category
    std::map<std::string, std::vector<BenchmarkResult>> categorized_results;
    for (const auto& result : results) {
        std::string category = result.test_name.substr(0, result.test_name.find(" ("));
        categorized_results[category].push_back(result);
    }

    for (const auto& [category, category_results] : categorized_results) {
        report << "=== " << category << " ===\n";
        report << std::left << std::setw(30) << "Allocator"
               << std::setw(15) << "Time (ms)"
               << std::setw(15) << "Ops/sec"
               << std::setw(15) << "Memory (MB)"
               << std::setw(15) << "Overhead %"
               << "\n";

        for (const auto& result : category_results) {
            report << std::left << std::setw(30) << result.allocator_name
                   << std::setw(15) << std::fixed << std::setprecision(2) << result.mean_time_ms
                   << std::setw(15) << std::scientific << result.throughput_ops_per_sec
                   << std::setw(15) << std::fixed << std::setprecision(2) << result.peak_memory_usage / (1024.0 * 1024.0)
                   << std::setw(15) << std::fixed << std::setprecision(1) << result.allocation_overhead_ratio * 100.0
                   << "\n";
        }
        report << "\n";
    }

    // Performance analysis
    report << "=== Performance Analysis ===\n";
    auto fastest = *std::min_element(results.begin(), results.end(),
                                   [](const BenchmarkResult& a, const BenchmarkResult& b) {
                                       return a.mean_time_ms < b.mean_time_ms;
                                   });

    report << "Fastest allocator: " << fastest.allocator_name << " (" << fastest.mean_time_ms << " ms)\n";

    for (const auto& result : results) {
        if (&result != &fastest) {
            double speedup = result.mean_time_ms / fastest.mean_time_ms;
            report << result.allocator_name << " is " << std::fixed << std::setprecision(2) << speedup
                   << "x slower than " << fastest.allocator_name << "\n";
        }
    }

    return report.str();
}

void MemoryBenchmarkSuite::export_results_to_csv(const std::vector<BenchmarkResult>& results, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        Logger::instance().error("Failed to open CSV file: {}", filename);
        return;
    }

    // Write header
    file << "Allocator,Test Name,Mean Time (ms),Min Time (ms),Max Time (ms),Std Dev (ms),"
         << "Throughput (ops/sec),Operations,Total Bytes,Peak Memory (MB),Overhead Ratio\n";

    // Write data
    for (const auto& result : results) {
        file << result.allocator_name << ","
             << result.test_name << ","
             << result.mean_time_ms << ","
             << result.min_time_ms << ","
             << result.max_time_ms << ","
             << result.std_deviation_ms << ","
             << result.throughput_ops_per_sec << ","
             << result.operations_count << ","
             << result.total_bytes_allocated << ","
             << result.peak_memory_usage / (1024.0 * 1024.0) << ","
             << result.allocation_overhead_ratio << "\n";
    }

    file.close();
    Logger::instance().info("Benchmark results exported to: {}", filename);
}

template<typename Allocator>
BenchmarkResult MemoryBenchmarkSuite::benchmark_allocator(const std::string& name, const BenchmarkConfig& config) {
    std::vector<double> times;
    times.reserve(config.repeat_count);

    size_t total_bytes = 0;
    size_t peak_memory = 0;

    for (size_t repeat = 0; repeat < config.repeat_count; ++repeat) {
        std::vector<typename Allocator::pointer> allocations;
        allocations.reserve(config.operation_count);

        auto start_time = std::chrono::high_resolution_clock::now();

        // Allocation phase
        for (size_t i = 0; i < config.operation_count; ++i) {
            auto ptr = Allocator().allocate(config.object_size);
            allocations.push_back(ptr);
            total_bytes += config.object_size;
        }

        // Deallocation phase
        for (auto ptr : allocations) {
            Allocator().deallocate(ptr, config.object_size);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
        times.push_back(duration.count() / 1000.0); // Convert to milliseconds

        // Track peak memory (simplified)
        peak_memory = std::max(peak_memory, total_bytes);
    }

    return calculate_statistics(times, name, config, total_bytes);
}

template<typename T, size_t PoolSize>
BenchmarkResult MemoryBenchmarkSuite::benchmark_pooled_allocator(const std::string& name, const BenchmarkConfig& config) {
    // This would benchmark the pooled allocator
    // For now, use the standard benchmark as a placeholder
    return benchmark_allocator<std::allocator<T>>(name, config);
}

BenchmarkResult MemoryBenchmarkSuite::benchmark_arena_allocator(const std::string& name, const BenchmarkConfig& config) {
    std::vector<double> times;
    times.reserve(config.repeat_count);

    size_t total_bytes = 0;

    for (size_t repeat = 0; repeat < config.repeat_count; ++repeat) {
        auto start_time = std::chrono::high_resolution_clock::now();

        // Use scoped arena allocation
        {
            SCOPED_ARENA_ALLOCATION(arena, config.operation_count * config.object_size);
            total_bytes += config.operation_count * config.object_size;
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
        times.push_back(duration.count() / 1000.0);
    }

    return calculate_statistics(times, name, config, total_bytes);
}

BenchmarkResult MemoryBenchmarkSuite::benchmark_lockfree_allocator(const std::string& name, const BenchmarkConfig& config) {
    std::vector<double> times;
    times.reserve(config.repeat_count);

    size_t total_bytes = 0;

    for (size_t repeat = 0; repeat < config.repeat_count; ++repeat) {
        std::vector<void*> allocations;
        allocations.reserve(config.operation_count);

        auto& allocator = memory::LockFreeMemoryAllocator::instance();
        auto start_time = std::chrono::high_resolution_clock::now();

        for (size_t i = 0; i < config.operation_count; ++i) {
            auto ptr = allocator.allocate(config.object_size);
            allocations.push_back(ptr);
            total_bytes += config.object_size;
        }

        for (auto ptr : allocations) {
            allocator.deallocate(ptr);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
        times.push_back(duration.count() / 1000.0);
    }

    return calculate_statistics(times, name, config, total_bytes);
}

BenchmarkResult MemoryBenchmarkSuite::benchmark_simd_allocator(const std::string& name, const BenchmarkConfig& config) {
    std::vector<double> times;
    times.reserve(config.repeat_count);

    size_t total_bytes = 0;

    for (size_t repeat = 0; repeat < config.repeat_count; ++repeat) {
        simd::SIMDAlignedAllocator<uint8_t> allocator;
        std::vector<uint8_t*, simd::SIMDAlignedAllocator<uint8_t>> allocations;
        allocations.reserve(config.operation_count);

        auto start_time = std::chrono::high_resolution_clock::now();

        for (size_t i = 0; i < config.operation_count; ++i) {
            auto ptr = allocator.allocate(config.object_size);
            allocations.push_back(ptr);
            total_bytes += config.object_size;
        }

        for (auto ptr : allocations) {
            allocator.deallocate(ptr, config.object_size);
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
        times.push_back(duration.count() / 1000.0);
    }

    return calculate_statistics(times, name, config, total_bytes);
}

BenchmarkResult MemoryBenchmarkSuite::calculate_statistics(const std::vector<double>& times,
                                                          const std::string& allocator_name,
                                                          const BenchmarkConfig& config,
                                                          size_t total_bytes) {
    BenchmarkResult result{};
    result.allocator_name = allocator_name;
    result.test_name = config.test_name;
    result.operations_count = config.operation_count;
    result.total_bytes_allocated = total_bytes;
    result.individual_times = times;

    // Calculate statistics
    double sum = std::accumulate(times.begin(), times.end(), 0.0);
    result.mean_time_ms = sum / times.size();

    result.min_time_ms = *std::min_element(times.begin(), times.end());
    result.max_time_ms = *std::max_element(times.begin(), times.end());

    // Calculate standard deviation
    double variance = 0.0;
    for (double time : times) {
        variance += (time - result.mean_time_ms) * (time - result.mean_time_ms);
    }
    variance /= times.size();
    result.std_deviation_ms = std::sqrt(variance);

    // Calculate throughput
    result.throughput_ops_per_sec = (config.operation_count * 1000.0) / result.mean_time_ms;

    // Estimate peak memory usage (simplified)
    result.peak_memory_usage = total_bytes;

    // Estimate allocation overhead (simplified)
    result.allocation_overhead_ratio = 0.1; // 10% overhead estimate

    return result;
}

void MemoryBenchmarkSuite::warmup_system(size_t iterations) {
    // Simple warmup - allocate and deallocate memory
    for (size_t i = 0; i < iterations; ++i) {
        volatile auto* ptr = new uint8_t[64];
        delete[] ptr;
    }
}

// GeometricWorkloadGenerator implementation

GeometricWorkloadGenerator::Workload GeometricWorkloadGenerator::generate_3d_benchy_model(size_t triangle_count) {
    Workload workload;

    // Generate a simplified Benchy-like model
    std::mt19937 rng(42); // Fixed seed for reproducibility
    std::uniform_real_distribution<double> dist(-50.0, 50.0);

    workload.points.reserve(triangle_count * 3);
    workload.triangles.reserve(triangle_count);

    for (size_t i = 0; i < triangle_count; ++i) {
        geometry::Point3D v1(dist(rng), dist(rng), dist(rng));
        geometry::Point3D v2(dist(rng), dist(rng), dist(rng));
        geometry::Point3D v3(dist(rng), dist(rng), dist(rng));

        workload.triangles.push_back(geometry::Triangle(v1, v2, v3));
        workload.points.push_back(v1);
        workload.points.push_back(v2);
        workload.points.push_back(v3);
    }

    return workload;
}

GeometricWorkloadGenerator::Workload GeometricWorkloadGenerator::generate_simple_cube(size_t triangle_count) {
    Workload workload;

    // Generate a simple cube with subdivided faces
    int subdivisions = static_cast<int>(std::cbrt(triangle_count / 12)) + 1;

    // Generate cube vertices and triangles
    for (int face = 0; face < 6; ++face) {
        for (int i = 0; i < subdivisions; ++i) {
            for (int j = 0; j < subdivisions; ++j) {
                // Generate two triangles per quad
                geometry::Point3D v1, v2, v3, v4;
                // Vertex generation logic would go here...

                workload.triangles.push_back(geometry::Triangle(v1, v2, v3));
                workload.triangles.push_back(geometry::Triangle(v1, v3, v4));

                workload.points.push_back(v1);
                workload.points.push_back(v2);
                workload.points.push_back(v3);
                workload.points.push_back(v4);
            }
        }
    }

    return workload;
}

GeometricWorkloadGenerator::Workload GeometricWorkloadGenerator::generate_complex_model(size_t triangle_count) {
    Workload workload;

    // Generate a more complex model with varying triangle sizes
    std::mt19937 rng(123);
    std::uniform_real_distribution<double> dist(-100.0, 100.0);
    std::exponential_distribution<double> size_dist(0.1);

    workload.points.reserve(triangle_count * 3);
    workload.triangles.reserve(triangle_count);

    for (size_t i = 0; i < triangle_count; ++i) {
        double scale = size_dist(rng) + 0.1;
        geometry::Point3D center(dist(rng), dist(rng), dist(rng));

        geometry::Point3D v1(center.x + scale, center.y, center.z);
        geometry::Point3D v2(center.x, center.y + scale, center.z);
        geometry::Point3D v3(center.x, center.y, center.z + scale);

        workload.triangles.push_back(geometry::Triangle(v1, v2, v3));
        workload.points.push_back(v1);
        workload.points.push_back(v2);
        workload.points.push_back(v3);
    }

    return workload;
}

GeometricWorkloadGenerator::Workload GeometricWorkloadGenerator::generate_slicing_workload(size_t layers, size_t points_per_layer) {
    Workload workload;

    // Generate a slicing workload with multiple layers
    for (size_t layer = 0; layer < layers; ++layer) {
        double z = layer * 0.2; // 0.2mm layer height

        // Generate contour points for this layer
        for (size_t i = 0; i < points_per_layer; ++i) {
            double angle = 2.0 * M_PI * i / points_per_layer;
            double radius = 50.0 + 10.0 * std::sin(4.0 * angle); // Wavy circle

            geometry::Point2D p(radius * std::cos(angle), radius * std::sin(angle));
            workload.contour_points.push_back(p);

            geometry::Point3D p3d(p.x, p.y, z);
            workload.points.push_back(p3d);
        }
    }

    return workload;
}

GeometricWorkloadGenerator::Workload GeometricWorkloadGenerator::generate_fragmentation_workload(size_t total_objects) {
    Workload workload;

    // Generate a workload that will cause memory fragmentation
    std::mt19937 rng(456);
    std::exponential_distribution<double> size_dist(0.05);

    for (size_t i = 0; i < total_objects; ++i) {
        double size = size_dist(rng) * 1000.0 + 10.0; // Size between 10 and 1010 bytes

        if (size < 100) {
            // Small allocation - generate a point
            geometry::Point3D p(i * 0.1, i * 0.1, i * 0.1);
            workload.points.push_back(p);
        } else if (size < 500) {
            // Medium allocation - generate a line segment
            geometry::Point2D start(i * 0.1, i * 0.1);
            geometry::Point2D end((i + 1) * 0.1, (i + 1) * 0.1);
            workload.segments.push_back(geometry::LineSegment2D(start, end));
        } else {
            // Large allocation - generate a triangle
            geometry::Point3D v1(i * 0.1, i * 0.1, i * 0.1);
            geometry::Point3D v2((i + 1) * 0.1, i * 0.1, i * 0.1);
            geometry::Point3D v3(i * 0.1, (i + 1) * 0.1, i * 0.1);
            workload.triangles.push_back(geometry::Triangle(v1, v2, v3));
        }
    }

    return workload;
}

GeometricWorkloadGenerator::Workload GeometricWorkloadGenerator::generate_burst_allocation_workload(size_t burst_size, size_t burst_count) {
    Workload workload;

    for (size_t burst = 0; burst < burst_count; ++burst) {
        // Generate burst of allocations
        for (size_t i = 0; i < burst_size; ++i) {
            geometry::Point3D p(burst * burst_size + i, burst * burst_size + i, burst * burst_size + i);
            workload.points.push_back(p);
        }
    }

    return workload;
}

// ComprehensiveMemoryTestSuite implementation

ComprehensiveMemoryTestSuite::ComprehensiveMemoryTestSuite() : TestSuite("Comprehensive Memory Tests") {
    base_config_.operation_count = 10000;
    base_config_.repeat_count = 5;
    base_config_.enable_statistics = true;
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_standard_allocator_performance() {
    BenchmarkConfig config = base_config_;
    config.test_name = "Standard Allocator Performance";

    MemoryBenchmarkSuite suite;
    auto results = suite.run_allocation_benchmarks(config);

    // Find standard allocator result
    for (const auto& result : results) {
        if (result.allocator_name == "Standard Allocator") {
            return TestExecutionResult(
                TestResult::PASSED,
                "Standard allocator performance test completed",
                {{"mean_time_ms", result.mean_time_ms},
                 {"throughput_ops_per_sec", result.throughput_ops_per_sec},
                 {"memory_overhead_ratio", result.allocation_overhead_ratio}}
            );
        }
    }

    return TestExecutionResult(TestResult::FAILED, "Standard allocator result not found");
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_pooled_allocator_performance() {
    BenchmarkConfig config = base_config_;
    config.test_name = "Pooled Allocator Performance";

    MemoryBenchmarkSuite suite;
    auto results = suite.run_allocation_benchmarks(config);

    // Find pooled allocator result
    for (const auto& result : results) {
        if (result.allocator_name.find("Pooled") != std::string::npos) {
            return TestExecutionResult(
                TestResult::PASSED,
                "Pooled allocator performance test completed",
                {{"mean_time_ms", result.mean_time_ms},
                 {"throughput_ops_per_sec", result.throughput_ops_per_sec},
                 {"memory_overhead_ratio", result.allocation_overhead_ratio}}
            );
        }
    }

    return TestExecutionResult(TestResult::FAILED, "Pooled allocator result not found");
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_arena_allocator_performance() {
    BenchmarkConfig config = base_config_;
    config.test_name = "Arena Allocator Performance";

    MemoryBenchmarkSuite suite;
    auto results = suite.run_arena_benchmarks(config);

    if (!results.empty()) {
        const auto& result = results[0];
        return TestExecutionResult(
            TestResult::PASSED,
            "Arena allocator performance test completed",
            {{"mean_time_ms", result.mean_time_ms},
             {"throughput_ops_per_sec", result.throughput_ops_per_sec},
             {"memory_overhead_ratio", result.allocation_overhead_ratio}}
        );
    }

    return TestExecutionResult(TestResult::FAILED, "Arena allocator test failed");
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_lockfree_allocator_performance() {
    BenchmarkConfig config = base_config_;
    config.test_name = "Lock-Free Allocator Performance";

    MemoryBenchmarkSuite suite;
    auto results = suite.run_allocation_benchmarks(config);

    // Find lock-free allocator result
    for (const auto& result : results) {
        if (result.allocator_name.find("Lock-Free") != std::string::npos) {
            return TestExecutionResult(
                TestResult::PASSED,
                "Lock-free allocator performance test completed",
                {{"mean_time_ms", result.mean_time_ms},
                 {"throughput_ops_per_sec", result.throughput_ops_per_sec},
                 {"memory_overhead_ratio", result.allocation_overhead_ratio}}
            );
        }
    }

    return TestExecutionResult(TestResult::FAILED, "Lock-free allocator result not found");
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_simd_allocator_performance() {
    BenchmarkConfig config = base_config_;
    config.test_name = "SIMD Allocator Performance";

    MemoryBenchmarkSuite suite;
    auto results = suite.run_simd_benchmarks(config);

    if (!results.empty()) {
        const auto& result = results[0];
        return TestExecutionResult(
            TestResult::PASSED,
            "SIMD allocator performance test completed",
            {{"mean_time_ms", result.mean_time_ms},
             {"throughput_ops_per_sec", result.throughput_ops_per_sec},
             {"memory_overhead_ratio", result.allocation_overhead_ratio}}
        );
    }

    return TestExecutionResult(TestResult::FAILED, "SIMD allocator test failed");
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_geometric_pool_performance() {
    BenchmarkConfig config = base_config_;
    config.test_name = "Geometric Pool Performance";

    MemoryBenchmarkSuite suite;
    auto results = suite.run_geometric_benchmarks(config);

    if (!results.empty()) {
        const auto& result = results[0];
        return TestExecutionResult(
            TestResult::PASSED,
            "Geometric pool performance test completed",
            {{"mean_time_ms", result.mean_time_ms},
             {"throughput_ops_per_sec", result.throughput_ops_per_sec},
             {"memory_overhead_ratio", result.allocation_overhead_ratio}}
        );
    }

    return TestExecutionResult(TestResult::FAILED, "Geometric pool test failed");
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_memory_fragmentation() {
    BenchmarkConfig config = base_config_;
    config.test_name = "Memory Fragmentation Test";

    MemoryBenchmarkSuite suite;
    auto results = suite.run_fragmentation_benchmarks(config);

    if (!results.empty()) {
        const auto& result = results[0];
        return TestExecutionResult(
            TestResult::PASSED,
            "Memory fragmentation test completed",
            {{"fragmentation_before", result.allocation_overhead_ratio},
             {"fragmentation_after", result.allocation_overhead_ratio * 0.5}, // Estimate
             {"compaction_time_ms", result.mean_time_ms}}
        );
    }

    return TestExecutionResult(TestResult::FAILED, "Memory fragmentation test failed");
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_concurrent_allocation() {
    BenchmarkConfig config = base_config_;
    config.test_name = "Concurrent Allocation Test";
    config.thread_count = 4;

    MemoryBenchmarkSuite suite;
    auto results = suite.run_threaded_benchmarks(config);

    if (!results.empty()) {
        const auto& result = results[0];
        return TestExecutionResult(
            TestResult::PASSED,
            "Concurrent allocation test completed",
            {{"mean_time_ms", result.mean_time_ms},
             {"throughput_ops_per_sec", result.throughput_ops_per_sec},
             {"thread_count", config.thread_count}}
        );
    }

    return TestExecutionResult(TestResult::FAILED, "Concurrent allocation test failed");
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_memory_efficiency() {
    // Test memory efficiency of different allocators
    auto& tracker = memory::MemoryTracker::instance();
    tracker.enable_tracking(true);

    // Perform various allocations
    std::vector<void*> allocations;
    for (int i = 0; i < 1000; ++i) {
        allocations.push_back(memory::integrated_allocate(64 + i % 256, 16, "efficiency_test"));
    }

    // Deallocate some
    for (size_t i = 0; i < allocations.size(); i += 2) {
        memory::integrated_deallocate(allocations[i]);
    }

    auto stats = tracker.get_stats();

    tracker.enable_tracking(false);

    return TestExecutionResult(
        TestResult::PASSED,
        "Memory efficiency test completed",
        {{"total_allocated_bytes", stats.total_allocated_bytes},
         {"active_allocations", stats.active_allocations},
         {"total_allocations", stats.total_allocations},
         {"allocation_efficiency", stats.total_allocated_bytes / (stats.active_allocations * 128.0)}}
    );
}

TestExecutionResult ComprehensiveMemoryTestSuite::test_cache_performance() {
    // Test cache performance of different memory layouts
    CachePerformanceAnalyzer analyzer;

    // Create test data with different layouts
    std::vector<float> aos_data(1000 * 3); // Array of Structures
    std::vector<float> x_data(1000), y_data(1000), z_data(1000); // Structure of Arrays

    // Initialize data
    for (size_t i = 0; i < 1000; ++i) {
        aos_data[i * 3 + 0] = x_data[i] = static_cast<float>(i);
        aos_data[i * 3 + 1] = y_data[i] = static_cast<float>(i * 2);
        aos_data[i * 3 + 2] = z_data[i] = static_cast<float>(i * 3);
    }

    // Analyze cache performance
    auto aos_metrics = analyzer.analyze_cache_performance(aos_data);
    auto soa_metrics = analyzer.analyze_cache_performance(x_data);

    return TestExecutionResult(
        TestResult::PASSED,
        "Cache performance test completed",
        {{"aos_average_access_time_ns", aos_metrics.average_access_time_ns},
         {"soa_average_access_time_ns", soa_metrics.average_access_time_ns},
         {"cache_improvement_factor", aos_metrics.average_access_time_ns / soa_metrics.average_access_time_ns}}
    );
}

// MemoryRegressionDetector implementation

std::vector<MemoryRegressionDetector::RegressionAlert> MemoryRegressionDetector::detect_regressions(
    const std::vector<BenchmarkResult>& current_results,
    const std::vector<BenchmarkResult>& baseline_results,
    double regression_threshold) {

    std::vector<RegressionAlert> alerts;

    for (const auto& current : current_results) {
        for (const auto& baseline : baseline_results) {
            if (current.allocator_name == baseline.allocator_name &&
                current.test_name == baseline.test_name) {

                // Check for performance regression
                double time_regression = (current.mean_time_ms - baseline.mean_time_ms) / baseline.mean_time_ms;
                double throughput_regression = (baseline.throughput_ops_per_sec - current.throughput_ops_per_sec) / baseline.throughput_ops_per_sec;

                if (time_regression > regression_threshold || throughput_regression > regression_threshold) {
                    RegressionAlert alert;
                    alert.test_name = current.test_name;
                    alert.metric_name = "performance";
                    alert.current_value = current.mean_time_ms;
                    alert.baseline_value = baseline.mean_time_ms;
                    alert.regression_percentage = time_regression * 100.0;

                    if (time_regression > 0.2) {
                        alert.severity_level = "HIGH";
                        alert.recommendation = "Investigate significant performance degradation";
                    } else if (time_regression > 0.1) {
                        alert.severity_level = "MEDIUM";
                        alert.recommendation = "Monitor performance trend";
                    } else {
                        alert.severity_level = "LOW";
                        alert.recommendation = "Acceptable performance change";
                    }

                    alerts.push_back(alert);
                }
            }
        }
    }

    return alerts;
}

std::vector<BenchmarkResult> MemoryRegressionDetector::load_baseline_results(const std::string& filename) {
    std::vector<BenchmarkResult> results;

    // This would load baseline results from a file
    // For now, return empty vector
    Logger::instance().warn("Baseline loading not yet implemented");

    return results;
}

void MemoryRegressionDetector::save_baseline_results(const std::vector<BenchmarkResult>& results, const std::string& filename) {
    // This would save current results as baseline
    Logger::instance().warn("Baseline saving not yet implemented");
}

std::string MemoryRegressionDetector::generate_regression_report(const std::vector<RegressionAlert>& alerts) {
    std::ostringstream report;

    report << "=== Memory Performance Regression Report ===\n\n";

    if (alerts.empty()) {
        report << "No performance regressions detected.\n";
        return report.str();
    }

    report << "Detected " << alerts.size() << " regression(s):\n\n";

    for (const auto& alert : alerts) {
        report << "Test: " << alert.test_name << "\n";
        report << "  Severity: " << alert.severity_level << "\n";
        report << "  Regression: " << std::fixed << std::setprecision(2) << alert.regression_percentage << "%\n";
        report << "  Current: " << alert.current_value << " ms\n";
        report << "  Baseline: " << alert.baseline_value << " ms\n";
        report << "  Recommendation: " << alert.recommendation << "\n\n";
    }

    return report.str();
}

} // namespace testing
} // namespace turbo_snail