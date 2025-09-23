/**
 * @file memory_benchmarks.hpp
 * @brief Comprehensive memory performance benchmarks and optimization analysis
 *
 * This file provides benchmarks for evaluating the performance of the advanced
 * memory management system and comparing it against standard allocators.
 */

#pragma once

#include "../utils/advanced_memory_allocator.hpp"
#include "../utils/lockfree_memory_allocator.hpp"
#include "../utils/simd_memory_alignment.hpp"
#include "../engine/performance/geometric_memory_pools_optimized.hpp"
#include "../utils/slicing_arena_allocator.hpp"
#include "testing_framework.hpp"
#include <chrono>
#include <vector>
#include <memory>
#include <random>
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace testing {

/**
 * @brief Memory benchmark configuration
 */
struct BenchmarkConfig {
    size_t operation_count = 100000;        // Number of operations to benchmark
    size_t object_size = 64;               // Size of objects to allocate
    size_t thread_count = 1;               // Number of threads for concurrent tests
    bool enable_statistics = true;          // Enable detailed statistics collection
    size_t warmup_iterations = 1000;       // Warmup iterations before benchmark
    size_t repeat_count = 5;                // Number of times to repeat each test
    std::string test_name;                 // Name of the benchmark test
};

/**
 * @brief Benchmark result statistics
 */
struct BenchmarkResult {
    std::string allocator_name;
    std::string test_name;
    double mean_time_ms;
    double min_time_ms;
    double max_time_ms;
    double std_deviation_ms;
    double throughput_ops_per_sec;
    size_t operations_count;
    size_t total_bytes_allocated;
    size_t peak_memory_usage;
    double allocation_overhead_ratio;
    std::vector<double> individual_times;
    std::string additional_metrics;
};

/**
 * @brief Memory allocation benchmark suite
 */
class MemoryBenchmarkSuite {
public:
    MemoryBenchmarkSuite() = default;
    ~MemoryBenchmarkSuite() = default;

    /**
     * @brief Run comprehensive memory allocation benchmarks
     */
    std::vector<BenchmarkResult> run_allocation_benchmarks(const BenchmarkConfig& config);

    /**
     * @brief Run geometric object allocation benchmarks
     */
    std::vector<BenchmarkResult> run_geometric_benchmarks(const BenchmarkConfig& config);

    /**
     * @brief Run multi-threaded allocation benchmarks
     */
    std::vector<BenchmarkResult> run_threaded_benchmarks(const BenchmarkConfig& config);

    /**
     * @brief Run arena allocation benchmarks
     */
    std::vector<BenchmarkResult> run_arena_benchmarks(const BenchmarkConfig& config);

    /**
     * @brief Run SIMD allocation benchmarks
     */
    std::vector<BenchmarkResult> run_simd_benchmarks(const BenchmarkConfig& config);

    /**
     * @brief Run memory fragmentation benchmarks
     */
    std::vector<BenchmarkResult> run_fragmentation_benchmarks(const BenchmarkConfig& config);

    /**
     * @brief Compare different allocators and generate report
     */
    std::string generate_comparison_report(const std::vector<BenchmarkResult>& results);

    /**
     * @brief Export results to CSV format
     */
    void export_results_to_csv(const std::vector<BenchmarkResult>& results, const std::string& filename);

private:
    template<typename Allocator>
    BenchmarkResult benchmark_allocator(const std::string& name, const BenchmarkConfig& config);

    template<typename T, size_t PoolSize>
    BenchmarkResult benchmark_pooled_allocator(const std::string& name, const BenchmarkConfig& config);

    BenchmarkResult benchmark_arena_allocator(const std::string& name, const BenchmarkConfig& config);
    BenchmarkResult benchmark_lockfree_allocator(const std::string& name, const BenchmarkConfig& config);
    BenchmarkResult benchmark_simd_allocator(const std::string& name, const BenchmarkConfig& config);

    // Helper methods
    BenchmarkResult calculate_statistics(const std::vector<double>& times, const std::string& allocator_name,
                                       const BenchmarkConfig& config, size_t total_bytes);
    void warmup_system(size_t iterations);
    void measure_memory_usage(size_t& current_usage, size_t& peak_usage);
};

/**
 * @brief Geometric workload generator for realistic benchmarks
 */
class GeometricWorkloadGenerator {
public:
    struct Workload {
        std::vector<geometry::Point3D> points;
        std::vector<geometry::Triangle> triangles;
        std::vector<geometry::Point2D> contour_points;
        std::vector<geometry::LineSegment2D> segments;
    };

    /**
     * @brief Generate realistic 3D model workload
     */
    static Workload generate_3d_benchy_model(size_t triangle_count = 200000);
    static Workload generate_simple_cube(size_t triangle_count = 12);
    static Workload generate_complex_model(size_t triangle_count = 50000);
    static Workload generate_slicing_workload(size_t layers = 100, size_t points_per_layer = 1000);

    /**
     * @brief Generate workload with specific memory patterns
     */
    static Workload generate_fragmentation_workload(size_t total_objects = 10000);
    static Workload generate_burst_allocation_workload(size_t burst_size = 1000, size_t burst_count = 100);
};

/**
 * @brief Memory overhead and efficiency analyzer
 */
class MemoryEfficiencyAnalyzer {
public:
    struct EfficiencyMetrics {
        double allocation_overhead_ratio;      // Overhead / total allocated
        double memory_efficiency_ratio;        // Useful data / total allocated
        double fragmentation_ratio;            // Fragmented / total allocated
        double cache_hit_rate;                // Cache hit percentage
        double allocation_success_rate;         // Successful allocations / total attempts
        size_t average_allocation_time_ns;    // Average time per allocation
        size_t average_deallocation_time_ns;  // Average time per deallocation
        size_t peak_working_set_size;         // Peak memory usage
        size_t total_system_memory_used;      // Total system memory used
    };

    /**
     * @brief Analyze memory efficiency of an allocator
     */
    template<typename Allocator>
    static EfficiencyMetrics analyze_efficiency(const BenchmarkConfig& config);

    /**
     * @brief Compare efficiency between allocators
     */
    static std::string generate_efficiency_comparison(
        const std::vector<std::pair<std::string, EfficiencyMetrics>>& metrics);

    /**
     * @brief Generate recommendations based on efficiency analysis
     */
    static std::string generate_optimization_recommendations(const EfficiencyMetrics& metrics);
};

/**
 * @brief Real-world memory usage simulator
 */
class MemoryUsageSimulator {
public:
    struct SimulationScenario {
        std::string name;
        std::vector<std::pair<size_t, size_t>> allocation_pattern; // (size, count) pairs
        size_t total_memory_requirement;
        double fragmentation_probability;
        size_t concurrent_threads;
        bool mixed_allocation_sizes;
    };

    /**
     * @brief Predefined simulation scenarios
     */
    static SimulationScenario small_model_slicing();
    static SimulationScenario large_model_slicing();
    static SimulationScenario multi_material_printing();
    static SimulationScenario batch_processing();
    static SimulationScenario real_time_monitoring();

    /**
     * @brief Run memory usage simulation
     */
    template<typename Allocator>
    static BenchmarkResult run_simulation(const SimulationScenario& scenario);

    /**
     * @brief Generate memory usage heat map
     */
    static std::string generate_memory_heatmap(const std::vector<BenchmarkResult>& results);
};

/**
 * @brief Cache performance analyzer
 */
class CachePerformanceAnalyzer {
public:
    struct CacheMetrics {
        double l1_hit_rate;
        double l2_hit_rate;
        double l3_hit_rate;
        double cache_miss_penalty_cycles;
        double average_access_time_ns;
        size_t cache_line_utilization;
        size_t prefetch_efficiency;
    };

    /**
     * @brief Analyze cache performance of memory access patterns
     */
    template<typename T>
    static CacheMetrics analyze_cache_performance(const std::vector<T>& data);

    /**
     * @brief Generate cache optimization recommendations
     */
    static std::string generate_cache_optimization_recommendations(const CacheMetrics& metrics);
};

/**
 * @brief Comprehensive memory test suite
 */
class ComprehensiveMemoryTestSuite : public TestSuite {
public:
    ComprehensiveMemoryTestSuite();

    TestExecutionResult test_standard_allocator_performance();
    TestExecutionResult test_pooled_allocator_performance();
    TestExecutionResult test_arena_allocator_performance();
    TestExecutionResult test_lockfree_allocator_performance();
    TestExecutionResult test_simd_allocator_performance();
    TestExecutionResult test_geometric_pool_performance();
    TestExecutionResult test_memory_fragmentation();
    TestExecutionResult test_concurrent_allocation();
    TestExecutionResult test_memory_efficiency();
    TestExecutionResult test_cache_performance();

private:
    BenchmarkConfig base_config_;
    MemoryBenchmarkSuite benchmark_suite_;
};

/**
 * @brief Performance regression detector
 */
class MemoryRegressionDetector {
public:
    struct RegressionAlert {
        std::string test_name;
        std::string metric_name;
        double current_value;
        double baseline_value;
        double regression_percentage;
        std::string severity_level;
        std::string recommendation;
    };

    /**
     * @brief Detect performance regressions compared to baseline
     */
    static std::vector<RegressionAlert> detect_regressions(
        const std::vector<BenchmarkResult>& current_results,
        const std::vector<BenchmarkResult>& baseline_results,
        double regression_threshold = 0.1); // 10% threshold

    /**
     * @brief Load baseline results from file
     */
    static std::vector<BenchmarkResult> load_baseline_results(const std::string& filename);

    /**
     * @brief Save current results as new baseline
     */
    static void save_baseline_results(const std::vector<BenchmarkResult>& results, const std::string& filename);

    /**
     * @brief Generate regression report
     */
    static std::string generate_regression_report(const std::vector<RegressionAlert>& alerts);
};

// Convenience functions for running benchmarks

/**
 * @brief Run quick memory benchmark with default settings
 */
inline std::vector<BenchmarkResult> run_quick_memory_benchmark() {
    BenchmarkConfig config;
    config.operation_count = 10000;
    config.test_name = "Quick Benchmark";

    MemoryBenchmarkSuite suite;
    return suite.run_allocation_benchmarks(config);
}

/**
 * @brief Run comprehensive memory benchmark analysis
 */
inline std::string run_comprehensive_memory_analysis() {
    BenchmarkConfig config;
    config.operation_count = 100000;
    config.thread_count = 4;
    config.repeat_count = 10;
    config.test_name = "Comprehensive Analysis";

    MemoryBenchmarkSuite suite;

    std::vector<BenchmarkResult> all_results;

    auto alloc_results = suite.run_allocation_benchmarks(config);
    auto geom_results = suite.run_geometric_benchmarks(config);
    auto threaded_results = suite.run_threaded_benchmarks(config);
    auto arena_results = suite.run_arena_benchmarks(config);
    auto simd_results = suite.run_simd_benchmarks(config);

    all_results.insert(all_results.end(), alloc_results.begin(), alloc_results.end());
    all_results.insert(all_results.end(), geom_results.begin(), geom_results.end());
    all_results.insert(all_results.end(), threaded_results.begin(), threaded_results.end());
    all_results.insert(all_results.end(), arena_results.begin(), arena_results.end());
    all_results.insert(all_results.end(), simd_results.begin(), simd_results.end());

    return suite.generate_comparison_report(all_results);
}

/**
 * @brief Benchmark macro for quick testing
 */
#define BENCHMARK_ALLOCATOR(Allocator, Name, Count) \
    do { \
        BenchmarkConfig config; \
        config.operation_count = Count; \
        config.test_name = Name; \
        MemoryBenchmarkSuite suite; \
        auto result = suite.benchmark_allocator<Allocator>(Name, config); \
        std::cout << Name << ": " << result.mean_time_ms << "ms, " \
                  << result.throughput_ops_per_sec << " ops/sec" << std::endl; \
    } while(0)

} // namespace testing
} // namespace turbo_snail