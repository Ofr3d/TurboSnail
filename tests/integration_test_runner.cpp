/**
 * @file integration_test_runner.cpp
 * @brief Main entry point for integration test execution
 */

#include "integration/end_to_end_test.hpp"
#include <iostream>
#include <string>
#include <chrono>
#include <iomanip>

using namespace turbo_snail;
using namespace turbo_snail::tests;

void print_test_header() {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║              TurboSnail Integration Test Suite                ║\n";
    std::cout << "║                  Production-Grade 3D Slicer                 ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n";
    std::cout << "\n";
}

void print_test_results(const std::vector<TestResult>& results) {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                         Test Results                          ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n";
    std::cout << "\n";

    size_t passed_count = 0;
    size_t failed_count = 0;

    for (const auto& result : results) {
        std::cout << "📊 " << std::left << std::setw(35) << result.test_name;
        if (result.passed) {
            std::cout << "✅ PASS (" << std::fixed << std::setprecision(2) << result.execution_time_ms << "ms)\n";
            passed_count++;
        } else {
            std::cout << "❌ FAIL (" << result.error_message << ")\n";
            failed_count++;
        }

        // Print performance metrics if available
        if (!result.performance_metrics.empty()) {
            std::cout << "   Performance Metrics:\n";
            for (const auto& [key, value] : result.performance_metrics) {
                std::cout << "     • " << std::left << std::setw(25) << key << ": "
                         << std::fixed << std::setprecision(2) << value << "ms\n";
            }
        }
        std::cout << "\n";
    }

    std::cout << "╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                         Summary                              ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n";
    std::cout << "\n";
    std::cout << "🎯 Total Tests: " << results.size() << "\n";
    std::cout << "✅ Passed:      " << passed_count << "\n";
    std::cout << "❌ Failed:      " << failed_count << "\n";
    std::cout << "📈 Success Rate: " << std::fixed << std::setprecision(1)
             << (results.empty() ? 0.0 : (double)passed_count / results.size() * 100.0) << "%\n";

    if (failed_count > 0) {
        std::cout << "\n⚠️  Some tests failed. Please check the logs for details.\n";
    } else {
        std::cout << "\n🎉 All tests passed! TurboSnail is ready for production.\n";
    }
}

void print_usage() {
    std::cout << "Usage: turbo_snail_integration_test [OPTIONS]\n\n";
    std::cout << "Options:\n";
    std::cout << "  --help, -h              Show this help message\n";
    std::cout << "  --verbose, -v           Enable verbose logging\n";
    std::cout << "  --no-gpu, -ng           Disable GPU tests\n";
    std::cout << "  --no-ai, -na            Disable AI tests\n";
    std::cout << "  --no-enterprise, -ne    Disable enterprise tests\n";
    std::cout << "  --no-digital-twin, -nd  Disable digital twin tests\n";
    std::cout << "  --timeout N, -t N       Maximum test duration in seconds (default: 300)\n";
    std::cout << "  --test-dir DIR, -d DIR  Test data directory (default: tests/)\n";
    std::cout << "  --output-dir DIR, -o DIR Output directory (default: test_output/)\n";
    std::cout << "\n";
    std::cout << "Examples:\n";
    std::cout << "  turbo_snail_integration_test                    # Run all tests\n";
    std::cout << "  turbo_snail_integration_test --verbose          # Run with verbose logging\n";
    std::cout << "  turbo_snail_integration_test --no-gpu --no-ai   # Skip GPU and AI tests\n";
}

int main(int argc, char* argv[]) {
    print_test_header();

    IntegrationTestConfig config;

    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage();
            return 0;
        } else if (arg == "--verbose" || arg == "-v") {
            config.verbose_logging = true;
        } else if (arg == "--no-gpu" || arg == "-ng") {
            config.enable_gpu_tests = false;
        } else if (arg == "--no-ai" || arg == "-na") {
            config.enable_ai_tests = false;
        } else if (arg == "--no-enterprise" || arg == "-ne") {
            config.enable_enterprise_tests = false;
        } else if (arg == "--no-digital-twin" || arg == "-nd") {
            config.enable_digital_twin_tests = false;
        } else if (arg == "--timeout" || arg == "-t") {
            if (i + 1 < argc) {
                config.max_test_duration_seconds = std::stoi(argv[++i]);
            }
        } else if (arg == "--test-dir" || arg == "-d") {
            if (i + 1 < argc) {
                config.test_data_dir = argv[++i];
            }
        } else if (arg == "--output-dir" || arg == "-o") {
            if (i + 1 < argc) {
                config.output_dir = argv[++i];
            }
        } else {
            std::cout << "Unknown option: " << arg << "\n";
            print_usage();
            return 1;
        }
    }

    std::cout << "🚀 Starting Integration Tests with configuration:\n";
    std::cout << "   • Verbose Logging: " << (config.verbose_logging ? "Yes" : "No") << "\n";
    std::cout << "   • GPU Tests: " << (config.enable_gpu_tests ? "Enabled" : "Disabled") << "\n";
    std::cout << "   • AI Tests: " << (config.enable_ai_tests ? "Enabled" : "Disabled") << "\n";
    std::cout << "   • Enterprise Tests: " << (config.enable_enterprise_tests ? "Enabled" : "Disabled") << "\n";
    std::cout << "   • Digital Twin Tests: " << (config.enable_digital_twin_tests ? "Enabled" : "Disabled") << "\n";
    std::cout << "   • Timeout: " << config.max_test_duration_seconds << " seconds\n";
    std::cout << "   • Test Directory: " << config.test_data_dir << "\n";
    std::cout << "   • Output Directory: " << config.output_dir << "\n";
    std::cout << "\n";

    try {
        // Create and run integration test suite
        auto test_suite = create_integration_test_suite(config);

        auto start_time = std::chrono::high_resolution_clock::now();
        bool success = test_suite->run_all_tests();
        auto end_time = std::chrono::high_resolution_clock::now();

        auto total_time = std::chrono::duration<double, std::milli>(end_time - start_time).count();

        std::cout << "\n⏱️  Total execution time: " << std::fixed << std::setprecision(2) << total_time << "ms\n";

        // Print detailed results
        auto results = test_suite->get_results();
        print_test_results(results);

        return success ? 0 : 1;

    } catch (const std::exception& e) {
        std::cout << "\n💥 Integration test execution failed: " << e.what() << "\n";
        return 1;
    }
}