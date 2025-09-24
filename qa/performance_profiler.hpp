/**
 * @file performance_profiler.hpp
 * @brief High-performance profiling and benchmarking system
 */

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <memory>
#include <functional>
#include <atomic>
#include <thread>
#include <mutex>
#include <fstream>

namespace turbo_snail {
namespace qa {

/**
 * @brief Performance event types
 */
enum class PerformanceEventType {
    FUNCTION_CALL,    // Function execution
    ALLOCATION,       // Memory allocation
    IO_OPERATION,     // I/O operation
    GPU_OPERATION,    // GPU computation
    THREAD_OPERATION,  // Threading operation
    CUSTOM_EVENT      // Custom performance event
};

/**
 * @brief Performance event data
 */
struct PerformanceEvent {
    std::string name;
    PerformanceEventType type;
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point end_time;
    std::chrono::microseconds duration;

    // Thread information
    std::thread::id thread_id;
    int thread_priority;

    // Memory information
    size_t memory_before;
    size_t memory_after;
    size_t memory_delta;

    // GPU information
    size_t gpu_memory_before;
    size_t gpu_memory_after;
    size_t gpu_memory_delta;
    double gpu_utilization;

    // Call stack
    std::vector<std::string> call_stack;
    int call_depth;

    // Custom metrics
    std::unordered_map<std::string, double> custom_metrics;
    std::unordered_map<std::string, std::string> tags;

    // Metadata
    bool success;
    std::string error_message;
    std::string category;
};

/**
 * @brief Performance statistics
 */
struct PerformanceStatistics {
    std::string name;
    size_t call_count = 0;
    std::chrono::microseconds total_duration{0};
    std::chrono::microseconds min_duration{0};
    std::chrono::microseconds max_duration{0};
    std::chrono::microseconds average_duration{0};
    std::chrono::microseconds median_duration{0};
    std::chrono::microseconds p95_duration{0};
    std::chrono::microseconds p99_duration{0};

    // Memory statistics
    size_t total_memory_delta = 0;
    size_t average_memory_delta = 0;
    size_t max_memory_delta = 0;

    // GPU statistics
    size_t total_gpu_memory_delta = 0;
    double average_gpu_utilization = 0.0;

    // Success rate
    size_t success_count = 0;
    double success_rate = 0.0;

    // Thread distribution
    std::unordered_map<std::thread::id, size_t> thread_distribution;
    std::vector<std::chrono::microseconds> all_durations;
};

/**
 * @brief Performance benchmark configuration
 */
struct BenchmarkConfig {
    std::string name;
    std::string description;
    int warmup_iterations = 3;
    int measurement_iterations = 10;
    std::chrono::milliseconds max_duration{10000};  // 10 seconds max
    bool parallel_execution = false;
    int num_threads = 1;

    // Validation
    bool validate_results = true;
    double expected_result_tolerance = 1e-6;

    // Resource monitoring
    bool monitor_memory = true;
    bool monitor_gpu = true;
    bool monitor_cpu = true;

    // Custom metrics
    std::vector<std::string> custom_metrics;
};

/**
 * @brief Benchmark result
 */
struct BenchmarkResult {
    std::string benchmark_name;
    std::string test_scenario;
    bool success = false;
    std::string error_message;

    // Timing results
    std::chrono::microseconds total_duration{0};
    std::chrono::microseconds average_duration{0};
    std::chrono::microseconds min_duration{0};
    std::chrono::microseconds max_duration{0};
    std::chrono::microseconds median_duration{0};
    std::chrono::microseconds p95_duration{0};
    std::chrono::microseconds p99_duration{0};

    // Operations per second
    double operations_per_second = 0.0;
    double throughput_mb_per_sec = 0.0;

    // Resource usage
    size_t peak_memory_usage_mb = 0;
    size_t average_memory_usage_mb = 0;
    double average_cpu_utilization = 0.0;
    double average_gpu_utilization = 0.0;
    size_t gpu_memory_usage_mb = 0;

    // Iteration details
    std::vector<std::chrono::microseconds> iteration_durations;
    std::vector<size_t> iteration_memory_usage;
    std::vector<double> iteration_cpu_usage;

    // Comparison with baseline
    double regression_percentage = 0.0;
    double improvement_percentage = 0.0;
    std::string baseline_comparison;

    // Metadata
    int iterations_completed = 0;
    std::chrono::system_clock::time_point execution_time;
    std::string test_environment;
    std::unordered_map<std::string, double> custom_metrics;
};

/**
 * @brief Performance profiler interface
 */
class PerformanceProfiler {
public:
    virtual ~PerformanceProfiler() = default;

    // Profiling control
    virtual bool start_profiling() = 0;
    virtual bool stop_profiling() = 0;
    virtual bool is_profiling() const = 0;

    // Event recording
    virtual void record_event(const PerformanceEvent& event) = 0;
    virtual void record_function_call(const std::string& function_name,
                                   std::function<void()> function,
                                   const std::unordered_map<std::string, std::string>& tags = {}) = 0;

    // Statistics
    virtual PerformanceStatistics get_statistics(const std::string& event_name) const = 0;
    virtual std::vector<PerformanceStatistics> get_all_statistics() const = 0;
    virtual std::vector<PerformanceEvent> get_events(const std::string& event_name) const = 0;

    // Analysis
    virtual std::vector<std::string> find_performance_bottlenecks() const = 0;
    virtual std::vector<std::string> analyze_memory_usage() const = 0;
    virtual std::vector<std::string> analyze_thread_performance() const = 0;

    // Reporting
    virtual std::string generate_performance_report() const = 0;
    virtual bool export_profiling_data(const std::string& filename) const = 0;
    virtual bool import_profiling_data(const std::string& filename) = 0;

    // Configuration
    virtual void set_profiling_enabled(bool enabled) = 0;
    virtual void set_max_events(size_t max_events) = 0;
    virtual void set_sampling_interval(std::chrono::microseconds interval) = 0;
};

/**
 * @brief High-performance profiler implementation
 */
class HighPerformanceProfiler : public PerformanceProfiler {
public:
    HighPerformanceProfiler(size_t max_events = 100000);
    ~HighPerformanceProfiler() override;

    // PerformanceProfiler implementation
    bool start_profiling() override;
    bool stop_profiling() override;
    bool is_profiling() const override;

    void record_event(const PerformanceEvent& event) override;
    void record_function_call(const std::string& function_name,
                            std::function<void()> function,
                            const std::unordered_map<std::string, std::string>& tags = {}) override;

    PerformanceStatistics get_statistics(const std::string& event_name) const override;
    std::vector<PerformanceStatistics> get_all_statistics() const override;
    std::vector<PerformanceEvent> get_events(const std::string& event_name) const override;

    std::vector<std::string> find_performance_bottlenecks() const override;
    std::vector<std::string> analyze_memory_usage() const override;
    std::vector<std::string> analyze_thread_performance() const override;

    std::string generate_performance_report() const override;
    bool export_profiling_data(const std::string& filename) const override;
    bool import_profiling_data(const std::string& filename) override;

    void set_profiling_enabled(bool enabled) override;
    void set_max_events(size_t max_events) override;
    void set_sampling_interval(std::chrono::microseconds interval) override;

    // Additional features
    void start_timing(const std::string& name, const std::unordered_map<std::string, std::string>& tags = {});
    void end_timing(const std::string& name, bool success = true);
    void record_memory_allocation(size_t bytes);
    void record_memory_deallocation(size_t bytes);
    void record_gpu_operation(const std::string& name, double duration_ms, size_t memory_bytes = 0);

    // Scoped timing helper
    class ScopedTimer {
    public:
        ScopedTimer(HighPerformanceProfiler* profiler, const std::string& name,
                   const std::unordered_map<std::string, std::string>& tags = {});
        ~ScopedTimer();

        void set_success(bool success) { success_ = success; }
        void add_tag(const std::string& key, const std::string& value) { tags_[key] = value; }

    private:
        HighPerformanceProfiler* profiler_;
        std::string name_;
        std::chrono::steady_clock::time_point start_time_;
        std::unordered_map<std::string, std::string> tags_;
        bool success_;
    };

private:
    // Implementation details
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Benchmark runner
 */
class BenchmarkRunner {
public:
    BenchmarkRunner(std::shared_ptr<PerformanceProfiler> profiler = nullptr);
    ~BenchmarkRunner();

    // Benchmark execution
    BenchmarkResult run_benchmark(const BenchmarkConfig& config,
                                 std::function<void()> benchmark_function);
    BenchmarkResult run_comparison_benchmark(const BenchmarkConfig& config,
                                            std::function<void()> baseline_function,
                                            std::function<void()> improved_function);

    // Batch benchmarking
    std::vector<BenchmarkResult> run_benchmark_suite(const std::vector<BenchmarkConfig>& configs,
                                                    std::function<void(const BenchmarkConfig&)> benchmark_function);

    // Regression testing
    std::vector<BenchmarkResult> run_regression_tests(const std::string& baseline_file);
    bool save_benchmark_results(const std::vector<BenchmarkResult>& results,
                              const std::string& filename);
    std::vector<BenchmarkResult> load_benchmark_results(const std::string& filename);

    // Analysis
    std::vector<std::string> analyze_regressions(const std::vector<BenchmarkResult>& results,
                                                 double max_regression_percent = 5.0);
    std::string generate_benchmark_report(const std::vector<BenchmarkResult>& results);

private:
    std::shared_ptr<PerformanceProfiler> profiler_;
    std::vector<BenchmarkResult> benchmark_history_;

    BenchmarkResult execute_benchmark(const BenchmarkConfig& config,
                                   std::function<void()> benchmark_function);
    BenchmarkResult compare_results(const BenchmarkResult& baseline,
                                  const BenchmarkResult& improved);
};

/**
 * @brief Performance monitoring system
 */
class PerformanceMonitor {
public:
    PerformanceMonitor();
    ~PerformanceMonitor();

    // Monitoring control
    bool start_monitoring(std::chrono::milliseconds interval = std::chrono::milliseconds(100));
    bool stop_monitoring();
    bool is_monitoring() const;

    // Metrics collection
    void collect_system_metrics();
    void collect_process_metrics();
    void collect_thread_metrics();

    // Current metrics
    double get_cpu_utilization() const;
    double get_memory_utilization() const;
    double get_gpu_utilization() const;
    size_t get_memory_usage_mb() const;
    size_t get_gpu_memory_usage_mb() const;
    int get_active_thread_count() const;

    // Historical data
    std::vector<double> get_cpu_history(int minutes = 60) const;
    std::vector<double> get_memory_history(int minutes = 60) const;
    std::vector<double> get_gpu_history(int minutes = 60) const;

    // Alerting
    void set_cpu_threshold(double threshold_percent);
    void set_memory_threshold(double threshold_mb);
    void set_gpu_threshold(double threshold_percent);
    bool check_thresholds() const;
    std::vector<std::string> get_alerts() const;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Convenience macros for profiling
 */
#define TURBOSNAIL_PROFILE_SCOPE(name) \
    turbo_snail::qa::HighPerformanceProfiler::ScopedTimer _profile_timer(\
        turbo_snail::qa::g_profiler, name)

#define TURBOSNAIL_PROFILE_FUNCTION() \
    turbo_snail::qa::HighPerformanceProfiler::ScopedTimer _profile_timer(\
        turbo_snail::qa::g_profiler, __FUNCTION__)

#define TURBOSNAIL_PROFILE_BLOCK(name, ...) \
    turbo_snail::qa::HighPerformanceProfiler::ScopedTimer _profile_timer(\
        turbo_snail::qa::g_profiler, name, {__VA_ARGS__})

// Global profiler instance
extern HighPerformanceProfiler* g_profiler;

} // namespace qa
} // namespace turbo_snail