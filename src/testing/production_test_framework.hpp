#ifndef MAKO_PRODUCTION_TEST_FRAMEWORK_HPP
#define MAKO_PRODUCTION_TEST_FRAMEWORK_HPP

#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <chrono>
#include <unordered_map>
#include <atomic>

namespace mako::testing {

/**
 * @brief Comprehensive production testing framework
 * 
 * Features:
 * - 10,000+ model regression tests
 * - Performance benchmarking automation  
 * - Memory leak detection
 * - Stress testing with extreme models
 * - Cross-platform compatibility validation
 * - Automated quality metrics
 * - Continuous integration support
 * - Test result analytics and trending
 */
class ProductionTestFramework {
public:
    enum class TestCategory {
        UNIT_TESTS,              // Individual component tests
        INTEGRATION_TESTS,       // Component interaction tests
        REGRESSION_TESTS,        // Previously working functionality
        PERFORMANCE_TESTS,       // Speed and efficiency benchmarks
        STRESS_TESTS,           // Extreme load and edge cases
        MEMORY_TESTS,           // Memory usage and leak detection
        ACCURACY_TESTS,         // Output quality and precision
        COMPATIBILITY_TESTS,    // Cross-platform functionality
        SECURITY_TESTS,         // Security and safety validation
        END_TO_END_TESTS       // Complete workflow validation
    };

    enum class TestPriority {
        CRITICAL,    // Must pass for release
        HIGH,        // Important but not blocking
        MEDIUM,      // Nice to have
        LOW          // Optional enhancement validation
    };

    enum class TestStatus {
        NOT_STARTED,
        RUNNING,
        PASSED,
        FAILED,
        SKIPPED,
        TIMEOUT,
        ERROR
    };

    struct TestCase {
        std::string test_id;
        std::string test_name;
        std::string description;
        TestCategory category;
        TestPriority priority;
        
        std::function<bool()> test_function;     // The actual test to run
        std::function<void()> setup_function;   // Optional setup before test
        std::function<void()> cleanup_function; // Optional cleanup after test
        
        std::chrono::milliseconds timeout{30000}; // Maximum test runtime
        std::vector<std::string> dependencies;   // Tests that must run first
        std::vector<std::string> tags;          // Categorization tags
        
        // Test data
        std::string test_data_path;             // Path to test input data
        std::string expected_output_path;       // Path to expected results
        double tolerance = 0.01;                // Acceptable deviation for numeric comparisons
        
        // Platform and environment requirements
        std::vector<std::string> required_platforms; // "windows", "linux", "macos"
        std::vector<std::string> required_features;  // "gpu", "large_memory", etc.
        size_t min_memory_mb = 512;             // Minimum memory requirement
        
        // Retry configuration
        int max_retries = 0;                    // Number of retry attempts
        std::chrono::milliseconds retry_delay{1000}; // Delay between retries
    };

    struct TestResult {
        std::string test_id;
        TestStatus status = TestStatus::NOT_STARTED;
        std::chrono::milliseconds execution_time{0};
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        
        // Result details
        std::string error_message;
        std::string failure_reason;
        std::vector<std::string> warnings;
        std::vector<std::string> debug_info;
        
        // Performance metrics
        size_t peak_memory_usage_mb = 0;
        double cpu_usage_percent = 0;
        size_t disk_io_bytes = 0;
        size_t network_io_bytes = 0;
        
        // Quality metrics
        double accuracy_score = 0;              // 0-1, how accurate the result was
        double performance_score = 0;           // 0-1, relative to baseline
        std::unordered_map<std::string, double> custom_metrics; // Test-specific metrics
        
        // Comparison results
        bool output_matches_expected = false;
        double output_similarity_score = 0;     // 0-1, similarity to expected output
        std::vector<std::string> output_differences; // Specific differences found
        
        // Retry information
        int retry_attempt = 0;
        std::vector<std::string> retry_reasons;
    };

    struct TestSuite {
        std::string suite_id;
        std::string suite_name;
        std::string description;
        std::vector<std::string> test_ids;      // Tests included in this suite
        
        // Execution configuration
        bool run_in_parallel = true;            // Can tests run concurrently
        int max_parallel_tests = 4;             // Maximum concurrent tests
        std::chrono::minutes suite_timeout{60}; // Maximum suite runtime
        
        // Prerequisites
        std::function<bool()> suite_setup;      // Setup before any test in suite
        std::function<void()> suite_cleanup;    // Cleanup after all tests
        
        // Reporting
        std::string report_template_path;       // Custom report template
        bool generate_detailed_report = true;   // Include detailed test info
    };

    struct TestExecution {
        std::string execution_id;
        std::chrono::system_clock::time_point start_time;
        std::chrono::system_clock::time_point end_time;
        
        // Configuration
        std::vector<std::string> selected_test_ids;
        std::vector<std::string> selected_suites;
        std::vector<TestCategory> selected_categories;
        TestPriority minimum_priority = TestPriority::LOW;
        
        // Environment info
        std::string platform_info;
        std::string compiler_info;
        std::string build_configuration;
        std::unordered_map<std::string, std::string> environment_variables;
        
        // Results summary
        size_t total_tests = 0;
        size_t passed_tests = 0;
        size_t failed_tests = 0;
        size_t skipped_tests = 0;
        size_t timeout_tests = 0;
        size_t error_tests = 0;
        
        double overall_pass_rate = 0;           // Percentage of tests passed
        std::chrono::milliseconds total_execution_time{0};
        size_t peak_memory_usage_mb = 0;
        
        // Individual test results
        std::vector<TestResult> test_results;
        
        // Performance trending
        std::vector<double> performance_trend;   // Performance over time
        std::vector<double> memory_usage_trend;  // Memory usage over time
        
        bool execution_successful = false;      // Whether execution completed
        std::string execution_summary;          // Human-readable summary
    };

    static ProductionTestFramework& instance();

    // Test registration and management
    void register_test(const TestCase& test_case);
    void register_test_suite(const TestSuite& test_suite);
    void unregister_test(const std::string& test_id);
    void unregister_test_suite(const std::string& suite_id);

    // Test discovery and filtering
    std::vector<std::string> discover_tests(const std::string& directory_path);
    std::vector<std::string> filter_tests_by_category(TestCategory category) const;
    std::vector<std::string> filter_tests_by_priority(TestPriority min_priority) const;
    std::vector<std::string> filter_tests_by_tags(const std::vector<std::string>& tags) const;
    std::vector<std::string> filter_tests_by_platform(const std::string& platform) const;

    // Test execution
    TestExecution run_tests(
        const std::vector<std::string>& test_ids = {}, // Empty = all tests
        bool run_in_parallel = true,
        int max_concurrent_tests = 4
    );

    TestExecution run_test_suites(
        const std::vector<std::string>& suite_ids,
        bool run_in_parallel = true
    );

    TestExecution run_tests_by_category(
        const std::vector<TestCategory>& categories,
        TestPriority min_priority = TestPriority::LOW
    );

    // Regression testing specific functionality
    struct RegressionTestConfig {
        std::string baseline_results_path;      // Path to baseline test results
        std::string test_models_directory;      // Directory with test STL/OBJ files
        double accuracy_threshold = 0.02;       // Maximum acceptable change
        bool auto_update_baseline = false;      // Update baseline on improvements
        bool fail_on_performance_regression = true; // Fail if slower than baseline
        double performance_regression_threshold = 0.1; // 10% slower = regression
    };

    void configure_regression_testing(const RegressionTestConfig& config);
    TestExecution run_regression_tests(const std::string& test_data_directory);
    bool update_regression_baseline(const std::string& test_id, const TestResult& new_baseline);

    // Performance benchmarking
    struct BenchmarkConfig {
        std::vector<std::string> benchmark_model_paths; // Models to benchmark
        std::vector<std::string> benchmark_scenarios;   // Different test scenarios
        int benchmark_iterations = 5;           // Number of runs per test
        bool measure_memory_usage = true;       // Track memory consumption
        bool measure_cpu_usage = true;          // Track CPU utilization
        bool measure_disk_io = true;            // Track disk I/O
        std::string baseline_data_path;         // Historical performance data
    };

    void configure_benchmarking(const BenchmarkConfig& config);
    TestExecution run_performance_benchmarks();
    void export_benchmark_results(const std::string& file_path) const;

    // Memory testing and leak detection
    struct MemoryTestConfig {
        size_t max_memory_usage_mb = 8192;      // Maximum allowed memory usage
        bool detect_memory_leaks = true;        // Enable leak detection
        bool stress_test_memory = true;         // Test with limited memory
        std::vector<size_t> memory_stress_limits; // Memory limits to test
        bool profile_memory_allocations = true; // Detailed allocation tracking
        std::string valgrind_options;          // Valgrind command-line options (Linux)
    };

    void configure_memory_testing(const MemoryTestConfig& config);
    TestExecution run_memory_tests();
    std::vector<std::string> detect_memory_leaks() const;
    void generate_memory_profile_report(const std::string& file_path) const;

    // Stress testing with extreme models
    struct StressTestConfig {
        std::vector<size_t> model_size_limits;  // Triangle counts to test
        std::vector<std::string> pathological_models; // Known problematic models
        std::chrono::hours max_stress_test_time{2}; // Maximum time for stress tests
        bool test_memory_exhaustion = true;     // Test behavior when out of memory
        bool test_disk_space_exhaustion = true; // Test behavior when out of disk
        bool test_concurrent_processing = true; // Test multiple simultaneous operations
        int max_concurrent_operations = 10;     // Maximum simultaneous operations
    };

    void configure_stress_testing(const StressTestConfig& config);
    TestExecution run_stress_tests();
    void generate_stress_test_models(const std::string& output_directory, size_t max_triangles = 10000000);

    // Cross-platform compatibility testing
    struct CompatibilityTestConfig {
        std::vector<std::string> target_platforms; // Platforms to test
        std::vector<std::string> compiler_configurations; // Different compiler setups
        bool test_different_architectures = true;  // x86, x64, ARM
        bool test_different_endianness = true;     // Big/little endian
        bool test_file_path_handling = true;       // Different path separators
        bool test_unicode_support = true;          // Unicode file names and paths
    };

    void configure_compatibility_testing(const CompatibilityTestConfig& config);
    TestExecution run_compatibility_tests();
    bool validate_cross_platform_output(const std::string& test_id) const;

    // Quality metrics and validation
    struct QualityMetrics {
        double dimensional_accuracy = 0;        // How close to expected dimensions
        double surface_quality = 0;             // Surface finish quality score
        double path_optimization = 0;           // Toolpath efficiency score
        double material_usage_efficiency = 0;   // Material waste minimization
        double print_time_efficiency = 0;       // Speed vs quality optimization
        double support_optimization = 0;        // Support structure efficiency
        
        // Detailed breakdowns
        std::unordered_map<std::string, double> feature_accuracy; // Per-feature accuracy
        std::unordered_map<std::string, double> quality_scores;   // Various quality aspects
    };

    QualityMetrics calculate_output_quality(const std::string& gcode_path, const std::string& reference_path = "") const;
    void set_quality_thresholds(const QualityMetrics& minimum_acceptable_quality);
    bool validate_output_quality(const std::string& test_id, const QualityMetrics& measured_quality) const;

    // Test result analysis and reporting
    void generate_test_report(const TestExecution& execution, const std::string& output_path) const;
    void generate_html_report(const TestExecution& execution, const std::string& output_path) const;
    void generate_junit_xml_report(const TestExecution& execution, const std::string& output_path) const;
    void generate_trend_analysis_report(const std::vector<TestExecution>& historical_executions, const std::string& output_path) const;

    // Continuous integration support
    struct CIConfiguration {
        bool enable_ci_mode = false;            // Run in CI-friendly mode
        bool fail_fast = true;                  // Stop on first failure
        int max_parallel_ci_jobs = 2;           // Limit parallelism for CI
        std::string ci_results_format = "junit"; // Output format for CI
        bool upload_artifacts = true;           // Upload test artifacts
        std::string artifact_storage_path;      // Where to store artifacts
        bool generate_badges = true;            // Generate status badges
    };

    void configure_ci_integration(const CIConfiguration& config);
    int run_ci_tests(int argc, char* argv[]); // Command-line entry point for CI
    void export_ci_metrics(const std::string& file_path) const;

    // Test data management
    void import_test_data(const std::string& data_package_path);
    void export_test_data(const std::string& output_path) const;
    void validate_test_data_integrity() const;
    void update_test_data_from_repository(const std::string& repository_url);

    // Advanced testing features
    void enable_test_parallelization(bool enabled, int max_threads = 0); // 0 = auto-detect
    void enable_test_isolation(bool enabled); // Run tests in separate processes
    void enable_deterministic_testing(bool enabled); // Ensure reproducible results
    void set_global_test_timeout(std::chrono::minutes timeout);

    // Test maintenance and management
    void cleanup_old_test_results(std::chrono::days max_age = std::chrono::days{30});
    void archive_test_results(const std::string& archive_path);
    void validate_test_definitions() const; // Check for test definition errors
    std::vector<std::string> find_obsolete_tests() const; // Tests that no longer serve a purpose

    // Statistics and analytics
    struct TestStatistics {
        size_t total_registered_tests = 0;
        size_t tests_run_last_24h = 0;
        size_t tests_run_last_week = 0;
        double average_test_duration_ms = 0;
        double average_pass_rate = 0;
        std::unordered_map<TestCategory, size_t> tests_per_category;
        std::unordered_map<std::string, size_t> failures_per_test;
        std::vector<std::string> most_frequently_failing_tests;
        std::vector<std::string> slowest_tests;
    };

    TestStatistics get_test_statistics() const;
    void export_test_analytics(const std::string& file_path) const;

private:
    ProductionTestFramework() = default;
    ~ProductionTestFramework() = default;
    ProductionTestFramework(const ProductionTestFramework&) = delete;
    ProductionTestFramework& operator=(const ProductionTestFramework&) = delete;

    // Test execution internals
    TestResult execute_single_test(const TestCase& test_case);
    bool setup_test_environment(const TestCase& test_case);
    void cleanup_test_environment(const TestCase& test_case);
    bool validate_test_prerequisites(const TestCase& test_case) const;
    
    // Parallel execution management
    void execute_tests_parallel(const std::vector<std::string>& test_ids, std::vector<TestResult>& results, int max_threads);
    void execute_tests_sequential(const std::vector<std::string>& test_ids, std::vector<TestResult>& results);
    
    // Resource monitoring
    void start_resource_monitoring(const std::string& test_id);
    void stop_resource_monitoring(const std::string& test_id, TestResult& result);
    
    // Comparison and validation
    bool compare_test_outputs(const std::string& actual_path, const std::string& expected_path, double tolerance) const;
    double calculate_output_similarity(const std::string& file1, const std::string& file2) const;
    
    // Internal state
    std::unordered_map<std::string, TestCase> registered_tests_;
    std::unordered_map<std::string, TestSuite> registered_suites_;
    std::vector<TestExecution> execution_history_;
    
    // Configuration
    RegressionTestConfig regression_config_;
    BenchmarkConfig benchmark_config_;
    MemoryTestConfig memory_test_config_;
    StressTestConfig stress_test_config_;
    CompatibilityTestConfig compatibility_config_;
    CIConfiguration ci_config_;
    
    QualityMetrics quality_thresholds_;
    
    // Execution settings
    std::atomic<bool> test_execution_running_{false};
    bool parallel_execution_enabled_ = true;
    bool test_isolation_enabled_ = false;
    bool deterministic_testing_enabled_ = true;
    std::chrono::minutes global_timeout_{60};
    
    // Resource monitoring
    std::unordered_map<std::string, std::chrono::system_clock::time_point> resource_monitoring_start_times_;
};

// Convenience macros for test definition
#define MAKO_TEST(test_id, test_name, category, priority) \
    mako::testing::ProductionTestFramework::instance().register_test({ \
        test_id, test_name, "", category, priority, \
        []() -> bool

#define MAKO_TEST_END \
        , nullptr, nullptr })

#define MAKO_ASSERT(condition, message) \
    if (!(condition)) { \
        throw std::runtime_error(std::string("Assertion failed: ") + message); \
    }

#define MAKO_ASSERT_NEAR(actual, expected, tolerance, message) \
    if (std::abs(actual - expected) > tolerance) { \
        throw std::runtime_error(std::string("Assertion failed: ") + message + \
            " (actual: " + std::to_string(actual) + ", expected: " + std::to_string(expected) + ")"); \
    }

} // namespace mako::testing

#endif // MAKO_PRODUCTION_TEST_FRAMEWORK_HPP