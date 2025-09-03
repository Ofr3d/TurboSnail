#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "performance_timer.hpp"
#include "logging.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <chrono>
#include <memory>

namespace turbo_snail {
namespace utils {

// Comprehensive benchmarking result
struct BenchmarkResult {
    std::string test_name;
    std::string configuration_name;
    
    // Performance metrics
    double average_processing_time_ms = 0.0;
    double min_processing_time_ms = 0.0;
    double max_processing_time_ms = 0.0;
    double std_dev_processing_time_ms = 0.0;
    
    // Memory metrics
    double peak_memory_usage_mb = 0.0;
    double average_memory_usage_mb = 0.0;
    
    // Quality metrics
    double average_surface_quality = 0.0;
    double average_adhesion_quality = 0.0;
    double average_dimensional_accuracy = 0.0;
    double average_strength_prediction = 0.0;
    
    // Efficiency metrics
    double average_print_time_min = 0.0;
    double average_material_usage_g = 0.0;
    double average_energy_usage_kwh = 0.0;
    
    // Improvement metrics
    double speed_improvement_percent = 0.0;
    double quality_improvement_percent = 0.0;
    double strength_improvement_percent = 0.0;
    double material_savings_percent = 0.0;
    
    // AI system performance
    double genetic_algorithm_usage_percent = 0.0;
    double neural_network_usage_percent = 0.0;
    double rl_adaptation_usage_percent = 0.0;
    double ai_optimization_time_ms = 0.0;
    
    // Success metrics
    double success_rate = 0.0;
    int total_runs = 0;
    int successful_runs = 0;
    std::vector<std::string> error_messages;
    
    // Raw data for statistical analysis
    std::vector<double> individual_times_ms;
    std::vector<double> individual_quality_scores;
    std::vector<double> individual_memory_usage_mb;
    
    // Comparison baselines
    double baseline_time_ms = 0.0;
    double baseline_quality = 0.0;
    double performance_ratio = 0.0; // vs baseline
    
    // System information
    std::string system_info;
    std::string timestamp;
    int cpu_cores = 0;
    std::string gpu_info;
};

// Benchmark test configuration
struct BenchmarkTest {
    std::string name;
    std::string description;
    std::vector<std::string> test_files;
    core::MakoSlicingConfig config;
    int iterations = 3;
    bool measure_memory = true;
    bool compare_to_baseline = true;
    std::string baseline_config_name = "basic";
    
    // Test-specific parameters
    std::unordered_map<std::string, std::string> parameters;
};

// Main benchmark suite
class BenchmarkSuite {
public:
    BenchmarkSuite();
    ~BenchmarkSuite();
    
    // Test registration
    void register_test(const BenchmarkTest& test);
    void register_standard_tests(); // Pre-defined standard tests
    void register_ai_comparison_tests(); // AI vs non-AI comparisons
    void register_stress_tests(); // Performance stress tests
    void register_regression_tests(); // Performance regression detection
    
    // Benchmark execution
    BenchmarkResult run_single_test(const std::string& test_name);
    std::vector<BenchmarkResult> run_all_tests();
    std::vector<BenchmarkResult> run_test_suite(const std::vector<std::string>& test_names);
    
    // Comparative benchmarking
    std::vector<BenchmarkResult> compare_configurations(
        const std::vector<std::string>& config_names,
        const std::string& test_name);
    
    std::vector<BenchmarkResult> benchmark_ai_systems(
        const std::vector<std::string>& test_meshes);
    
    BenchmarkResult benchmark_scaling(
        const std::string& test_file,
        const std::vector<int>& thread_counts);
    
    // Performance analysis
    struct PerformanceAnalysis {
        std::string analysis_summary;
        std::vector<std::string> performance_insights;
        std::vector<std::string> optimization_recommendations;
        std::unordered_map<std::string, double> key_metrics;
        std::string performance_grade; // A, B, C, D, F
        double overall_score = 0.0; // 0-100
    };
    
    PerformanceAnalysis analyze_results(const std::vector<BenchmarkResult>& results);
    PerformanceAnalysis detect_regressions(
        const std::vector<BenchmarkResult>& current_results,
        const std::vector<BenchmarkResult>& baseline_results);
    
    // Reporting
    void generate_html_report(
        const std::vector<BenchmarkResult>& results,
        const std::string& output_file);
    
    void generate_csv_report(
        const std::vector<BenchmarkResult>& results,
        const std::string& output_file);
    
    void generate_json_report(
        const std::vector<BenchmarkResult>& results,
        const std::string& output_file);
    
    std::string generate_summary_report(const std::vector<BenchmarkResult>& results);
    
    // System profiling
    struct SystemProfile {
        std::string cpu_info;
        double total_memory_gb;
        std::string gpu_info;
        std::string os_info;
        int available_cores;
        bool gpu_acceleration_available;
        std::vector<std::string> available_optimizations;
    };
    
    SystemProfile profile_system();
    void log_system_info();
    
    // Configuration management
    void add_configuration(const std::string& name, const core::MakoSlicingConfig& config);
    void load_configurations_from_file(const std::string& config_file);
    std::vector<std::string> get_available_configurations() const;
    
    // Test data management
    void add_test_mesh(const std::string& name, const std::string& file_path);
    void generate_synthetic_test_meshes(int count, const std::string& output_dir);
    std::vector<std::string> get_available_test_meshes() const;
    
    // Performance tracking
    void enable_continuous_monitoring(bool enabled);
    void set_performance_baseline(const std::string& test_name, const BenchmarkResult& baseline);
    void check_performance_regression(double threshold_percent = 10.0);
    
    // Advanced features
    void enable_profiling(bool enabled); // Detailed CPU/memory profiling
    void set_memory_limit(size_t limit_mb); // Memory usage limit
    void set_time_limit(double limit_seconds); // Time limit per test
    
    // Statistical analysis
    struct StatisticalSummary {
        double mean;
        double median;
        double std_deviation;
        double min_value;
        double max_value;
        double percentile_95;
        double percentile_99;
        int sample_count;
    };
    
    StatisticalSummary calculate_statistics(const std::vector<double>& values);
    double calculate_confidence_interval(const std::vector<double>& values, double confidence_level = 0.95);
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    std::unordered_map<std::string, BenchmarkTest> registered_tests_;
    std::unordered_map<std::string, core::MakoSlicingConfig> configurations_;
    std::unordered_map<std::string, std::string> test_meshes_;
    std::unordered_map<std::string, BenchmarkResult> performance_baselines_;
    
    bool continuous_monitoring_enabled_;
    bool profiling_enabled_;
    size_t memory_limit_mb_;
    double time_limit_seconds_;
    
    // Internal benchmark execution
    BenchmarkResult execute_benchmark(
        const BenchmarkTest& test,
        const core::MakoSlicingConfig& config,
        const std::string& config_name);
    
    double measure_memory_usage() const;
    std::string get_system_timestamp() const;
    
    // Analysis helpers
    std::string grade_performance(double score);
    std::vector<std::string> generate_recommendations(const BenchmarkResult& result);
    
    // Report generation helpers
    std::string format_duration(double milliseconds) const;
    std::string format_memory(double megabytes) const;
    std::string format_percentage(double value) const;
};

// Predefined benchmark configurations
namespace benchmark_configs {
    core::MakoSlicingConfig create_speed_config();
    core::MakoSlicingConfig create_quality_config();
    core::MakoSlicingConfig create_balanced_config();
    core::MakoSlicingConfig create_ai_disabled_config();
    core::MakoSlicingConfig create_ai_full_config();
    core::MakoSlicingConfig create_stress_test_config();
}

// Standard benchmark test generators
namespace benchmark_tests {
    std::vector<BenchmarkTest> create_standard_suite();
    std::vector<BenchmarkTest> create_ai_comparison_suite();
    std::vector<BenchmarkTest> create_performance_regression_suite();
    std::vector<BenchmarkTest> create_stress_test_suite();
    
    BenchmarkTest create_speed_test(const std::vector<std::string>& test_files);
    BenchmarkTest create_quality_test(const std::vector<std::string>& test_files);
    BenchmarkTest create_memory_test(const std::vector<std::string>& test_files);
    BenchmarkTest create_scalability_test(const std::vector<std::string>& test_files);
}

// Utility functions for benchmark data analysis
namespace benchmark_utils {
    double calculate_performance_score(const BenchmarkResult& result);
    std::string classify_mesh_complexity(const std::string& mesh_file);
    std::vector<std::string> identify_performance_bottlenecks(const BenchmarkResult& result);
    
    // Data visualization helpers (for external tools)
    std::string generate_gnuplot_script(const std::vector<BenchmarkResult>& results);
    std::string generate_python_analysis_script(const std::vector<BenchmarkResult>& results);
}

// Performance monitoring for continuous integration
class ContinuousPerformanceMonitor {
public:
    ContinuousPerformanceMonitor(const std::string& config_file);
    
    void run_daily_benchmarks();
    void run_regression_tests();
    void alert_performance_degradation(double threshold = 15.0);
    
    void set_notification_webhook(const std::string& webhook_url);
    void set_results_database(const std::string& db_connection);
    
    struct PerformanceAlert {
        std::string test_name;
        double performance_degradation_percent;
        std::string alert_level; // "warning", "critical"
        std::string timestamp;
        std::string details;
    };
    
    std::vector<PerformanceAlert> get_recent_alerts(int days = 7);
    
private:
    std::unique_ptr<BenchmarkSuite> benchmark_suite_;
    std::string config_file_;
    std::string webhook_url_;
    std::string database_connection_;
};

} // namespace utils
} // namespace turbo_snail