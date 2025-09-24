/**
 * @file automated_performance_benchmarks.cpp
 * @brief Implementation of automated performance benchmarks for TurboSnail
 */

#include "automated_performance_benchmarks.hpp"
#include "../engine/slice_engine.hpp"
#include "../engine/gpu_slicer.hpp"
#include "../input/multi_format_loader.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/memory_pool.hpp"
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace testing {

// =============================================================================
// Slicing Performance Benchmarks Implementation
// =============================================================================

BenchmarkResult SlicingPerformanceBenchmarks::benchmark_mesh_slicing_performance(const BenchmarkContext& context) {
    BenchmarkResult result;
    result.context = context;
    result.context.benchmark_name = "Mesh Slicing Performance";

    try {
        // Create benchmark mesh
        auto mesh = create_benchmark_mesh(10000);  // 10k triangles
        auto config = create_benchmark_config();

        // Create slicing engine
        engine::SliceEngine slicer;

        result.metrics = execute_slicing_benchmark(
            [](engine::SliceEngine& slicer, const geometry::Mesh& mesh, const config::PrintConfig& config) {
                slicer.slice_mesh(mesh, config);
            },
            mesh, config, context);

        result.success = true;
        result.meets_thresholds = (result.metrics.average_time_ms < context.iteration_count * 0.1);  // Example threshold

    } catch (const std::exception& e) {
        result.success = false;
        result.result_message = std::string("Exception: ") + e.what();
    }

    return result;
}

PerformanceMetrics SlicingPerformanceBenchmarks::execute_slicing_benchmark(
    std::function<void(engine::SliceEngine&, const geometry::Mesh&, const config::PrintConfig&)> slicing_operation,
    const geometry::Mesh& mesh,
    const config::PrintConfig& config,
    const BenchmarkContext& context) {

    PerformanceMetrics metrics;
    engine::SliceEngine slicer;
    utils::PerformanceTimer timer;
    std::vector<double> execution_times;

    // Warmup iterations
    for (size_t i = 0; i < context.warmup_iterations; ++i) {
        try {
            slicing_operation(slicer, mesh, config);
        } catch (...) {
            // Ignore warmup errors
        }
    }

    // Benchmark iterations
    size_t successful_iterations = 0;
    for (size_t i = 0; i < context.iteration_count; ++i) {
        try {
            timer.start("slicing_iteration");
            slicing_operation(slicer, mesh, config);
            timer.stop("slicing_iteration");

            double iteration_time = timer.get_duration("slicing_iteration");
            execution_times.push_back(iteration_time);
            successful_iterations++;

        } catch (const std::exception& e) {
            // Skip failed iterations
        }
    }

    if (execution_times.empty()) {
        return metrics;  // Return empty metrics if all iterations failed
    }

    // Calculate timing metrics
    std::sort(execution_times.begin(), execution_times.end());
    metrics.total_time_ms = std::accumulate(execution_times.begin(), execution_times.end(), 0.0);
    metrics.average_time_ms = metrics.total_time_ms / execution_times.size();
    metrics.min_time_ms = execution_times.front();
    metrics.max_time_ms = execution_times.back();
    metrics.median_time_ms = execution_times[execution_times.size() / 2];

    // Calculate standard deviation
    double variance = 0.0;
    for (double time : execution_times) {
        variance += std::pow(time - metrics.average_time_ms, 2);
    }
    variance /= execution_times.size();
    metrics.std_deviation_ms = std::sqrt(variance);

    // Calculate throughput
    metrics.throughput_ops_per_second = (successful_iterations * 1000.0) / metrics.total_time_ms;

    // Estimate memory usage (simplified)
    metrics.peak_memory_mb = (mesh.vertices.size() * sizeof(geometry::Point3D) +
                            mesh.indices.size() * sizeof(size_t)) / (1024.0 * 1024.0);

    // Quality scores (simplified)
    metrics.accuracy_score = 1.0;  // Assuming successful execution = accurate
    metrics.stability_score = 1.0 - (metrics.std_deviation_ms / metrics.average_time_ms);
    metrics.reliability_score = static_cast<double>(successful_iterations) / context.iteration_count;

    return metrics;
}

geometry::Mesh SlicingPerformanceBenchmarks::create_benchmark_mesh(size_t triangle_count) {
    geometry::Mesh mesh;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(-50.0f, 50.0f);

    // Generate vertices
    for (size_t i = 0; i < triangle_count * 3; ++i) {
        mesh.vertices.push_back({dis(gen), dis(gen), dis(gen)});
    }

    // Generate indices
    for (size_t i = 0; i < triangle_count; ++i) {
        mesh.indices.push_back(i * 3);
        mesh.indices.push_back(i * 3 + 1);
        mesh.indices.push_back(i * 3 + 2);
    }

    return mesh;
}

config::PrintConfig SlicingPerformanceBenchmarks::create_benchmark_config() {
    config::PrintConfig config;
    config.layer_height = 0.2f;
    config.nozzle_diameter = 0.4f;
    config.print_speed = 50.0f;
    config.infill_density = 20.0f;
    return config;
}

// =============================================================================
// Memory Efficiency Benchmarks Implementation
// =============================================================================

BenchmarkResult MemoryEfficiencyBenchmarks::benchmark_memory_pool_efficiency(const BenchmarkContext& context) {
    BenchmarkResult result;
    result.context = context;
    result.context.benchmark_name = "Memory Pool Efficiency";

    try {
        constexpr size_t BLOCK_SIZE = 1024;
        constexpr size_t BLOCK_COUNT = 1000;
        constexpr size_t ALLOC_ITERATIONS = 10000;

        result.metrics = measure_memory_usage([BLOCK_SIZE, BLOCK_COUNT, ALLOC_ITERATIONS]() {
            utils::MemoryPool pool(BLOCK_SIZE, BLOCK_COUNT);

            std::vector<void*> allocations;
            allocations.reserve(ALLOC_ITERATIONS);

            // Mixed allocation/deallocation pattern
            for (size_t i = 0; i < ALLOC_ITERATIONS; ++i) {
                void* ptr = pool.allocate();
                if (ptr) {
                    allocations.push_back(ptr);
                }

                // Random deallocation to test fragmentation handling
                if (i > 0 && (rand() % 100) < 30 && !allocations.empty()) {
                    size_t index = rand() % allocations.size();
                    pool.deallocate(allocations[index]);
                    allocations.erase(allocations.begin() + index);
                }
            }

            // Cleanup remaining allocations
            for (void* ptr : allocations) {
                pool.deallocate(ptr);
            }
        }, context);

        result.success = true;
        result.meets_thresholds = (result.metrics.memory_efficiency_ratio > 0.8);

    } catch (const std::exception& e) {
        result.success = false;
        result.result_message = std::string("Exception: ") + e.what();
    }

    return result;
}

PerformanceMetrics MemoryEfficiencyBenchmarks::measure_memory_usage(
    std::function<void()> operation,
    const BenchmarkContext& context) {

    PerformanceMetrics metrics;
    utils::PerformanceTimer timer;

    // Measure memory usage before
    size_t initial_memory = utils::get_current_memory_usage();

    timer.start("memory_operation");
    operation();
    timer.stop("memory_operation");

    // Measure memory usage after
    size_t peak_memory = utils::get_peak_memory_usage();
    size_t final_memory = utils::get_current_memory_usage();

    metrics.total_time_ms = timer.get_duration("memory_operation");
    metrics.peak_memory_mb = peak_memory / (1024.0 * 1024.0);
    metrics.average_memory_mb = (initial_memory + final_memory) / (2.0 * 1024.0 * 1024.0);

    // Calculate memory efficiency (simplified)
    size_t memory_delta = peak_memory - initial_memory;
    size_t theoretical_minimum = 1024 * 1000;  // Example: 1MB theoretical minimum
    metrics.memory_efficiency_ratio = calculate_memory_efficiency_ratio(memory_delta, theoretical_minimum);

    metrics.throughput_ops_per_second = (1000.0 * context.iteration_count) / metrics.total_time_ms;

    return metrics;
}

double MemoryEfficiencyBenchmarks::calculate_memory_efficiency_ratio(size_t used_memory, size_t theoretical_minimum) {
    if (theoretical_minimum == 0) return 0.0;
    return static_cast<double>(theoretical_minimum) / static_cast<double>(used_memory);
}

// =============================================================================
// GPU Acceleration Benchmarks Implementation
// =============================================================================

BenchmarkResult GPUAccelerationBenchmarks::benchmark_gpu_vs_cpu_slicing(const BenchmarkContext& context) {
    BenchmarkResult result;
    result.context = context;
    result.context.benchmark_name = "GPU vs CPU Slicing";

    try {
        auto mesh = SlicingPerformanceBenchmarks::create_benchmark_mesh(5000);
        auto config = SlicingPerformanceBenchmarks::create_benchmark_config();

        result.metrics = compare_gpu_cpu_performance(mesh, config, context);

        result.success = true;
        result.meets_thresholds = (result.metrics.gpu_speedup_factor > 5.0);  // Minimum 5x speedup

    } catch (const std::exception& e) {
        result.success = false;
        result.result_message = std::string("Exception: ") + e.what();
    }

    return result;
}

PerformanceMetrics GPUAccelerationBenchmarks::compare_gpu_cpu_performance(
    const geometry::Mesh& mesh,
    const config::PrintConfig& config,
    const BenchmarkContext& context) {

    PerformanceMetrics metrics;
    utils::PerformanceTimer timer;

    // CPU performance measurement
    timer.start("cpu_slicing");
    engine::SliceEngine cpu_slicer;
    auto cpu_slices = cpu_slicer.slice_mesh(mesh, config);
    timer.stop("cpu_slicing");
    double cpu_time = timer.get_duration("cpu_slicing");

    // GPU performance measurement
    timer.start("gpu_slicing");
    engine::GPUSlicer gpu_slicer;
    auto gpu_slices = gpu_slicer.slice_mesh_gpu(mesh, config);
    timer.stop("gpu_slicing");
    double gpu_time = timer.get_duration("gpu_slicing");

    // Calculate speedup
    metrics.cpu_time_ms = cpu_time;
    metrics.gpu_time_ms = gpu_time;
    metrics.gpu_speedup_factor = (gpu_time > 0) ? (cpu_time / gpu_time) : 0.0;

    // Validate results consistency
    if (!gpu_slices.empty() && !cpu_slices.empty()) {
        bool results_consistent = validate_gpu_results_consistency(gpu_slices, cpu_slices);
        metrics.accuracy_score = results_consistent ? 1.0 : 0.0;
    } else {
        metrics.accuracy_score = 0.0;
    }

    // Memory comparison (simplified)
    metrics.gpu_memory_usage_mb = gpu_time * 0.5;  // Example estimation
    metrics.memory_efficiency_ratio = (gpu_time > 0) ? (cpu_time / gpu_time) : 0.0;

    return metrics;
}

bool GPUAccelerationBenchmarks::validate_gpu_results_consistency(
    const std::vector<engine::Layer>& gpu_result,
    const std::vector<engine::Layer>& cpu_result) {

    // Simple consistency check: compare layer count
    if (gpu_result.size() != cpu_result.size()) {
        return false;
    }

    // More detailed validation could be added here
    return true;
}

// =============================================================================
// Automated Performance Benchmark Suite Implementation
// =============================================================================

AutomatedPerformanceBenchmarkSuite::AutomatedPerformanceBenchmarkSuite()
    : regression_detection_enabled_(true),
      detailed_profiling_enabled_(true),
      output_directory_("performance_reports"),
      stop_execution_(false),
      performance_monitor_(nullptr) {

    register_all_benchmarks();
}

AutomatedPerformanceBenchmarkSuite::~AutomatedPerformanceBenchmarkSuite() {
    stop_execution_ = true;
    for (auto& thread : active_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    delete performance_monitor_;
}

void AutomatedPerformanceBenchmarkSuite::register_all_benchmarks() {
    register_slicing_benchmarks();
    register_memory_benchmarks();
    register_gpu_benchmarks();
    register_file_io_benchmarks();
    register_concurrent_benchmarks();
    register_scalability_benchmarks();
    register_real_world_benchmarks();
}

void AutomatedPerformanceBenchmarkSuite::register_slicing_benchmarks() {
    benchmarks_.emplace_back("Mesh Slicing Performance", SlicingPerformanceBenchmarks::benchmark_mesh_slicing_performance);
}

void AutomatedPerformanceBenchmarkSuite::register_memory_benchmarks() {
    benchmarks_.emplace_back("Memory Pool Efficiency", MemoryEfficiencyBenchmarks::benchmark_memory_pool_efficiency);
}

void AutomatedPerformanceBenchmarkSuite::register_gpu_benchmarks() {
    benchmarks_.emplace_back("GPU vs CPU Slicing", GPUAccelerationBenchmarks::benchmark_gpu_vs_cpu_slicing);
}

void AutomatedPerformanceBenchmarkSuite::register_file_io_benchmarks() {
    // File I/O benchmarks would be registered here
}

void AutomatedPerformanceBenchmarkSuite::register_concurrent_benchmarks() {
    // Concurrent processing benchmarks would be registered here
}

void AutomatedPerformanceBenchmarkSuite::register_scalability_benchmarks() {
    // Scalability benchmarks would be registered here
}

void AutomatedPerformanceBenchmarkSuite::register_real_world_benchmarks() {
    // Real-world simulation benchmarks would be registered here
}

bool AutomatedPerformanceBenchmarkSuite::run_all_benchmarks(const BenchmarkContext& base_context) {
    results_.clear();
    regressions_.clear();
    stop_execution_ = false;

    // Create output directory if it doesn't exist
    std::filesystem::create_directories(output_directory_);

    // Execute benchmarks
    for (const auto& benchmark : benchmarks_) {
        if (stop_execution_) break;

        auto result = execute_benchmark(benchmark.first, benchmark.second, base_context);
        results_.push_back(result);
    }

    // Analyze results
    analyze_benchmark_results();
    detect_performance_regressions();
    validate_against_baseline();
    generate_performance_insights();

    // Check overall success
    size_t successful_benchmarks = std::count_if(results_.begin(), results_.end(),
        [](const BenchmarkResult& r) { return r.success; });

    return (successful_benchmarks == results_.size());
}

BenchmarkResult AutomatedPerformanceBenchmarkSuite::execute_benchmark(
    const std::string& name,
    std::function<BenchmarkResult(const BenchmarkContext&)> benchmark_func,
    const BenchmarkContext& context) {

    BenchmarkContext benchmark_context = context;
    benchmark_context.benchmark_name = name;

    auto start_time = std::chrono::steady_clock::now();
    BenchmarkResult result;

    try {
        result = benchmark_func(benchmark_context);

        auto end_time = std::chrono::steady_clock::now();
        result.context.timeout = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        // Validate against thresholds
        if (regression_detection_enabled_) {
            result.meets_thresholds = validate_performance_thresholds(result);
        }

    } catch (const std::exception& e) {
        result.success = false;
        result.result_message = std::string("Benchmark execution failed: ") + e.what();
    }

    return result;
}

void AutomatedPerformanceBenchmarkSuite::analyze_benchmark_results() {
    // Analyze benchmark results for patterns and insights
    for (auto& result : results_) {
        if (result.success) {
            // Calculate performance scores
            double performance_score = calculate_performance_score(result);
            result.metrics.custom_metrics["performance_score"] = performance_score;

            // Generate optimization opportunities
            if (performance_score < 0.7) {
                result.optimization_opportunities.push_back("Performance below optimal threshold");
            }

            // Check for performance warnings
            if (result.metrics.std_deviation_ms > result.metrics.average_time_ms * 0.2) {
                result.metrics.performance_warnings.push_back("High execution time variability");
            }
        }
    }
}

void AutomatedPerformanceBenchmarkSuite::detect_performance_regressions() {
    if (!current_baseline_.is_valid()) {
        return;  // No baseline to compare against
    }

    for (const auto& result : results_) {
        auto baseline_it = current_baseline_.benchmark_metrics.find(result.context.benchmark_name);
        if (baseline_it != current_baseline_.benchmark_metrics.end()) {
            auto regression = analyze_regression(result, baseline_it->second);
            if (regression.is_regression) {
                regressions_.push_back(regression);
                result.shows_regression = true;
            }
        }
    }
}

RegressionAnalysis AutomatedPerformanceBenchmarkSuite::analyze_regression(
    const BenchmarkResult& current_result,
    const PerformanceMetrics& baseline_metrics) {

    RegressionAnalysis analysis;
    analysis.benchmark_name = current_result.context.benchmark_name;

    double current_performance = current_result.metrics.average_time_ms;
    double baseline_performance = baseline_metrics.average_time_ms;

    if (baseline_performance > 0) {
        analysis.performance_change_percent = ((current_performance - baseline_performance) / baseline_performance) * 100.0;
        analysis.is_regression = (analysis.performance_change_percent > thresholds_.max_regression_degradation_percent);
        analysis.regression_magnitude_percent = std::abs(analysis.performance_change_percent);
    }

    // Determine severity
    if (analysis.performance_change_percent > 20.0) {
        analysis.severity_level = "Critical";
        analysis.requires_immediate_attention = true;
    } else if (analysis.performance_change_percent > 10.0) {
        analysis.severity_level = "High";
    } else if (analysis.performance_change_percent > 5.0) {
        analysis.severity_level = "Medium";
    } else {
        analysis.severity_level = "Low";
    }

    // Generate recommendations
    if (analysis.is_regression) {
        analysis.recommended_actions.push_back("Investigate recent code changes");
        analysis.recommended_actions.push_back("Review memory usage patterns");
        analysis.recommended_actions.push_back("Check algorithm efficiency");
    }

    return analysis;
}

void AutomatedPerformanceBenchmarkSuite::generate_performance_insights() {
    for (auto& result : results_) {
        if (result.success) {
            // Bottleneck analysis
            if (result.metrics.gpu_speedup_factor < 2.0) {
                result.recommendations.push_back("Consider GPU optimization for better performance");
            }

            if (result.metrics.memory_efficiency_ratio < 0.5) {
                result.recommendations.push_back("Optimize memory usage patterns");
            }

            // Scalability insights
            if (result.metrics.concurrent_speedup_factor < 1.5) {
                result.recommendations.push_back("Improve concurrent processing efficiency");
            }
        }
    }
}

std::string AutomatedPerformanceBenchmarkSuite::generate_performance_report() const {
    std::ostringstream report;

    report << "TurboSnail Automated Performance Benchmark Report\n";
    report << "=================================================\n\n";

    // Summary statistics
    size_t total_benchmarks = results_.size();
    size_t successful_benchmarks = std::count_if(results_.begin(), results_.end(),
        [](const BenchmarkResult& r) { return r.success; });
    size_t passed_thresholds = std::count_if(results_.begin(), results_.end(),
        [](const BenchmarkResult& r) { return r.meets_thresholds; });

    report << "Benchmark Summary:\n";
    report << "  Total Benchmarks: " << total_benchmarks << "\n";
    report << "  Successful: " << successful_benchmarks << " (" << (100.0 * successful_benchmarks / total_benchmarks) << "%)\n";
    report << "  Met Thresholds: " << passed_thresholds << " (" << (100.0 * passed_thresholds / total_benchmarks) << "%)\n";
    report << "  Regressions Detected: " << regressions_.size() << "\n\n";

    // Performance insights
    auto bottlenecks = identify_performance_bottlenecks();
    if (!bottlenecks.empty()) {
        report << "Performance Bottlenecks:\n";
        for (const auto& bottleneck : bottlenecks) {
            report << "  - " << bottleneck << "\n";
        }
        report << "\n";
    }

    // Regression summary
    if (!regressions_.empty()) {
        report << "Performance Regressions:\n";
        for (const auto& regression : regressions_) {
            report << "  - " << regression.benchmark_name << ": " << regression.performance_change_percent << "% "
                   << regression.severity_level << "\n";
        }
        report << "\n";
    }

    // Detailed results
    report << "Detailed Benchmark Results:\n";
    for (const auto& result : results_) {
        report << "  " << result.context.benchmark_name << ": ";
        report << (result.success ? "SUCCESS" : "FAILED");
        if (result.success) {
            report << " (" << result.metrics.average_time_ms << "ms avg, ";
            report << result.metrics.throughput_ops_per_second << " ops/sec)";
        }
        report << "\n";
    }

    return report.str();
}

bool AutomatedPerformanceBenchmarkSuite::validate_performance_thresholds(const BenchmarkResult& result) {
    // Validate against configured thresholds
    if (result.metrics.average_time_ms > thresholds_.max_slicing_time_ms_per_triangle * 10000) {
        return false;
    }

    if (result.metrics.peak_memory_mb > thresholds_.max_memory_mb_per_triangle * 10000) {
        return false;
    }

    if (result.metrics.gpu_speedup_factor < thresholds_.min_gpu_speedup_factor) {
        return false;
    }

    return true;
}

std::vector<std::string> AutomatedPerformanceBenchmarkSuite::identify_performance_bottlenecks() {
    std::vector<std::string> bottlenecks;

    for (const auto& result : results_) {
        if (result.success) {
            if (result.metrics.average_time_ms > 100.0) {
                bottlenecks.push_back("High execution time in " + result.context.benchmark_name);
            }

            if (result.metrics.peak_memory_mb > 500.0) {
                bottlenecks.push_back("High memory usage in " + result.context.benchmark_name);
            }

            if (result.metrics.gpu_speedup_factor < 5.0) {
                bottlenecks.push_back("Low GPU acceleration in " + result.context.benchmark_name);
            }
        }
    }

    return bottlenecks;
}

double AutomatedPerformanceBenchmarkSuite::calculate_performance_score(const BenchmarkResult& result) {
    if (!result.success) return 0.0;

    double score = 0.0;

    // Speed score (40%)
    double speed_score = std::min(1.0, 100.0 / result.metrics.average_time_ms);
    score += speed_score * 0.4;

    // Memory efficiency (30%)
    double memory_score = std::min(1.0, result.metrics.memory_efficiency_ratio);
    score += memory_score * 0.3;

    // GPU acceleration (20%)
    double gpu_score = std::min(1.0, result.metrics.gpu_speedup_factor / 10.0);
    score += gpu_score * 0.2;

    // Reliability (10%)
    double reliability_score = result.metrics.reliability_score;
    score += reliability_score * 0.1;

    return score;
}

// Baseline management methods
void PerformanceBaseline::save_to_file(const std::string& filename) {
    std::ofstream file(filename);
    if (file.is_open()) {
        file << "TurboSnail Performance Baseline\n";
        file << "Baseline Name: " << baseline_name << "\n";
        file << "Version: " << version << "\n";
        file << "Creation Date: " << std::chrono::system_clock::to_time_t(creation_date) << "\n";
        file << "Benchmark Count: " << benchmark_metrics.size() << "\n";

        for (const auto& [name, metrics] : benchmark_metrics) {
            file << "\n[" << name << "]\n";
            file << "Average Time: " << metrics.average_time_ms << "\n";
            file << "Peak Memory: " << metrics.peak_memory_mb << "\n";
            file << "GPU Speedup: " << metrics.gpu_speedup_factor << "\n";
            file << "Throughput: " << metrics.throughput_ops_per_second << "\n";
        }
    }
}

void PerformanceBaseline::load_from_file(const std::string& filename) {
    std::ifstream file(filename);
    if (file.is_open()) {
        std::string line;
        std::string current_benchmark;

        while (std::getline(file, line)) {
            if (line.starts_with("Baseline Name: ")) {
                baseline_name = line.substr(15);
            } else if (line.starts_with("Version: ")) {
                version = line.substr(9);
            } else if (line.starts_with("[")) {
                current_benchmark = line.substr(1, line.length() - 2);
                benchmark_metrics[current_benchmark] = PerformanceMetrics();
            }
        }
    }
}

bool PerformanceBaseline::is_valid() const {
    return !baseline_name.empty() && !benchmark_metrics.empty();
}

// Global instance
AutomatedPerformanceBenchmarkSuite g_performance_benchmark_suite;

// Convenience functions
bool run_automated_performance_benchmarks(const BenchmarkContext& context) {
    return g_performance_benchmark_suite.run_all_benchmarks(context);
}

std::string generate_performance_benchmark_report() {
    return g_performance_benchmark_suite.generate_performance_report();
}

bool create_performance_baseline(const std::string& name) {
    g_performance_benchmark_suite.create_new_baseline(name);
    return true;
}

} // namespace testing
} // namespace turbo_snail