/**
 * @file performance_profiler.hpp
 * @brief Advanced performance profiler for identifying bottlenecks and optimization opportunities
 *
 * This profiler provides detailed analysis of TurboSnail's performance characteristics,
 * identifying bottlenecks and recommending specific optimizations to achieve 20-50x speed improvements.
 */

#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <map>
#include <memory>
#include <functional>
#include <fstream>
#include <sstream>
#include <iomanip>

#include "testing_framework.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

namespace turbo_snail {
namespace profiling {

/**
 * @brief Profiling operation types
 */
enum class ProfilingOperation {
    MEMORY_ALLOCATION,     // Memory allocation and deallocation
    MESH_LOADING,          // File I/O and parsing
    SPATIAL_INDEXING,      // BVH and spatial data structures
    INTERSECTION_CALC,     // Triangle-plane intersection
    POLYGON_PROCESSING,    // Contour and polygon operations
    PERIMETER_GEN,         // Perimeter generation
    INFILL_GEN,            // Infill pattern generation
    SUPPORT_GEN,           // Support structure calculation
    TOOLPATH_OPT,          // Toolpath planning and optimization
    GCODE_GEN,             // G-code generation and output
    GPU_COMPUTE,           // GPU compute operations
    MEMORY_TRANSFER,        // CPU-GPU data transfer
    PARALLEL_TASKS,        // Thread pool and parallel processing
    CACHE_OPERATIONS,      // Cache access and optimization
    AI_OPTIMIZATION,       // AI-powered optimizations
    SYNCHRONIZATION,       // Thread synchronization and locking
    IO_OPERATIONS,         // File and network I/O
    END_TO_END_PIPELINE    // Complete slicing pipeline
};

/**
 * @brief Performance bottleneck severity levels
 */
enum class BottleneckSeverity {
    NONE,           // No significant bottleneck
    LOW,            // Minor performance impact
    MEDIUM,         // Noticeable performance impact
    HIGH,           // Significant bottleneck
    CRITICAL        // Major bottleneck preventing performance goals
};

/**
 * @brief Detailed performance metrics for a single operation
 */
struct PerformanceMetrics {
    std::string operation_name;
    ProfilingOperation operation_type;
    size_t input_size_triangles;
    size_t output_size_layers;

    // Time measurements (microseconds)
    std::chrono::microseconds total_time;
    std::chrono::microseconds cpu_time;
    std::chrono::microseconds gpu_time;
    std::chrono::microseconds io_time;
    std::chrono::microseconds sync_time;
    std::chrono::microseconds memory_time;

    // Memory measurements
    size_t memory_allocated_mb;
    size_t memory_freed_mb;
    size_t peak_memory_usage_mb;
    size_t memory_leaked_mb;
    double memory_efficiency_score;  // 0.0-1.0

    // Algorithmic efficiency
    double computational_complexity;  // Big-O factor
    double actual_vs_theoretical_ratio; // Performance vs theoretical optimum
    double cache_hit_rate;
    double vectorization_efficiency;

    // GPU metrics
    double gpu_utilization_percent;
    double memory_bandwidth_utilization;
    double compute_kernel_efficiency;
    size_t gpu_memory_transferred_mb;

    // Threading metrics
    size_t threads_used;
    double thread_efficiency;
    double load_balance_score;
    size_t synchronization_overhead_us;

    // Quality metrics
    double output_quality_score;    // 0.0-1.0
    double numerical_accuracy;      // 0.0-1.0
    bool output_correctness;

    PerformanceMetrics() : input_size_triangles(0), output_size_layers(0),
                         memory_allocated_mb(0), memory_freed_mb(0),
                         peak_memory_usage_mb(0), memory_leaked_mb(0),
                         memory_efficiency_score(0), computational_complexity(0),
                         actual_vs_theoretical_ratio(0), cache_hit_rate(0),
                         vectorization_efficiency(0), gpu_utilization_percent(0),
                         memory_bandwidth_utilization(0), compute_kernel_efficiency(0),
                         gpu_memory_transferred_mb(0), threads_used(0),
                         thread_efficiency(0), load_balance_score(0),
                         synchronization_overhead_us(0), output_quality_score(0),
                         numerical_accuracy(0), output_correctness(false) {}
};

/**
 * @brief Bottleneck analysis result
 */
struct BottleneckAnalysis {
    std::string operation_name;
    ProfilingOperation operation_type;
    BottleneckSeverity severity;
    double performance_impact_percent;  // % of total execution time
    std::string bottleneck_description;
    std::vector<std::string> root_causes;
    std::vector<std::string> optimization_recommendations;
    double potential_speedup_factor;    // Estimated improvement potential
    int implementation_complexity;       // 1-10 scale
    int optimization_priority;          // 1-10 scale

    BottleneckAnalysis() : severity(BottleneckSeverity::NONE),
                         performance_impact_percent(0), potential_speedup_factor(1.0),
                         implementation_complexity(1), optimization_priority(1) {}
};

/**
 * @brief Profiling session configuration
 */
struct ProfilingConfig {
    bool enable_memory_profiling = true;
    bool enable_gpu_profiling = true;
    bool enable_threading_profiling = true;
    bool enable_cache_analysis = true;
    bool enable_algorithmic_analysis = true;
    bool enable_detailed_timing = true;
    bool generate_flame_graph = true;
    bool generate_memory_map = true;
    int min_samples_for_analysis = 100;
    double significance_threshold = 0.05;  // 5% impact threshold
    std::string output_directory = "profiling_results";
    int max_profiling_depth = 10;
};

/**
 * @brief Complete profiling session results
 */
struct ProfilingSession {
    std::string session_id;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;
    std::chrono::seconds total_duration;

    // Performance metrics for all operations
    std::map<std::string, PerformanceMetrics> operation_metrics;

    // Bottleneck analysis
    std::vector<BottleneckAnalysis> bottlenecks;
    std::map<ProfilingOperation, BottleneckSeverity> category_severity;

    // System-wide analysis
    double overall_efficiency_score;
    double theoretical_max_speedup;
    double realistic_achievable_speedup;
    std::vector<std::string> critical_path_operations;
    std::vector<std::string> optimization_candidates;

    // Hardware utilization
    double average_cpu_utilization;
    double average_gpu_utilization;
    double average_memory_utilization;
    double io_bottleneck_score;

    ProfilingSession() : overall_efficiency_score(0), theoretical_max_speedup(1.0),
                        realistic_achievable_speedup(1.0), average_cpu_utilization(0),
                        average_gpu_utilization(0), average_memory_utilization(0),
                        io_bottleneck_score(0) {}
};

/**
 * @brief Advanced performance profiler for bottleneck identification
 *
 * This class provides comprehensive profiling capabilities to identify performance
 * bottlenecks and recommend specific optimizations for TurboSnail.
 */
class PerformanceProfiler {
public:
    PerformanceProfiler(const ProfilingConfig& config = ProfilingConfig{});
    ~PerformanceProfiler();

    /**
     * @brief Start a new profiling session
     */
    void start_profiling_session(const std::string& session_name = "");

    /**
     * @brief Profile a specific operation
     */
    PerformanceMetrics profile_operation(
        const std::string& operation_name,
        ProfilingOperation operation_type,
        std::function<void()> operation_func,
        size_t input_size_triangles = 0,
        size_t output_size_layers = 0
    );

    /**
     * @brief Profile the complete slicing pipeline
     */
    ProfilingSession profile_complete_pipeline(size_t triangle_count);

    /**
     * @brief Complete current profiling session and generate analysis
     */
    ProfilingSession complete_profiling_session();

    /**
     * @brief Analyze bottlenecks in profiling results
     */
    std::vector<BottleneckAnalysis> analyze_bottlenecks(const ProfilingSession& session);

    /**
     * @brief Generate detailed profiling report
     */
    std::string generate_profiling_report(const ProfilingSession& session);

    /**
     * @brief Export profiling data for external analysis
     */
    bool export_profiling_data(const ProfilingSession& session, const std::string& export_path);

    /**
     * @brief Generate optimization recommendations
     */
    std::vector<std::string> generate_optimization_recommendations(const ProfilingSession& session);

private:
    ProfilingConfig config_;
    std::string session_id_;
    std::string current_session_name_;
    ProfilingSession current_session_;
    bool session_active_;

    // Profiling tools and helpers
    utils::PerformanceTimer timer_;
    std::map<std::string, std::chrono::high_resolution_clock::time_point> operation_start_times_;

    // Memory profiling
    size_t baseline_memory_usage_;
    std::map<std::string, size_t> operation_memory_usage_;

    // GPU profiling
    std::map<std::string, std::chrono::microseconds> gpu_execution_times_;

    // Threading profiling
    std::map<std::string, size_t> thread_counts_;
    std::map<std::string, double> thread_efficiencies_;

    // Profiling execution
    void measure_memory_usage(const std::string& operation_name);
    void measure_gpu_usage(const std::string& operation_name);
    void measure_threading_efficiency(const std::string& operation_name);
    void analyze_algorithmic_efficiency(PerformanceMetrics& metrics);

    // Bottleneck analysis
    BottleneckSeverity calculate_bottleneck_severity(double performance_impact);
    std::vector<std::string> identify_root_causes(const PerformanceMetrics& metrics);
    std::vector<std::string> generate_specific_recommendations(
        const PerformanceMetrics& metrics,
        BottleneckSeverity severity
    );
    double estimate_potential_speedup(const PerformanceMetrics& metrics);

    // System measurement helpers
    size_t get_current_memory_usage();
    double get_current_cpu_usage();
    double get_current_gpu_usage();
    double get_memory_bandwidth_utilization();
    double get_cache_hit_rate();

    // Report generation
    std::string generate_flame_graph_data(const ProfilingSession& session);
    std::string generate_memory_usage_map(const ProfilingSession& session);
    std::string generate_bottleneck_summary(const std::vector<BottleneckAnalysis>& bottlenecks);

    // File I/O
    void create_profiling_output_directory();
    std::string generate_profiling_filename(const std::string& suffix);

    // Session management
    void initialize_profiling_session();
    void finalize_profiling_session();
    void validate_profiling_configuration();
};

/**
 * @brief Auto-profiler for automatic bottleneck detection
 */
class AutoProfiler {
public:
    AutoProfiler(PerformanceProfiler& profiler, const std::string& operation_name,
                ProfilingOperation operation_type, size_t input_triangles = 0);
    ~AutoProfiler();

    // Set additional metrics
    void set_output_layers(size_t layers);
    void add_custom_metric(const std::string& name, double value);

private:
    PerformanceProfiler& profiler_;
    std::string operation_name_;
    ProfilingOperation operation_type_;
    size_t input_triangles_;
    size_t output_layers_;
    std::chrono::high_resolution_clock::time_point start_time_;
    std::map<std::string, double> custom_metrics_;
};

/**
 * @brief Performance optimization advisor
 *
 * Provides specific optimization recommendations based on profiling results
 */
class OptimizationAdvisor {
public:
    struct OptimizationRecommendation {
        std::string target_operation;
        std::string optimization_type;
        std::string description;
        double expected_speedup;
        int implementation_difficulty;  // 1-10
        int priority;                 // 1-10
        std::vector<std::string> implementation_steps;
        std::vector<std::string> potential_risks;
        bool quick_win;               // Can be implemented quickly
        bool requires_refactoring;    // Requires code restructuring
    };

    /**
     * @brief Generate optimization recommendations from profiling session
     */
    std::vector<OptimizationRecommendation> generate_recommendations(
        const ProfilingSession& session
    );

    /**
     * @brief Get quick-win optimizations (high impact, low effort)
     */
    std::vector<OptimizationRecommendation> get_quick_wins(
        const std::vector<OptimizationRecommendation>& all_recommendations
    );

    /**
     * @brief Get high-impact optimizations for 20-50x speedup goals
     */
    std::vector<OptimizationRecommendation> get_high_impact_optimizations(
        const std::vector<OptimizationRecommendation>& all_recommendations
    );

private:
    std::vector<OptimizationRecommendation> analyze_memory_bottlenecks(
        const ProfilingSession& session
    );

    std::vector<OptimizationRecommendation> analyze_gpu_bottlenecks(
        const ProfilingSession& session
    );

    std::vector<OptimizationRecommendation> analyze_algorithmic_bottlenecks(
        const ProfilingSession& session
    );

    std::vector<OptimizationRecommendation> analyze_threading_bottlenecks(
        const ProfilingSession& session
    );

    double calculate_roi(const OptimizationRecommendation& rec);
};

/**
 * @brief Convenience macros for easy profiling
 */
#define PROFILE_OPERATION(profiler, name, type, func, triangles) \
    profiler.profile_operation(name, type, func, triangles)

#define PROFILE_SCOPE(profiler, name, type, triangles) \
    AutoProfiler auto_profiler(profiler, name, type, triangles)

/**
 * @brief Convenience functions for profiling
 */
ProfilingSession profile_turbosnail_performance(size_t triangle_count = 100000);
std::string generate_performance_optimization_report();
std::vector<BottleneckAnalysis> identify_performance_bottlenecks();

} // namespace profiling
} // namespace turbo_snail