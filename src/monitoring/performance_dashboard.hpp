/**
 * @file performance_dashboard.hpp
 * @brief Real-time Performance Monitoring Dashboard for Turbo Snail
 * 
 * Provides comprehensive real-time monitoring of slicing performance, GPU utilization,
 * memory usage, and quality metrics for production environments.
 */

#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../gpu/gpu_slicer.hpp"
#include <vector>
#include <string>
#include <memory>
#include <chrono>
#include <unordered_map>

namespace turbo_snail {
namespace monitoring {

/**
 * @brief Real-time performance metrics
 */
struct PerformanceMetrics {
    // Timing metrics
    double slicing_time_ms = 0.0;
    double gpu_processing_time_ms = 0.0;
    double cpu_fallback_time_ms = 0.0;
    double memory_allocation_time_ms = 0.0;
    double gcode_generation_time_ms = 0.0;
    
    // Throughput metrics
    double triangles_per_second = 0.0;
    double layers_per_second = 0.0;
    double segments_per_second = 0.0;
    
    // Resource utilization
    double gpu_utilization_percent = 0.0;
    double cpu_utilization_percent = 0.0;
    size_t memory_usage_mb = 0;
    size_t vram_usage_mb = 0;
    
    // Quality metrics
    double average_segment_length = 0.0;
    double path_efficiency_score = 0.0;
    int precision_warnings = 0;
    int fallback_occurrences = 0;
    
    // Model complexity analysis
    size_t triangle_count = 0;
    size_t layer_count = 0;
    double model_complexity_score = 0.0;
    
    std::chrono::system_clock::time_point timestamp;
};

/**
 * @brief Performance trend analysis
 */
struct PerformanceTrend {
    std::vector<double> values;
    double current_value = 0.0;
    double average_value = 0.0;
    double min_value = 0.0;
    double max_value = 0.0;
    double trend_slope = 0.0;  // Positive = improving, Negative = degrading
    
    void add_sample(double value);
    double get_percentile(double percentile) const;
    bool is_trending_up() const { return trend_slope > 0.01; }
    bool is_stable() const { return std::abs(trend_slope) < 0.01; }
};

/**
 * @brief System health indicators
 */
struct SystemHealth {
    enum class Status { EXCELLENT, GOOD, WARNING, CRITICAL };
    
    Status overall_status = Status::GOOD;
    Status gpu_status = Status::GOOD;
    Status memory_status = Status::GOOD;
    Status thermal_status = Status::GOOD;
    
    double gpu_temperature_celsius = 0.0;
    double cpu_temperature_celsius = 0.0;
    double memory_pressure_score = 0.0;
    
    std::vector<std::string> warnings;
    std::vector<std::string> recommendations;
    
    std::string get_status_string() const;
    bool needs_attention() const { return overall_status >= Status::WARNING; }
};

/**
 * @brief Performance benchmark results
 */
struct BenchmarkResult {
    std::string test_name;
    std::string model_name;
    size_t triangle_count;
    size_t layer_count;
    
    double baseline_time_ms = 0.0;
    double optimized_time_ms = 0.0;
    double speedup_factor = 0.0;
    double quality_score = 0.0;
    
    bool gpu_acceleration_used = false;
    std::string optimization_features;
    
    std::chrono::system_clock::time_point benchmark_time;
};

/**
 * @brief Real-time Performance Dashboard
 */
class PerformanceDashboard {
public:
    /**
     * @brief Initialize performance monitoring
     */
    PerformanceDashboard();
    
    /**
     * @brief Start monitoring session
     */
    void start_monitoring();
    
    /**
     * @brief Stop monitoring session
     */
    void stop_monitoring();
    
    /**
     * @brief Record slicing operation metrics
     */
    void record_slicing_metrics(const PerformanceMetrics& metrics);
    
    /**
     * @brief Update GPU performance data
     */
    void update_gpu_metrics(const gpu::GPUSlicingStats& gpu_stats);
    
    /**
     * @brief Record system health snapshot
     */
    void record_system_health();
    
    /**
     * @brief Get current performance snapshot
     */
    PerformanceMetrics get_current_metrics() const;
    
    /**
     * @brief Get system health status
     */
    SystemHealth get_system_health() const;
    
    /**
     * @brief Get performance trends over time
     */
    std::unordered_map<std::string, PerformanceTrend> get_performance_trends() const;
    
    /**
     * @brief Generate performance report
     */
    std::string generate_performance_report() const;
    
    /**
     * @brief Run automated benchmark suite
     */
    std::vector<BenchmarkResult> run_benchmark_suite() const;
    
    /**
     * @brief Export performance data to CSV
     */
    void export_to_csv(const std::string& filename) const;
    
    /**
     * @brief Get optimization recommendations
     */
    std::vector<std::string> get_optimization_recommendations() const;
    
    /**
     * @brief Check if performance is degrading
     */
    bool is_performance_degrading() const;
    
    /**
     * @brief Enable/disable real-time console output
     */
    void set_console_output(bool enabled) { console_output_enabled_ = enabled; }
    
    /**
     * @brief Set performance alert thresholds
     */
    void set_alert_thresholds(double max_slicing_time_ms, double min_gpu_utilization_percent);

private:
    // Monitoring state
    bool monitoring_active_ = false;
    bool console_output_enabled_ = true;
    std::chrono::system_clock::time_point session_start_time_;
    
    // Performance data storage
    std::vector<PerformanceMetrics> metrics_history_;
    mutable std::unordered_map<std::string, PerformanceTrend> performance_trends_;
    SystemHealth current_health_;
    
    // Alert thresholds
    double max_slicing_time_threshold_ms_ = 5000.0;
    double min_gpu_utilization_threshold_ = 70.0;
    double max_memory_usage_threshold_mb_ = 8192.0;
    
    // Internal monitoring functions
    void update_performance_trends();
    void analyze_system_health();
    void check_performance_alerts();
    void print_real_time_stats() const;
    
    // System monitoring
    double get_gpu_utilization() const;
    double get_cpu_utilization() const;
    size_t get_memory_usage_mb() const;
    size_t get_vram_usage_mb() const;
    double get_gpu_temperature() const;
    double get_cpu_temperature() const;
    
    // Trend analysis
    void update_trend(const std::string& metric_name, double value);
    double calculate_trend_slope(const std::vector<double>& values) const;
    
    // Benchmark utilities
    BenchmarkResult run_single_benchmark(
        const std::string& test_name,
        const std::string& model_path,
        bool use_gpu_acceleration
    ) const;
    
    // Reporting utilities
    std::string format_metrics_table() const;
    std::string format_trends_summary() const;
    std::string format_health_report() const;
    std::string format_recommendations() const;
};

/**
 * @brief Performance Dashboard Utilities
 */
namespace dashboard_utils {

/**
 * @brief Create optimal dashboard configuration for current system
 */
PerformanceDashboard create_optimized_dashboard();

/**
 * @brief Calculate model complexity score
 */
double calculate_model_complexity(const geometry::Mesh& mesh);

/**
 * @brief Estimate optimal performance thresholds
 */
void estimate_performance_thresholds(
    size_t system_memory_gb,
    bool has_discrete_gpu,
    double& max_slicing_time_ms,
    double& min_gpu_utilization_percent
);

/**
 * @brief Generate performance comparison report
 */
std::string compare_performance_profiles(
    const std::vector<BenchmarkResult>& baseline_results,
    const std::vector<BenchmarkResult>& current_results
);

} // namespace dashboard_utils

} // namespace monitoring
} // namespace turbo_snail