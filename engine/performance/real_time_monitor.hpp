/**
 * @file real_time_monitor.hpp
 * @brief Real-time performance monitoring system for TurboSnail
 *
 * Provides live monitoring of system performance, resource usage, and operational metrics
 * with configurable alerts, historical tracking, and visualization capabilities.
 */

#pragma once

#include "../performance/performance_profiler.hpp"
#include "../geometry/geometry_types.hpp"
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <chrono>
#include <functional>
#include <variant>

namespace turbo_snail {
namespace performance {

/**
 * @brief System resource metrics
 */
struct SystemMetrics {
    double cpu_usage_percent = 0.0;
    double memory_usage_mb = 0.0;
    double memory_usage_percent = 0.0;
    double disk_usage_mb = 0.0;
    double disk_usage_percent = 0.0;
    double network_usage_mbps = 0.0;
    double gpu_usage_percent = 0.0;
    double gpu_memory_mb = 0.0;
    double gpu_memory_usage_percent = 0.0;
    double temperature_celsius = 0.0;
    std::chrono::system_clock::time_point timestamp;
};

/**
 * @brief Performance metrics for slicing operations
 */
struct SlicingMetrics {
    double mesh_loading_time_ms = 0.0;
    double layer_generation_time_ms = 0.0;
    double perimeter_generation_time_ms = 0.0;
    double infill_generation_time_ms = 0.0;
    double support_generation_time_ms = 0.0;
    double gcode_generation_time_ms = 0.0;
    double total_slicing_time_ms = 0.0;
    size_t triangles_processed = 0;
    size_t layers_generated = 0;
    size cache_hits = 0;
    size_t cache_misses = 0;
    double cache_hit_rate() const { return cache_hits + cache_misses > 0 ? static_cast<double>(cache_hits) / (cache_hits + cache_misses) : 0.0; }
    std::chrono::system_clock::time_point timestamp;
};

/**
 * @brief Memory pool metrics
 */
struct MemoryPoolMetrics {
    std::string pool_name;
    size_t total_objects = 0;
    size_t active_objects = 0;
    size_t total_memory_bytes = 0;
    size_t active_memory_bytes = 0;
    size_t allocation_count = 0;
    size_t deallocation_count = 0;
    double fragmentation_ratio = 0.0;
    double hit_rate = 0.0;
    std::chrono::system_clock::time_point timestamp;
};

/**
 * @brief GPU acceleration metrics
 */
struct GPUMetrics {
    bool gpu_available = false;
    std::string gpu_name;
    size_t gpu_memory_total_mb = 0;
    size_t gpu_memory_used_mb = 0;
    double gpu_utilization_percent = 0.0;
    double gpu_temperature_celsius = 0.0;
    size_t active_kernels = 0;
    double total_gpu_time_ms = 0.0;
    double memory_bandwidth_gbps = 0.0;
    double compute_throughput_gflops = 0.0;
    std::chrono::system_clock::time_point timestamp;
};

/**
 * @brief Alert severity levels
 */
enum class AlertSeverity {
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

/**
 * @brief Alert types
 */
enum class AlertType {
    SYSTEM_RESOURCE,
    MEMORY_POOL,
    GPU_PERFORMANCE,
    SLICING_PERFORMANCE,
    CACHE_PERFORMANCE,
    ALGORITHM_PERFORMANCE,
    NETWORK,
    TEMPERATURE
};

/**
 * @brief Performance alert
 */
struct PerformanceAlert {
    std::string alert_id;
    AlertSeverity severity = AlertSeverity::INFO;
    AlertType type = AlertType::SYSTEM_RESOURCE;
    std::string title;
    std::string description;
    std::chrono::system_clock::time_point timestamp;
    std::unordered_map<std::string, double> metrics;
    std::string recommended_action;
    bool auto_resolved = false;
    std::chrono::system_clock::time_point resolved_time;
};

/**
 * @brief Monitoring configuration
 */
struct MonitoringConfig {
    // Update intervals
    std::chrono::seconds system_update_interval{1};
    std::chrono::seconds slicing_update_interval{5};
    std::chrono::seconds memory_pool_update_interval{10};
    std::chrono::seconds gpu_update_interval{2};
    std::chrono::seconds alert_check_interval{30};

    // Alert thresholds
    double cpu_warning_threshold = 80.0;      // CPU usage %
    double cpu_critical_threshold = 95.0;    // CPU usage %
    double memory_warning_threshold = 2048;   // MB
    double memory_critical_threshold = 4096;  // MB
    double disk_warning_threshold = 90.0;     // Disk usage %
    double temperature_warning_threshold = 70.0; // Celsius
    double temperature_critical_threshold = 85.0; // Celsius
    double cache_hit_rate_threshold = 0.7;   // Minimum cache hit rate

    // Data retention
    std::chrono::hours history_retention{24};   // Keep 24 hours of history
    size_t max_alerts = 1000;                  // Maximum alerts to retain

    // Alert actions
    bool enable_email_alerts = false;
    bool enable_console_alerts = true;
    bool enable_file_logging = true;
    std::string log_file_path = "./performance_monitor.log";

    // Visualization
    bool enable_real_time_dashboard = true;
    int dashboard_port = 8080;
    std::string dashboard_host = "localhost";
};

/**
 * @brief Real-time performance monitor
 */
class RealTimePerformanceMonitor {
public:
    explicit RealTimePerformanceMonitor(const MonitoringConfig& config = MonitoringConfig{});
    ~RealTimePerformanceMonitor();

    /**
     * @brief Start monitoring
     */
    void start_monitoring();

    /**
     * @brief Stop monitoring
     */
    void stop_monitoring();

    /**
     * @brief Check if monitoring is active
     */
    bool is_monitoring() const { return monitoring_active_.load(); }

    /**
     * @brief Get current system metrics
     */
    SystemMetrics get_current_system_metrics() const;

    /**
     * @brief Get current slicing metrics
     */
    SlicingMetrics get_current_slicing_metrics() const;

    /**
     * @brief Get memory pool metrics
     */
    std::vector<MemoryPoolMetrics> get_memory_pool_metrics() const;

    /**
     * @brief Get GPU metrics
     */
    GPUMetrics get_gpu_metrics() const;

    /**
     * @brief Get historical metrics (time range)
     */
    template<typename MetricType>
    std::vector<MetricType> get_historical_metrics(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) const;

    /**
     * @brief Record slicing operation metrics
     */
    void record_slicing_operation(const SlicingMetrics& metrics);

    /**
     * @brief Record memory pool metrics
     */
    void record_memory_pool_metrics(const MemoryPoolMetrics& metrics);

    /**
     * @brief Get active alerts
     */
    std::vector<PerformanceAlert> get_active_alerts() const;

    /**
     * @brief Get alert history
     */
    std::vector<PerformanceAlert> get_alert_history(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) const;

    /**
     * @brief Add custom alert callback
     */
    void set_alert_callback(std::function<void(const PerformanceAlert&)> callback);

    /**
     * @brief Get performance summary
     */
    struct PerformanceSummary {
        size_t total_slicing_operations = 0;
        double average_slicing_time_ms = 0.0;
        double fastest_slicing_time_ms = std::numeric_limits<double>::max();
        double slowest_slicing_time_ms = 0.0;
        double average_cpu_usage = 0.0;
        double average_memory_usage_mb = 0.0;
        double overall_cache_hit_rate = 0.0;
        size_t total_alerts_generated = 0;
        size_t active_alerts_count = 0;
        std::chrono::seconds uptime{0};
    };

    PerformanceSummary get_performance_summary() const;

    /**
     * @brief Export performance report
     */
    std::string export_performance_report() const;

    /**
     * @brief Set monitoring configuration
     */
    void set_config(const MonitoringConfig& config);

    /**
     * @brief Get current configuration
     */
    MonitoringConfig get_config() const { return config_; }

private:
    MonitoringConfig config_;
    std::atomic<bool> monitoring_active_{false};
    std::atomic<bool> shutdown_requested_{false};

    // Metrics storage
    mutable std::mutex system_metrics_mutex_;
    mutable std::mutex slicing_metrics_mutex_;
    mutable std::mutex memory_pool_metrics_mutex_;
    mutable std::mutex gpu_metrics_mutex_;
    mutable std::mutex alerts_mutex_;

    std::vector<SystemMetrics> system_metrics_history_;
    std::vector<SlicingMetrics> slicing_metrics_history_;
    std::vector<MemoryPoolMetrics> memory_pool_metrics_history_;
    std::vector<GPUMetrics> gpu_metrics_history_;
    std::vector<PerformanceAlert> alerts_;

    // Current metrics
    SystemMetrics current_system_metrics_;
    SlicingMetrics current_slicing_metrics_;
    GPUMetrics current_gpu_metrics_;

    // Monitoring threads
    std::thread system_monitor_thread_;
    std::thread slicing_monitor_thread_;
    std::thread memory_pool_monitor_thread_;
    std::thread gpu_monitor_thread_;
    std::thread alert_checker_thread_;
    std::thread cleanup_thread_;

    // Alert callback
    std::function<void(const PerformanceAlert&)> alert_callback_;

    // Thread functions
    void system_monitor_loop();
    void slicing_monitor_loop();
    void memory_pool_monitor_loop();
    void gpu_monitor_loop();
    void alert_checker_loop();
    void cleanup_loop();

    // Metrics collection
    SystemMetrics collect_system_metrics();
    GPUMetrics collect_gpu_metrics();
    void update_slicing_metrics();

    // Alert generation
    void check_system_alerts();
    void check_memory_pool_alerts();
    void check_gpu_alerts();
    void check_slicing_alerts();
    void generate_alert(AlertSeverity severity, AlertType type,
                       const std::string& title, const std::string& description,
                       const std::unordered_map<std::string, double>& metrics = {});

    // Utility methods
    void cleanup_old_data();
    void write_log_entry(const std::string& message);
    std::string severity_to_string(AlertSeverity severity) const;
    std::string alert_type_to_string(AlertType type) const;

    // Platform-specific methods
    double get_cpu_usage();
    double get_memory_usage();
    double get_disk_usage();
    double get_network_usage();
    double get_temperature();
};

/**
 * @brief Performance dashboard for real-time visualization
 */
class PerformanceDashboard {
public:
    /**
     * @brief Dashboard configuration
     */
    struct Config {
        int port = 8080;
        std::string host = "localhost";
        bool enable_websockets = true;
        int max_websocket_connections = 100;
        std::chrono::seconds update_interval{1};
        bool enable_authentication = false;
        std::string auth_token = "";
    };

    explicit PerformanceDashboard(const Config& config = Config{}, RealTimePerformanceMonitor& monitor);
    ~PerformanceDashboard();

    /**
     * @brief Start dashboard server
     */
    bool start_server();

    /**
     * @brief Stop dashboard server
     */
    void stop_server();

    /**
     * @brief Check if server is running
     */
    bool is_server_running() const { return server_running_.load(); }

    /**
     * @brief Get dashboard URL
     */
    std::string get_dashboard_url() const;

private:
    Config config_;
    RealTimePerformanceMonitor& monitor_;
    std::atomic<bool> server_running_{false};
    std::thread server_thread_;

    void server_loop();
    std::string generate_dashboard_html();
    std::string generate_metrics_json();
    void handle_websocket_connection(int client_socket);
};

/**
 * @brief Performance analyzer for trend detection
 */
class PerformanceAnalyzer {
public:
    /**
     * @brief Performance trend analysis
     */
    struct TrendAnalysis {
        enum class TrendDirection {
            IMPROVING,
            STABLE,
            DEGRADING
        };

        TrendDirection cpu_trend = TrendDirection::STABLE;
        TrendDirection memory_trend = TrendDirection::STABLE;
        TrendDirection slicing_time_trend = TrendDirection::STABLE;
        TrendDirection cache_hit_rate_trend = TrendDirection::STABLE;

        double cpu_change_rate = 0.0;        // % change per hour
        double memory_change_rate = 0.0;      // MB change per hour
        double slicing_time_change_rate = 0.0; // ms change per hour
        double cache_hit_rate_change_rate = 0.0; // absolute change per hour

        std::vector<std::string> insights;
        std::vector<std::string> recommendations;
    };

    /**
     * @brief Analyze performance trends
     */
    static TrendAnalysis analyze_trends(
        const RealTimePerformanceMonitor& monitor,
        const std::chrono::hours& analysis_period = std::chrono::hours{24});

    /**
     * @brief Detect performance anomalies
     */
    static std::vector<std::string> detect_anomalies(
        const RealTimePerformanceMonitor& monitor,
        const std::chrono::hours& lookback_period = std::chrono::hours{1});

    /**
     * @brief Generate performance insights
     */
    static std::vector<std::string> generate_insights(
        const RealTimePerformanceMonitor& monitor);

    /**
     * @brief Predict future performance based on trends
     */
    static struct PerformancePrediction {
        double predicted_cpu_usage_1h = 0.0;
        double predicted_memory_usage_1h = 0.0;
        double predicted_slicing_time_1h = 0.0;
        double confidence_level = 0.0;  // 0.0 to 1.0
        std::string prediction_model;
    } predict_performance(
        const RealTimePerformanceMonitor& monitor,
        const std::chrono::hours& prediction_horizon = std::chrono::hours{1});

private:
    static double calculate_trend_slope(const std::vector<double>& values);
    static TrendDirection classify_trend(double slope, double threshold = 0.1);
    static std::vector<double> extract_metric_values(
        const std::vector<SystemMetrics>& metrics,
        std::function<double(const SystemMetrics&)> extractor);
};

/**
 * @brief Performance benchmarking utilities
 */
class PerformanceBenchmark {
public:
    /**
     * @brief Benchmark configuration
     */
    struct BenchmarkConfig {
        int warmup_iterations = 3;
        int measurement_iterations = 10;
        bool enable_memory_tracking = true;
        bool enable_cache_clearing = true;
        std::string benchmark_name = "unnamed";
    };

    /**
     * @brief Benchmark result
     */
    struct BenchmarkResult {
        std::string benchmark_name;
        double average_time_ms = 0.0;
        double min_time_ms = std::numeric_limits<double>::max();
        double max_time_ms = 0.0;
        double standard_deviation_ms = 0.0;
        size_t peak_memory_usage_mb = 0;
        size_t memory_leaked_bytes = 0;
        int cache_hits = 0;
        int cache_misses = 0;
        std::chrono::system_clock::time_point timestamp;
    };

    /**
     * @brief Run benchmark
     */
    template<typename Func, typename... Args>
    static BenchmarkResult run_benchmark(
        const std::string& name,
        Func func,
        const BenchmarkConfig& config = BenchmarkConfig{},
        Args&&... args) {

        BenchmarkResult result;
        result.benchmark_name = name;
        result.timestamp = std::chrono::system_clock::now();

        // Warmup
        for (int i = 0; i < config.warmup_iterations; ++i) {
            func(std::forward<Args>(args)...);
        }

        if (config.enable_cache_clearing) {
            // Clear caches between runs
            auto& cache = MeshCacheSystem::instance();
            cache.clear();
        }

        std::vector<double> times;
        times.reserve(config.measurement_iterations);

        size_t initial_memory = 0;
        if (config.enable_memory_tracking) {
            auto profiler = PerformanceProfiler::instance();
            auto mem_summary = profiler.get_memory_summary();
            initial_memory = mem_summary.current_usage;
        }

        // Measurement
        for (int i = 0; i < config.measurement_iterations; ++i) {
            auto start = std::chrono::high_resolution_clock::now();
            func(std::forward<Args>(args)...);
            auto end = std::chrono::high_resolution_clock::now();

            double time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
                end - start).count() / 1000.0;
            times.push_back(time_ms);
        }

        if (config.enable_memory_tracking) {
            auto profiler = PerformanceProfiler::instance();
            auto mem_summary = profiler.get_memory_summary();
            result.peak_memory_usage_mb = mem_summary.peak_usage / 1024 / 1024;
            result.memory_leaked_bytes = mem_summary.current_usage > initial_memory ?
                                       mem_summary.current_usage - initial_memory : 0;
        }

        // Calculate statistics
        result.average_time_ms = std::accumulate(times.begin(), times.end(), 0.0) / times.size();
        result.min_time_ms = *std::min_element(times.begin(), times.end());
        result.max_time_ms = *std::max_element(times.begin(), times.end());

        double variance = 0.0;
        for (double time : times) {
            double diff = time - result.average_time_ms;
            variance += diff * diff;
        }
        variance /= times.size();
        result.standard_deviation_ms = std::sqrt(variance);

        return result;
    }

    /**
     * @brief Compare two benchmark results
     */
    static struct ComparisonResult {
        double speedup_factor = 1.0;
        double improvement_percent = 0.0;
        std::string conclusion;
        bool is_significant = false;
    } compare_benchmarks(
        const BenchmarkResult& baseline,
        const BenchmarkResult& improved);
};

} // namespace performance
} // namespace turbo_snail