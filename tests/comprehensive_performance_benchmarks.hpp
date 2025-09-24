/**
 * @file comprehensive_performance_benchmarks.hpp
 * @brief Comprehensive performance validation system for TurboSnail
 *
 * This module provides independent validation of theoretical performance claims
 * against industry standards and real-world benchmarks.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <random>

// Include core components
#include "../engine/slicing/mesh_plane_intersection.hpp"
#include "../engine/gpu/gpu_acceleration.hpp"
#include "testing_framework.hpp"

namespace turbo_snail {
namespace performance {

/**
 * @brief Test model characteristics for benchmarking
 */
struct TestModel {
    std::string name;
    size_t triangle_count;
    std::string description;
    struct {
        geometry::Point3D min_point;
        geometry::Point3D max_point;
    } bounding_box;
    double file_size_mb;
    int expected_layer_count_0_2mm;
};

/**
 * @brief Industry standard performance baselines
 */
class PerformanceBaselines {
public:
    static const std::unordered_map<std::string, double>& get_industry_baselines() {
        return industry_baselines_;
    }

    static double get_baseline(const std::string& model_tool_combo) {
        auto it = industry_baselines_.find(model_tool_combo);
        return it != industry_baselines_.end() ? it->second : -1.0;
    }

private:
    static const std::unordered_map<std::string, double> industry_baselines_;
};

/**
 * @brief Validation modes for performance testing
 */
enum class ValidationMode {
    INDEPENDENT,        // Independent validation without bias
    COMPETITIVE,        // Competitive benchmarking against industry
    REGRESSION,         // Regression testing for performance
    OPTIMIZATION        // Performance optimization focused
};

/**
 * @brief Baseline comparison modes
 */
enum class BaselineMode {
    INDUSTRY_STANDARD,  // Compare against industry standards
    HISTORICAL,         // Compare against previous versions
    THEORETICAL,        // Compare against theoretical maximums
    CUSTOM             // User-defined baselines
};

/**
 * @brief Detailed benchmark suite result
 */
struct BenchmarkSuiteResult {
    std::string suite_name;
    ValidationMode validation_mode;
    BaselineMode baseline_mode;
    double total_execution_time;
    size_t total_benchmarks;
    size_t successful_benchmarks;
    double overall_success_rate;

    std::unordered_map<std::string, PhaseResult> phase_results;
    std::unordered_map<std::string, double> phase_timings;

    std::vector<std::string> recommendations;
    std::vector<std::string> critical_issues;
    std::vector<std::string> performance_gains;
};

/**
 * @brief Individual phase result
 */
struct PhaseResult {
    std::string phase_name;
    std::vector<BenchmarkResult> benchmark_results;
    double success_rate;
    double average_execution_time;
    size_t total_memory_usage;
    std::vector<std::string> warnings;
    std::vector<std::string> recommendations;
};

/**
 * @brief Validation configuration
 */
struct ValidationConfig {
    int min_iterations;
    int max_iterations;
    int warmup_iterations;
    double confidence_level;
    double outlier_threshold;
    bool enable_detailed_profiling;
    bool enable_memory_tracking;
    bool enable_gpu_validation;
};

/**
 * @brief Comprehensive performance benchmarking system
 *
 * This class provides independent validation of TurboSnail's performance claims,
 * including theoretical 10-50x GPU speedup validation and industry-standard comparisons.
 */
class ComprehensivePerformanceBenchmarks {
public:
    ComprehensivePerformanceBenchmarks();

    // Main execution methods
    BenchmarkSuiteResult run_comprehensive_benchmarks();
    PhaseResult run_baseline_assessment();
    PhaseResult run_gpu_validation();
    PhaseResult run_algorithmic_efficiency_analysis();
    PhaseResult run_memory_io_optimization_tests();
    PhaseResult run_industry_comparison_tests();

    // Configuration
    void set_validation_mode(ValidationMode mode) { validation_mode_ = mode; }
    void set_baseline_mode(BaselineMode mode) { baseline_mode_ = mode; }
    void enable_detailed_profiling(bool enable) { detailed_profiling_enabled_ = enable; }
    void enable_memory_monitoring(bool enable) { memory_monitoring_enabled_ = enable; }
    void enable_gpu_validation(bool enable) { gpu_validation_enabled_ = enable; }

    // Results access
    const BenchmarkSuiteResult& get_last_suite_result() const { return last_suite_result_; }
    const std::vector<TestModel>& get_test_models() const { return test_models_; }

    // Custom test model addition
    void add_test_model(const TestModel& model) { test_models_.push_back(model); }

private:
    // Configuration
    ValidationMode validation_mode_;
    BaselineMode baseline_mode_;
    ValidationConfig validation_config_;
    bool detailed_profiling_enabled_;
    bool memory_monitoring_enabled_;
    bool gpu_validation_enabled_;

    // Test data
    std::vector<TestModel> test_models_;
    BenchmarkSuiteResult last_suite_result_;

    // Core benchmark methods
    BenchmarkResult benchmark_model_slicing(const TestModel& model);
    BenchmarkResult benchmark_gpu_vs_cpu(const TestModel& model);
    BenchmarkResult benchmark_mesh_plane_intersection_efficiency();
    BenchmarkResult benchmark_spatial_indexing_efficiency();
    BenchmarkResult benchmark_layer_generation_efficiency();
    BenchmarkResult benchmark_memory_efficiency(const TestModel& model);
    BenchmarkResult benchmark_file_io_performance(const TestModel& model);
    BenchmarkResult benchmark_gpu_memory_utilization(const TestModel& model);
    BenchmarkResult benchmark_vs_industry_standard(const TestModel& model, const std::string& industry_tool);

    // Test data generation
    void initialize_test_models();
    std::vector<float> generate_synthetic_mesh(const TestModel& model);
    std::vector<geometry::Triangle> generate_triangles_from_data(const std::vector<float>& mesh_data);

    // Validation and analysis
    bool validate_theoretical_performance(const BenchmarkResult& result, const TestModel& model);
    void calculate_phase_statistics(PhaseResult& phase_result);
    void calculate_suite_statistics(BenchmarkSuiteResult& suite_result);

    // Statistical analysis
    double calculate_mean(const std::vector<double>& values);
    double calculate_stddev(const std::vector<double>& values);
    std::vector<double> remove_outliers(const std::vector<double>& values, double threshold);

    // GPU/CPU comparison helpers
    std::vector<std::vector<geometry::Point2D>> perform_cpu_slicing(const std::vector<float>& mesh_data);
    std::vector<std::vector<geometry::Point2D>> perform_gpu_slicing(const std::vector<float>& mesh_data, gpu::GPUAccelerationManager& gpu_manager);

    // Report generation
    std::string generate_performance_report(const BenchmarkSuiteResult& result);
    std::string generate_validation_summary(const BenchmarkSuiteResult& result);
    void save_benchmark_results(const BenchmarkSuiteResult& result, const std::string& filename);

    // Performance validation helpers
    bool validate_gpu_speedup_claim(double measured_speedup);
    bool validate_memory_efficiency_claim(size_t memory_used, size_t triangle_count);
    bool validate_algorithmic_complexity(const std::string& algorithm, double complexity_improvement);
};

/**
 * @brief Performance validation result
 */
struct ValidationResult {
    bool claim_validated;
    double measured_value;
    double theoretical_value;
    double variance_percentage;
    std::string validation_message;
    std::vector<std::string> caveats;
    std::vector<std::string> recommendations;
};

/**
 * @brief Independent performance validator
 *
 * This class provides unbiased validation of performance claims
 * without influence from development assumptions.
 */
class IndependentPerformanceValidator {
public:
    IndependentPerformanceValidator();

    ValidationResult validate_gpu_speedup_claim(const std::string& test_scenario);
    ValidationResult validate_memory_efficiency_claim(const std::string& test_scenario);
    ValidationResult validate_algorithmic_efficiency_claim(const std::string& algorithm);
    ValidationResult validate_real_world_performance(const std::string& use_case);

    std::vector<ValidationResult> validate_all_claims();
    std::string generate_validation_report();

private:
    std::vector<ValidationResult> validation_results_;
    std::unordered_map<std::string, double> theoretical_claims_;

    void initialize_theoretical_claims();
    ValidationResult perform_validation(const std::string& claim_type, const std::string& test_scenario);
};

/**
 * @brief Industry standard comparator
 */
class IndustryStandardComparator {
public:
    struct ComparisonResult {
        std::string industry_tool;
        double industry_baseline_ms;
        double turbo_snail_ms;
        double performance_ratio;
        std::string performance_category;  // "Superior", "Comparable", "Inferior"
        std::string analysis;
    };

    IndustryStandardComparator();

    std::vector<ComparisonResult> compare_with_industry_standards(const TestModel& model);
    ComparisonResult compare_with_orcaslicer(const TestModel& model);
    ComparisonResult compare_with_cura(const TestModel& model);
    ComparisonResult compare_with_prusaslicer(const TestModel& model);

    std::string generate_industry_comparison_report(const std::vector<ComparisonResult>& results);

private:
    std::unordered_map<std::string, double> industry_baselines_;

    void load_industry_baselines();
    double estimate_industry_performance(const TestModel& model, const std::string& tool);
    std::string categorize_performance(double ratio);
};

/**
 * @brief Real-world performance profiler
 */
class RealWorldPerformanceProfiler {
public:
    struct ProfileResult {
        std::string scenario_name;
        double total_time_ms;
        double user_time_ms;
        double system_time_ms;
        double memory_peak_mb;
        double cpu_utilization_percent;
        double gpu_utilization_percent;
        size_t disk_io_bytes;
        std::vector<std::pair<std::string, double>> detailed_timings;
    };

    RealWorldPerformanceProfiler();

    ProfileResult profile_file_loading(const std::string& file_path);
    ProfileResult profile_mesh_processing(const std::string& mesh_data);
    ProfileResult profile_slicing_workflow(const std::string& workflow_config);
    ProfileResult profile_gcode_generation(const std::string& gcode_config);

    std::vector<ProfileResult> profile_typical_workflows();
    std::string generate_profiling_report(const std::vector<ProfileResult>& results);

private:
    std::vector<ProfileResult> profile_results_;

    ProfileResult execute_profiling_scenario(const std::string& scenario, std::function<void()> scenario_func);
    void capture_system_metrics(ProfileResult& result);
};

} // namespace performance
} // namespace turbo_snail