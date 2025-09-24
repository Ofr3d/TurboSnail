/**
 * @file performance_baseline_system.hpp
 * @brief Comprehensive performance baseline establishment system for TurboSnail
 *
 * This system establishes baseline performance metrics for all operations,
 * providing a foundation for validating 20-50x performance improvements
 * and identifying optimization opportunities.
 */

#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <map>
#include <memory>
#include <fstream>
#include <functional>

#include "testing_framework.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

namespace turbo_snail {
namespace performance {

/**
 * @brief Performance operation categories
 */
enum class OperationCategory {
    MESH_LOADING,           // File I/O and mesh parsing
    MESH_PROCESSING,        // Mesh validation and repair
    INTERSECTION_CALCULATION, // Triangle-plane intersection
    LAYER_GENERATION,       // Layer height calculation
    PERIMETER_GENERATION,   // Outer wall generation
    INFILL_GENERATION,      // Internal structure generation
    SUPPORT_GENERATION,     // Support structure calculation
    TOOLPATH_PLANNING,      // Print path optimization
    GCODE_GENERATION,       // Final output generation
    MEMORY_MANAGEMENT,      // Memory allocation and pooling
    GPU_OPERATIONS,         // GPU compute operations
    PARALLEL_PROCESSING,    // Multi-threaded operations
    OPTIMIZATION,           // AI and algorithmic optimization
    END_TO_END_SLICING      // Complete pipeline performance
};

/**
 * @brief Performance baseline metrics for a single operation
 */
struct OperationBaseline {
    std::string operation_name;
    OperationCategory category;
    size_t input_size_triangles;
    size_t output_size_layers;

    // Time metrics (in milliseconds)
    double mean_execution_time_ms;
    double min_execution_time_ms;
    double max_execution_time_ms;
    double std_deviation_ms;
    double percentile_95_ms;
    double percentile_99_ms;

    // Memory metrics (in MB)
    size_t mean_memory_usage_mb;
    size_t peak_memory_usage_mb;
    size_t memory_efficiency_bytes_per_triangle;

    // Throughput metrics
    double triangles_per_second;
    double layers_per_second;
    double megabytes_per_second;

    // Quality metrics
    double geometric_accuracy_score;  // 0.0-1.0
    double path_quality_score;        // 0.0-1.0
    double success_rate;              // 0.0-1.0

    // System resource usage
    double mean_cpu_usage_percent;
    double mean_gpu_usage_percent;
    double mean_memory_utilization_percent;

    // Benchmark metadata
    std::string hardware_configuration;
    std::string test_environment;
    std::chrono::system_clock::time_point baseline_date;
    int sample_count;

    OperationBaseline() : input_size_triangles(0), output_size_layers(0),
                        mean_execution_time_ms(0), min_execution_time_ms(0),
                        max_execution_time_ms(0), std_deviation_ms(0),
                        percentile_95_ms(0), percentile_99_ms(0),
                        mean_memory_usage_mb(0), peak_memory_usage_mb(0),
                        memory_efficiency_bytes_per_triangle(0),
                        triangles_per_second(0), layers_per_second(0),
                        megabytes_per_second(0), geometric_accuracy_score(0),
                        path_quality_score(0), success_rate(0),
                        mean_cpu_usage_percent(0), mean_gpu_usage_percent(0),
                        mean_memory_utilization_percent(0), sample_count(0) {}
};

/**
 * @brief Performance baseline configuration
 */
struct BaselineConfig {
    int min_iterations = 10;
    int max_iterations = 50;
    int warmup_iterations = 5;
    double confidence_level = 0.95;
    double outlier_threshold = 2.5;  // Standard deviations
    bool enable_detailed_profiling = true;
    bool measure_memory_efficiency = true;
    bool measure_quality_metrics = true;
    bool save_detailed_results = true;
    std::string output_directory = "performance_baselines";
    std::vector<size_t> test_triangle_counts = {1000, 10000, 50000, 100000, 200000, 500000};
};

/**
 * @brief Complete performance baseline dataset
 */
struct PerformanceBaseline {
    std::string baseline_id;
    std::string version;
    std::chrono::system_clock::time_point creation_date;
    std::string hardware_signature;

    // Individual operation baselines
    std::map<std::string, OperationBaseline> operation_baselines;

    // System-wide baselines
    OperationBaseline end_to_end_baseline;
    OperationBaseline gpu_acceleration_baseline;
    OperationBaseline memory_management_baseline;

    // Summary statistics
    double overall_triangles_per_second;
    double overall_memory_efficiency;
    std::map<OperationCategory, double> category_performance_summary;

    PerformanceBaseline() : overall_triangles_per_second(0), overall_memory_efficiency(0) {}
};

/**
 * @brief Performance baseline establishment system
 *
 * This class provides comprehensive baseline establishment for all TurboSnail operations,
 * enabling accurate performance validation and optimization identification.
 */
class PerformanceBaselineSystem {
public:
    PerformanceBaselineSystem(const BaselineConfig& config = BaselineConfig{});
    ~PerformanceBaselineSystem();

    /**
     * @brief Establish comprehensive performance baselines
     */
    PerformanceBaseline establish_comprehensive_baselines();

    /**
     * @brief Establish baseline for specific operation
     */
    OperationBaseline establish_operation_baseline(
        const std::string& operation_name,
        OperationCategory category,
        std::function<std::pair<bool, double>(size_t)> operation_func,
        size_t triangle_count
    );

    /**
     * @brief Establish end-to-end slicing baseline
     */
    OperationBaseline establish_end_to_end_baseline(size_t triangle_count);

    /**
     * @brief Establish GPU acceleration baseline
     */
    OperationBaseline establish_gpu_baseline(size_t triangle_count);

    /**
     * @brief Load existing baseline from file
     */
    bool load_baseline(const std::string& baseline_path);

    /**
     * @brief Save baseline to file
     */
    bool save_baseline(const PerformanceBaseline& baseline, const std::string& output_path);

    /**
     * @brief Compare current performance against baseline
     */
    std::map<std::string, double> compare_against_baseline(
        const PerformanceBaseline& current,
        const PerformanceBaseline& reference
    );

    /**
     * @brief Generate baseline performance report
     */
    std::string generate_baseline_report(const PerformanceBaseline& baseline);

    /**
     * @brief Get hardware signature for reproducibility
     */
    std::string get_hardware_signature() const;

private:
    BaselineConfig config_;
    std::string session_id_;
    utils::PerformanceTimer performance_timer_;

    // Baseline establishment helpers
    std::vector<double> execute_performance_samples(
        std::function<std::pair<bool, double>(size_t)> operation_func,
        size_t triangle_count,
        int sample_count
    );

    OperationBaseline calculate_operation_baseline(
        const std::vector<double>& execution_times,
        const std::string& operation_name,
        OperationCategory category,
        size_t triangle_count,
        size_t output_size
    );

    // Memory and resource measurement
    size_t measure_peak_memory_usage();
    double measure_cpu_usage();
    double measure_gpu_usage();
    double measure_memory_efficiency(size_t triangle_count, size_t memory_used);

    // Statistical analysis
    std::vector<double> remove_outliers(const std::vector<double>& values, double threshold);
    double calculate_percentile(const std::vector<double>& values, double percentile);
    double calculate_mean(const std::vector<double>& values);
    double calculate_std_deviation(const std::vector<double>& values, double mean);

    // Quality assessment
    double assess_geometric_accuracy();
    double assess_path_quality();

    // Test data generation
    std::vector<float> generate_test_mesh(size_t triangle_count);

    // File I/O
    bool create_output_directory();
    std::string generate_baseline_filename();

    // Configuration and setup
    void initialize_baseline_system();
    void log_baseline_configuration();
};

/**
 * @brief Performance test case definition
 */
struct PerformanceTestCase {
    std::string test_name;
    OperationCategory category;
    std::function<std::pair<bool, double>(size_t)> test_function;
    std::vector<size_t> triangle_counts;
    std::string description;
    bool enabled;

    PerformanceTestCase() : enabled(true) {}
};

/**
 * @brief Pre-defined performance test cases
 */
class PerformanceTestCases {
public:
    static std::vector<PerformanceTestCase> get_standard_test_suite();
    static std::vector<PerformanceTestCase> get_core_algorithm_tests();
    static std::vector<PerformanceTestCase> get_gpu_acceleration_tests();
    static std::vector<PerformanceTestCase> get_memory_management_tests();
    static std::vector<PerformanceTestCase> get_end_to_end_tests();

    // Individual test cases
    static PerformanceTestCase create_mesh_loading_test();
    static PerformanceTestCase create_intersection_calculation_test();
    static PerformanceTestCase create_layer_generation_test();
    static PerformanceTestCase create_perimeter_generation_test();
    static PerformanceTestCase create_infill_generation_test();
    static PerformanceTestCase create_gcode_generation_test();
    static PerformanceTestCase create_gpu_slicing_test();
    static PerformanceTestCase create_memory_pooling_test();
    static PerformanceTestCase create_complete_pipeline_test();
};

/**
 * @brief Performance validation result
 */
struct PerformanceValidationResult {
    std::string operation_name;
    OperationCategory category;
    size_t triangle_count;
    double current_performance;
    double baseline_performance;
    double performance_ratio;
    bool meets_expectations;
    std::string performance_category;
    std::vector<std::string> observations;
    std::vector<std::string> recommendations;

    PerformanceValidationResult() : current_performance(0), baseline_performance(0),
                                 performance_ratio(0), meets_expectations(false) {}
};

/**
 * @brief Performance baseline manager
 *
 * Manages multiple baseline versions and provides validation capabilities
 */
class PerformanceBaselineManager {
public:
    PerformanceBaselineManager();
    ~PerformanceBaselineManager();

    /**
     * @brief Create new performance baseline
     */
    PerformanceBaseline create_baseline(
        const std::string& baseline_name,
        const BaselineConfig& config = BaselineConfig{}
    );

    /**
     * @brief Load existing baseline
     */
    bool load_baseline(const std::string& baseline_id, const std::string& baseline_path);

    /**
     * @brief Validate current performance against baseline
     */
    std::vector<PerformanceValidationResult> validate_performance_against_baseline(
        const std::string& baseline_id
    );

    /**
     * @brief Get performance trends over multiple baselines
     */
    std::map<std::string, std::vector<double>> get_performance_trends(
        const std::string& operation_name,
        OperationCategory category
    );

    /**
     * @brief Generate performance improvement recommendations
     */
    std::vector<std::string> generate_optimization_recommendations(
        const std::vector<PerformanceValidationResult>& validation_results
    );

private:
    std::map<std::string, PerformanceBaseline> loaded_baselines_;
    std::string baseline_directory_;
    std::shared_ptr<PerformanceBaselineSystem> baseline_system_;

    void initialize_baseline_manager();
    std::vector<std::string> discover_available_baselines();
};

/**
 * @brief Convenience functions for baseline establishment
 */
PerformanceBaseline establish_performance_baselines();
PerformanceValidationResult validate_operation_performance(
    const std::string& operation_name,
    size_t triangle_count
);
std::string generate_performance_baseline_report();

} // namespace performance
} // namespace turbo_snail