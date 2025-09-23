/**
 * @file performance_test_runner.cpp
 * @brief Performance Validation Test Runner
 *
 * Executes comprehensive performance benchmarks and validates optimization results.
 */

#include "tests/performance_validation_suite.hpp"
#include "utils/logging.hpp"
#include <iostream>

int main() {
    std::cout << "🚀 TURBOSNAIL PERFORMANCE VALIDATION\n";
    std::cout << "=====================================\n\n";

    try {
        // Initialize logging
        turbo_snail::utils::Logger::instance().set_level(turbo_snail::utils::LogLevel::INFO);

        // Create and run performance validation suite
        turbo_snail::testing::PerformanceValidationSuite validation_suite;

        std::cout << "📊 Running comprehensive performance benchmarks...\n\n";

        auto results = validation_suite.run_complete_suite();

        // Display results
        validation_suite.generate_performance_report();

        // Calculate final metrics
        double avg_speedup = 0.0;
        int success_count = 0;

        for (const auto& result : results) {
            if (result.success) {
                avg_speedup += result.speedup_factor;
                success_count++;
            }
        }

        if (success_count > 0) {
            avg_speedup /= success_count;
        }

        std::cout << "\n🏆 FINAL RESULTS:\n";
        std::cout << "==================\n";
        std::cout << "Average Speedup: " << std::fixed << std::setprecision(2) << avg_speedup << "x\n";
        std::cout << "Tests Passed: " << success_count << "/" << results.size() << "\n";
        std::cout << "Success Rate: " << std::fixed << std::setprecision(1)
                  << (static_cast<double>(success_count) / results.size() * 100.0) << "%\n";

        // Determine if performance targets were met
        bool target_met = avg_speedup >= 2.0; // 2x minimum target
        bool excellent_performance = avg_speedup >= 5.0; // 5x excellent target

        std::cout << "\n🎯 PERFORMANCE TARGETS:\n";
        std::cout << "Minimum (2x): " << (target_met ? "✅ ACHIEVED" : "❌ NOT MET") << "\n";
        std::cout << "Excellent (5x): " << (excellent_performance ? "🏆 EXCEEDED" : "⚠️  NOT REACHED") << "\n";

        if (target_met) {
            std::cout << "\n🎉 SUCCESS: Performance optimization targets have been achieved!";
            if (excellent_performance) {
                std::cout << " Excellent work!";
            }
            std::cout << "\n";
        } else {
            std::cout << "\n⚠️  WARNING: Performance targets not fully met. Further optimization may be needed.\n";
        }

        return target_met ? 0 : 1;

    } catch (const std::exception& e) {
        std::cerr << "❌ Performance validation failed with error: " << e.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "❌ Performance validation failed with unknown error\n";
        return 1;
    }
}