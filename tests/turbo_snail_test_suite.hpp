#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <fstream>

namespace turbo_snail {
namespace testing {

enum class TestStatus {
    PASSED,
    FAILED, 
    SKIPPED,
    ERROR,
    TIMEOUT
};

struct TestResult {
    std::string test_name;
    TestStatus status = TestStatus::FAILED;
    std::string error_message;
    
    // Performance metrics
    double execution_time_ms = 0.0;
    size_t memory_usage_mb = 0;
    size_t triangles_processed = 0;
    
    // Quality metrics
    double dimensional_accuracy = 0.0;
    int layers_generated = 0;
    size_t gcode_lines = 0;
    bool gpu_acceleration_used = false;
    
    // Validation checks
    bool file_loads_successfully = false;
    bool generates_valid_gcode = false;
    bool meets_performance_target = false;
    
    std::string model_file;
    std::string output_file;
    int64_t timestamp;
};

struct TestSuiteResult {
    int total_tests = 0;
    int passed_tests = 0;
    int failed_tests = 0;
    int skipped_tests = 0;
    
    double total_execution_time_seconds = 0.0;
    size_t peak_memory_usage_mb = 0;
    
    std::vector<TestResult> detailed_results;
    std::vector<TestResult> critical_failures;
    
    bool all_critical_tests_passed = false;
    double overall_success_rate = 0.0;
    
    std::string summary_report;
};

class TurboSnailTestSuite {
public:
    struct TestConfig {
        // Test execution settings
        bool run_basic_functionality = true;
        bool run_file_format_tests = true;
        bool run_performance_tests = true;
        bool run_stress_tests = true;
        bool run_gpu_tests = true;
        bool run_regression_tests = true;
        
        // Performance targets
        double max_slicing_time_seconds = 30.0;
        double min_dimensional_accuracy = 95.0;
        size_t max_memory_usage_mb = 2048;
        double min_gpu_speedup = 2.0;
        
        // Test data
        std::string test_models_directory = "tests";
        double test_timeout_seconds = 300.0;
        
        // Output
        std::string output_directory = "test_results";
        bool generate_detailed_report = true;
        bool save_gcode_outputs = false;
    };
    
    TurboSnailTestSuite(const TestConfig& config = TestConfig{});
    
    // Main test execution
    TestSuiteResult run_all_tests();
    TestSuiteResult run_basic_tests();
    TestSuiteResult run_performance_tests();
    TestSuiteResult run_stress_tests();
    TestSuiteResult run_gpu_tests();
    
    // Specific test categories
    TestResult test_stl_loading();
    TestResult test_obj_loading();
    TestResult test_3mf_loading();
    TestResult test_step_loading();
    TestResult test_ply_loading();
    
    TestResult test_basic_slicing();
    TestResult test_gpu_acceleration();
    TestResult test_advanced_features();
    TestResult test_gcode_validation();
    
    // Performance benchmarks
    TestResult benchmark_small_model();
    TestResult benchmark_medium_model();
    TestResult benchmark_large_model();
    TestResult benchmark_complex_model();
    
    // Stress tests
    TestResult stress_test_memory_usage();
    TestResult stress_test_large_triangle_count();
    TestResult stress_test_concurrent_operations();
    
    // Report generation
    void generate_html_report(const TestSuiteResult& results);
    void generate_json_report(const TestSuiteResult& results);
    
private:
    TestConfig config_;
    std::vector<TestResult> all_results_;
    
    // Test execution helpers
    TestResult execute_turbo_snail_test(const std::string& input_file,
                                       const std::string& test_name,
                                       const std::vector<std::string>& extra_args = {});
    
    TestResult measure_performance(std::function<TestResult()> test_function);
    
    bool validate_gcode_output(const std::string& gcode_file);
    bool validate_file_structure(const std::string& test_file);
    
    // Test model paths
    std::vector<std::string> get_test_model_files();
    std::string get_output_path(const std::string& test_name);
    
    // Validation utilities
    double calculate_file_size_mb(const std::string& file_path);
    size_t count_gcode_lines(const std::string& gcode_file);
    bool check_gcode_syntax(const std::string& gcode_file);
    
    // Report helpers
    std::string format_test_result(const TestResult& result);
    std::string create_summary_report(const TestSuiteResult& results);
};

// Automated testing for continuous integration
class ContinuousIntegrationTester {
public:
    struct CIConfig {
        bool run_on_every_build = true;
        bool fail_on_performance_regression = true;
        double max_performance_regression_percent = 10.0;
        int max_acceptable_failures = 0;
    };
    
    ContinuousIntegrationTester(const CIConfig& config = CIConfig{});
    
    bool run_ci_test_suite();
    bool validate_build_quality();
    void generate_ci_report();
    
private:
    CIConfig config_;
    TurboSnailTestSuite test_suite_;
};

// G-code validation utilities
class GCodeValidator {
public:
    struct ValidationResult {
        bool is_valid = false;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        
        // G-code metrics
        size_t total_lines = 0;
        size_t movement_commands = 0;
        size_t extrusion_commands = 0;
        size_t temperature_commands = 0;
        
        double total_print_time_estimate = 0.0;
        double total_filament_length = 0.0;
        
        // Validation checks
        bool has_proper_header = false;
        bool has_proper_footer = false;
        bool has_bed_leveling = false;
        bool has_temperature_control = false;
    };
    
    static ValidationResult validate_gcode_file(const std::string& file_path);
    static bool is_printer_compatible(const std::string& gcode_file, 
                                     const std::string& printer_profile);
    
private:
    static std::vector<std::string> parse_gcode_lines(const std::string& file_path);
    static bool validate_gcode_command(const std::string& line);
};

} // namespace testing
} // namespace turbo_snail