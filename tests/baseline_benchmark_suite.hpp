/**
 * @file baseline_benchmark_suite.hpp
 * @brief Comprehensive baseline benchmarking suite for TurboSnail performance validation
 * @author Performance Validation Team
 * @date September 2025
 */

#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <memory>
#include <fstream>
#include <filesystem>
#include "../testing_framework.hpp"
#include "../geometry/mesh.hpp"
#include "../config/print_config.hpp"
#include "../engine/gpu_slicer.hpp"

// Use nlohmann/json for JSON serialization
#include <nlohmann/json.hpp>
using json = nlohmann::json;

namespace turbo_snail {
namespace benchmarking {

/**
 * @brief Configuration for the benchmark suite
 */
struct BenchmarkConfig {
    std::string output_directory = "benchmark_results";
    int num_iterations = 5;
    bool enable_gpu_tests = true;
    bool enable_memory_profiling = true;
    bool generate_comparison_reports = true;
    std::string test_models_directory = "test_models";
    double regression_threshold_percent = 10.0;
};

/**
 * @brief Test model information
 */
struct TestModel {
    std::string name;
    std::string file_path;
    std::string file_format;
    size_t triangle_count;
    size_t file_size_bytes;
    bool is_synthetic;
};

/**
 * @brief Quality profile for slicing tests
 */
struct QualityProfile {
    std::string name;
    float layer_height;
    float nozzle_diameter;
    float print_speed;
};

/**
 * @brief Performance metrics for mesh loading
 */
struct MeshPerformanceMetrics {
    std::string model_name;
    size_t triangle_count;
    size_t file_size_bytes;
    std::string file_format;
    double mean_load_time_ms;
    double min_load_time_ms;
    double max_load_time_ms;
    double std_dev_load_time_ms;
    double mean_memory_usage_mb;
    double mean_cpu_usage_percent;
    double triangles_per_second;
};

/**
 * @brief Performance data point for algorithms
 */
struct PerformanceDataPoint {
    int input_size;
    double mean_execution_time_ms;
    double min_execution_time_ms;
    double max_execution_time_ms;
    double operations_per_second;
    std::string metadata;
};

/**
 * @brief Algorithm performance metrics
 */
struct AlgorithmPerformanceMetrics {
    std::string algorithm_name;
    std::string description;
    std::vector<PerformanceDataPoint> performance_data;
};

/**
 * @brief Core algorithm benchmark results
 */
struct CoreAlgorithmResults {
    AlgorithmPerformanceMetrics intersection_metrics;
    AlgorithmPerformanceMetrics perimeter_metrics;
    AlgorithmPerformanceMetrics infill_metrics;
    AlgorithmPerformanceMetrics layer_metrics;
};

/**
 * @brief Pipeline performance metrics
 */
struct PipelinePerformanceMetrics {
    std::string model_name;
    size_t triangle_count;
    std::string quality_profile;
    float layer_height_mm;
    double total_time_ms;
    double mesh_processing_time_ms;
    double layer_generation_time_ms;
    double path_generation_time_ms;
    size_t layers_generated;
    double layers_per_second;
    bool success;
};

/**
 * @brief Slicing pipeline benchmark results
 */
struct SlicingPipelineResults {
    std::vector<PipelinePerformanceMetrics> pipeline_results;
};

/**
 * @brief GPU performance metrics
 */
struct GPUPerformanceMetrics {
    std::string model_name;
    size_t triangle_count;
    double cpu_time_ms;
    double gpu_time_ms;
    double speedup_factor;
    double gpu_utilization_percent;
};

/**
 * @brief GPU acceleration benchmark results
 */
struct GPUAccelerationResults {
    bool gpu_available;
    std::string gpu_info;
    std::vector<GPUPerformanceMetrics> model_metrics;
};

/**
 * @brief Memory performance metrics
 */
struct MemoryPerformanceMetrics {
    std::string model_name;
    size_t triangle_count;
    double baseline_memory_mb;
    double peak_memory_mb;
    double mesh_memory_mb;
    double processing_memory_mb;
    double memory_per_triangle_kb;
};

/**
 * @brief Memory usage benchmark results
 */
struct MemoryUsageResults {
    std::vector<MemoryPerformanceMetrics> model_metrics;
};

/**
 * @brief Concurrency metrics
 */
struct ConcurrencyMetrics {
    int thread_count;
    double total_time_ms;
    double speedup_factor;
    double efficiency_percent;
    double success_rate;
};

/**
 * @brief Concurrency benchmark results
 */
struct ConcurrencyResults {
    std::vector<ConcurrencyMetrics> thread_metrics;
};

/**
 * @brief Summary benchmark results
 */
struct SummaryResults {
    double total_benchmark_time_ms;
    size_t models_tested;
    bool gpu_available;
    double peak_triangles_per_second;
    double max_gpu_speedup;
    bool performance_claim_validated;
    bool performance_claim_exceeded;
};

/**
 * @brief Complete benchmark results
 */
struct BenchmarkResults {
    std::string test_session_id;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::string hardware_info;
    std::string software_version;

    MeshLoadingResults mesh_loading_results;
    CoreAlgorithmResults algorithm_results;
    SlicingPipelineResults slicing_results;
    GPUAccelerationResults gpu_results;
    MemoryUsageResults memory_results;
    ConcurrencyResults concurrency_results;
    SummaryResults summary;
};

/**
 * @brief Mesh loading benchmark results
 */
struct MeshLoadingResults {
    std::vector<MeshPerformanceMetrics> model_results;
};

/**
 * @brief Comprehensive baseline benchmarking suite for TurboSnail
 *
 * This class provides a complete benchmarking framework to validate TurboSnail's
 * performance claims and establish baseline metrics for comparison with commercial slicers.
 */
class BaselineBenchmarkSuite {
public:
    /**
     * @brief Constructor
     * @param config Benchmark configuration
     */
    explicit BaselineBenchmarkSuite(const BenchmarkConfig& config);

    /**
     * @brief Destructor
     */
    ~BaselineBenchmarkSuite();

    /**
     * @brief Initialize the benchmark suite
     * @return true if initialization successful
     */
    bool initialize();

    /**
     * @brief Run comprehensive benchmarks
     */
    void run_comprehensive_benchmarks();

    /**
     * @brief Run mesh loading benchmarks
     * @return Mesh loading results
     */
    MeshLoadingResults run_mesh_loading_benchmarks();

    /**
     * @brief Run core algorithm benchmarks
     * @return Core algorithm results
     */
    CoreAlgorithmResults run_core_algorithm_benchmarks();

    /**
     * @brief Run slicing pipeline benchmarks
     * @return Slicing pipeline results
     */
    SlicingPipelineResults run_slicing_pipeline_benchmarks();

    /**
     * @brief Run GPU acceleration benchmarks
     * @return GPU acceleration results
     */
    GPUAccelerationResults run_gpu_acceleration_benchmarks();

    /**
     * @brief Run memory usage benchmarks
     * @return Memory usage results
     */
    MemoryUsageResults run_memory_usage_benchmarks();

    /**
     * @brief Run concurrency benchmarks
     * @return Concurrency results
     */
    ConcurrencyResults run_concurrency_benchmarks();

private:
    // Configuration and state
    BenchmarkConfig config_;
    bool initialized_;
    bool gpu_available_;
    std::ofstream output_file_;
    std::vector<TestModel> test_models_;

    // Private helper methods

    /**
     * @brief Initialize test models
     * @return true if successful
     */
    bool initialize_test_models();

    /**
     * @brief Generate synthetic test models
     * @return Vector of synthetic test models
     */
    std::vector<TestModel> generate_synthetic_test_models();

    /**
     * @brief Discover real test models
     * @return Vector of real test models
     */
    std::vector<TestModel> discover_real_test_models();

    /**
     * @brief Initialize performance monitoring
     * @return true if successful
     */
    bool initialize_performance_monitoring();

    /**
     * @brief Initialize GPU systems
     */
    void initialize_gpu_systems();

    // Algorithm benchmarking methods

    /**
     * @brief Benchmark mesh-plane intersection algorithm
     * @return Algorithm performance metrics
     */
    AlgorithmPerformanceMetrics benchmark_mesh_plane_intersection();

    /**
     * @brief Benchmark perimeter generation algorithm
     * @return Algorithm performance metrics
     */
    AlgorithmPerformanceMetrics benchmark_perimeter_generation();

    /**
     * @brief Benchmark infill generation algorithm
     * @return Algorithm performance metrics
     */
    AlgorithmPerformanceMetrics benchmark_infill_generation();

    /**
     * @brief Benchmark layer generation algorithm
     * @return Algorithm performance metrics
     */
    AlgorithmPerformanceMetrics benchmark_layer_generation();

    // Pipeline benchmarking methods

    /**
     * @brief Benchmark slicing pipeline for a specific model and quality profile
     * @param model Test model
     * @param profile Quality profile
     * @return Pipeline performance metrics
     */
    PipelinePerformanceMetrics benchmark_slicing_pipeline(const TestModel& model, const QualityProfile& profile);

    /**
     * @brief Benchmark GPU vs CPU performance
     * @param model Test model
     * @return GPU performance metrics
     */
    GPUPerformanceMetrics benchmark_gpu_vs_cpu(const TestModel& model);

    /**
     * @brief Benchmark memory usage
     * @param model Test model
     * @return Memory performance metrics
     */
    MemoryPerformanceMetrics benchmark_memory_usage(const TestModel& model);

    /**
     * @brief Benchmark concurrency
     * @param thread_count Number of threads to test
     * @return Concurrency metrics
     */
    ConcurrencyMetrics benchmark_concurrency(int thread_count);

    // Utility methods

    /**
     * @brief Generate unique session ID
     * @return Session ID string
     */
    std::string generate_session_id();

    /**
     * @brief Get hardware information
     * @return Hardware info string
     */
    std::string get_hardware_info();

    /**
     * @brief Get current memory usage
     * @return Current memory usage in bytes
     */
    size_t get_current_memory_usage();

    /**
     * @brief Get total system memory
     * @return Total memory in MB
     */
    size_t get_total_memory_mb();

    /**
     * @brief Get current CPU usage
     * @return CPU usage percentage
     */
    double get_current_cpu_usage();

    /**
     * @brief Get GPU information
     * @return GPU info string
     */
    std::string get_gpu_info();

    /**
     * @brief Get GPU utilization
     * @return GPU utilization percentage
     */
    double get_gpu_utilization();

    /**
     * @brief Estimate triangle count from file
     * @param file_path Path to model file
     * @return Estimated triangle count
     */
    int estimate_triangle_count(const std::string& file_path);

    /**
     * @brief Generate test mesh
     * @param triangle_count Number of triangles
     * @return Generated mesh
     */
    geometry::Mesh generate_test_mesh(int triangle_count);

    /**
     * @brief Generate point on sphere
     * @param u U parameter
     * @param v V parameter
     * @return Point on sphere
     */
    geometry::Point3D sphere_point(double u, double v);

    /**
     * @brief Generate test polygons
     * @param polygon_count Number of polygons
     * @return Vector of test polygons
     */
    std::vector<std::vector<geometry::Point2D>> generate_test_polygons(int polygon_count);

    /**
     * @brief Calculate mean of values
     * @param values Vector of values
     * @return Mean value
     */
    double calculate_mean(const std::vector<double>& values);

    /**
     * @brief Calculate standard deviation of values
     * @param values Vector of values
     * @return Standard deviation
     */
    double calculate_standard_deviation(const std::vector<double>& values);

    /**
     * @brief Calculate summary statistics
     * @param results Benchmark results to update
     */
    void calculate_summary_statistics(BenchmarkResults& results);

    /**
     * @brief Save benchmark results
     * @param results Benchmark results
     */
    void save_results(const BenchmarkResults& results);

    /**
     * @brief Generate comparison with commercial slicers
     * @param results Benchmark results
     */
    void generate_commercial_slicer_comparison(const BenchmarkResults& results);

    // JSON serialization methods

    /**
     * @brief Serialize mesh loading results
     * @param results Mesh loading results
     * @return JSON object
     */
    json serialize_mesh_loading_results(const MeshLoadingResults& results);

    /**
     * @brief Serialize algorithm results
     * @param results Algorithm results
     * @return JSON object
     */
    json serialize_algorithm_results(const CoreAlgorithmResults& results);

    /**
     * @brief Serialize algorithm metrics
     * @param metrics Algorithm metrics
     * @return JSON object
     */
    json serialize_algorithm_metrics(const AlgorithmPerformanceMetrics& metrics);

    /**
     * @brief Serialize slicing results
     * @param results Slicing results
     * @return JSON object
     */
    json serialize_slicing_results(const SlicingPipelineResults& results);

    /**
     * @brief Serialize GPU results
     * @param results GPU results
     * @return JSON object
     */
    json serialize_gpu_results(const GPUAccelerationResults& results);

    /**
     * @brief Serialize memory results
     * @param results Memory results
     * @return JSON object
     */
    json serialize_memory_results(const MemoryUsageResults& results);

    /**
     * @brief Serialize concurrency results
     * @param results Concurrency results
     * @return JSON object
     */
    json serialize_concurrency_results(const ConcurrencyResults& results);

    /**
     * @brief Serialize summary results
     * @param summary Summary results
     * @return JSON object
     */
    json serialize_summary_results(const SummaryResults& summary);
};

} // namespace benchmarking
} // namespace turbo_snail