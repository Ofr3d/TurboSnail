/**
 * @file end_to_end_test.hpp
 * @brief Comprehensive end-to-end integration tests for TurboSnail
 *
 * This file contains integration tests that validate the complete workflow
 * from file loading through slicing to G-code generation, including all
 * advanced features like AI optimization, enterprise features, and digital twin.
 */

#ifndef TURBOSNAIL_END_TO_END_TEST_HPP
#define TURBOSNAIL_END_TO_END_TEST_HPP

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <map>

#include "engine/slice_engine.hpp"
#include "input/multi_format_loader.hpp"
#include "output/gcode_generator.hpp"
#include "ai/realtime_monitoring.hpp"
#include "ai/predictive_analytics.hpp"
#include "digital_twin/virtual_printer.hpp"
#include "enterprise/multi_tenant.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"

namespace turbo_snail {
namespace tests {

/**
 * @struct TestResult
 * @brief Results from integration test execution
 */
struct TestResult {
    bool passed;
    double execution_time_ms;
    std::string test_name;
    std::string error_message;
    std::map<std::string, double> performance_metrics;

    TestResult() : passed(false), execution_time_ms(0.0) {}
};

/**
 * @struct IntegrationTestConfig
 * @brief Configuration for integration tests
 */
struct IntegrationTestConfig {
    std::string test_data_dir;
    std::string output_dir;
    bool enable_gpu_tests;
    bool enable_enterprise_tests;
    bool enable_ai_tests;
    bool enable_digital_twin_tests;
    int max_test_duration_seconds;
    bool verbose_logging;

    IntegrationTestConfig()
        : test_data_dir("tests/")
        , output_dir("test_output/")
        , enable_gpu_tests(true)
        , enable_enterprise_tests(true)
        , enable_ai_tests(true)
        , enable_digital_twin_tests(true)
        , max_test_duration_seconds(300)
        , verbose_logging(false) {}
};

/**
 * @class EndToEndIntegrationTest
 * @brief Comprehensive integration test suite for TurboSnail
 */
class EndToEndIntegrationTest {
public:
    EndToEndIntegrationTest(const IntegrationTestConfig& config);
    ~EndToEndIntegrationTest();

    // Test execution
    bool run_all_tests();
    std::vector<TestResult> get_results() const { return results_; }

    // Individual test methods
    TestResult test_file_loading_pipeline();
    TestResult test_slicing_engine_integration();
    TestResult test_gui_slicing_integration();
    TestResult test_ai_optimization_pipeline();
    TestResult test_enterprise_features();
    TestResult test_digital_twin_simulation();
    TestResult test_multi_material_workflow();
    TestResult test_performance_benchmarks();
    TestResult test_production_readiness();

    // Utility methods
    void set_up_test_environment();
    void tear_down_test_environment();
    bool validate_test_results(const TestResult& result);

private:
    IntegrationTestConfig config_;
    std::vector<TestResult> results_;
    std::unique_ptr<SliceEngine> slice_engine_;
    std::unique_ptr<MultiFormatLoader> file_loader_;
    std::unique_ptr<GCodeGenerator> gcode_generator_;
    std::unique_ptr<RealtimeMonitoring> ai_monitoring_;
    std::unique_ptr<PredictiveAnalytics> predictive_analytics_;
    std::unique_ptr<VirtualPrinter> virtual_printer_;
    std::unique_ptr<MultiTenantSystem> enterprise_system_;

    // Helper methods
    bool initialize_components();
    bool cleanup_test_files();
    std::string get_test_file_path(const std::string& filename);
    bool compare_gcode_files(const std::string& file1, const std::string& file2);
    bool validate_gcode_output(const std::string& gcode_file);
    double measure_performance(std::function<void()> operation);

    // Test data
    std::vector<std::string> test_files_;
    std::map<std::string, std::string> expected_outputs_;

    // Logging
    utils::Logger& logger_;
};

/**
 * @brief Factory function to create integration test suite
 */
std::unique_ptr<EndToEndIntegrationTest> create_integration_test_suite(
    const IntegrationTestConfig& config = IntegrationTestConfig());

} // namespace tests
} // namespace turbo_snail

#endif // TURBOSNAIL_END_TO_END_TEST_HPP