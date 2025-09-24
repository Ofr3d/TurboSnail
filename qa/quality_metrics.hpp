/**
 * @file quality_metrics.hpp
 * @brief Quality metrics collection and analysis for TurboSnail
 */

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <atomic>
#include <memory>

namespace turbo_snail {
namespace qa {

/**
 * @brief Code quality metrics
 */
struct CodeQualityMetrics {
    // Coverage metrics
    double unit_test_coverage = 0.0;        // Percentage (0-100)
    double integration_test_coverage = 0.0;  // Percentage (0-100)
    double system_test_coverage = 0.0;       // Percentage (0-100)

    // Complexity metrics
    double average_cyclomatic_complexity = 0.0;
    int max_function_complexity = 0;
    int total_functions = 0;
    int complex_functions_count = 0;  // Functions with complexity > 10

    // Duplication metrics
    double code_duplication_percentage = 0.0;
    int total_lines_of_code = 0;
    int duplicated_lines = 0;

    // Documentation metrics
    double documentation_coverage = 0.0;     // Percentage of documented APIs
    int undocumented_apis = 0;
    int total_apis = 0;

    // Style metrics
    int style_violations = 0;
    int compilation_warnings = 0;
    int static_analysis_issues = 0;

    // Timestamp
    std::chrono::system_clock::time_point collection_time;
};

/**
 * @brief Performance metrics
 */
struct PerformanceMetrics {
    // Slicing performance
    double slicing_speed_triangles_per_sec = 0.0;
    double average_slicing_time_ms = 0.0;
    double max_slicing_time_ms = 0.0;
    double min_slicing_time_ms = 0.0;

    // Memory performance
    size_t peak_memory_usage_mb = 0;
    size_t average_memory_usage_mb = 0;
    double memory_efficiency_ratio = 0.0;  // Used memory vs allocated memory

    // GPU performance
    double gpu_utilization_percentage = 0.0;
    double gpu_memory_usage_mb = 0.0;
    double gpu_compute_speedup = 0.0;  // Speedup over CPU

    // I/O performance
    double file_load_speed_mb_per_sec = 0.0;
    double gcode_generation_speed_lines_per_sec = 0.0;
    double mesh_processing_speed_triangles_per_sec = 0.0;

    // Concurrency performance
    double thread_utilization_percentage = 0.0;
    double parallel_efficiency = 0.0;  // Speedup vs theoretical maximum
    int active_threads = 0;

    // Benchmark results
    std::unordered_map<std::string, double> benchmark_results;
    std::unordered_map<std::string, double> regression_metrics;

    // Timestamp
    std::chrono::system_clock::time_point collection_time;
};

/**
 * @brief Reliability metrics
 */
struct ReliabilityMetrics {
    // Crash metrics
    int total_test_runs = 0;
    int crash_count = 0;
    double crash_rate = 0.0;  // Crashes per 1000 runs

    // Error handling
    int total_error_conditions = 0;
    int handled_gracefully = 0;
    double error_recovery_rate = 0.0;  // Percentage

    // Edge case coverage
    int total_edge_cases = 0;
    int covered_edge_cases = 0;
    double edge_case_coverage_percentage = 0.0;

    // Load testing
    double max_load_factor = 0.0;  // Tested load factor (1.0 = normal load)
    double load_stability_factor = 0.0;  // Stability under load (0-1)

    // Stress testing
    double max_concurrent_operations = 0.0;
    double stress_failure_rate = 0.0;  // Failure rate under stress

    // Long-running stability
    double uptime_hours = 0.0;
    int memory_leaks_detected = 0;
    int resource_leaks_detected = 0;

    // Timestamp
    std::chrono::system_clock::time_point collection_time;
};

/**
 * @brief Security metrics
 */
struct SecurityMetrics {
    // Vulnerability counts
    int critical_vulnerabilities = 0;
    int high_vulnerabilities = 0;
    int medium_vulnerabilities = 0;
    int low_vulnerabilities = 0;
    int total_vulnerabilities = 0;

    // Input validation
    int input_validation_tests = 0;
    int input_validation_failures = 0;
    double input_validation_success_rate = 0.0;

    // Buffer safety
    int buffer_operations_tested = 0;
    int buffer_overflows_detected = 0;
    double buffer_safety_rate = 0.0;

    // Resource management
    int resource_operations_tested = 0;
    int resource_leaks_detected = 0;
    double resource_safety_rate = 0.0;

    // Authentication and authorization
    int auth_tests = 0;
    int auth_failures = 0;
    double auth_success_rate = 0.0;

    // Data protection
    int data_protection_tests = 0;
    int data_breaches_detected = 0;
    double data_protection_rate = 0.0;

    // Security scanning results
    std::vector<std::string> security_scans;
    std::vector<std::string> vulnerabilities_found;

    // Timestamp
    std::chrono::system_clock::time_point collection_time;
};

/**
 * @brief Comprehensive quality metrics
 */
struct QualityMetrics {
    CodeQualityMetrics code_quality;
    PerformanceMetrics performance;
    ReliabilityMetrics reliability;
    SecurityMetrics security;

    // Overall scores
    double overall_quality_score = 0.0;      // 0-100
    double code_quality_score = 0.0;         // 0-100
    double performance_score = 0.0;           // 0-100
    double reliability_score = 0.0;           // 0-100
    double security_score = 0.0;              // 0-100

    // Trend analysis
    std::vector<double> quality_history;      // Last 30 days
    std::vector<double> performance_history;  // Last 30 days
    std::vector<double> reliability_history;  // Last 30 days
    std::vector<double> security_history;     // Last 30 days

    // Metadata
    std::string test_run_id;
    std::chrono::system_clock::time_point collection_time;
    std::string build_version;
    std::string test_environment;
};

/**
 * @brief Metrics collector interface
 */
class MetricsCollector {
public:
    virtual ~MetricsCollector() = default;

    // Collection methods
    virtual CodeQualityMetrics collect_code_quality_metrics() = 0;
    virtual PerformanceMetrics collect_performance_metrics() = 0;
    virtual ReliabilityMetrics collect_reliability_metrics() = 0;
    virtual SecurityMetrics collect_security_metrics() = 0;
    virtual QualityMetrics collect_all_metrics() = 0;

    // Historical data
    virtual std::vector<QualityMetrics> get_historical_metrics(int days = 30) = 0;
    virtual bool save_metrics(const QualityMetrics& metrics) = 0;
    virtual bool load_metrics(const std::string& filename) = 0;

    // Analysis
    virtual double calculate_quality_score(const QualityMetrics& metrics) = 0;
    virtual std::vector<std::string> analyze_trends(const std::vector<QualityMetrics>& history) = 0;
    virtual std::vector<std::string> generate_recommendations(const QualityMetrics& metrics) = 0;
};

/**
 * @brief Real-time metrics collector
 */
class RealTimeMetricsCollector : public MetricsCollector {
public:
    RealTimeMetricsCollector();
    ~RealTimeMetricsCollector() override;

    // MetricsCollector implementation
    CodeQualityMetrics collect_code_quality_metrics() override;
    PerformanceMetrics collect_performance_metrics() override;
    ReliabilityMetrics collect_reliability_metrics() override;
    SecurityMetrics collect_security_metrics() override;
    QualityMetrics collect_all_metrics() override;

    // Real-time monitoring
    void start_monitoring();
    void stop_monitoring();
    bool is_monitoring() const;
    QualityMetrics get_current_metrics() const;

    // Historical data
    std::vector<QualityMetrics> get_historical_metrics(int days = 30) override;
    bool save_metrics(const QualityMetrics& metrics) override;
    bool load_metrics(const std::string& filename) override;

    // Analysis
    double calculate_quality_score(const QualityMetrics& metrics) override;
    std::vector<std::string> analyze_trends(const std::vector<QualityMetrics>& history) override;
    std::vector<std::string> generate_recommendations(const QualityMetrics& metrics) override;

private:
    // Implementation details
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Metrics utilities
 */
class MetricsUtils {
public:
    // Score calculation
    static double calculate_code_quality_score(const CodeQualityMetrics& metrics);
    static double calculate_performance_score(const PerformanceMetrics& metrics);
    static double calculate_reliability_score(const ReliabilityMetrics& metrics);
    static double calculate_security_score(const SecurityMetrics& metrics);

    // Trend analysis
    static double calculate_trend(const std::vector<double>& values);
    static bool is_regression(const std::vector<double>& values, double threshold = 5.0);
    static double calculate_stability(const std::vector<double>& values);

    // Comparison
    static double compare_metrics(const QualityMetrics& current, const QualityMetrics& baseline);
    static std::vector<std::string> find_regressions(const QualityMetrics& current, const QualityMetrics& baseline);

    // Formatting
    static std::string format_metric_value(double value, const std::string& unit);
    static std::string format_score(double score);
    static std::string format_timestamp(const std::chrono::system_clock::time_point& time);

private:
    MetricsUtils() = delete;  // Static class
};

} // namespace qa
} // namespace turbo_snail