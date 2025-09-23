/**
 * @file gpu_performance_monitoring.hpp
 * @brief GPU performance profiling and monitoring system for TurboSnail
 *
 * Comprehensive performance monitoring for GPU acceleration including:
 * - Real-time performance metrics
 * - Memory usage tracking
 * - Query timing analysis
 * - GPU vs CPU performance comparison
 * - Adaptive optimization recommendations
 */

#pragma once

#include "gpu_slice_engine_integration.hpp"
#include "gpu_geometry_integration.hpp"
#include "../utils/logging.hpp"
#include <chrono>
#include <unordered_map>
#include <vector>
#include <atomic>
#include <thread>
#include <mutex>

namespace turbo_snail {
namespace gpu_monitoring {

/**
 * @brief Performance metric types
 */
enum class MetricType {
    TIMING,           // Execution time in milliseconds
    MEMORY_USAGE,     // Memory usage in MB
    THROUGHPUT,       // Operations per second
    ACCURACY,         // Accuracy score (0.0 to 1.0)
    EFFICIENCY,       // Computational efficiency
    SPEEDUP,          // Speedup factor over CPU
    SUCCESS_RATE,     // Operation success rate
    ERROR_COUNT       // Error count
};

/**
 * @brief Performance metric data
 */
struct PerformanceMetric {
    std::string name;
    MetricType type;
    double value;
    std::string unit;
    std::chrono::steady_clock::time_point timestamp;
    std::string context;  // Additional context information

    PerformanceMetric() : value(0.0) {}
    PerformanceMetric(const std::string& n, MetricType t, double v, const std::string& u)
        : name(n), type(t), value(v), unit(u), timestamp(std::chrono::steady_clock::now()) {}
};

/**
 * @brief GPU operation timing data
 */
struct OperationTiming {
    std::string operation_name;
    double gpu_time_ms = 0.0;
    double cpu_time_ms = 0.0;
    double memory_transfer_time_ms = 0.0;
    double total_time_ms = 0.0;
    size_t operation_count = 0;
    double speedup_factor = 1.0;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point end_time;

    OperationTiming() = default;
    OperationTiming(const std::string& name) : operation_name(name) {}
};

/**
 * @brief Memory usage statistics
 */
struct MemoryStats {
    size_t total_gpu_memory_mb = 0;
    size_t available_gpu_memory_mb = 0;
    size_t used_gpu_memory_mb = 0;
    size_t peak_used_memory_mb = 0;
    size_t allocated_buffers = 0;
    size_t cache_memory_mb = 0;
    double memory_efficiency = 1.0;
    std::chrono::steady_clock::time_point last_update;

    MemoryStats() = default;
};

/**
 * @brief GPU device information
 */
struct GPUDeviceInfo {
    std::string device_name;
    std::string vendor;
    size_t total_memory_mb = 0;
    int compute_units = 0;
    int clock_frequency_mhz = 0;
    float memory_bandwidth_gb_s = 0.0f;
    bool is_available = false;
    std::string driver_version;
    std::string opencl_version;

    GPUDeviceInfo() = default;
};

/**
 * @brief Performance profiling session
 */
struct ProfilingSession {
    std::string session_name;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point end_time;
    std::vector<PerformanceMetric> metrics;
    std::unordered_map<std::string, OperationTiming> operations;
    MemoryStats memory_stats;
    bool is_active = false;

    ProfilingSession() = default;
    ProfilingSession(const std::string& name) : session_name(name) {}
};

/**
 * @brief GPU performance monitoring configuration
 */
struct MonitoringConfig {
    // Real-time monitoring
    bool enable_real_time_monitoring = true;
    int monitoring_interval_ms = 1000;  // Update every second
    bool enable_memory_tracking = true;
    bool enable_temperature_monitoring = false;  // If supported

    // Profiling settings
    bool enable_detailed_profiling = true;
    bool enable_timing_analysis = true;
    bool enable_memory_profiling = true;
    int max_profiled_operations = 1000;

    // Reporting and logging
    bool enable_performance_logging = true;
    int log_interval_seconds = 60;  // Log every minute
    bool enable_csv_export = true;
    std::string log_file_path = "gpu_performance.log";
    std::string csv_export_path = "gpu_performance.csv";

    // Adaptive optimization
    bool enable_adaptive_optimization = true;
    double performance_threshold = 0.8;  // Trigger optimization below this
    double memory_threshold = 0.9;       // Trigger cleanup above this
    bool enable_auto_tuning = true;

    MonitoringConfig() = default;
};

/**
 * @brief Comprehensive GPU performance monitoring system
 */
class GPUPerformanceMonitor {
public:
    explicit GPUPerformanceMonitor(const MonitoringConfig& config = MonitoringConfig());
    ~GPUPerformanceMonitor();

    // Initialization and control
    bool initialize();
    void shutdown();
    bool is_initialized() const;

    // Profiling sessions
    void start_profiling_session(const std::string& session_name);
    void end_profiling_session();
    std::string get_current_session_name() const;
    bool is_profiling_active() const;

    // Operation timing
    void start_operation_timing(const std::string& operation_name);
    void end_operation_timing(const std::string& operation_name);
    void record_operation_timing(const std::string& operation_name, double gpu_time_ms, double cpu_time_ms = 0.0);

    // Performance metrics
    void record_metric(const std::string& name, MetricType type, double value, const std::string& unit = "");
    void record_timing_metric(const std::string& operation, double duration_ms);
    void record_memory_metric(const std::string& context, size_t memory_mb);
    void record_accuracy_metric(const std::string& test, double accuracy_score);

    // Memory monitoring
    void update_memory_stats();
    MemoryStats get_current_memory_stats() const;
    size_t get_peak_memory_usage() const;
    double get_memory_efficiency() const;

    // GPU device information
    GPUDeviceInfo get_gpu_device_info() const;
    bool is_gpu_available() const;
    std::string get_gpu_capabilities_string() const;

    // Performance analysis
    OperationTiming get_operation_timing(const std::string& operation_name) const;
    std::vector<OperationTiming> get_all_operation_timings() const;
    double get_average_speedup() const;
    double get_total_gpu_time() const;
    double get_total_cpu_time() const;

    // Real-time monitoring
    void start_real_time_monitoring();
    void stop_real_time_monitoring();
    bool is_monitoring_active() const;
    std::vector<PerformanceMetric> get_recent_metrics(int count = 100) const;

    // Performance reporting
    std::string generate_performance_report() const;
    std::string generate_session_summary(const std::string& session_name) const;
    bool export_performance_data(const std::string& file_path) const;
    void clear_performance_data();

    // Adaptive optimization recommendations
    std::vector<std::string> get_optimization_recommendations() const;
    bool should_optimize_settings() const;
    MonitoringConfig get_recommended_config() const;

    // Configuration
    void set_config(const MonitoringConfig& config);
    const MonitoringConfig& get_config() const;
    void reset_config_to_defaults();

private:
    // Core monitoring methods
    void monitor_gpu_performance();
    void collect_performance_metrics();
    void analyze_performance_trends();

    // Memory management
    void track_memory_allocation(size_t size_mb);
    void track_memory_deallocation(size_t size_mb);
    void detect_memory_leaks();
    void optimize_memory_usage();

    // Performance analysis
    void calculate_performance_statistics();
    void identify_performance_bottlenecks();
    void generate_optimization_suggestions();

    // Data management
    void store_metric(const PerformanceMetric& metric);
    std::vector<PerformanceMetric> get_metrics_by_type(MetricType type) const;
    std::vector<PerformanceMetric> get_metrics_by_context(const std::string& context) const;

    // Background monitoring
    void setup_monitoring_thread();
    void monitoring_worker_function();
    void stop_monitoring_thread();

    // Reporting and export
    void log_performance_metrics();
    bool export_to_csv(const std::string& file_path) const;
    std::string format_metric_value(const PerformanceMetric& metric) const;

    // GPU-specific queries
    bool query_gpu_memory_info();
    bool query_gpu_temperature();  // If supported
    bool query_gpu_utilization();

    // Configuration and state
    MonitoringConfig config_;
    bool initialized_ = false;
    bool monitoring_active_ = false;

    // Performance data storage
    mutable std::mutex metrics_mutex_;
    std::vector<PerformanceMetric> performance_metrics_;
    std::unordered_map<std::string, OperationTiming> operation_timings_;
    std::vector<ProfilingSession> profiling_sessions_;

    // Current session
    ProfilingSession current_session_;
    mutable std::mutex session_mutex_;

    // Memory tracking
    MemoryStats current_memory_stats_;
    mutable std::mutex memory_mutex_;
    std::chrono::steady_clock::time_point last_memory_update_;

    // GPU device info
    GPUDeviceInfo gpu_device_info_;
    bool device_info_queried_ = false;

    // Background monitoring thread
    std::unique_ptr<std::thread> monitoring_thread_;
    std::atomic<bool> stop_monitoring_{false};

    // Performance analysis cache
    struct PerformanceAnalysis {
        double average_speedup = 1.0;
        std::vector<std::string> bottlenecks;
        std::vector<std::string> recommendations;
        bool needs_optimization = false;
        std::chrono::steady_clock::time_point last_analysis;
    };

    mutable std::mutex analysis_mutex_;
    PerformanceAnalysis performance_analysis_;

    // Optimization recommendations
    struct OptimizationRecommendation {
        std::string setting;
        std::string current_value;
        std::string recommended_value;
        double expected_improvement;
        std::string reasoning;
    };

    std::vector<OptimizationRecommendation> optimization_recommendations_;

    // Utility functions
    std::string get_timestamp_string() const;
    std::string metric_type_to_string(MetricType type) const;
    double calculate_percentile(const std::vector<double>& values, double percentile) const;
    bool is_performance_degraded() const;
    void trigger_performance_alert(const std::string& message);
};

/**
 * @brief Scoped performance timer for automatic timing
 */
class ScopedPerformanceTimer {
public:
    ScopedPerformanceTimer(GPUPerformanceMonitor& monitor, const std::string& operation_name);
    ~ScopedPerformanceTimer();

private:
    GPUPerformanceMonitor& monitor_;
    std::string operation_name_;
    std::chrono::high_resolution_clock::time_point start_time_;
};

/**
 * @brief Performance metrics collector for batch operations
 */
class BatchPerformanceCollector {
public:
    explicit BatchPerformanceCollector(GPUPerformanceMonitor& monitor);
    ~BatchPerformanceCollector();

    void start_batch(const std::string& batch_name, size_t batch_size);
    void record_batch_operation(const std::string& operation, double duration_ms);
    void end_batch();

    // Statistics
    double get_average_batch_time() const;
    double get_total_batch_time() const;
    size_t get_operation_count() const;
    std::string get_batch_summary() const;

private:
    GPUPerformanceMonitor& monitor_;
    std::string batch_name_;
    size_t batch_size_;
    std::chrono::high_resolution_clock::time_point batch_start_time_;
    std::vector<std::pair<std::string, double>> operation_times_;
    bool batch_active_ = false;
};

/**
 * @brief GPU memory usage tracker
 */
class GPUMemoryTracker {
public:
    explicit GPUMemoryTracker(GPUPerformanceMonitor& monitor);
    ~GPUMemoryTracker();

    void allocate(size_t size_mb, const std::string& context = "");
    void deallocate(size_t size_mb, const std::string& context = "");
    size_t get_current_allocation() const;
    size_t get_peak_allocation() const;
    std::string get_memory_usage_summary() const;

private:
    GPUPerformanceMonitor& monitor_;
    size_t current_allocation_ = 0;
    size_t peak_allocation_ = 0;
    mutable std::mutex allocation_mutex_;
};

/**
 * @brief Factory functions for common monitoring configurations
 */
MonitoringConfig create_detailed_monitoring_config();
MonitoringConfig create_lightweight_monitoring_config();
MonitoringConfig create_production_monitoring_config();

/**
 * @brief Performance monitoring utility functions
 */
namespace monitoring_utils {

// Performance analysis
double calculate_speedup_efficiency(const std::vector<OperationTiming>& timings);
std::string format_performance_summary(const GPUPerformanceMonitor& monitor);
std::vector<std::string> identify_performance_issues(const GPUPerformanceMonitor& monitor);

// Memory analysis
bool detect_memory_leak(const GPUPerformanceMonitor& monitor);
std::string generate_memory_optimization_report(const GPUPerformanceMonitor& monitor);
size_t estimate_optimal_memory_usage(const GPUPerformanceMonitor& monitor);

// Benchmarking utilities
struct BenchmarkResult {
    std::string benchmark_name;
    double gpu_time_ms = 0.0;
    double cpu_time_ms = 0.0;
    double speedup_factor = 1.0;
    size_t memory_used_mb = 0;
    double accuracy_score = 1.0;
    std::string status;
};

BenchmarkResult run_gpu_benchmark(
    GPUPerformanceMonitor& monitor,
    const std::string& benchmark_name,
    std::function<void()> gpu_operation,
    std::function<void()> cpu_operation = nullptr
);

} // namespace monitoring_utils

/**
 * @brief Convenience macros for performance monitoring
 */
#define SCOPED_GPU_TIMER(monitor, operation) \
    ScopedPerformanceTimer _scoped_timer_##__LINE__(monitor, operation)

#define RECORD_GPU_METRIC(monitor, type, value, unit) \
    monitor.record_metric(__FUNCTION__, type, value, unit)

#define START_GPU_MONITORING(monitor) \
    monitor.start_real_time_monitoring()

#define STOP_GPU_MONITORING(monitor) \
    monitor.stop_real_time_monitoring()

} // namespace gpu_monitoring
} // namespace turbo_snail