#include "turbo_snail_test_suite.hpp"
#include "utils/logging.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    auto& logger = turbo_snail::utils::Logger::instance();
    
    logger.info("🚀 Starting Turbo Snail Comprehensive Test Suite");
    
    // Configure test suite
    turbo_snail::testing::TurboSnailTestSuite::TestConfig config;
    config.run_basic_functionality = true;
    config.run_file_format_tests = true;
    config.run_performance_tests = true;
    config.run_gpu_tests = true;
    config.run_stress_tests = true;
    
    // Performance targets
    config.max_slicing_time_seconds = 30.0;
    config.min_dimensional_accuracy = 95.0;
    config.max_memory_usage_mb = 2048;
    
    // Output configuration
    config.output_directory = "test_results";
    config.generate_detailed_report = true;
    config.save_gcode_outputs = false; // Don't save G-code files to save space
    
    // Parse command line arguments
    bool quick_test = false;
    bool verbose = false;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--quick") {
            quick_test = true;
        } else if (arg == "--verbose") {
            verbose = true;
        } else if (arg == "--help") {
            std::cout << "Turbo Snail Test Suite\n";
            std::cout << "Usage: run_test_suite [options]\n\n";
            std::cout << "Options:\n";
            std::cout << "  --quick     Run only basic tests (faster)\n";
            std::cout << "  --verbose   Enable verbose output\n";
            std::cout << "  --help      Show this help\n";
            return 0;
        }
    }
    
    // Adjust configuration for quick test
    if (quick_test) {
        config.run_stress_tests = false;
        config.run_performance_tests = false;
        logger.info("🏃 Quick test mode enabled - running basic tests only");
    }
    
    // Create and run test suite
    turbo_snail::testing::TurboSnailTestSuite test_suite(config);
    
    auto results = test_suite.run_all_tests();
    
    // Display results
    std::cout << "\n" << results.summary_report << std::endl;
    
    // Generate reports
    if (config.generate_detailed_report) {
        test_suite.generate_html_report(results);
        test_suite.generate_json_report(results);
    }
    
    // Exit with appropriate code
    if (results.all_critical_tests_passed && results.failed_tests == 0) {
        logger.info("✅ All tests passed successfully!");
        return 0;
    } else if (results.critical_failures.empty() && results.overall_success_rate >= 80.0) {
        logger.info("⚠️ Most tests passed, but some non-critical failures occurred");
        return 1;
    } else {
        logger.error("❌ Critical test failures detected!");
        return 2;
    }
}