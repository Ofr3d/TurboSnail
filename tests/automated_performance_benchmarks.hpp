/**
 * @file automated_performance_benchmarks.hpp
 * @brief Automated performance benchmarking and validation system for TurboSnail
 *
 * This module provides comprehensive performance benchmarking with:
 * - Automated baseline testing and comparison
 * - Performance regression detection
 * - Industry standard validation
 * - Scalability and load testing
 * - Real-world performance simulation
 * - Performance trend analysis
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <future>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <numeric>

#include "testing_framework.hpp"
#include "comprehensive_performance_benchmarks.hpp"
#include "../engine/slice_engine.hpp"
#include "../engine/gpu_slicer.hpp"
#include "../input/multi_format_loader.hpp"
#include "../utils/performance_timer.hpp"

namespace turbo_snail {
namespace testing {

/**
 * @brief Benchmark categories
 */
enum class BenchmarkCategory {
    SLICING_PERFORMANCE,      // Core slicing algorithm performance
    MEMORY_EFFICIENCY,        // Memory usage and optimization
    GPU_ACCELERATION,         // GPU vs CPU performance comparison
    FILE_IO_PERFORMANCE,      // File loading and processing speed
    CONCURRENT_PROCESSING,    // Multi-threading and parallel processing
    SCALABILITY,              // Performance with increasing complexity
    REAL_WORLD_SIMULATION,    // Real-world usage scenarios
    BOTTLENECK_ANALYSIS       // System bottleneck identification
};

/**
 * @brief Performance thresholds and targets
 */
struct PerformanceThresholds {
    double max_slicing_time_ms_per_triangle;     // Maximum time per triangle
    double max_memory_mb_per_triangle;          // Maximum memory per triangle
    double min_gpu_speedup_factor;               // Minimum GPU speedup factor
    double max_file_loading_time_mb_per_second;  // Maximum file loading time
    double min_concurrent_speedup_factor;       // Minimum concurrent processing speedup
    double max_regression_degradation_percent;  // Maximum allowed performance regression

    PerformanceThresholds() : max_slicing_time_ms_per_triangle(0.001),
                             max_memory_mb_per_triangle(0.0001),
                             min_gpu_speedup_factor(10.0),
                             max_file_loading_time_mb_per_second(100.0),
                             min_concurrent_speedup_factor(2.0),
                             max_regression_degradation_percent(5.0) {}
};

/**
 * @brief Benchmark execution context
 */
struct BenchmarkContext {
    std::string benchmark_name;
    BenchmarkCategory category;
    size_t iteration_count;
    size_t warmup_iterations;
    std::chrono::milliseconds timeout;
    bool enable_detailed_profiling;
    bool enable_memory_tracking;
    bool enable_gpu_validation;
    bool enable_concurrent_testing;

    BenchmarkContext() : category(BenchmarkCategory::SLICING_PERFORMANCE),
                         iteration_count(100),
                         warmup_iterations(10),
                         timeout(std::chrono::milliseconds(30000)),
                         enable_detailed_profiling(true),
                         enable_memory_tracking(true),
                         enable_gpu_validation(true),
                         enable_concurrent_testing(true) {}
};

/**
 * @brief Detailed performance metrics
 */
struct PerformanceMetrics {
    // Timing metrics
    double total_time_ms;
    double average_time_ms;
    double min_time_ms;
    double max_time_ms;
    double median_time_ms;
    double std_deviation_ms;
    double throughput_ops_per_second;

    // Memory metrics
    double peak_memory_mb;
    double average_memory_mb;
    double memory_efficiency_ratio;
    size_t memory_allocations;
    size_t memory_deallocations;

    // GPU metrics (if applicable)
    double gpu_time_ms;
    double gpu_speedup_factor;
    double gpu_memory_usage_mb;
    double gpu_utilization_percent;

    // Concurrent processing metrics
    double concurrent_speedup_factor;
    double thread_utilization_percent;
    double load_balancing_efficiency;

    // Quality metrics
    double accuracy_score;
    double stability_score;
    double reliability_score;

    // Additional metrics
    std::unordered_map<std::string, double> custom_metrics;
    std::vector<std::string> performance_warnings;
    std::vector<std::string> optimization_opportunities;

    PerformanceMetrics() : total_time_ms(0), average_time_ms(0), min_time_ms(0),
                          max_time_ms(0), median_time_ms(0), std_deviation_ms(0),
                          throughput_ops_per_second(0), peak_memory_mb(0),
                          average_memory_mb(0), memory_efficiency_ratio(0),
                          memory_allocations(0), memory_deallocations(0),
                          gpu_time_ms(0), gpu_speedup_factor(0), gpu_memory_usage_mb(0),
                          gpu_utilization_percent(0), concurrent_speedup_factor(0),
                          thread_utilization_percent(0), load_balancing_efficiency(0),
                          accuracy_score(0), stability_score(0), reliability_score(0) {}
};

/**
 * @brief Benchmark result with validation
 */
struct BenchmarkResult {
    BenchmarkContext context;
    PerformanceMetrics metrics;
    bool success;
    bool meets_thresholds;
    bool shows_regression;
    std::string result_message;
    std::vector<std::string> validation_failures;
    std::vector<std::string> performance_issues;
    std::vector<std::string> recommendations;

    BenchmarkResult() : success(false), meets_thresholds(false), shows_regression(false) {}
};

/**
 * @brief Performance baseline data
 */
struct PerformanceBaseline {
    std::string baseline_name;
    std::string version;
    std::chrono::system_clock::time_point creation_date;
    std::unordered_map<std::string, PerformanceMetrics> benchmark_metrics;
    PerformanceThresholds thresholds;
    std::unordered_map<std::string, double> industry_standards;

    void save_to_file(const std::string& filename);
    void load_from_file(const std::string& filename);
    bool is_valid() const;
};

/**
 * @brief Performance regression detection
 */
struct RegressionAnalysis {
    std::string benchmark_name;
    double performance_change_percent;
    bool is_regression;
    double regression_magnitude_percent;
    std::string severity_level;  // "Low", "Medium", "High", "Critical"
    std::vector<std::string> contributing_factors;
    std::vector<std::string> recommended_actions;
    bool requires_immediate_attention;

    RegressionAnalysis() : performance_change_percent(0), is_regression(false),
                          regression_magnitude_percent(0), severity_level("Low"),
                          requires_immediate_attention(false) {}
};

/**
 * @brief Slicing performance benchmarks
 */
class SlicingPerformanceBenchmarks {
public:
    static BenchmarkResult benchmark_mesh_slicing_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_layer_generation_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_perimeter_generation_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_infill_generation_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_support_generation_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_toolpath_planning_performance(const BenchmarkContext& context);

private:
    static PerformanceMetrics execute_slicing_benchmark(
        std::function<void(engine::SliceEngine&, const geometry::Mesh&, const config::PrintConfig&)> slicing_operation,
        const geometry::Mesh& mesh,
        const config::PrintConfig& config,
        const BenchmarkContext& context);
    static geometry::Mesh create_benchmark_mesh(size_t triangle_count);
    static config::PrintConfig create_benchmark_config();
};

/**
 * @brief Memory efficiency benchmarks
 */
class MemoryEfficiencyBenchmarks {
public:
    static BenchmarkResult benchmark_memory_pool_efficiency(const BenchmarkContext& context);
    static BenchmarkResult benchmark_mesh_memory_usage(const BenchmarkContext& context);
    static BenchmarkResult benchmark_cache_efficiency(const BenchmarkContext& context);
    static BenchmarkResult benchmark_memory_leak_prevention(const BenchmarkContext& context);
    static BenchmarkResult benchmark_fragmentation_handling(const BenchmarkContext& context);

private:
    static PerformanceMetrics measure_memory_usage(
        std::function<void()> operation,
        const BenchmarkContext& context);
    static double calculate_memory_efficiency_ratio(size_t used_memory, size_t theoretical_minimum);
};

/**
 * @brief GPU acceleration benchmarks
 */
class GPUAccelerationBenchmarks {
public:
    static BenchmarkResult benchmark_gpu_vs_cpu_slicing(const BenchmarkContext& context);
    static BenchmarkResult benchmark_gpu_memory_transfer(const BenchmarkContext& context);
    static BenchmarkResult benchmark_gpu_concurrent_processing(const BenchmarkContext& context);
    static BenchmarkResult benchmark_gpu_fallback_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_gpu_scaling_efficiency(const BenchmarkContext& context);

private:
    static PerformanceMetrics compare_gpu_cpu_performance(
        const geometry::Mesh& mesh,
        const config::PrintConfig& config,
        const BenchmarkContext& context);
    static bool validate_gpu_results_consistency(const std::vector<engine::Layer>& gpu_result,
                                                const std::vector<engine::Layer>& cpu_result);
};

/**
 * @brief File I/O performance benchmarks
 */
class FileIOBenchmarks {
public:
    static BenchmarkResult benchmark_stl_loading_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_obj_loading_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_3mf_loading_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_step_loading_performance(const BenchmarkContext& context);
    static BenchmarkResult benchmark_batch_loading_performance(const BenchmarkContext& context);

private:
    static PerformanceMetrics measure_file_loading_performance(
        const std::string& file_path,
        const BenchmarkContext& context);
    static std::string create_test_file(const std::string& format, size_t size_mb);
};

/**
 * @brief Concurrent processing benchmarks
 */
class ConcurrentProcessingBenchmarks {
public:
    static BenchmarkResult benchmark_multithreaded_slicing(const BenchmarkContext& context);
    static BenchmarkResult benchmark_parallel_file_loading(const BenchmarkContext& context);
    static BenchmarkResult benchmark_concurrent_gpu_processing(const BenchmarkContext& context);
    static BenchmarkResult benchmark_task_scheduling_efficiency(const BenchmarkContext& context);

private:
    static PerformanceMetrics measure_concurrent_performance(
        std::function<void(size_t thread_id)> operation,
        size_t thread_count,
        const BenchmarkContext& context);
    static double calculate_speedup_efficiency(double theoretical_speedup, double actual_speedup);
};

/**
 * @brief Scalability benchmarks
 */
class ScalabilityBenchmarks {
public:
    static BenchmarkResult benchmark_triangle_count_scaling(const BenchmarkContext& context);
    static BenchmarkResult benchmark_layer_count_scaling(const BenchmarkContext& context);
    static BenchmarkResult benchmark_resolution_scaling(const BenchmarkContext& context);
    static BenchmarkResult benchmark_complexity_scaling(const BenchmarkContext& context);

private:
    static std::vector<PerformanceMetrics> measure_scaling_performance(
        std::function<PerformanceMetrics(size_t scale_factor)> benchmark_func,
        const std::vector<size_t>& scale_factors,
        const BenchmarkContext& context);
    static double calculate_scaling_efficiency(const std::vector<PerformanceMetrics>& metrics);
};

/**
 * @brief Real-world simulation benchmarks
 */
class RealWorldSimulationBenchmarks {
public:
    static BenchmarkResult benchmark_typical_user_workflow(const BenchmarkContext& context);
    static BenchmarkResult benchmark_large_model_processing(const BenchmarkContext& context);
    static BenchmarkResult benchmark_batch_processing_workflow(const BenchmarkContext& context);
    static BenchmarkResult benchmark_parameter_optimization_workflow(const BenchmarkContext& context);

private:
    static PerformanceMetrics simulate_user_workflow(
        const std::vector<std::string>& workflow_steps,
        const BenchmarkContext& context);
};

/**
 * @brief Automated performance benchmarking system
 */
class AutomatedPerformanceBenchmarkSuite {
public:
    AutomatedPerformanceBenchmarkSuite();
    ~AutomatedPerformanceBenchmarkSuite();

    // Benchmark execution
    bool run_all_benchmarks(const BenchmarkContext& base_context = BenchmarkContext());
    bool run_category_benchmarks(BenchmarkCategory category, const BenchmarkContext& context = BenchmarkContext());
    bool run_specific_benchmark(const std::string& benchmark_name, const BenchmarkContext& context = BenchmarkContext());

    // Baseline management
    void set_baseline(const PerformanceBaseline& baseline);
    void load_baseline_from_file(const std::string& filename);
    void save_baseline_to_file(const std::string& filename);
    void create_new_baseline(const std::string& name);
    PerformanceBaseline get_current_baseline() const { return current_baseline_; }

    // Performance validation
    std::vector<RegressionAnalysis> detect_regressions();
    bool validate_performance_thresholds(const BenchmarkResult& result);
    bool compare_with_industry_standards(const BenchmarkResult& result);

    // Results and reporting
    const std::vector<BenchmarkResult>& get_results() const { return results_; }
    const std::vector<RegressionAnalysis>& get_regressions() const { return regressions_; }
    std::string generate_performance_report() const;
    std::string generate_regression_report() const;
    bool save_performance_report(const std::string& filename) const;

    // Configuration
    void set_performance_thresholds(const PerformanceThresholds& thresholds) { thresholds_ = thresholds; }
    void enable_regression_detection(bool enable) { regression_detection_enabled_ = enable; }
    void enable_detailed_profiling(bool enable) { detailed_profiling_enabled_ = enable; }
    void set_output_directory(const std::string& directory) { output_directory_ = directory; }

    // Performance analysis
    std::unordered_map<std::string, double> calculate_performance_trends();
    std::vector<std::string> identify_performance_bottlenecks();
    std::vector<std::string> generate_optimization_recommendations();

private:
    // Benchmark registration
    void register_all_benchmarks();
    void register_slicing_benchmarks();
    void register_memory_benchmarks();
    void register_gpu_benchmarks();
    void register_file_io_benchmarks();
    void register_concurrent_benchmarks();
    void register_scalability_benchmarks();
    void register_real_world_benchmarks();

    // Benchmark execution
    std::vector<BenchmarkResult> results_;
    std::vector<RegressionAnalysis> regressions_;
    PerformanceBaseline current_baseline_;
    PerformanceThresholds thresholds_;

    // Benchmark storage
    std::vector<std::pair<std::string, std::function<BenchmarkResult(const BenchmarkContext&)>>> benchmarks_;

    // Configuration
    bool regression_detection_enabled_;
    bool detailed_profiling_enabled_;
    std::string output_directory_;

    // Performance monitoring
    class PerformanceMonitor* performance_monitor_;

    // Threading
    mutable std::mutex results_mutex_;
    std::atomic<bool> stop_execution_;
    std::vector<std::thread> active_threads_;

    // Internal methods
    BenchmarkResult execute_benchmark(const std::string& name,
                                   std::function<BenchmarkResult(const BenchmarkContext&)> benchmark_func,
                                   const BenchmarkContext& context);
    void analyze_benchmark_results();
    void detect_performance_regressions();
    void validate_against_baseline();
    void generate_performance_insights();

    // Report generation
    std::string generate_html_report() const;
    std::string generate_json_report() const;
    std::string generate_csv_report() const;

    // Performance analysis helpers
    double calculate_performance_score(const BenchmarkResult& result);
    std::string categorize_performance(double performance_ratio);
    RegressionAnalysis analyze_regression(const BenchmarkResult& current_result,
                                        const PerformanceMetrics& baseline_metrics);
};

/**
 * @brief Performance trend analyzer
 */
class PerformanceTrendAnalyzer {
public:
    struct TrendData {
        std::string benchmark_name;
        std::vector<std::pair<std::chrono::system_clock::time_point, double>> performance_values;
        double trend_slope;
        std::string trend_direction;  // "improving", "declining", "stable"
        double confidence_level;
        bool is_significant;
    };

    static std::vector<TrendData> analyze_performance_trends(const std::string& history_file);
    static std::vector<std::string> generate_trend_insights(const std::vector<TrendData>& trends);
    static bool predict_performance_regression(const TrendData& trend);

private:
    static double calculate_linear_regression_slope(const std::vector<double>& values);
    static double calculate_correlation_coefficient(const std::vector<double>& x_values,
                                                   const std::vector<double>& y_values);
};

/**
 * @brief Industry standard comparison system
 */
class IndustryStandardComparator {
public:
    struct IndustryBenchmark {
        std::string industry_tool;
        std::string benchmark_name;
        double baseline_performance_ms;
        double performance_variance;
        std::string performance_category;
        std::vector<std::string> notes;
    };

    static std::vector<IndustryBenchmark> get_industry_baselines();
    static std::vector<std::string> compare_with_industry_standards(const BenchmarkResult& result);
    static double calculate_industry_competitiveness_score(const BenchmarkResult& result);
    static std::vector<std::string> generate_competitive_analysis(const BenchmarkResult& result);

private:
    static std::vector<IndustryBenchmark> load_industry_data();
    static double calculate_performance_ratio(double turbo_snail_performance, double industry_performance);
    static std::string categorize_competitiveness(double ratio);
};

/**
 * @brief Global automated performance benchmark suite instance
 */
extern AutomatedPerformanceBenchmarkSuite g_performance_benchmark_suite;

/**
 * @brief Convenience functions for performance benchmarking
 */
bool run_automated_performance_benchmarks(const BenchmarkContext& context = BenchmarkContext());
bool validate_performance_regressions();
std::string generate_performance_benchmark_report();
bool create_performance_baseline(const std::string& name);

} // namespace testing
} // namespace turbo_snail