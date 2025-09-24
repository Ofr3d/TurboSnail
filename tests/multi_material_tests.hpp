/**
 * @file multi_material_tests.hpp
 * @brief Header file for multi-material test suite
 */

#pragma once

#include "testing_framework.hpp"
#include <chrono>

namespace turbo_snail {
namespace testing {

/**
 * @brief Multi-material test configuration
 */
struct MultiMaterialTestConfig {
    size_t test_model_triangle_count;
    size_t material_count;
    bool include_ams_tests;
    bool include_mmu_tests;
    bool include_protocol_tests;
    bool enable_performance_benchmarks;
    std::chrono::milliseconds test_timeout;

    MultiMaterialTestConfig();
};

/**
 * @brief Test data generator for multi-material scenarios
 */
class MultiMaterialTestDataGenerator {
public:
    static std::vector<multimat::MaterialInfo> generate_test_materials(size_t count);
    static std::vector<multimat::AMSSlotStatus> generate_ams_slot_status(size_t slot_count);
    static multimat::MMUConfiguration generate_mmu_configuration();
    static multimat::ToolChangeSequence generate_test_tool_sequence(size_t material_count, size_t changes);
};

/**
 * @brief Unit tests for AMS System
 */
class AMSTests {
public:
    static TestExecutionResult test_ams_initialization();
    static TestExecutionResult test_ams_filament_loading();
    static TestExecutionResult test_ams_health_monitoring();
};

/**
 * @brief Unit tests for MMU System
 */
class MMUTests {
public:
    static TestExecutionResult test_mmu_initialization();
    static TestExecutionResult test_mmu_tool_change();
    static TestExecutionResult test_mmu_bowden_compensation();
};

/**
 * @brief Unit tests for Multi-material G-code Generator
 */
class GCodeTests {
public:
    static TestExecutionResult test_gcode_generator_initialization();
    static TestExecutionResult test_multi_material_gcode_generation();
};

/**
 * @brief Unit tests for Tool Change Optimizer
 */
class ToolChangeOptimizerTests {
public:
    static TestExecutionResult test_optimizer_initialization();
    static TestExecutionResult test_tool_sequence_optimization();
};

/**
 * @brief Unit tests for Enhanced Purge Tower
 */
class PurgeTowerTests {
public:
    static TestExecutionResult test_purge_tower_generation();
};

/**
 * @brief Integration tests for multi-material systems
 */
class MultiMaterialIntegrationTests {
public:
    static TestExecutionResult test_ams_mmu_integration();
    static TestExecutionResult test_complete_multi_material_workflow();
};

/**
 * @brief Performance benchmarks for multi-material systems
 */
class MultiMaterialPerformanceBenchmarks {
public:
    static BenchmarkResult benchmark_ams_response_time();
    static BenchmarkResult benchmark_mmu_tool_change_speed();
    static BenchmarkResult benchmark_gcode_generation_performance();
};

/**
 * @brief Stress tests for multi-material systems
 */
class MultiMaterialStressTests {
public:
    static TestExecutionResult test_high_frequency_tool_changes();
    static TestExecutionResult test_memory_usage_with_large_models();
};

/**
 * @brief Protocol integration tests
 */
class ProtocolIntegrationTests {
public:
    static TestExecutionResult test_bambu_protocol_simulation();
};

/**
 * @brief Main multi-material test suite
 */
class MultiMaterialTestSuite {
public:
    MultiMaterialTestSuite();
    ~MultiMaterialTestSuite();

    void register_tests(TestSuite& test_suite);
};

/**
 * @brief Convenience function to run all multi-material tests
 */
bool run_multi_material_tests(const MultiMaterialTestConfig& config = MultiMaterialTestConfig());

} // namespace testing
} // namespace turbo_snail