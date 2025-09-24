/**
 * @file run_multi_material_tests.cpp
 * @brief Standalone test runner for multi-material systems
 *
 * This file provides a standalone executable to run comprehensive tests
 * for the TurboSnail multi-material system.
 */

#include "multi_material_tests.hpp"
#include "../utils/logging.hpp"
#include <iostream>
#include <iomanip>
#include <string>

namespace turbo_snail {
namespace testing {

/**
 * @brief Command line argument parser
 */
struct CommandLineArgs {
    bool run_unit_tests = true;
    bool run_integration_tests = true;
    bool run_performance_tests = true;
    bool run_stress_tests = true;
    bool run_memory_tests = true;
    bool run_end_to_end_tests = true;
    bool verbose_output = false;
    bool generate_report = true;
    std::string report_file = "multi_material_test_report.html";
    std::string specific_test;
    size_t material_count = 4;
    size_t model_triangle_count = 10000;
    std::chrono::milliseconds timeout{30000};
    bool help = false;

    CommandLineArgs(int argc, char* argv[]) {
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];

            if (arg == "--help" || arg == "-h") {
                help = true;
            } else if (arg == "--unit-only") {
                run_integration_tests = false;
                run_performance_tests = false;
                run_stress_tests = false;
                run_memory_tests = false;
                run_end_to_end_tests = false;
            } else if (arg == "--integration-only") {
                run_unit_tests = false;
                run_performance_tests = false;
                run_stress_tests = false;
                run_memory_tests = false;
                run_end_to_end_tests = false;
            } else if (arg == "--performance-only") {
                run_unit_tests = false;
                run_integration_tests = false;
                run_stress_tests = false;
                run_memory_tests = false;
                run_end_to_end_tests = false;
            } else if (arg == "--stress-only") {
                run_unit_tests = false;
                run_integration_tests = false;
                run_performance_tests = false;
                run_memory_tests = false;
                run_end_to_end_tests = false;
            } else if (arg == "--memory-only") {
                run_unit_tests = false;
                run_integration_tests = false;
                run_performance_tests = false;
                run_stress_tests = false;
                run_end_to_end_tests = false;
            } else if (arg == "--e2e-only") {
                run_unit_tests = false;
                run_integration_tests = false;
                run_performance_tests = false;
                run_stress_tests = false;
                run_memory_tests = false;
            } else if (arg == "--no-unit") {
                run_unit_tests = false;
            } else if (arg == "--no-integration") {
                run_integration_tests = false;
            } else if (arg == "--no-performance") {
                run_performance_tests = false;
            } else if (arg == "--no-stress") {
                run_stress_tests = false;
            } else if (arg == "--no-memory") {
                run_memory_tests = false;
            } else if (arg == "--no-e2e") {
                run_end_to_end_tests = false;
            } else if (arg == "--verbose" || arg == "-v") {
                verbose_output = true;
            } else if (arg == "--no-report") {
                generate_report = false;
            } else if (arg == "--report" && i + 1 < argc) {
                report_file = argv[++i];
            } else if (arg == "--test" && i + 1 < argc) {
                specific_test = argv[++i];
            } else if (arg == "--materials" && i + 1 < argc) {
                material_count = static_cast<size_t>(std::stoul(argv[++i]));
            } else if (arg == "--triangles" && i + 1 < argc) {
                model_triangle_count = static_cast<size_t>(std::stoul(argv[++i]));
            } else if (arg == "--timeout" && i + 1 < argc) {
                timeout = std::chrono::milliseconds(std::stoi(argv[++i]));
            }
        }
    }

    void print_help() const {
        std::cout << "\nTurboSnail Multi-Material Test Runner\n\n";
        std::cout << "Usage: run_multi_material_tests [options]\n\n";
        std::cout << "Options:\n";
        std::cout << "  -h, --help                   Show this help message\n";
        std::cout << "  --unit-only                  Run only unit tests\n";
        std::cout << "  --integration-only           Run only integration tests\n";
        std::cout << "  --performance-only           Run only performance tests\n";
        std::cout << "  --stress-only                Run only stress tests\n";
        std::cout << "  --memory-only                Run only memory tests\n";
        std::cout << "  --e2e-only                   Run only end-to-end tests\n";
        std::cout << "  --no-unit                    Skip unit tests\n";
        std::cout << "  --no-integration             Skip integration tests\n";
        std::cout << "  --no-performance             Skip performance tests\n";
        std::cout << "  --no-stress                  Skip stress tests\n";
        std::cout << "  --no-memory                  Skip memory tests\n";
        std::cout << "  --no-e2e                     Skip end-to-end tests\n";
        std::cout << "  -v, --verbose                Verbose output\n";
        std::cout << "  --no-report                  Don't generate HTML report\n";
        std::cout << "  --report FILE                Set report file name (default: multi_material_test_report.html)\n";
        std::cout << "  --test NAME                  Run specific test by name\n";
        std::cout << "  --materials N                Set number of test materials (default: 4)\n";
        std::cout << "  --triangles N                Set test model triangle count (default: 10000)\n";
        std::cout << "  --timeout MS                 Set test timeout in milliseconds (default: 30000)\n\n";
        std::cout << "Examples:\n";
        std::cout << "  run_multi_material_tests                           # Run all tests\n";
        std::cout << "  run_multi_material_tests --unit-only --verbose     # Run unit tests with verbose output\n";
        std::cout << "  run_multi_material_tests --test \"MMU Tool Change\"  # Run specific test\n";
        std::cout << "  run_multi_material_tests --materials 8 --stress-only  # Stress test with 8 materials\n";
    }
};

/**
 * @brief Test result printer
 */
class TestResultPrinter {
public:
    static void print_header() {
        std::cout << "\n" << std::string(80, '=') << "\n";
        std::cout << "TURBOSNAIL MULTI-MATERIAL TEST SUITE\n";
        std::cout << std::string(80, '=') << "\n\n";
    }

    static void print_test_start(const TestMetadata& metadata) {
        std::cout << "[" << to_string(metadata.category) << "] "
                  << metadata.name << "\n";
        if (!metadata.description.empty()) {
            std::cout << "  " << metadata.description << "\n";
        }
        std::cout << std::string(60, '-') << "\n";
    }

    static void print_test_result(const TestExecutionResult& result) {
        const char* status_color = "";
        const char* status_text = "";

        switch (result.result) {
            case TestResult::PASSED:
                status_color = "\033[32m"; // Green
                status_text = "PASSED";
                break;
            case TestResult::FAILED:
                status_color = "\033[31m"; // Red
                status_text = "FAILED";
                break;
            case TestResult::SKIPPED:
                status_color = "\033[33m"; // Yellow
                status_text = "SKIPPED";
                break;
            case TestResult::TIMEOUT:
                status_color = "\033[31m"; // Red
                status_text = "TIMEOUT";
                break;
            case TestResult::ERROR:
                status_color = "\033[31m"; // Red
                status_text = "ERROR";
                break;
        }

        std::cout << status_color << "Status: " << status_text << "\033[0m\n";
        std::cout << "Time: " << result.execution_time.count() << "ms\n";

        if (!result.message.empty()) {
            std::cout << "Message: " << result.message << "\n";
        }

        if (!result.errors.empty()) {
            std::cout << "Errors:\n";
            for (const auto& error : result.errors) {
                std::cout << "  - " << error << "\n";
            }
        }

        std::cout << "\n";
    }

    static void print_benchmark_result(const BenchmarkResult& result) {
        std::cout << "Benchmark: " << result.benchmark_name << "\n";
        if (result.success) {
            std::cout << "\033[32m  SUCCESS\033[0m\n";
            std::cout << "  Time: " << result.execution_time.count() << "ms\n";
            std::cout << "  Ops/sec: " << result.operations_per_second << "\n";
            if (!result.additional_metrics.empty()) {
                std::cout << "  " << result.additional_metrics << "\n";
            }
        } else {
            std::cout << "\033[31m  FAILED\033[0m\n";
            if (!result.additional_metrics.empty()) {
                std::cout << "  " << result.additional_metrics << "\n";
            }
        }
        std::cout << "\n";
    }

    static void print_summary(const TestSuite& test_suite) {
        const auto& results = test_suite.get_test_results();
        const auto& benchmarks = test_suite.get_benchmark_results();

        size_t passed = 0, failed = 0, skipped = 0, errors = 0, timeouts = 0;
        std::chrono::milliseconds total_time(0);

        for (const auto& result : results) {
            total_time += result.execution_time;
            switch (result.result) {
                case TestResult::PASSED: passed++; break;
                case TestResult::FAILED: failed++; break;
                case TestResult::SKIPPED: skipped++; break;
                case TestResult::TIMEOUT: timeouts++; break;
                case TestResult::ERROR: errors++; break;
            }
        }

        std::cout << std::string(80, '=') << "\n";
        std::cout << "TEST SUMMARY\n";
        std::cout << std::string(80, '=') << "\n";
        std::cout << "Tests Run:    " << results.size() << "\n";
        std::cout << "Passed:       " << "\033[32m" << passed << "\033[0m\n";
        std::cout << "Failed:       " << "\033[31m" << failed << "\033[0m\n";
        std::cout << "Skipped:      " << "\033[33m" << skipped << "\033[0m\n";
        std::cout << "Timeouts:     " << "\033[31m" << timeouts << "\033[0m\n";
        std::cout << "Errors:       " << "\033[31m" << errors << "\033[0m\n";
        std::cout << "Benchmarks:   " << benchmarks.size() << "\n";
        std::cout << "Total Time:   " << total_time.count() << "ms\n";
        std::cout << std::string(80, '=') << "\n";

        if (failed > 0 || errors > 0 || timeouts > 0) {
            std::cout << "\033[31mTESTS FAILED\033[0m\n";
        } else {
            std::cout << "\033[32mALL TESTS PASSED\033[0m\n";
        }
        std::cout << std::string(80, '=') << "\n";
    }

private:
    static std::string to_string(TestCategory category) {
        switch (category) {
            case TestCategory::UNIT: return "UNIT";
            case TestCategory::INTEGRATION: return "INTEGRATION";
            case TestCategory::PERFORMANCE: return "PERFORMANCE";
            case TestCategory::STRESS: return "STRESS";
            case TestCategory::MEMORY: return "MEMORY";
            case TestCategory::DEPLOYMENT: return "DEPLOYMENT";
            case TestCategory::END_TO_END: return "END-TO-END";
            default: return "UNKNOWN";
        }
    }
};

/**
 * @brief Main test runner
 */
int run_tests(const CommandLineArgs& args) {
    // Initialize logging
    utils::Logger::instance().set_level(utils::LogLevel::INFO);

    TestResultPrinter::print_header();

    if (args.help) {
        args.print_help();
        return 0;
    }

    std::cout << "Configuration:\n";
    std::cout << "  Materials: " << args.material_count << "\n";
    std::cout << "  Triangles: " << args.model_triangle_count << "\n";
    std::cout << "  Timeout: " << args.timeout.count() << "ms\n";
    std::cout << "  Report: " << (args.generate_report ? args.report_file : "Disabled") << "\n";
    std::cout << "\n";

    // Create and configure test suite
    TestSuite test_suite;
    MultiMaterialTestSuite mm_test_suite;
    mm_test_suite.register_tests(test_suite);

    MultiMaterialTestConfig config;
    config.material_count = args.material_count;
    config.test_model_triangle_count = args.model_triangle_count;
    config.test_timeout = args.timeout;
    config.enable_performance_benchmarks = args.run_performance_tests;

    TestConfig test_config;
    test_config.run_unit_tests = args.run_unit_tests;
    test_config.run_integration_tests = args.run_integration_tests;
    test_config.run_performance_tests = args.run_performance_tests;
    test_config.run_stress_tests = args.run_stress_tests;
    test_config.run_memory_tests = args.run_memory_tests;
    test_config.run_end_to_end_tests = args.run_end_to_end_tests;
    test_config.verbose_output = args.verbose_output;
    test_config.generate_report = args.generate_report;
    test_config.report_file = args.report_file;
    test_config.global_timeout = args.timeout;

    // Run specific test or all tests
    bool success;
    if (!args.specific_test.empty()) {
        std::cout << "Running specific test: " << args.specific_test << "\n\n";
        success = test_suite.run_specific_test(args.specific_test, test_config);
    } else {
        std::cout << "Running all tests...\n\n";
        success = test_suite.run_all_tests(test_config);
    }

    // Print summary
    TestResultPrinter::print_summary(test_suite);

    // Save report if requested
    if (args.generate_report) {
        std::cout << "Saving report to: " << args.report_file << "\n";
        if (test_suite.save_test_report(args.report_file)) {
            std::cout << "Report saved successfully.\n";
        } else {
            std::cout << "\033[31mFailed to save report.\033[0m\n";
        }
    }

    return success ? 0 : 1;
}

} // namespace testing
} // namespace turbo_snail

/**
 * @brief Main entry point
 */
int main(int argc, char* argv[]) {
    try {
        turbo_snail::testing::CommandLineArgs args(argc, argv);
        return turbo_snail::testing::run_tests(args);
    } catch (const std::exception& e) {
        std::cerr << "\033[31mFatal error: " << e.what() << "\033[0m\n";
        return 1;
    } catch (...) {
        std::cerr << "\033[31mUnknown fatal error\033[0m\n";
        return 1;
    }
}