#pragma once

#include "../src/core/geometry/geometry_types.hpp"
#include "../src/algorithms/width_distribution/arachne_analyzer.hpp"
#include "../src/algorithms/toolpath/tsinghua_pathfinder.hpp"
#include "../src/algorithms/critical_zones/zone_detector.hpp"
#include "../src/algorithms/critical_zones/adhesion_enhancer.hpp"
#include "../src/ai/optimization/genetic_optimizer.hpp"
#include "../src/ai/neural/path_predictor.hpp"
#include <vector>
#include <string>
#include <functional>
#include <chrono>
#include <memory>

namespace mako {
namespace testing {

// Test result status
enum class TestStatus {
    PASSED,
    FAILED,
    SKIPPED,
    ERROR,
    TIMEOUT
};

// Performance benchmark categories
enum class BenchmarkCategory {
    GEOMETRY_PROCESSING,
    WIDTH_OPTIMIZATION,
    PATHFINDING,
    CRITICAL_ZONES,
    AI_GENETIC,
    AI_NEURAL,
    AI_REINFORCEMENT,
    FILE_IO,
    MEMORY_USAGE,
    MULTI_THREADING
};

// Test case result with detailed metrics
struct TestResult {
    std::string test_name;
    TestStatus status = TestStatus::FAILED;
    std::string error_message;
    
    // Performance metrics
    double execution_time_ms = 0.0;
    size_t memory_usage_bytes = 0;
    size_t peak_memory_bytes = 0;
    
    // Algorithm-specific metrics
    double accuracy_score = 0.0;      // For AI tests
    double performance_improvement = 0.0; // vs baseline
    bool meets_performance_target = false;
    
    // Validation metrics
    int assertions_passed = 0;
    int assertions_total = 0;
    std::vector<std::string> validation_failures;
    
    // Test metadata
    std::string test_category;
    std::string dataset_used;
    int64_t timestamp;
    bool is_benchmark = false;
};

// Comprehensive test suite for all MakoSlicer components
class MakoTestFramework {
public:
    // Test configuration
    struct TestConfig {
        // Test execution settings
        bool run_unit_tests = true;
        bool run_integration_tests = true;
        bool run_performance_tests = true;
        bool run_stress_tests = true;
        bool run_ai_validation_tests = true;
        
        // Performance requirements
        double max_slicing_time_seconds = 30.0;
        double min_accuracy_percentage = 95.0;
        size_t max_memory_usage_mb = 1024;
        double min_ai_confidence = 0.8;
        
        // Test data configuration
        std::string test_models_directory = "tests/data/models";
        std::string benchmark_dataset = "thingi10k_subset";
        bool use_synthetic_test_data = true;
        int synthetic_model_count = 100;
        
        // Parallelization
        bool enable_parallel_testing = true;
        int max_concurrent_tests = 8;
        double test_timeout_seconds = 300.0;
        
        // Reporting
        bool generate_html_report = true;
        bool generate_json_report = true;
        bool enable_performance_profiling = true;
        std::string output_directory = "test_results";
    };
    
    // Main test execution interface
    struct TestSuiteResult {
        int total_tests = 0;
        int passed_tests = 0;
        int failed_tests = 0;
        int skipped_tests = 0;
        
        double total_execution_time_seconds = 0.0;
        size_t peak_memory_usage_mb = 0;
        
        // Performance benchmarks
        std::vector<TestResult> benchmark_results;
        
        // Critical failures (tests that must pass)
        std::vector<TestResult> critical_failures;
        
        bool all_critical_tests_passed = false;
        double overall_success_rate = 0.0;
        
        std::string summary_report;
        std::string detailed_log_file;
    };
    
    // Constructor and configuration
    MakoTestFramework(const TestConfig& config = TestConfig{});
    ~MakoTestFramework();
    
    // Main test execution
    TestSuiteResult run_all_tests();
    TestSuiteResult run_test_category(const std::string& category);
    TestResult run_single_test(const std::string& test_name);
    
    // Specialized test suites
    TestSuiteResult run_geometry_tests();
    TestSuiteResult run_algorithm_tests();
    TestSuiteResult run_ai_validation_tests();
    TestSuiteResult run_performance_benchmarks();
    TestSuiteResult run_stress_tests();
    
    // Algorithm-specific test suites
    TestSuiteResult test_width_distribution();
    TestSuiteResult test_tsinghua_pathfinding();
    TestSuiteResult test_critical_zone_enhancement();
    TestSuiteResult test_genetic_optimization();
    TestSuiteResult test_neural_prediction();
    
    // Performance benchmarking
    TestResult benchmark_slicing_performance(const geometry::Mesh& test_model);
    TestResult benchmark_ai_optimization_speed();
    TestResult benchmark_memory_usage();
    TestResult benchmark_multi_threading_scalability();
    
    // Regression testing
    TestSuiteResult run_regression_tests(const std::string& baseline_version);
    void save_performance_baseline(const std::string& version);
    bool compare_against_baseline(const TestResult& current, const TestResult& baseline);
    
    // Test data management
    std::vector<geometry::Mesh> load_test_models();
    geometry::Mesh generate_synthetic_test_model(int complexity_level);
    std::vector<geometry::Mesh> create_stress_test_models();
    
    // Validation utilities
    bool validate_toolpath_quality(const geometry::ToolPath& toolpath);
    bool validate_ai_predictions(const ai::neural::PredictionResult& prediction);
    bool validate_genetic_optimization(const ai::GeneticOptimizer::OptimizationResult& result);
    
    // Report generation
    void generate_html_report(const TestSuiteResult& results, const std::string& filename);
    void generate_json_report(const TestSuiteResult& results, const std::string& filename);
    void generate_performance_report(const std::vector<TestResult>& benchmarks);
    void generate_coverage_report();
    
private:
    TestConfig config_;
    std::vector<TestResult> all_results_;
    
    // Test execution helpers
    TestResult execute_test_with_timeout(std::function<TestResult()> test_function, 
                                       double timeout_seconds);
    
    void measure_performance_metrics(TestResult& result, 
                                   std::function<void()> test_function);
    
    bool check_memory_leaks();
    void cleanup_test_environment();
    
    // Specialized test implementations
    TestResult test_mesh_loading_accuracy();
    TestResult test_geometry_calculations();
    TestResult test_width_optimization_convergence();
    TestResult test_pathfinding_optimality();
    TestResult test_critical_zone_detection_accuracy();
    TestResult test_genetic_algorithm_convergence();
    TestResult test_neural_network_prediction_accuracy();
    TestResult test_reinforcement_learning_adaptation();
    
    // Performance testing
    TestResult stress_test_large_models();
    TestResult stress_test_concurrent_operations();
    TestResult stress_test_memory_pressure();
    
    // Validation helpers
    double calculate_dimensional_accuracy(const geometry::ToolPath& expected, 
                                        const geometry::ToolPath& actual);
    
    double calculate_algorithm_performance_score(BenchmarkCategory category, 
                                                double execution_time);
    
    bool verify_ai_optimization_improvements(const ai::GeneticOptimizer::OptimizationResult& result);
    
    // Test data generators
    geometry::Mesh create_precision_test_cube();
    geometry::Mesh create_overhang_test_model();
    geometry::Mesh create_complex_geometry_model();
    std::vector<geometry::Mesh> create_ai_training_test_set();
};

// Automated continuous integration testing
class ContinuousIntegration {
public:
    struct CIConfig {
        bool run_on_every_commit = true;
        bool run_performance_regression = true;
        bool run_cross_platform_tests = true;
        
        // Failure thresholds
        double max_performance_regression_percent = 5.0;
        int max_failed_tests = 0; // Zero tolerance for failures
        
        // Notification settings
        bool notify_on_failure = true;
        std::string notification_webhook;
        std::vector<std::string> notification_emails;
    };
    
    ContinuousIntegration(const CIConfig& config = CIConfig{});
    
    // CI pipeline execution
    bool run_ci_pipeline();
    bool run_pr_validation_tests();
    bool run_nightly_full_test_suite();
    
    // Platform-specific testing
    bool run_windows_tests();
    bool run_linux_tests();
    bool run_macos_tests();
    
    // Build verification
    bool verify_build_system();
    bool verify_dependencies();
    bool verify_performance_targets();
    
    // Automated reporting
    void generate_ci_report();
    void send_failure_notifications();
    void update_build_status();
    
private:
    CIConfig config_;
    MakoTestFramework test_framework_;
};

// Performance profiling and optimization detection
class PerformanceProfiler {
public:
    struct ProfileConfig {
        bool enable_cpu_profiling = true;
        bool enable_memory_profiling = true;
        bool enable_gpu_profiling = true;
        bool enable_algorithm_profiling = true;
        
        double profiling_duration_seconds = 60.0;
        int profiling_samples_per_second = 1000;
    };
    
    PerformanceProfiler(const ProfileConfig& config = ProfileConfig{});
    
    // Profiling operations
    void start_profiling_session();
    void stop_profiling_session();
    
    // Algorithm-specific profiling
    void profile_width_distribution_performance();
    void profile_pathfinding_scalability();
    void profile_ai_optimization_efficiency();
    
    // Bottleneck detection
    std::vector<std::string> detect_performance_bottlenecks();
    std::vector<std::string> detect_memory_leaks();
    std::vector<std::string> suggest_optimizations();
    
    // Report generation
    void generate_profiling_report(const std::string& filename);
    void generate_optimization_recommendations();
    
private:
    ProfileConfig config_;
    std::vector<std::pair<std::string, double>> performance_samples_;
    std::vector<std::pair<std::string, size_t>> memory_samples_;
};

// Quality assurance automation
namespace qa {
    
    // Automated code quality checks
    class CodeQualityChecker {
    public:
        bool check_coding_standards();
        bool check_documentation_coverage();
        bool check_test_coverage();
        bool check_security_vulnerabilities();
        
        std::vector<std::string> get_quality_issues();
        void generate_quality_report();
    };
    
    // Automated regression detection
    class RegressionDetector {
    public:
        bool detect_performance_regressions();
        bool detect_accuracy_regressions();
        bool detect_stability_regressions();
        
        std::vector<std::string> get_regression_alerts();
        void set_regression_thresholds(double performance_threshold, 
                                     double accuracy_threshold);
    };
    
    // Release readiness assessment
    class ReleaseValidator {
    public:
        struct ReleaseMetrics {
            bool all_critical_tests_pass = false;
            bool performance_targets_met = false;
            bool security_scan_clean = false;
            bool documentation_complete = false;
            double test_coverage_percentage = 0.0;
            int known_critical_bugs = 0;
        };
        
        ReleaseMetrics assess_release_readiness();
        bool is_ready_for_release();
        std::vector<std::string> get_blocking_issues();
    };
}

} // namespace testing
} // namespace mako