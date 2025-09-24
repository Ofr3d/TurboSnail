/**
 * @file run_performance_optimization_tests.cpp
 * @brief Test Runner for Performance Optimization Validation
 *
 * Simple test runner to execute the performance optimization benchmarks
 * and generate a comprehensive validation report.
 */

#include "performance_optimization_benchmarks.hpp"
#include <iostream>

int main() {
    std::cout << "🚀 TurboSnail Performance Optimization Validation\n";
    std::cout << "================================================\n\n";

    try {
        // Initialize logging
        turbo_snail::utils::Logger::instance().info("🚀 Starting performance optimization validation");

        // Create and run benchmarks
        turbo_snail::testing::PerformanceOptimizationBenchmarks benchmarks;
        auto results = benchmarks.run_all_benchmarks();

        // Display results
        std::cout << "\n📊 Performance Optimization Results:\n";
        std::cout << "======================================\n\n";

        for (const auto& result : results) {
            std::cout << "🔍 " << result.benchmark_name << "\n";
            std::cout << "   Status: " << (result.success ? "✅ SUCCESS" : "❌ FAILED") << "\n";
            std::cout << "   Speedup: " << result.speedup_factor << "x\n";
            std::cout << "   Memory Reduction: " << result.memory_reduction_percent << "%\n";
            std::cout << "   Details: " << result.additional_metrics << "\n\n";
        }

        // Generate comprehensive report
        benchmarks.generate_performance_report(results);

        // Summary
        size_t successful_benchmarks = std::count_if(results.begin(), results.end(),
            [](const auto& r) { return r.success; });

        std::cout << "🎯 Summary:\n";
        std::cout << "   Successful benchmarks: " << successful_benchmarks << "/" << results.size() << "\n";
        std::cout << "   Average speedup: " <<
            std::accumulate(results.begin(), results.end(), 0.0,
                [](double sum, const auto& r) { return sum + r.speedup_factor; }) / results.size() << "x\n";
        std::cout << "   Average memory reduction: " <<
            std::accumulate(results.begin(), results.end(), 0.0,
                [](double sum, const auto& r) { return sum + r.memory_reduction_percent; }) / results.size() << "%\n";

        std::cout << "\n📄 Detailed report generated: performance_optimization_report.md\n";

        return successful_benchmarks == results.size() ? 0 : 1;

    } catch (const std::exception& e) {
        std::cerr << "💥 Test runner failed with exception: " << e.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "💥 Test runner failed with unknown exception\n";
        return 1;
    }
}