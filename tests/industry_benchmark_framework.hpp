/**
 * @file industry_benchmark_framework.hpp
 * @brief Industry-Standard Performance Benchmarking Framework for TurboSnail
 *
 * This framework provides comprehensive benchmarking capabilities including:
 * - Competitor comparison (PrusaSlicer, OrcaSlicer, Cura)
 * - Industry-standard test models and scenarios
 * - Production workload simulation
 * - Automated regression detection
 * - Real-time performance monitoring
 * - Comprehensive reporting and analysis
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <memory>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <numeric>
#include <thread>
#include <future>
#include <mutex>

#include "testing_framework.hpp"
#include "performance_validation_suite.hpp"

namespace turbo_snail {
namespace benchmarking {

/**
 * @brief Industry-standard test model specifications
 */
struct IndustryTestModel {
    std::string name;
    std::string file_path;
    std::string description;
    size_t triangle_count;
    double file_size_mb;
    std::string category;
    std::string difficulty;
    double baseline_time_prusa;     // seconds
    double baseline_time_orca;      // seconds
    double baseline_time_cura;      // seconds
};

/**
 * @brief Competitor slicer configuration
 */
struct CompetitorConfig {
    std::string name;
    std::string executable_path;
    std::string version;
    std::vector<std::string> default_args;
    bool available;
    std::string install_path;
};

/**
 * @brief Comprehensive benchmark result with industry comparison
 */
struct IndustryBenchmarkResult {
    std::string test_model_name;
    std::string category;
    size_t triangle_count;
    double file_size_mb;

    // TurboSnail performance
    double turbosnail_time_seconds;
    double turbosnail_memory_mb;
    double turbosnail_cpu_percent;
    double turbosnail_triangles_per_second;

    // Competitor performance
    double prusa_time_seconds;
    double orca_time_seconds;
    double cura_time_seconds;

    // Performance comparisons
    double speedup_vs_prusa;
    double speedup_vs_orca;
    double speedup_vs_cura;
    double industry_rank;

    // Quality metrics
    double gcode_quality_score;
    double slice_accuracy_score;
    double optimization_efficiency;

    // Metadata
    std::chrono::system_clock::time_point timestamp;
    std::string hardware_config;
    bool success;
    std::string error_message;

    IndustryBenchmarkResult() : turbosnail_time_seconds(0), prusa_time_seconds(0),
                              orca_time_seconds(0), cura_time_seconds(0),
                              speedup_vs_prusa(0), speedup_vs_orca(0), speedup_vs_cura(0),
                              industry_rank(0), gcode_quality_score(0),
                              slice_accuracy_score(0), optimization_efficiency(0),
                              success(false) {}
};

/**
 * @brief Performance regression detection result
 */
struct RegressionResult {
    std::string test_name;
    double current_performance;
    double baseline_performance;
    double regression_percent;
    bool is_regression;
    double regression_threshold;
    std::string severity;
    std::string recommendation;

    RegressionResult() : current_performance(0), baseline_performance(0),
                        regression_percent(0), is_regression(false),
                        regression_threshold(5.0) {}
};

/**
 * @brief Real-time performance metrics
 */
struct RealTimeMetrics {
    double cpu_usage_percent;
    double memory_usage_mb;
    double gpu_usage_percent;
    double disk_io_mb_s;
    double network_io_mb_s;
    double triangles_processed_per_second;
    double layers_generated_per_second;
    std::chrono::system_clock::time_point timestamp;

    RealTimeMetrics() : cpu_usage_percent(0), memory_usage_mb(0), gpu_usage_percent(0),
                       disk_io_mb_s(0), network_io_mb_s(0), triangles_processed_per_second(0),
                       layers_generated_per_second(0) {}
};

/**
 * @brief Industry-Standard Benchmarking Framework
 */
class IndustryBenchmarkFramework {
private:
    std::vector<IndustryTestModel> test_models_;
    std::map<std::string, CompetitorConfig> competitors_;
    std::vector<IndustryBenchmarkResult> benchmark_results_;
    std::vector<RegressionResult> regression_results_;
    std::vector<RealTimeMetrics> realtime_metrics_;

    // Benchmark configuration
    std::string output_directory_;
    int max_concurrent_tests_;
    double regression_threshold_;
    bool enable_competitor_testing_;
    bool enable_realtime_monitoring_;
    bool generate_comprehensive_report_;

    // Threading
    std::mutex results_mutex_;
    std::mutex metrics_mutex_;
    std::atomic<bool> monitoring_active_;

    // Performance baseline storage
    std::map<std::string, double> performance_baselines_;

public:
    IndustryBenchmarkFramework();
    ~IndustryBenchmarkFramework();

    // Core benchmarking methods
    std::vector<IndustryBenchmarkResult> run_comprehensive_benchmarks();
    std::vector<IndustryBenchmarkResult> run_competitor_comparison();
    std::vector<IndustryBenchmarkResult> run_production_workload_simulation();

    // Real-time monitoring
    void start_realtime_monitoring();
    void stop_realtime_monitoring();
    std::vector<RealTimeMetrics> get_realtime_metrics() const;

    // Regression detection
    std::vector<RegressionResult> detect_performance_regressions();
    bool update_performance_baselines();

    // Industry-standard test models
    void register_industry_test_models();
    void register_competitor_slicers();

    // Reporting and analysis
    void generate_industry_benchmark_report();
    void generate_competitor_analysis_report();
    void generate_regression_report();
    void generate_performance_trends_report();

    // Configuration
    void configure_benchmark_settings(const std::string& output_dir, int max_threads = 8,
                                     double regression_threshold = 5.0);

    // Results access
    const std::vector<IndustryBenchmarkResult>& get_benchmark_results() const;
    const std::vector<RegressionResult>& get_regression_results() const;

private:
    // Benchmark execution helpers
    IndustryBenchmarkResult benchmark_single_model(const IndustryTestModel& model);
    IndustryBenchmarkResult benchmark_with_competitors(const IndustryTestModel& model);

    // Competitor execution
    double execute_competitor_benchmark(const CompetitorConfig& competitor,
                                      const std::string& model_path);

    // Real-time monitoring
    void monitoring_thread_func();
    RealTimeMetrics collect_system_metrics();

    // Quality assessment
    double assess_gcode_quality(const std::string& gcode_file);
    double assess_slice_accuracy(const std::string& original_model,
                                const std::string& sliced_gcode);
    double calculate_optimization_efficiency(const IndustryBenchmarkResult& result);

    // Industry ranking calculation
    double calculate_industry_rank(const IndustryBenchmarkResult& result);

    // Report generation helpers
    void generate_html_report();
    void generate_json_report();
    void generate_csv_report();

    // Utility functions
    std::string get_hardware_fingerprint();
    double calculate_geometric_mean(const std::vector<double>& values);
    std::string format_performance_comparison(const IndustryBenchmarkResult& result);

    // Industry-standard test models registry
    void initialize_industry_test_models();
    void initialize_competitor_configurations();
};

/**
 * @brief Production workload simulator
 */
class ProductionWorkloadSimulator {
private:
    struct WorkloadScenario {
        std::string name;
        std::string description;
        int concurrent_models;
        int total_models;
        std::vector<std::string> model_types;
        double duration_minutes;
        bool stress_test;
    };

    std::vector<WorkloadScenario> scenarios_;

public:
    ProductionWorkloadSimulator();

    // Workload simulation methods
    struct SimulationResult {
        std::string scenario_name;
        double total_time_seconds;
        double avg_time_per_model;
        double max_memory_usage_mb;
        double avg_cpu_usage_percent;
        int models_processed;
        int success_count;
        int failure_count;
        double throughput_models_per_hour;
        bool success;
        std::string error_message;
    };

    SimulationResult run_workload_simulation(const WorkloadScenario& scenario);
    std::vector<SimulationResult> run_all_scenarios();

    // Predefined scenarios
    WorkloadScenario get_small_workshop_scenario();
    WorkloadScenario get_medium_production_scenario();
    WorkloadScenario get_large_enterprise_scenario();
    WorkloadScenario get_stress_test_scenario();

private:
    std::vector<std::string> generate_workload_models(const WorkloadScenario& scenario);
    SimulationResult execute_concurrent_workload(const WorkloadScenario& scenario,
                                               const std::vector<std::string>& model_files);
};

/**
 * @brief Automated regression detection system
 */
class RegressionDetectionSystem {
private:
    struct PerformanceBaseline {
        std::string test_name;
        double performance_value;
        std::string metric_type;
        std::chrono::system_clock::time_point timestamp;
        std::string hardware_config;
        double standard_deviation;
        int sample_count;
    };

    std::map<std::string, PerformanceBaseline> baselines_;
    std::vector<RegressionResult> regression_history_;

public:
    RegressionDetectionSystem();

    // Baseline management
    bool load_baselines_from_file(const std::string& filename);
    bool save_baselines_to_file(const std::string& filename);
    bool update_baseline(const std::string& test_name, double performance_value,
                        const std::string& metric_type);

    // Regression detection
    std::vector<RegressionResult> check_for_regressions(
        const std::map<std::string, double>& current_results,
        double threshold_percent = 5.0);

    bool is_regression_detected(const std::string& test_name,
                              double current_value);

    // Trend analysis
    std::vector<RegressionResult> get_regression_trends(int days = 30);
    std::string generate_regression_summary();

    // Configuration
    void set_regression_threshold(double threshold_percent);
    void set_minimum_sample_count(int count);

private:
    double regression_threshold_;
    int minimum_sample_count_;

    double calculate_regression_significance(const PerformanceBaseline& baseline,
                                           double current_value);
    std::string determine_regression_severity(double regression_percent);
    std::string generate_regression_recommendation(const RegressionResult& result);
};

/**
 * @brief Real-time performance monitoring system
 */
class RealTimePerformanceMonitor {
private:
    std::vector<RealTimeMetrics> metrics_history_;
    std::thread monitoring_thread_;
    std::atomic<bool> monitoring_active_;
    std::mutex metrics_mutex_;

    int monitoring_interval_ms_;
    int max_history_size_;

public:
    RealTimePerformanceMonitor();
    ~RealTimePerformanceMonitor();

    // Monitoring control
    void start_monitoring(int interval_ms = 1000);
    void stop_monitoring();
    bool is_monitoring_active() const;

    // Metrics collection
    RealTimeMetrics get_current_metrics();
    std::vector<RealTimeMetrics> get_metrics_history(int minutes = 60);
    std::vector<RealTimeMetrics> get_metrics_history_range(
        const std::chrono::system_clock::time_point& start,
        const std::chrono::system_clock::time_point& end);

    // Performance analysis
    double calculate_average_cpu_usage(int minutes = 5);
    double calculate_average_memory_usage(int minutes = 5);
    double calculate_peak_memory_usage(int minutes = 5);
    std::vector<RealTimeMetrics> detect_performance_anomalies(int minutes = 30);

    // Alert system
    struct PerformanceAlert {
        std::string alert_type;
        std::string message;
        double severity;
        std::chrono::system_clock::time_point timestamp;
        RealTimeMetrics metrics;
    };

    std::vector<PerformanceAlert> check_performance_thresholds(
        double max_cpu = 90.0, double max_memory = 80.0, double max_gpu = 95.0);

    // Configuration
    void set_monitoring_interval(int interval_ms);
    void set_max_history_size(int size);

private:
    void monitoring_loop();
    RealTimeMetrics collect_system_metrics_internal();
    bool is_performance_anomaly(const RealTimeMetrics& metrics);
    double calculate_performance_score(const RealTimeMetrics& metrics);
};

/**
 * @brief Convenience functions for industry benchmarking
 */
inline std::vector<IndustryBenchmarkResult> run_industry_benchmarks() {
    IndustryBenchmarkFramework framework;
    return framework.run_comprehensive_benchmarks();
}

inline std::vector<RegressionResult> check_performance_regressions() {
    IndustryBenchmarkFramework framework;
    return framework.detect_performance_regressions();
}

inline void start_performance_monitoring() {
    IndustryBenchmarkFramework framework;
    framework.start_realtime_monitoring();
}

} // namespace benchmarking
} // namespace turbo_snail