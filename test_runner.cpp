/**
 * @file test_runner.cpp
 * @brief Main test runner application for TurboSnail
 *
 * This application runs the comprehensive test suite and generates detailed reports.
 */

#include "tests/testing_framework.hpp"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <chrono>

// Function to display help
void display_help() {
    std::cout << "TurboSnail Test Runner" << std::endl;
    std::cout << "=====================" << std::endl;
    std::cout << "Usage: test_runner [options]" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --help                 Display this help message" << std::endl;
    std::cout << "  --unit                 Run unit tests only" << std::endl;
    std::cout << "  --integration          Run integration tests only" << std::endl;
    std::cout << "  --performance          Run performance benchmarks only" << std::endl;
    std::cout << "  --stress               Run stress tests only" << std::endl;
    std::cout << "  --memory               Run memory tests only" << std::endl;
    std::cout << "  --deployment           Run deployment tests only" << std::endl;
    std::cout << "  --end-to-end           Run end-to-end tests only" << std::endl;
    std::cout << "  --verbose              Enable verbose output" << std::endl;
    std::cout << "  --continue-on-failure  Continue testing even if some tests fail" << std::endl;
    std::cout << "  --no-report            Don't generate test report" << std::endl;
    std::cout << "  --report-file <file>   Specify custom report file (default: test_report.html)" << std::endl;
    std::cout << "  --timeout <ms>         Set global timeout in milliseconds (default: 300000)" << std::endl;
    std::cout << "  --max-concurrent <n>   Set maximum concurrent tests (default: 4)" << std::endl;
    std::cout << "  --validate-only        Only validate system readiness, don't run tests" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  test_runner                    Run all tests" << std::endl;
    std::cout << "  test_runner --performance       Run only performance benchmarks" << std::endl;
    std::cout << "  test_runner --unit --verbose     Run unit tests with verbose output" << std::endl;
    std::cout << "  test_runner --validate-only     Check if system is ready for testing" << std::endl;
}

// Function to parse command line arguments
testing::TestConfig parse_arguments(int argc, char* argv[]) {
    testing::TestConfig config;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--help") {
            display_help();
            exit(0);
        } else if (arg == "--unit") {
            config.run_integration_tests = false;
            config.run_performance_tests = false;
            config.run_stress_tests = false;
            config.run_memory_tests = false;
            config.run_deployment_tests = false;
            config.run_end_to_end_tests = false;
        } else if (arg == "--integration") {
            config.run_unit_tests = false;
            config.run_performance_tests = false;
            config.run_stress_tests = false;
            config.run_memory_tests = false;
            config.run_deployment_tests = false;
            config.run_end_to_end_tests = false;
        } else if (arg == "--performance") {
            config.run_unit_tests = false;
            config.run_integration_tests = false;
            config.run_stress_tests = false;
            config.run_memory_tests = false;
            config.run_deployment_tests = false;
            config.run_end_to_end_tests = false;
        } else if (arg == "--stress") {
            config.run_unit_tests = false;
            config.run_integration_tests = false;
            config.run_performance_tests = false;
            config.run_memory_tests = false;
            config.run_deployment_tests = false;
            config.run_end_to_end_tests = false;
        } else if (arg == "--memory") {
            config.run_unit_tests = false;
            config.run_integration_tests = false;
            config.run_performance_tests = false;
            config.run_stress_tests = false;
            config.run_deployment_tests = false;
            config.run_end_to_end_tests = false;
        } else if (arg == "--deployment") {
            config.run_unit_tests = false;
            config.run_integration_tests = false;
            config.run_performance_tests = false;
            config.run_stress_tests = false;
            config.run_memory_tests = false;
            config.run_end_to_end_tests = false;
        } else if (arg == "--end-to-end") {
            config.run_unit_tests = false;
            config.run_integration_tests = false;
            config.run_performance_tests = false;
            config.run_stress_tests = false;
            config.run_memory_tests = false;
            config.run_deployment_tests = false;
        } else if (arg == "--verbose") {
            config.verbose_output = true;
        } else if (arg == "--continue-on-failure") {
            config.continue_on_failure = true;
        } else if (arg == "--no-report") {
            config.generate_report = false;
        } else if (arg == "--report-file" && i + 1 < argc) {
            config.report_file = argv[++i];
        } else if (arg == "--timeout" && i + 1 < argc) {
            config.global_timeout = std::chrono::milliseconds(std::stoi(argv[++i]));
        } else if (arg == "--max-concurrent" && i + 1 < argc) {
            config.max_concurrent_tests = std::stoi(argv[++i]);
        } else if (arg == "--validate-only") {
            // Special case handled in main
            config.run_unit_tests = false;
            config.run_integration_tests = false;
            config.run_performance_tests = false;
            config.run_stress_tests = false;
            config.run_memory_tests = false;
            config.run_deployment_tests = false;
            config.run_end_to_end_tests = false;
        } else {
            std::cerr << "Unknown argument: " << arg << std::endl;
            std::cerr << "Use --help for usage information" << std::endl;
            exit(1);
        }
    }

    return config;
}

// Function to validate system readiness
bool validate_system_readiness_verbose() {
    std::cout << "Validating System Readiness" << std::endl;
    std::cout << "==========================" << std::endl;

    turbo_snail::testing::TestSuite suite;

    std::cout << "Testing GPU Support... ";
    bool gpu_support = suite.validate_gpu_support();
    std::cout << (gpu_support ? "✓ PASS" : "✗ FAIL") << std::endl;

    std::cout << "Testing Threading Support... ";
    bool threading_support = suite.validate_threading_support();
    std::cout << (threading_support ? "✓ PASS" : "✗ FAIL") << std::endl;

    std::cout << "Testing Memory System... ";
    bool memory_system = suite.validate_memory_system();
    std::cout << (memory_system ? "✓ PASS" : "✗ FAIL") << std::endl;

    std::cout << "Testing Deployment System... ";
    bool deployment_system = suite.validate_deployment_system();
    std::cout << (deployment_system ? "✓ PASS" : "✗ FAIL") << std::endl;

    bool all_valid = gpu_support && threading_support && memory_system && deployment_system;

    std::cout << std::endl;
    if (all_valid) {
        std::cout << "✓ All systems ready for testing!" << std::endl;
    } else {
        std::cout << "✗ Some systems are not ready. Testing may be limited." << std::endl;
    }

    return all_valid;
}

// Function to display test configuration
void display_config(const testing::TestConfig& config) {
    std::cout << "Test Configuration" << std::endl;
    std::cout << "=================" << std::endl;
    std::cout << "Unit Tests: " << (config.run_unit_tests ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Integration Tests: " << (config.run_integration_tests ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Performance Tests: " << (config.run_performance_tests ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Stress Tests: " << (config.run_stress_tests ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Memory Tests: " << (config.run_memory_tests ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Deployment Tests: " << (config.run_deployment_tests ? "Enabled" : "Disabled") << std::endl;
    std::cout << "End-to-End Tests: " << (config.run_end_to_end_tests ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Verbose Output: " << (config.verbose_output ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Continue on Failure: " << (config.continue_on_failure ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Generate Report: " << (config.generate_report ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Report File: " << config.report_file << std::endl;
    std::cout << "Global Timeout: " << config.global_timeout.count() << "ms" << std::endl;
    std::cout << "Max Concurrent Tests: " << config.max_concurrent_tests << std::endl;
    std::cout << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "TurboSnail Test Runner" << std::endl;
    std::cout << "=====================" << std::endl;
    std::cout << std::endl;

    // Check if we just want to validate system readiness
    bool validate_only = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--validate-only") {
            validate_only = true;
            break;
        }
    }

    if (validate_only) {
        bool ready = validate_system_readiness_verbose();
        return ready ? 0 : 1;
    }

    // Parse command line arguments
    auto config = parse_arguments(argc, argv);

    // Display configuration
    if (config.verbose_output) {
        display_config(config);
    }

    // Validate system readiness
    std::cout << "Validating System Readiness... ";
    bool system_ready = turbo_snail::testing::validate_system_readiness();
    if (!system_ready) {
        std::cout << "⚠ WARNING: System may not be fully ready for testing" << std::endl;
    } else {
        std::cout << "✓ System ready" << std::endl;
    }
    std::cout << std::endl;

    // Run tests
    std::cout << "Starting Test Suite" << std::endl;
    std::cout << "==================" << std::endl;

    auto start_time = std::chrono::steady_clock::now();

    bool all_passed = turbo_snail::testing::run_all_tests(config);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto total_time = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);

    std::cout << std::endl;
    std::cout << "Test Execution Complete" << std::endl;
    std::cout << "=======================" << std::endl;
    std::cout << "Total Execution Time: " << total_time.count() << " seconds" << std::endl;

    if (all_passed) {
        std::cout << "✓ All tests passed!" << std::endl;

        if (config.generate_report) {
            std::cout << "✓ Test report generated: " << config.report_file << std::endl;
        }
    } else {
        std::cout << "✗ Some tests failed!" << std::endl;

        if (config.generate_report) {
            std::cout << "✓ Test report generated with failure details: " << config.report_file << std::endl;
        }
    }

    return all_passed ? 0 : 1;
}