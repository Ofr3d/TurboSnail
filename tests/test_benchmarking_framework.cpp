/**
 * @file test_benchmarking_framework.cpp
 * @brief Simple test to verify the benchmarking framework is working
 */

#include "comprehensive_performance_benchmarks.hpp"
#include "testing_framework.hpp"
#include "../utils/logging.hpp"
#include <iostream>

using namespace turbo_snail;
using namespace turbo_snail::performance;

int main() {
    utils::Logger::instance().info("🧪 Testing benchmarking framework...");

    try {
        // Test basic benchmark creation
        ComprehensivePerformanceBenchmarks benchmarks;

        // Test that we can access test models
        auto test_models = benchmarks.get_test_models();
        utils::Logger::instance().info("📋 Found " + std::to_string(test_models.size()) + " test models");

        for (const auto& model : test_models) {
            utils::Logger::instance().info("   - " + model.name + ": " + std::to_string(model.triangle_count) + " triangles");
        }

        // Test a simple benchmark run
        utils::Logger::instance().info("🔍 Running simple benchmark test...");
        auto result = benchmarks.benchmark_model_slicing(test_models[0]);

        if (result.success) {
            utils::Logger::instance().info("✅ Benchmark completed successfully");
            utils::Logger::instance().info("   Execution time: " + std::to_string(result.execution_time.count()) + "ms");
            utils::Logger::instance().info("   Memory used: " + std::to_string(result.memory_used_mb) + "MB");
        } else {
            utils::Logger::instance().error("❌ Benchmark failed: " + result.additional_metrics);
        }

        utils::Logger::instance().info("🎉 Benchmarking framework test completed!");
        return 0;

    } catch (const std::exception& e) {
        utils::Logger::instance().error("❌ Framework test failed: " + std::string(e.what()));
        return 1;
    }
}