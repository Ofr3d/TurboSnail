/**
 * @file commercial_slicer_benchmark.hpp
 * @brief Comprehensive benchmarking framework against commercial slicers (OrcaSlicer, PrusaSlicer, Cura)
 *
 * This framework provides independent validation of TurboSnail's claimed 20-50x performance improvements
 * through rigorous testing against established commercial slicers.
 */

#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <memory>
#include <map>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>

#include "testing_framework.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

namespace turbo_snail {
namespace validation {

/**
 * @brief Commercial slicer types for comparison
 */
enum class CommercialSlicer {
    ORCASLICER,
    PRUSASLICER,
    CURA,
    SIMPLIFY3D,
    SUPERSLICER
};

/**
 * @brief Benchmark test scenarios
 */
enum class BenchmarkScenario {
    SMALL_MESH,        // < 10K triangles
    MEDIUM_MESH,       // 10K-100K triangles
    LARGE_MESH,        // 100K-500K triangles
    HUGE_MESH,         // > 500K triangles
    COMPLEX_GEOMETRY,  // Organic shapes, overhangs
    TECHNICAL_MODEL,   // Mechanical parts, precision
    ARTISTIC_MODEL,    // Sculptures, organic forms
    REAL_WORLD         // Typical user models
};

/**
 * @brief Test configuration for commercial slicer benchmarks
 */
struct CommercialBenchmarkConfig {
    BenchmarkScenario scenario;
    size_t triangle_count;
    double layer_height_mm;
    std::string model_name;
    std::string model_path;
    int num_iterations = 5;
    int warmup_iterations = 2;
    bool enable_gpu_comparison = true;
    bool measure_memory_usage = true;
    bool measure_cpu_usage = true;
    std::vector<CommercialSlicer> target_slicers = {
        CommercialSlicer::ORCASLICER,
        CommercialSlicer::PRUSASLICER,
        CommercialSlicer::CURA
    };
};

/**
 * @brief Detailed performance metrics for a single slicer run
 */
struct SlicerPerformanceMetrics {
    std::string slicer_name;
    std::string slicer_version;
    double total_time_seconds;
    double preprocessing_time_seconds;
    double slicing_time_seconds;
    double toolpath_generation_time_seconds;
    double gcode_generation_time_seconds;
    size_t peak_memory_usage_mb;
    double average_cpu_usage_percent;
    size_t layers_generated;
    double total_filament_usage_mm;
    double estimated_print_time_hours;
    bool success;
    std::string error_message;
    std::vector<std::string> warnings;

    // GPU-specific metrics (if applicable)
    bool used_gpu_acceleration;
    double gpu_processing_time_seconds;
    double gpu_memory_usage_mb;
    double gpu_utilization_percent;

    SlicerPerformanceMetrics() : total_time_seconds(0), preprocessing_time_seconds(0),
                                 slicing_time_seconds(0), toolpath_generation_time_seconds(0),
                                 gcode_generation_time_seconds(0), peak_memory_usage_mb(0),
                                 average_cpu_usage_percent(0), layers_generated(0),
                                 total_filament_usage_mm(0), estimated_print_time_hours(0),
                                 success(false), used_gpu_acceleration(false),
                                 gpu_processing_time_seconds(0), gpu_memory_usage_mb(0),
                                 gpu_utilization_percent(0) {}
};

/**
 * @brief Benchmark result comparing TurboSnail against commercial slicers
 */
struct CommercialBenchmarkResult {
    CommercialBenchmarkConfig config;
    std::string test_session_id;
    std::chrono::system_clock::time_point test_timestamp;

    // TurboSnail metrics
    SlicerPerformanceMetrics turbosnail_metrics;

    // Commercial slicer metrics
    std::map<CommercialSlicer, SlicerPerformanceMetrics> commercial_metrics;

    // Performance comparisons
    double turbosnail_speedup_vs_orca;
    double turbosnail_speedup_vs_prusa;
    double turbosnail_speedup_vs_cura;
    double turbosnail_speedup_vs_fastest_commercial;

    // Memory efficiency comparisons
    double turbosnail_memory_efficiency_vs_orca;
    double turbosnail_memory_efficiency_vs_prusa;
    double turbosnail_memory_efficiency_vs_cura;

    // Validation results
    bool meets_20x_claim;
    bool meets_50x_claim;
    std::string performance_category;
    std::vector<std::string> performance_observations;
    std::vector<std::string> optimization_recommendations;
    std::vector<std::string> validation_warnings;

    CommercialBenchmarkResult() : turbosnail_speedup_vs_orca(0), turbosnail_speedup_vs_prusa(0),
                                 turbosnail_speedup_vs_cura(0), turbosnail_speedup_vs_fastest_commercial(0),
                                 turbosnail_memory_efficiency_vs_orca(0), turbosnail_memory_efficiency_vs_prusa(0),
                                 turbosnail_memory_efficiency_vs_cura(0), meets_20x_claim(false),
                                 meets_50x_claim(false), performance_category("Unknown") {}
};

/**
 * @brief Commercial slicer benchmark system
 *
 * This class provides comprehensive benchmarking against commercial slicers
 * to validate TurboSnail's performance claims and identify optimization opportunities.
 */
class CommercialSlicerBenchmark {
public:
    CommercialSlicerBenchmark();
    ~CommercialSlicerBenchmark();

    /**
     * @brief Run comprehensive commercial slicer benchmarks
     */
    std::vector<CommercialBenchmarkResult> run_comprehensive_benchmarks(
        const std::vector<CommercialBenchmarkConfig>& configs = {}
    );

    /**
     * @brief Benchmark specific scenario against commercial slicers
     */
    CommercialBenchmarkResult benchmark_scenario(const CommercialBenchmarkConfig& config);

    /**
     * @brief Validate TurboSnail's theoretical performance claims
     */
    std::vector<CommercialBenchmarkResult> validate_theoretical_claims();

    /**
     * @brief Generate detailed performance comparison report
     */
    std::string generate_comparison_report(const std::vector<CommercialBenchmarkResult>& results);

    /**
     * @brief Export benchmark data for external analysis
     */
    bool export_benchmark_data(const std::vector<CommercialBenchmarkResult>& results,
                             const std::string& export_path);

    /**
     * @brief Get benchmark summary statistics
     */
    std::map<std::string, double> get_summary_statistics(
        const std::vector<CommercialBenchmarkResult>& results
    );

private:
    // Benchmark configuration
    std::string benchmark_data_directory_;
    std::string output_directory_;
    std::string session_id_;

    // Commercial slicer paths (to be configured)
    std::map<CommercialSlicer, std::string> slicer_executable_paths_;

    // Test models repository
    std::map<BenchmarkScenario, std::vector<std::string>> test_model_paths_;

    // Performance monitoring
    utils::PerformanceTimer performance_timer_;

    // Benchmark execution
    SlicerPerformanceMetrics benchmark_turbosnail(const CommercialBenchmarkConfig& config);
    SlicerPerformanceMetrics benchmark_commercial_slicer(
        CommercialSlicer slicer_type,
        const CommercialBenchmarkConfig& config
    );

    // Model management
    std::string get_test_model_path(BenchmarkScenario scenario, size_t min_triangles);
    size_t count_triangles_in_model(const std::string& model_path);
    std::vector<float> generate_synthetic_mesh(size_t triangle_count);

    // Commercial slicer execution
    bool execute_orcaslicer(const std::string& model_path, const CommercialBenchmarkConfig& config,
                           SlicerPerformanceMetrics& metrics);
    bool execute_prusaslicer(const std::string& model_path, const CommercialBenchmarkConfig& config,
                            SlicerPerformanceMetrics& metrics);
    bool execute_cura(const std::string& model_path, const CommercialBenchmarkConfig& config,
                      SlicerPerformanceMetrics& metrics);

    // Performance analysis
    void analyze_performance_results(CommercialBenchmarkResult& result);
    void categorize_performance(CommercialBenchmarkResult& result);
    void generate_recommendations(CommercialBenchmarkResult& result);

    // Validation helpers
    bool validate_slicer_output(const std::string& gcode_path);
    double calculate_speedup(const SlicerPerformanceMetrics& baseline,
                           const SlicerPerformanceMetrics& candidate);
    double calculate_memory_efficiency(const SlicerPerformanceMetrics& baseline,
                                    const SlicerPerformanceMetrics& candidate);

    // Configuration and setup
    void initialize_benchmark_environment();
    void setup_slicer_paths();
    void setup_test_models();
    void create_output_directories();

    // Reporting and data export
    std::string generate_csv_export(const std::vector<CommercialBenchmarkResult>& results);
    std::string generate_json_export(const std::vector<CommercialBenchmarkResult>& results);
    std::string format_metrics_table(const SlicerPerformanceMetrics& metrics);

    // Utility functions
    std::string get_slicer_name(CommercialSlicer slicer);
    std::string get_scenario_name(BenchmarkScenario scenario);
    std::string generate_session_id();
    bool setup_test_environment();
    void cleanup_test_environment();
};

/**
 * @brief Pre-defined benchmark configurations for common scenarios
 */
class BenchmarkConfigurations {
public:
    static std::vector<CommercialBenchmarkConfig> get_standard_test_suite();
    static std::vector<CommercialBenchmarkConfig> get_performance_validation_suite();
    static std::vector<CommercialBenchmarkConfig> get_stress_test_suite();
    static std::vector<CommercialBenchmarkConfig> get_real_world_suite();

    static CommercialBenchmarkConfig create_small_cube_config();
    static CommercialBenchmarkConfig create_benchy_config();
    static CommercialBenchmarkConfig create_complex_artistic_config();
    static CommercialBenchmarkConfig create_technical_part_config();
    static CommercialBenchmarkConfig create_large_scale_config();
};

/**
 * @brief Performance validation results and analysis
 */
struct PerformanceValidationReport {
    std::string validation_session_id;
    std::chrono::system_clock::time_point validation_date;
    int total_tests_run;
    int successful_tests;
    double average_speedup_vs_commercial;
    double max_speedup_achieved;
    double min_speedup_achieved;
    bool theoretical_20x_claim_validated;
    bool theoretical_50x_claim_validated;
    std::string overall_assessment;
    std::vector<std::string> key_findings;
    std::vector<std::string> performance_bottlenecks;
    std::vector<std::string> optimization_opportunities;
    std::vector<std::string> competitive_advantages;

    PerformanceValidationReport() : total_tests_run(0), successful_tests(0),
                                   average_speedup_vs_commercial(0), max_speedup_achieved(0),
                                   min_speedup_achieved(0), theoretical_20x_claim_validated(false),
                                   theoretical_50x_claim_validated(false) {}
};

/**
 * @brief Convenience functions for commercial slicer benchmarking
 */
std::vector<CommercialBenchmarkResult> run_commercial_slicer_benchmarks();
PerformanceValidationReport validate_performance_claims();
std::string generate_performance_validation_report(
    const std::vector<CommercialBenchmarkResult>& results
);

} // namespace validation
} // namespace turbo_snail