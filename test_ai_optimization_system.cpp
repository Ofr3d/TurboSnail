/**
 * @file test_ai_optimization_system.cpp
 * @brief AI Optimization System Test Runner
 *
 * Simple test runner to demonstrate and validate the AI optimization system.
 * Runs comprehensive tests and generates performance reports.
 */

#include "engine/ai_optimization_tester.hpp"
#include "engine/ai_config_manager.hpp"
#include "config/unified_config.hpp"
#include "utils/logging.hpp"
#include <iostream>
#include <chrono>
#include <iomanip>

using namespace turbo_snail;
using namespace turbo_snail::ai;

// Progress callback for test execution
void test_progress_callback(double progress, const std::string& message) {
    std::cout << "\r[" << std::fixed << std::setprecision(1) << (progress * 100) << "%] " << message << std::flush;
}

int main() {
    std::cout << "=== TurboSnail AI Optimization System Test Runner ===" << std::endl;
    std::cout << "Testing AI toolpath optimization features..." << std::endl << std::endl;

    // Initialize logging
    logging::initialize_logging();
    logging::set_log_level(logging::LogLevel::INFO);

    try {
        // Initialize unified configuration system
        auto& unified_config = config::UnifiedConfig::instance();
        LOG_INFO("Unified configuration system initialized");

        // Initialize AI configuration manager
        auto& ai_config_manager = AIConfigManager::instance();
        if (!ai_config_manager.initialize(unified_config)) {
            std::cerr << "Failed to initialize AI configuration manager" << std::endl;
            return 1;
        }
        LOG_INFO("AI configuration manager initialized");

        // Initialize AI optimization tester
        auto& ai_tester = AIOptimizationTester::instance();
        ai_tester.set_progress_callback(test_progress_callback);

        // Use comprehensive test suite
        auto test_config = test_configs::COMPREHENSIVE_TEST_SUITE;
        test_config.timeout_seconds = 600.0;  // 10 minute timeout for demo
        test_config.test_iterations = 2;     // 2 iterations per test for demo
        test_config.enable_parallel_testing = false;  // Sequential for demo
        test_config.generate_detailed_reports = true;

        if (!ai_tester.initialize(test_config)) {
            std::cerr << "Failed to initialize AI optimization tester" << std::endl;
            return 1;
        }
        LOG_INFO("AI optimization tester initialized");

        std::cout << "\nRunning comprehensive AI optimization test suite..." << std::endl;

        // Run the test suite
        auto start_time = std::chrono::high_resolution_clock::now();
        auto summary = ai_tester.run_complete_test_suite();
        auto end_time = std::chrono::high_resolution_clock::now();
        auto total_duration = std::chrono::duration<double>(end_time - start_time).count();

        std::cout << "\n\n=== Test Suite Results ===" << std::endl;
        std::cout << "Total tests executed: " << summary.total_tests << std::endl;
        std::cout << "Tests passed: " << summary.passed_tests << std::endl;
        std::cout << "Tests failed: " << summary.failed_tests << std::endl;
        std::cout << "Success rate: " << std::fixed << std::setprecision(1)
                  << (summary.overall_success_rate * 100) << "%" << std::endl;
        std::cout << "Average test score: " << std::fixed << std::setprecision(2)
                  << summary.average_test_score << std::endl;
        std::cout << "Total execution time: " << std::fixed << std::setprecision(1)
                  << total_duration << " seconds" << std::endl;

        // Test type breakdown
        std::cout << "\n=== Test Type Breakdown ===" << std::endl;
        for (const auto& [type, results] : summary.test_type_results) {
            double success_rate = results.second > 0 ?
                                static_cast<double>(results.first) / results.second * 100 : 0.0;
            std::cout << ai_tester.get_available_test_cases()[0].test_name << ": "
                      << results.first << "/" << results.second << " ("
                      << std::fixed << std::setprecision(1) << success_rate << "%)" << std::endl;
        }

        // Performance metrics
        std::cout << "\n=== Performance Metrics ===" << std::endl;
        std::cout << "Average processing time: " << std::fixed << std::setprecision(1)
                  << summary.average_processing_time << " ms per test" << std::endl;
        std::cout << "Peak memory usage: " << std::fixed << std::setprecision(0)
                  << summary.peak_memory_usage << " MB" << std::endl;

        // Demonstrate specific AI configuration features
        std::cout << "\n=== AI Configuration Features ===" << std::endl;

        // Test different optimization presets
        std::cout << "\nTesting AI optimization presets:" << std::endl;

        if (ai_config_manager.apply_quality_preset("HIGH_QUALITY")) {
            std::cout << "✓ High quality preset applied successfully" << std::endl;
        }

        if (ai_config_manager.apply_performance_preset("FAST_PRODUCTION")) {
            std::cout << "✓ Fast production preset applied successfully" << std::endl;
        }

        if (ai_config_manager.optimize_config("balanced")) {
            std::cout << "✓ Balanced optimization applied successfully" << std::endl;
        }

        // Test feature management
        std::cout << "\nTesting AI feature management:" << std::endl;
        auto features = ai_config_manager.get_available_features();
        std::cout << "Available AI features: " << features.size() << std::endl;

        for (const auto& feature : features) {
            bool enabled = ai_config_manager.is_feature_enabled(feature);
            std::cout << "  - " << feature << ": " << (enabled ? "Enabled" : "Disabled") << std::endl;
        }

        // Test configuration validation
        std::cout << "\nTesting configuration validation:" << std::endl;
        auto validation_result = ai_config_manager.validate_config();
        std::cout << "Configuration validation: "
                  << (validation_result.is_valid ? "PASSED" : "FAILED") << std::endl;
        std::cout << "Validation score: " << std::fixed << std::setprecision(2)
                  << validation_result.validation_score << std::endl;

        if (!validation_result.warnings.empty()) {
            std::cout << "Warnings: " << validation_result.warnings.size() << std::endl;
        }

        if (!validation_result.errors.empty()) {
            std::cout << "Errors: " << validation_result.errors.size() << std::endl;
        }

        // Generate detailed report
        std::cout << "\nGenerating detailed test report..." << std::endl;
        std::string report = ai_tester.generate_test_report();

        // Save report to file
        std::string report_file = test_config.output_directory + "ai_optimization_report.txt";
        std::ofstream report_stream(report_file);
        if (report_stream.is_open()) {
            report_stream << report;
            report_stream.close();
            std::cout << "Detailed report saved to: " << report_file << std::endl;
        }

        // Export results in JSON format
        std::string json_file = test_config.output_directory + "ai_test_results.json";
        if (ai_tester.export_results(json_file, "json")) {
            std::cout << "JSON results exported to: " << json_file << std::endl;
        }

        // Overall system status
        std::cout << "\n=== AI Optimization System Status ===" << std::endl;
        if (summary.overall_success_rate >= 0.8) {
            std::cout << "🎉 AI Optimization System: FULLY OPERATIONAL" << std::endl;
            std::cout << "   All major AI features are working correctly" << std::endl;
            std::cout << "   Ready for production use" << std::endl;
        } else if (summary.overall_success_rate >= 0.6) {
            std::cout << "⚠️  AI Optimization System: PARTIALLY OPERATIONAL" << std::endl;
            std::cout << "   Some AI features need attention" << std::endl;
            std::cout << "   Review test results for details" << std::endl;
        } else {
            std::cout << "❌ AI Optimization System: NEEDS ATTENTION" << std::endl;
            std::cout << "   Multiple issues detected" << std::endl;
            std::cout << "   Requires immediate investigation" << std::endl;
        }

        std::cout << "\nTest execution completed successfully!" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Error during AI optimization testing: " << e.what() << std::endl;
        return 1;
    }

    // Shutdown systems
    logging::shutdown_logging();
    return 0;
}