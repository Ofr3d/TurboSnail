/**
 * @file gpu_benchmarking_framework.hpp
 * @brief Comprehensive GPU Performance Benchmarking and Validation Framework for TurboSnail
 *
 * This framework provides automated performance testing, validation, and optimization
 * for GPU-accelerated 3D printing operations. Includes real-world model testing,
 * accuracy validation, and performance regression detection.
 */

#pragma once

#include "opencl_acceleration_system.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <vector>
#include <string>
#include <memory>
#include <chrono>
#include <map>
#include <fstream>
#include <functional>

namespace turbo_snail {
namespace gpu {

/**
 * @brief Benchmark test case configuration
 */
struct BenchmarkTestCase {
    std::string name;
    std::string description;
    std::string model_file_path;
    size_t expected_triangle_count;
    size_t layer_count;
    float layer_height;
    double expected_cpu_time_ms;
    double target_gpu_speedup;
    float max_error_tolerance;
    bool requires_validation;
};

/**
 * @brief Benchmark result metrics
 */
struct BenchmarkResult {
    std::string test_case_name;
    std::string gpu_device_name;

    // Performance metrics
    double gpu_execution_time_ms;
    double cpu_execution_time_ms;
    double speedup_factor;
    double memory_transfer_time_ms;
    double kernel_compilation_time_ms;
    size_t triangles_processed;
    size_t layers_generated;

    // Resource usage
    size_t peak_memory_usage_mb;
    float gpu_utilization_percent;
    uint32_t kernel_launches;

    // Quality metrics
    double geometric_accuracy;
    double intersection_accuracy;
    bool validation_passed;
    std::vector<std::string> validation_errors;

    // Benchmark metadata
    std::chrono::system_clock::time_point timestamp;
    std::string opencl_version;
    std::string driver_version;
};

/**
 * @brief Performance regression detection configuration
 */
struct RegressionDetectionConfig {
    double max_performance_degradation_percent = 5.0;
    double max_memory_increase_percent = 10.0;
    size_t min_sample_size = 5;
    double confidence_level = 0.95;
    bool enable_real_time_detection = true;
    std::string baseline_file_path = "gpu_benchmark_baseline.json";
};

/**
 * @brief Comprehensive GPU Benchmarking and Validation Framework
 */
class GPUBenchmarkingFramework {
public:
    explicit GPUBenchmarkingFramework(OpenCLAccelerationSystem& opencl_system);
    ~GPUBenchmarkingFramework();

    // Benchmark execution
    std::vector<BenchmarkResult> run_comprehensive_benchmarks();
    BenchmarkResult run_single_benchmark(const BenchmarkTestCase& test_case);
    bool validate_gpu_accuracy(const BenchmarkTestCase& test_case,
                             const BenchmarkResult& result);

    // Test case management
    void load_test_cases(const std::string& config_file_path);
    void add_test_case(const BenchmarkTestCase& test_case);
    void remove_test_case(const std::string& test_name);
    std::vector<BenchmarkTestCase> get_test_cases() const;

    // Baseline and regression detection
    bool establish_performance_baseline();
    bool detect_performance_regressions(std::vector<std::string>& regression_report);
    bool save_benchmark_results(const std::string& file_path);
    bool load_benchmark_results(const std::string& file_path);

    // Real-time monitoring
    void enable_real_time_monitoring(bool enable);
    void set_monitoring_callback(std::function<void(const BenchmarkResult&)> callback);
    void start_continuous_monitoring(const std::chrono::seconds& interval);
    void stop_continuous_monitoring();

    // Reporting and analysis
    void generate_performance_report(const std::string& report_path);
    void generate_accuracy_report(const std::string& report_path);
    std::string get_performance_summary() const;
    std::map<std::string, double> get_performance_metrics() const;

    // Configuration
    void set_regression_config(const RegressionDetectionConfig& config);
    void set_validation_tolerance(float tolerance);
    void enable_detailed_logging(bool enable);

private:
    // Core components
    OpenCLAccelerationSystem& opencl_system_;
    std::vector<BenchmarkTestCase> test_cases_;
    std::vector<BenchmarkResult> historical_results_;
    RegressionDetectionConfig regression_config_;
    std::function<void(const BenchmarkResult&)> monitoring_callback_;

    // Monitoring state
    bool monitoring_enabled_ = false;
    bool continuous_monitoring_active_ = false;
    std::thread monitoring_thread_;
    std::atomic<bool> stop_monitoring_;
    std::chrono::seconds monitoring_interval_;

    // Configuration
    float validation_tolerance_ = 1e-6f;
    bool detailed_logging_enabled_ = false;

    // Benchmark execution helpers
    BenchmarkResult execute_gpu_benchmark(const BenchmarkTestCase& test_case);
    BenchmarkResult execute_cpu_benchmark(const BenchmarkTestCase& test_case);
    bool validate_results(const BenchmarkTestCase& test_case,
                         const BenchmarkResult& gpu_result,
                         const BenchmarkResult& cpu_result);

    // Performance analysis
    double calculate_geometric_accuracy(const std::vector<geometry::Point2D>& gpu_points,
                                       const std::vector<geometry::Point2D>& cpu_points) const;
    double calculate_intersection_accuracy(const std::vector<GPUIntersectionResult>& gpu_intersections,
                                          const std::vector<GPUIntersectionResult>& cpu_intersections) const;

    // Statistical analysis
    bool is_performance_regression(const BenchmarkResult& current_result,
                                  const std::vector<BenchmarkResult>& baseline_results) const;
    double calculate_confidence_interval(const std::vector<double>& samples) const;
    std::vector<BenchmarkResult> get_baseline_results(const std::string& test_name) const;

    // File I/O
    bool save_test_cases(const std::string& file_path) const;
    bool load_test_cases_from_file(const std::string& file_path);
    void write_json_result(std::ofstream& stream, const BenchmarkResult& result) const;

    // Model loading helpers
    geometry::Mesh load_test_model(const std::string& file_path) const;
    std::vector<double> generate_layer_heights(double min_z, double max_z, float layer_height) const;

    // Continuous monitoring
    void monitoring_loop();
    void collect_system_metrics(BenchmarkResult& result) const;

    // Utility functions
    std::string generate_timestamp_string() const;
    double calculate_memory_bandwidth_gb_s(size_t bytes_transferred, double time_ms) const;
    std::string format_speedup(double speedup) const;
};

/**
 * @brief GPU Performance Profiler for detailed analysis
 */
class GPUPerformanceProfiler {
public:
    explicit GPUPerformanceProfiler(OpenCLAccelerationSystem& opencl_system);

    void start_profiling();
    void end_profiling();
    void add_kernel_timing(const std::string& kernel_name, double execution_time);
    void add_memory_timing(const std::string& operation, double transfer_time, size_t bytes_transferred);

    struct ProfileData {
        std::map<std::string, double> kernel_timings_ms;
        std::map<std::string, std::pair<double, size_t>> memory_operations; // time, bytes
        double total_profile_time_ms;
        size_t total_bytes_transferred;
        uint32_t profiling_session_count;
    };

    const ProfileData& get_profile_data() const;
    void reset_profile_data();
    void export_profile_report(const std::string& file_path) const;

private:
    OpenCLAccelerationSystem& opencl_system_;
    ProfileData profile_data_;
    std::chrono::high_resolution_clock::time_point profile_start_time_;
    bool profiling_active_ = false;
    mutable std::mutex profile_mutex_;
};

/**
 * @brief GPU Memory Usage Analyzer
 */
class GPUMemoryAnalyzer {
public:
    struct MemoryUsage {
        size_t total_allocated_mb;
        size_t peak_usage_mb;
        size_t current_usage_mb;
        std::map<std::string, size_t> allocation_by_type;
        std::map<std::string, size_t> allocation_by_name;
        uint32_t allocation_count;
        uint32_t deallocation_count;
    };

    explicit GPUMemoryAnalyzer(OpenCLAccelerationSystem& opencl_system);

    void track_allocation(cl_mem buffer, size_t size, const std::string& type, const std::string& name);
    void track_deallocation(cl_mem buffer);
    MemoryUsage get_current_memory_usage() const;
    void generate_memory_report(const std::string& report_path) const;
    void detect_memory_leaks(std::vector<std::string>& leak_report) const;

private:
    OpenCLAccelerationSystem& opencl_system_;
    mutable std::mutex memory_mutex_;
    std::map<cl_mem, std::tuple<size_t, std::string, std::string>> tracked_allocations_;
    size_t total_allocated_;
    size_t peak_usage_;
    uint32_t allocation_count_;
    uint32_t deallocation_count_;
};

/**
 * @brief GPU Stress Testing Suite
 */
class GPUStressTester {
public:
    struct StressTestConfig {
        size_t max_triangle_count = 10000000;
        size_t test_duration_seconds = 300;
        uint32_t concurrent_operations = 4;
        float memory_load_factor = 0.8f;
        bool enable_temperature_monitoring = true;
        std::string output_log_path = "gpu_stress_test.log";
    };

    explicit GPUStressTester(OpenCLAccelerationSystem& opencl_system);

    bool run_stress_test(const StressTestConfig& config);
    bool run_memory_stress_test(const StressTestConfig& config);
    bool run_compute_stress_test(const StressTestConfig& config);
    bool run_concurrent_access_test(const StressTestConfig& config);

    struct StressTestResult {
        bool test_passed;
        double average_gpu_utilization;
        double peak_memory_usage_mb;
        double average_kernel_execution_time_ms;
        uint32_t total_operations_executed;
        uint32_t failed_operations;
        std::vector<std::string> error_messages;
        double gpu_temperature_celsius;
        bool thermal_throttling_detected;
    };

    const StressTestResult& get_last_result() const;

private:
    OpenCLAccelerationSystem& opencl_system_;
    StressTestResult last_result_;

    bool generate_synthetic_mesh_data(size_t triangle_count, std::vector<geometry::Triangle>& triangles);
    bool measure_gpu_temperature(double& temperature) const;
    void log_stress_test_progress(const std::string& message) const;
};

/**
 * @brief Benchmark utility functions
 */
namespace benchmark_utils {

/**
 * @brief Create standard benchmark test cases for common 3D models
 */
std::vector<BenchmarkTestCase> create_standard_test_cases();

/**
 * @brief Generate performance comparison report between GPU and CPU
 */
std::string generate_gpu_vs_cpu_report(const std::vector<BenchmarkResult>& gpu_results,
                                      const std::vector<BenchmarkResult>& cpu_results);

/**
 * @brief Calculate overall GPU acceleration score (0-100)
 */
double calculate_gpu_acceleration_score(const std::vector<BenchmarkResult>& results);

/**
 * @brief Detect optimal GPU configuration based on benchmark results
 */
std::string detect_optimal_gpu_configuration(const std::vector<BenchmarkResult>& results);

/**
 * @brief Export benchmark data for external analysis tools
 */
bool export_benchmark_data_csv(const std::vector<BenchmarkResult>& results,
                               const std::string& file_path);

} // namespace benchmark_utils

} // namespace gpu
} // namespace turbo_snail