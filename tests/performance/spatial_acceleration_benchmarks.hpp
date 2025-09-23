/**
 * @file spatial_acceleration_benchmarks.hpp
 * @brief Comprehensive benchmarks for spatial acceleration structures
 */

#pragma once

#include "../../engine/performance/acceleration_integration.hpp"
#include "../../engine/geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <chrono>
#include <functional>

namespace turbo_snail {
namespace benchmarks {

/**
 * @brief Benchmark configuration
 */
struct BenchmarkConfig {
    bool enable_construction_benchmarks = true;
    bool enable_query_benchmarks = true;
    bool enable_memory_benchmarks = true;
    bool enable_comparison_benchmarks = true;
    bool enable_scalability_benchmarks = true;
    bool enable_real_workload_simulation = true;

    size_t min_mesh_size = 1000;
    size_t max_mesh_size = 1000000;
    size_t mesh_size_step = 10000;
    size_t num_repetitions = 5;
    size_t warmup_runs = 2;

    bool detailed_timing = true;
    bool memory_profiling = true;
    bool cache_analysis = true;
    bool thread_scaling_analysis = true;

    std::string output_file = "spatial_acceleration_benchmarks.json";
    bool export_json = true;
    bool export_csv = true;
};

/**
 * @brief Benchmark result for a single test
 */
struct BenchmarkResult {
    std::string test_name;
    std::string acceleration_strategy;
    size_t mesh_size;
    size_t num_queries;
    double construction_time_ms;
    double query_time_ms;
    double total_time_ms;
    size_t memory_usage_mb;
    double speedup_factor;
    double hit_rate;
    double cache_hit_rate;
    size_t threads_used;
    double parallel_efficiency;
    std::chrono::high_resolution_clock::time_point timestamp;
};

/**
 * @brief Benchmark category
 */
enum class BenchmarkCategory {
    CONSTRUCTION,      // Structure construction time
    RAY_CASTING,       // Ray casting performance
    NEAREST_NEIGHBOR,  // Nearest neighbor search
    MESH_PLANE_INTERSECTION,  // Mesh-plane intersection
    COLLISION_DETECTION,      // Collision detection
    MEMORY_USAGE,      // Memory efficiency
    SCALABILITY,       // Performance scaling
    REAL_WORKLOAD      // Real-world workload simulation
};

/**
 * @brief Comprehensive spatial acceleration benchmark suite
 */
class SpatialAccelerationBenchmarkSuite {
public:
    /**
     * @brief Constructor
     */
    explicit SpatialAccelerationBenchmarkSuite(const BenchmarkConfig& config = BenchmarkConfig{});

    /**
     * @brief Run all benchmarks
     */
    void run_all_benchmarks();

    /**
     * @brief Run specific benchmark category
     */
    void run_benchmark_category(BenchmarkCategory category);

    /**
     * @brief Generate benchmark report
     */
    std::string generate_report() const;

    /**
     * @brief Export results to file
     */
    void export_results(const std::string& filename) const;

    /**
     * @brief Get benchmark results
     */
    const std::vector<BenchmarkResult>& get_results() const;

    /**
     * @brief Generate test meshes of various sizes and complexities
     */
    std::vector<geometry::Mesh> generate_test_meshes() const;

    /**
     * @brief Generate test queries for performance testing
     */
    std::vector<std::pair<geometry::Point3D, geometry::Point3D>> generate_ray_queries(
        const geometry::Mesh& mesh, size_t num_queries) const;

    std::vector<geometry::Point3D> generate_nearest_neighbor_queries(
        const geometry::Mesh& mesh, size_t num_queries) const;

    std::vector<double> generate_plane_heights(
        const geometry::Mesh& mesh, size_t num_planes) const;

private:
    BenchmarkConfig config_;
    std::vector<BenchmarkResult> results_;
    std::vector<geometry::Mesh> test_meshes_;

    /**
     * @brief Benchmark runners for each category
     */
    void run_construction_benchmarks();
    void run_ray_casting_benchmarks();
    void run_nearest_neighbor_benchmarks();
    void run_mesh_plane_intersection_benchmarks();
    void run_collision_detection_benchmarks();
    void run_memory_usage_benchmarks();
    void run_scalability_benchmarks();
    void run_real_workload_benchmarks();

    /**
     * @brief Helper functions for benchmark execution
     */
    template<typename Func>
    BenchmarkResult measure_performance(
        const std::string& test_name,
        const std::string& strategy,
        const geometry::Mesh& mesh,
        Func benchmark_function,
        size_t num_queries = 1);

    void run_comparison_test(
        const std::string& test_name,
        const geometry::Mesh& mesh,
        const std::function<void(performance::AccelerationStrategy)>& test_function);

    /**
     * @brief Mesh generation utilities
     */
    geometry::Mesh generate_cube_mesh(size_t subdivision_level) const;
    geometry::Mesh generate_sphere_mesh(size_t subdivision_level) const;
    geometry::Mesh generate_complex_mesh(size_t num_triangles) const;
    geometry::Mesh generate_realistic_mesh(size_t num_triangles) const;

    /**
     * @brief Analysis functions
     */
    void analyze_performance_characteristics();
    void generate_performance_recommendations();
    std::string format_memory_size(size_t bytes) const;
    std::string format_time_duration(double ms) const;

    /**
     * @brief Export functions
     */
    void export_json_results(const std::string& filename) const;
    void export_csv_results(const std::string& filename) const;
};

/**
 * @brief Real-world workload simulation for 3D printing scenarios
 */
class PrintingWorkloadSimulator {
public:
    /**
     * @brief Simulate layer generation workload
     */
    struct LayerGenerationWorkload {
        size_t num_layers;
        double layer_height;
        std::vector<double> layer_heights;
        double total_time_ms;
        size_t memory_usage_mb;
    };

    /**
     * @brief Simulate support generation workload
     */
    struct SupportGenerationWorkload {
        size_t num_support_points;
        double detection_time_ms;
        double generation_time_ms;
        double total_time_ms;
    };

    /**
     * @brief Run printing workload simulation
     */
    LayerGenerationWorkload simulate_layer_generation(
        const geometry::Mesh& mesh,
        performance::AccelerationStrategy strategy);

    SupportGenerationWorkload simulate_support_generation(
        const geometry::Mesh& mesh,
        performance::AccelerationStrategy strategy);

    /**
     * @brief Compare workload performance across strategies
     */
    std::string compare_workload_performance(
        const geometry::Mesh& mesh,
        const std::vector<performance::AccelerationStrategy>& strategies);
};

/**
 * @brief Performance regression testing
 */
class PerformanceRegressionTester {
public:
    /**
     * @brief Run regression tests against baseline performance
     */
    struct RegressionTestResult {
        std::string test_name;
        double baseline_time_ms;
        double current_time_ms;
        double performance_change_percent;
        bool is_regression;
        bool is_improvement;
        double threshold_percent;
    };

    /**
     * @brief Run regression tests
     */
    std::vector<RegressionTestResult> run_regression_tests(
        const std::string& baseline_file = "baseline_performance.json");

    /**
     * @brief Save current performance as baseline
     */
    void save_baseline(const std::string& filename = "baseline_performance.json");

    /**
     * @brief Check for performance regressions
     */
    bool has_regressions(const std::vector<RegressionTestResult>& results,
                        double threshold_percent = 10.0) const;

private:
    std::vector<BenchmarkResult> run_baseline_tests();
    std::vector<BenchmarkResult> load_baseline(const std::string& filename) const;
    void save_baseline_results(const std::vector<BenchmarkResult>& results,
                             const std::string& filename) const;
};

/**
 * @brief Memory usage profiler for spatial structures
 */
class MemoryProfiler {
public:
    /**
     * @brief Memory usage snapshot
     */
    struct MemorySnapshot {
        size_t total_memory_mb;
        size_t structure_memory_mb;
        size_t cache_memory_mb;
        size_t overhead_memory_mb;
        double memory_efficiency;
        std::vector<std::pair<std::string, size_t>> component_usage;
    };

    /**
     * @brief Profile memory usage of acceleration structure
     */
    MemorySnapshot profile_memory_usage(
        const geometry::Mesh& mesh,
        performance::AccelerationStrategy strategy);

    /**
     * @brief Compare memory usage across strategies
     */
    std::vector<MemorySnapshot> compare_memory_usage(
        const geometry::Mesh& mesh,
        const std::vector<performance::AccelerationStrategy>& strategies);

    /**
     * @brief Generate memory usage report
     */
    std::string generate_memory_report(const std::vector<MemorySnapshot>& snapshots) const;

private:
    size_t measure_process_memory() const;
    size_t estimate_structure_memory(const performance::AccelerationIntegration& integration) const;
};

/**
 * @brief Factory function to create benchmark suite
 */
std::unique_ptr<SpatialAccelerationBenchmarkSuite> create_benchmark_suite(
    const BenchmarkConfig& config = BenchmarkConfig{});

/**
 * @brief Quick performance test for integration validation
 */
struct QuickTestResult {
    bool all_tests_passed;
    double total_time_ms;
    std::vector<std::string> failed_tests;
    std::vector<std::string> performance_warnings;
};

QuickTestResult run_quick_performance_tests();

/**
 * @brief Benchmark runner convenience function
 */
void run_spatial_acceleration_benchmarks(
    const BenchmarkConfig& config = BenchmarkConfig{},
    const std::string& output_file = "spatial_acceleration_benchmarks.json");

} // namespace benchmarks
} // namespace turbo_snail