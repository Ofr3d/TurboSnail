/**
 * @file run_baseline_benchmarks.cpp
 * @brief Entry point for running TurboSnail baseline benchmarks
 * @author Performance Validation Team
 * @date September 2025
 */

#include "tests/baseline_benchmark_suite.hpp"
#include "utils/logging.hpp"
#include <iostream>
#include <chrono>
#include <iomanip>

using namespace turbo_snail;

/**
 * @brief Main entry point for baseline benchmarking
 */
int main() {
    // Initialize logging
    auto& logger = utils::Logger::instance();
    logger.info("🚀 TurboSnail Baseline Performance Validation");
    logger.info("=" * 60);

    try {
        // Configure benchmark suite
        benchmarking::BenchmarkConfig config;
        config.output_directory = "benchmark_results";
        config.num_iterations = 3; // Reduced for faster execution
        config.enable_gpu_tests = true;
        config.enable_memory_profiling = true;
        config.generate_comparison_reports = true;
        config.test_models_directory = "test_models";
        config.regression_threshold_percent = 10.0;

        // Create and initialize benchmark suite
        logger.info("🔧 Initializing benchmark suite...");
        benchmarking::BaselineBenchmarkSuite suite(config);

        if (!suite.initialize()) {
            logger.error("❌ Failed to initialize benchmark suite");
            return 1;
        }

        logger.info("✅ Benchmark suite initialized successfully");

        // Start comprehensive benchmarks
        auto start_time = std::chrono::high_resolution_clock::now();

        logger.info("🏁 Starting comprehensive baseline benchmarks...");
        suite.run_comprehensive_benchmarks();

        auto end_time = std::chrono::high_resolution_clock::now();
        auto total_duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);

        logger.info("✅ Comprehensive benchmarks completed successfully!");
        logger.info("⏱️ Total execution time: " + std::to_string(total_duration.count()) + " seconds");

        // Display summary
        logger.info("📊 Benchmark Summary:");
        logger.info("   - Results saved to: " + config.output_directory);
        logger.info("   - Performance validation reports generated");
        logger.info("   - Commercial slicer comparisons available");

        logger.info("🎯 Next Steps:");
        logger.info("   1. Review benchmark results in " + config.output_directory);
        logger.info("   2. Check HTML comparison reports for performance validation");
        logger.info("   3. Analyze regression testing results");
        logger.info("   4. Use baseline metrics for future performance tracking");

        return 0;

    } catch (const std::exception& e) {
        logger.error("❌ Benchmark execution failed: " + std::string(e.what()));
        return 1;
    }
}