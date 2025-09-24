/**
 * @file ai_performance_monitor.hpp
 * @brief AI Performance Monitoring and Validation System
 *
 * Comprehensive performance monitoring and validation including:
 * - Real-time performance metrics tracking
 * - AI optimization effectiveness validation
 * - Quality assessment and benchmarking
 * - Resource usage monitoring
 * - Automated testing and validation
 */

#pragma once

#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <thread>
#include <mutex>
#include <unordered_map>

#include "ai_toolpath_optimizer.hpp"
#include "smart_corner_optimizer.hpp"
#include "real_time_adaptation_system.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace ai {

/**
 * @brief Performance metric types
 */
enum class MetricType {
    TIMING,           // Time-based metrics
    QUALITY,          // Quality-based metrics
    PERFORMANCE,      // Performance metrics
    RESOURCE,         // Resource usage metrics
    OPTIMIZATION,     // AI optimization metrics
    RELIABILITY       // System reliability metrics
};

/**
 * @brief Performance metric data
 */
struct PerformanceMetric {
    std::string name;
    MetricType type;
    double value;
    std::string unit;
    std::chrono::system_clock::time_point timestamp;
    std::map<std::string, std::string> metadata;

    PerformanceMetric(const std::string& n, MetricType t, double v, const std::string& u)
        : name(n), type(t), value(v), unit(u), timestamp(std::chrono::system_clock::now()) {}
};

/**
 * @brief Benchmark configuration
 */
struct BenchmarkConfig {
    std::string benchmark_name;
    int test_iterations = 5;
    double quality_threshold = 0.8;
    double performance_threshold = 0.7;
    bool enable_detailed_logging = true;
    bool save_results_to_file = true;
    std::string output_directory = "./benchmark_results/";
    std::vector<std::string> test_models;
};

/**
 * @brief Validation test result
 */
struct ValidationResult {
    std::string test_name;
    bool passed = false;
    double score = 0.0;                    // 0-1 score
    std::vector<std::string> issues;       // Issues found
    std::vector<std::string> recommendations; // Recommendations
    std::chrono::system_clock::time_point test_time;
    double test_duration = 0.0;            // Test duration in seconds

    // Detailed metrics
    std::map<std::string, double> detailed_metrics;
};

/**
 * @brief Performance monitoring configuration
 */
struct PerformanceMonitorConfig {
    // Monitoring settings
    bool enable_real_time_monitoring = true;
    std::chrono::milliseconds monitoring_interval = std::chrono::milliseconds(1000);
    bool enable_resource_monitoring = true;
    bool enable_quality_monitoring = true;

    // Validation settings
    bool enable_automated_validation = true;
    std::chrono::seconds validation_interval = std::chrono::seconds(300); // 5 minutes
    bool enable_continuous_testing = false;
    std::chrono::minutes testing_interval = std::chrono::minutes(60); // 1 hour

    // Alert thresholds
    double memory_usage_threshold_mb = 2048.0;  // Memory usage alert threshold
    double cpu_usage_threshold_percent = 80.0;   // CPU usage alert threshold
    double quality_degradation_threshold = 0.2;  // Quality degradation threshold
    double performance_degradation_threshold = 0.3; // Performance degradation threshold

    // Data retention
    size_t max_metrics_history = 10000;
    size_t max_validation_results = 1000;
    std::string data_storage_path = "./performance_data/";

    // Benchmark settings
    bool enable_periodic_benchmarks = true;
    std::chrono::hours benchmark_interval = std::chrono::hours(24); // Daily benchmarks
};

/**
 * @brief System health status
 */
struct SystemHealthStatus {
    enum class HealthLevel {
        EXCELLENT,    // System performing optimally
        GOOD,         // Minor issues, performance acceptable
        WARNING,      // Performance degraded, attention needed
        CRITICAL      // Critical issues, immediate attention required
    };

    HealthLevel overall_health = HealthLevel::GOOD;
    double health_score = 0.8;              // 0-1 overall health score
    std::vector<std::string> health_issues; // Current health issues
    std::vector<std::string> recommendations; // Recommendations for improvement

    // Component health scores
    double ai_optimizer_health = 1.0;
    double corner_optimizer_health = 1.0;
    double adaptation_system_health = 1.0;
    double integration_layer_health = 1.0;

    // Resource health
    double memory_health = 1.0;
    double cpu_health = 1.0;
    double disk_health = 1.0;

    std::chrono::system_clock::time_point last_assessment;
};

/**
 * @brief Performance monitoring and validation system
 */
class PerformanceMonitor {
public:
    /**
     * @brief Constructor
     * @param config Monitoring configuration
     */
    explicit PerformanceMonitor(const PerformanceMonitorConfig& config = PerformanceMonitorConfig());

    /**
     * @brief Destructor
     */
    ~PerformanceMonitor();

    /**
     * @brief Initialize the performance monitor
     * @param ai_optimizer AI toolpath optimizer reference
     * @param corner_optimizer Smart corner optimizer reference
     * @param adaptation_system Real-time adaptation system reference
     * @return True if initialization successful
     */
    bool initialize(std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
                   std::shared_ptr<SmartCornerOptimizer> corner_optimizer,
                   std::shared_ptr<RealTimeAdaptationSystem> adaptation_system);

    /**
     * @brief Start performance monitoring
     * @return True if started successfully
     */
    bool start_monitoring();

    /**
     * @brief Stop performance monitoring
     */
    void stop_monitoring();

    /**
     * @brief Check if monitoring is active
     * @return True if monitoring is active
     */
    bool is_monitoring() const;

    /**
     * @brief Record a performance metric
     * @param metric Performance metric to record
     */
    void record_metric(const PerformanceMetric& metric);

    /**
     * @brief Get current performance metrics
     * @param type Filter by metric type (optional)
     * @return Vector of performance metrics
     */
    std::vector<PerformanceMetric> get_metrics(MetricType type = MetricType::TIMING) const;

    /**
     * @brief Get current system health status
     * @return System health status
     */
    SystemHealthStatus get_system_health() const;

    /**
     * @brief Run comprehensive benchmark
     * @param config Benchmark configuration
     * @return Benchmark results
     */
    std::vector<ValidationResult> run_benchmark(const BenchmarkConfig& config);

    /**
     * @brief Run automated validation tests
     * @return Validation results
     */
    std::vector<ValidationResult> run_validation_tests();

    /**
     * @brief Get monitoring statistics
     * @return Monitoring statistics
     */
    struct MonitoringStats {
        size_t total_metrics_recorded = 0;
        size_t validation_tests_run = 0;
        size_t benchmarks_completed = 0;
        double average_quality_score = 0.0;
        double average_performance_score = 0.0;
        size_t alerts_triggered = 0;
        std::chrono::system_clock::time_point monitoring_start;
        std::chrono::system_clock::time_point last_metric;
        double uptime_hours = 0.0;

        // Data retention
        size_t metrics_in_memory = 0;
        size_t validation_results_in_memory = 0;
    };

    MonitoringStats get_statistics() const;

    /**
     * @brief Set alert callback for performance issues
     * @param callback Alert callback function
     */
    void set_alert_callback(std::function<void(const std::string&, double)> callback);

    /**
     * @brief Export performance data
     * @param filepath Output file path
     * @return True if export successful
     */
    bool export_performance_data(const std::string& filepath) const;

    /**
     * @brief Generate performance report
     * @return Performance report string
     */
    std::string generate_performance_report() const;

private:
    // Core monitoring methods
    void monitoring_loop();
    void validation_loop();
    void benchmark_loop();

    // Health assessment
    SystemHealthStatus assess_system_health() const;
    double calculate_health_score() const;
    std::vector<std::string> identify_health_issues() const;

    // Validation tests
    ValidationResult test_ai_optimizer_performance();
    ValidationResult test_corner_optimizer_effectiveness();
    ValidationResult test_adaptation_system_responsiveness();
    ValidationResult test_integration_layer_reliability();
    ValidationResult test_resource_utilization();
    ValidationResult test_quality_consistency();

    // Benchmark tests
    ValidationResult benchmark_speed_optimization();
    ValidationResult benchmark_quality_improvement();
    ValidationResult benchmark_memory_efficiency();
    ValidationResult benchmark_processing_time();
    ValidationResult benchmark_scalability();

    // Metric management
    void cleanup_old_metrics();
    void save_metrics_to_disk() const;
    void load_metrics_from_disk();

    // Alert system
    void check_alert_thresholds();
    void trigger_alert(const std::string& alert_message, double severity);
    bool is_alert_condition(const PerformanceMetric& metric) const;

    // Data analysis
    std::map<std::string, double> calculate_performance_trends() const;
    double calculate_quality_trend() const;
    double calculate_performance_trend() const;
    std::vector<std::string> generate_recommendations() const;

    // Utility methods
    std::string metric_type_to_string(MetricType type) const;
    std::string health_level_to_string(SystemHealthStatus::HealthLevel level) const;
    double calculate_average_metric(const std::string& metric_name, MetricType type) const;
    std::vector<PerformanceMetric> filter_metrics_by_time_range(
        const std::chrono::system_clock::time_point& start_time,
        const std::chrono::system_clock::time_point& end_time) const;

    // Member variables
    PerformanceMonitorConfig config_;
    MonitoringStats stats_;

    // External system references
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer_;
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer_;
    std::shared_ptr<RealTimeAdaptationSystem> adaptation_system_;

    // Thread management
    std::atomic<bool> is_running_;
    std::unique_ptr<std::thread> monitoring_thread_;
    std::unique_ptr<std::thread> validation_thread_;
    std::unique_ptr<std::thread> benchmark_thread_;

    // Data storage
    mutable std::mutex metrics_mutex_;
    mutable std::mutex validation_mutex_;
    std::vector<PerformanceMetric> metrics_;
    std::vector<ValidationResult> validation_results_;

    // System health
    mutable std::mutex health_mutex_;
    SystemHealthStatus current_health_;

    // Callbacks
    std::function<void(const std::string&, double)> alert_callback_;

    bool is_initialized_ = false;
};

/**
 * @brief Factory functions for creating performance monitors
 */

/**
 * @brief Create basic performance monitor
 * @param ai_optimizer AI toolpath optimizer
 * @param corner_optimizer Smart corner optimizer
 * @param adaptation_system Real-time adaptation system
 * @return Basic performance monitor
 */
std::unique_ptr<PerformanceMonitor> create_basic_performance_monitor(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer,
    std::shared_ptr<RealTimeAdaptationSystem> adaptation_system);

/**
 * @brief Create comprehensive performance monitor
 * @param ai_optimizer AI toolpath optimizer
 * @param corner_optimizer Smart corner optimizer
 * @param adaptation_system Real-time adaptation system
 * @return Comprehensive performance monitor
 */
std::unique_ptr<PerformanceMonitor> create_comprehensive_performance_monitor(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer,
    std::shared_ptr<RealTimeAdaptationSystem> adaptation_system);

/**
 * @brief Create production-ready performance monitor
 * @param ai_optimizer AI toolpath optimizer
 * @param corner_optimizer Smart corner optimizer
 * @param adaptation_system Real-time adaptation system
 * @return Production-ready performance monitor
 */
std::unique_ptr<PerformanceMonitor> create_production_performance_monitor(
    std::shared_ptr<AIToolpathOptimizer> ai_optimizer,
    std::shared_ptr<SmartCornerOptimizer> corner_optimizer,
    std::shared_ptr<RealTimeAdaptationSystem> adaptation_system);

} // namespace ai
} // namespace turbo_snail