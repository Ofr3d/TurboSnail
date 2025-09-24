/**
 * @file multi_material_tests.cpp
 * @brief Comprehensive test suite for TurboSnail multi-material systems
 *
 * This module provides unit tests, integration tests, performance benchmarks,
 * and validation procedures for all multi-material components including:
 * - Advanced AMS System
 * - Enhanced MMU System
 * - Multi-material G-code Generator
 * - Tool Change Optimizer
 * - Enhanced Purge Tower
 * - Bambu Protocol Integration
 */

#include "multi_material_tests.hpp"
#include "../engine/multimat/enhanced_mmu_system.hpp"
#include "../engine/multimat/advanced_ams_system.hpp"
#include "../output/multi_material_gcode_generator.hpp"
#include "../engine/multimat/tool_change_optimizer.hpp"
#include "../engine/multimat/enhanced_purge_tower.hpp"
#include "../output/printer/protocols/bambu_protocol.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <chrono>
#include <thread>
#include <random>
#include <fstream>
#include <iomanip>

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

    MultiMaterialTestConfig()
        : test_model_triangle_count(10000), material_count(4),
          include_ams_tests(true), include_mmu_tests(true),
          include_protocol_tests(true), enable_performance_benchmarks(true),
          test_timeout(std::chrono::milliseconds(30000)) {}
};

/**
 * @brief Test data generator for multi-material scenarios
 */
class MultiMaterialTestDataGenerator {
public:
    static std::vector<multimat::MaterialInfo> generate_test_materials(size_t count) {
        std::vector<multimat::MaterialInfo> materials;
        materials.reserve(count);

        const std::vector<std::string> material_types = {"PLA", "ABS", "PETG", "TPU", "ASA", "PC", "Nylon", "PVA"};
        const std::vector<std::string> colors = {"Red", "Blue", "Green", "Yellow", "Black", "White", "Gray", "Orange"};

        std::random_device rd;
        std::mt19937 gen(rd());

        for (size_t i = 0; i < count; ++i) {
            multimat::MaterialInfo material;
            material.name = "TestMaterial_" + std::to_string(i);
            material.type = material_types[i % material_types.size()];
            material.color = colors[i % colors.size()];
            material.diameter_mm = 1.75f;
            material.temperature_c = 200.0f + (i * 10);
            material.flow_multiplier = 1.0f;
            material.is_support = (i % 4 == 3); // Every 4th material is support
            material.compatibility_flags = 0xFFFF; // All compatible
            materials.push_back(material);
        }

        return materials;
    }

    static std::vector<multimat::AMSSlotStatus> generate_ams_slot_status(size_t slot_count) {
        std::vector<multimat::AMSSlotStatus> slots;
        slots.reserve(slot_count);

        for (size_t i = 0; i < slot_count; ++i) {
            multimat::AMSSlotStatus slot;
            slot.slot_id = static_cast<uint8_t>(i);
            slot.is_loaded = (i % 3 != 0); // Some slots empty
            slot.material_name = slot.is_loaded ? "Material_" + std::to_string(i) : "";
            slot.remaining_length_mm = slot.is_loaded ? 1000.0f + (i * 500) : 0.0f;
            slot.humidity_percent = slot.is_loaded ? 15.0f + (i * 5) : 0.0f;
            slot.temperature_c = 25.0f;
            slot.last_used = std::chrono::system_clock::now() - std::chrono::hours(i * 24);
            slots.push_back(slot);
        }

        return slots;
    }

    static multimat::MMUConfiguration generate_mmu_configuration() {
        multimat::MMUConfiguration config;
        config.max_filaments = 4;
        config.bowden_length_mm = 500.0f;
        config.extruder_to_nozzle_distance = 100.0f;
        config.supports_bowden_compensation = true;
        config.has_filament_sensors = true;
        config.has_encoders = true;
        config.max_retries = 3;
        config.enable_predictive_loading = true;
        return config;
    }

    static multimat::ToolChangeSequence generate_test_tool_sequence(size_t material_count, size_t changes) {
        multimat::ToolChangeSequence sequence;
        sequence.reserve(changes);

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<size_t> material_dist(0, material_count - 1);

        for (size_t i = 0; i < changes; ++i) {
            multimat::ToolChange change;
            change.from_tool = (i > 0) ? sequence.back().to_tool : 0;
            change.to_tool = material_dist(gen);
            change.layer_height = 0.2f;
            change.purge_volume_mm3 = 50.0f;
            change.retract_length_mm = 1.0f;
            change.prime_volume_mm3 = 25.0f;
            change.wipe_distance_mm = 5.0f;
            sequence.push_back(change);
        }

        return sequence;
    }
};

/**
 * @brief Unit tests for AMS System
 */
class AMSTests {
public:
    static TestExecutionResult test_ams_initialization() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto ams_system = std::make_unique<multimat::AdvancedAMSSystem>();

            if (!ams_system->initialize()) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize AMS system";
                return result;
            }

            multimat::AMSConfiguration config;
            config.max_slots = 4;
            config.supports_humidity_monitoring = true;

            if (!ams_system->configure(config)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to configure AMS system";
                return result;
            }

            // Test slot information
            auto slots = ams_system->get_slot_info();
            if (slots.size() != config.max_slots) {
                result.result = TestResult::FAILED;
                result.message = "Unexpected slot count: " + std::to_string(slots.size());
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "AMS system initialization successful";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during AMS initialization: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static TestExecutionResult test_ams_filament_loading() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto ams_system = std::make_unique<multimat::AdvancedAMSSystem>();
            ams_system->initialize();

            // Generate test materials
            auto materials = MultiMaterialTestDataGenerator::generate_test_materials(4);

            // Test filament loading
            for (size_t i = 0; i < materials.size(); ++i) {
                multimat::AMSSlotStatus slot;
                slot.slot_id = static_cast<uint8_t>(i);
                slot.is_loaded = true;
                slot.material_name = materials[i].name;
                slot.remaining_length_mm = 1000.0f;
                slot.humidity_percent = 15.0f;
                slot.temperature_c = 25.0f;

                if (!ams_system->load_filament(slot)) {
                    result.result = TestResult::FAILED;
                    result.message = "Failed to load filament in slot " + std::to_string(i);
                    return result;
                }
            }

            // Verify loaded status
            auto slots = ams_system->get_slot_info();
            size_t loaded_count = 0;
            for (const auto& slot : slots) {
                if (slot.is_loaded) loaded_count++;
            }

            if (loaded_count != materials.size()) {
                result.result = TestResult::FAILED;
                result.message = "Filament loading verification failed";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "AMS filament loading successful";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during AMS filament loading: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static TestExecutionResult test_ams_health_monitoring() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto ams_system = std::make_unique<multimat::AdvancedAMSSystem>();
            ams_system->initialize();

            // Load some test materials
            auto materials = MultiMaterialTestDataGenerator::generate_test_materials(2);
            multimat::AMSSlotStatus slot;
            slot.slot_id = 0;
            slot.is_loaded = true;
            slot.material_name = materials[0].name;
            slot.remaining_length_mm = 500.0f; // Low filament
            slot.humidity_percent = 65.0f; // High humidity
            slot.temperature_c = 35.0f; // High temperature

            ams_system->load_filament(slot);

            // Test health monitoring
            auto health_metrics = ams_system->get_health_metrics();

            if (health_metrics.overall_health_percent < 50.0f) {
                result.result = TestResult::FAILED;
                result.message = "Health monitoring not detecting issues properly";
                return result;
            }

            // Test maintenance recommendations
            auto recommendations = ams_system->get_maintenance_recommendations();
            if (recommendations.empty()) {
                result.result = TestResult::FAILED;
                result.message = "No maintenance recommendations generated";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "AMS health monitoring working correctly";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during AMS health monitoring: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }
};

/**
 * @brief Unit tests for MMU System
 */
class MMUTests {
public:
    static TestExecutionResult test_mmu_initialization() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto mmu_system = std::make_unique<multimat::EnhancedMMUSystem>();

            multimat::MMUConfiguration config =
                MultiMaterialTestDataGenerator::generate_mmu_configuration();

            if (!mmu_system->initialize(config)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize MMU system";
                return result;
            }

            // Test status checking
            auto status = mmu_system->get_system_status();
            if (!status.is_operational) {
                result.result = TestResult::FAILED;
                result.message = "MMU system not operational after initialization";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "MMU system initialization successful";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during MMU initialization: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static TestExecutionResult test_mmu_tool_change() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto mmu_system = std::make_unique<multimat::EnhancedMMUSystem>();
            auto config = MultiMaterialTestDataGenerator::generate_mmu_configuration();
            mmu_system->initialize(config);

            // Test tool change sequence
            multimat::ToolChange change;
            change.from_tool = 0;
            change.to_tool = 1;
            change.layer_height = 0.2f;
            change.purge_volume_mm3 = 50.0f;
            change.retract_length_mm = 1.0f;
            change.prime_volume_mm3 = 25.0f;
            change.wipe_distance_mm = 5.0f;

            if (!mmu_system->execute_tool_change(change)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to execute tool change";
                return result;
            }

            // Verify tool change completed
            auto status = mmu_system->get_system_status();
            if (status.current_tool != change.to_tool) {
                result.result = TestResult::FAILED;
                result.message = "Tool change not reflected in system status";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "MMU tool change successful";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during MMU tool change: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static TestExecutionResult test_mmu_bowden_compensation() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto mmu_system = std::make_unique<multimat::EnhancedMMUSystem>();
            auto config = MultiMaterialTestDataGenerator::generate_mmu_configuration();
            mmu_system->initialize(config);

            // Test bowden compensation calculation
            multimat::MMUBowdenCompensation compensation;
            compensation.bowden_length_mm = config.bowden_length_mm;
            compensation.filament_diameter_mm = 1.75f;
            compensation.material_type = "PLA";
            compensation.temperature_c = 200.0f;
            compensation.flow_multiplier = 1.0f;

            if (!mmu_system->calculate_bowden_compensation(compensation)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to calculate bowden compensation";
                return result;
            }

            // Validate compensation values
            if (compensation.extrusion_multiplier < 0.8f || compensation.extrusion_multiplier > 1.2f) {
                result.result = TestResult::FAILED;
                result.message = "Bowden compensation multiplier out of range: " +
                               std::to_string(compensation.extrusion_multiplier);
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "MMU bowden compensation calculation successful";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during MMU bowden compensation: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }
};

/**
 * @brief Unit tests for Multi-material G-code Generator
 */
class GCodeTests {
public:
    static TestExecutionResult test_gcode_generator_initialization() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto gcode_generator = std::make_unique<output::MultiMaterialGCodeGenerator>();

            output::GCodeConfig config;
            config.layer_height_mm = 0.2f;
            config.print_speed_mm_per_s = 60.0f;
            config.extrusion_width_mm = 0.4f;
            config.nozzle_diameter_mm = 0.4f;
            config.filament_diameter_mm = 1.75f;

            if (!gcode_generator->initialize(config)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize G-code generator";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "G-code generator initialization successful";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during G-code generator initialization: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static TestExecutionResult test_multi_material_gcode_generation() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto gcode_generator = std::make_unique<output::MultiMaterialGCodeGenerator>();

            output::GCodeConfig config;
            config.layer_height_mm = 0.2f;
            config.print_speed_mm_per_s = 60.0f;
            config.extrusion_width_mm = 0.4f;
            config.nozzle_diameter_mm = 0.4f;
            config.filament_diameter_mm = 1.75f;
            gcode_generator->initialize(config);

            // Generate test tool sequence
            auto tool_sequence = MultiMaterialTestDataGenerator::generate_test_tool_sequence(4, 10);

            // Generate multi-material G-code
            std::string gcode = gcode_generator->generate_multi_material_gcode(tool_sequence);

            if (gcode.empty()) {
                result.result = TestResult::FAILED;
                result.message = "Generated G-code is empty";
                return result;
            }

            // Validate G-code contains tool change commands
            if (gcode.find("T") == std::string::npos) {
                result.result = TestResult::FAILED;
                result.message = "G-code missing tool change commands";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Multi-material G-code generation successful (" +
                           std::to_string(gcode.length()) + " characters)";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during multi-material G-code generation: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }
};

/**
 * @brief Unit tests for Tool Change Optimizer
 */
class ToolChangeOptimizerTests {
public:
    static TestExecutionResult test_optimizer_initialization() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto optimizer = std::make_unique<multimat::ToolChangeOptimizer>();

            multimat::OptimizationConfig config;
            config.minimize_tool_changes = true;
            config.optimize_purge_volume = true;
            config.enable_waste_reduction = true;
            config.max_tool_changes_per_layer = 3;

            if (!optimizer->initialize(config)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize tool change optimizer";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Tool change optimizer initialization successful";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during optimizer initialization: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static TestExecutionResult test_tool_sequence_optimization() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto optimizer = std::make_unique<multimat::ToolChangeOptimizer>();

            multimat::OptimizationConfig config;
            config.minimize_tool_changes = true;
            config.optimize_purge_volume = true;
            optimizer->initialize(config);

            // Generate test sequence
            auto original_sequence = MultiMaterialTestDataGenerator::generate_test_tool_sequence(4, 20);

            // Optimize sequence
            auto optimized_sequence = optimizer->optimize_tool_sequence(original_sequence);

            if (optimized_sequence.empty()) {
                result.result = TestResult::FAILED;
                result.message = "Optimized sequence is empty";
                return result;
            }

            // Verify optimization reduced tool changes
            size_t original_changes = original_sequence.size();
            size_t optimized_changes = optimized_sequence.size();

            if (optimized_changes > original_changes) {
                result.result = TestResult::FAILED;
                result.message = "Optimization increased tool changes: " +
                               std::to_string(original_changes) + " -> " + std::to_string(optimized_changes);
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Tool sequence optimization successful (" +
                           std::to_string(original_changes) + " -> " + std::to_string(optimized_changes) + " changes)";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during tool sequence optimization: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }
};

/**
 * @brief Unit tests for Enhanced Purge Tower
 */
class PurgeTowerTests {
public:
    static TestExecutionResult test_purge_tower_generation() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto purge_tower = std::make_unique<multimat::EnhancedPurgeTower>();

            multimat::PurgeTowerConfig config;
            config.tower_size_mm = 10.0f;
            config.layer_height_mm = 0.2f;
            config.enable_brims = true;
            config.optimize_placement = true;

            if (!purge_tower->initialize(config)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize purge tower";
                return result;
            }

            // Generate test purge plan
            auto tool_sequence = MultiMaterialTestDataGenerator::generate_test_tool_sequence(4, 10);
            auto purge_plan = purge_tower->generate_purge_plan(tool_sequence);

            if (purge_plan.volumes_mm3.empty()) {
                result.result = TestResult::FAILED;
                result.message = "Purge plan is empty";
                return result;
            }

            // Verify purge volumes are reasonable
            float total_purge_volume = 0.0f;
            for (const auto& volume : purge_plan.volumes_mm3) {
                total_purge_volume += volume;
                if (volume <= 0.0f || volume > 200.0f) {
                    result.result = TestResult::FAILED;
                    result.message = "Invalid purge volume: " + std::to_string(volume);
                    return result;
                }
            }

            result.result = TestResult::PASSED;
            result.message = "Purge tower generation successful (total volume: " +
                           std::to_string(total_purge_volume) + " mm³)";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during purge tower generation: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }
};

/**
 * @brief Integration tests for multi-material systems
 */
class MultiMaterialIntegrationTests {
public:
    static TestExecutionResult test_ams_mmu_integration() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            // Initialize AMS and MMU systems
            auto ams_system = std::make_unique<multimat::AdvancedAMSSystem>();
            auto mmu_system = std::make_unique<multimat::EnhancedMMUSystem>();

            ams_system->initialize();

            multimat::MMUConfiguration mmu_config =
                MultiMaterialTestDataGenerator::generate_mmu_configuration();
            mmu_system->initialize(mmu_config);

            // Load materials in AMS
            auto materials = MultiMaterialTestDataGenerator::generate_test_materials(4);
            for (size_t i = 0; i < materials.size(); ++i) {
                multimat::AMSSlotStatus slot;
                slot.slot_id = static_cast<uint8_t>(i);
                slot.is_loaded = true;
                slot.material_name = materials[i].name;
                slot.remaining_length_mm = 1000.0f;
                slot.humidity_percent = 15.0f;
                ams_system->load_filament(slot);
            }

            // Test material mapping between AMS and MMU
            auto ams_slots = ams_system->get_slot_info();
            if (!mmu_system->map_ams_to_mmu(ams_slots)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to map AMS to MMU";
                return result;
            }

            // Execute coordinated tool change
            multimat::ToolChange change;
            change.from_tool = 0;
            change.to_tool = 2;
            change.layer_height = 0.2f;

            if (!mmu_system->execute_tool_change(change)) {
                result.result = TestResult::FAILED;
                result.message = "Coordinated tool change failed";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "AMS-MMU integration successful";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during AMS-MMU integration: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static TestExecutionResult test_complete_multi_material_workflow() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            // Initialize all systems
            auto ams_system = std::make_unique<multimat::AdvancedAMSSystem>();
            auto mmu_system = std::make_unique<multimat::EnhancedMMUSystem>();
            auto gcode_generator = std::make_unique<output::MultiMaterialGCodeGenerator>();
            auto optimizer = std::make_unique<multimat::ToolChangeOptimizer>();
            auto purge_tower = std::make_unique<multimat::EnhancedPurgeTower>();

            // Setup systems
            ams_system->initialize();

            multimat::MMUConfiguration mmu_config =
                MultiMaterialTestDataGenerator::generate_mmu_configuration();
            mmu_system->initialize(mmu_config);

            output::GCodeConfig gcode_config;
            gcode_config.layer_height_mm = 0.2f;
            gcode_config.print_speed_mm_per_s = 60.0f;
            gcode_generator->initialize(gcode_config);

            multimat::OptimizationConfig opt_config;
            opt_config.minimize_tool_changes = true;
            opt_config.optimize_purge_volume = true;
            optimizer->initialize(opt_config);

            multimat::PurgeTowerConfig purge_config;
            purge_config.tower_size_mm = 10.0f;
            purge_config.layer_height_mm = 0.2f;
            purge_tower->initialize(purge_config);

            // Load materials
            auto materials = MultiMaterialTestDataGenerator::generate_test_materials(4);
            for (size_t i = 0; i < materials.size(); ++i) {
                multimat::AMSSlotStatus slot;
                slot.slot_id = static_cast<uint8_t>(i);
                slot.is_loaded = true;
                slot.material_name = materials[i].name;
                slot.remaining_length_mm = 1000.0f;
                slot.humidity_percent = 15.0f;
                ams_system->load_filament(slot);
            }

            // Generate test tool sequence
            auto original_sequence = MultiMaterialTestDataGenerator::generate_test_tool_sequence(4, 15);

            // Optimize sequence
            auto optimized_sequence = optimizer->optimize_tool_sequence(original_sequence);

            // Generate purge plan
            auto purge_plan = purge_tower->generate_purge_plan(optimized_sequence);

            // Generate G-code
            std::string gcode = gcode_generator->generate_multi_material_gcode(optimized_sequence);

            // Validate workflow results
            if (gcode.empty()) {
                result.result = TestResult::FAILED;
                result.message = "Workflow produced empty G-code";
                return result;
            }

            if (purge_plan.volumes_mm3.empty()) {
                result.result = TestResult::FAILED;
                result.message = "Workflow produced empty purge plan";
                return result;
            }

            float total_waste = 0.0f;
            for (const auto& volume : purge_plan.volumes_mm3) {
                total_waste += volume;
            }

            result.result = TestResult::PASSED;
            result.message = "Complete multi-material workflow successful (" +
                           std::to_string(original_sequence.size()) + " -> " +
                           std::to_string(optimized_sequence.size()) + " tool changes, " +
                           std::to_string(total_waste) + " mm³ waste)";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during complete workflow: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }
};

/**
 * @brief Performance benchmarks for multi-material systems
 */
class MultiMaterialPerformanceBenchmarks {
public:
    static BenchmarkResult benchmark_ams_response_time() {
        BenchmarkResult result;
        result.benchmark_name = "AMS Response Time";
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto ams_system = std::make_unique<multimat::AdvancedAMSSystem>();
            ams_system->initialize();

            const size_t iterations = 1000;
            std::vector<std::chrono::milliseconds> response_times;
            response_times.reserve(iterations);

            for (size_t i = 0; i < iterations; ++i) {
                auto op_start = std::chrono::steady_clock::now();

                // Simulate AMS operations
                auto slots = ams_system->get_slot_info();
                auto health = ams_system->get_health_metrics();

                auto op_end = std::chrono::steady_clock::now();
                response_times.push_back(std::chrono::duration_cast<std::chrono::milliseconds>(op_end - op_start));
            }

            // Calculate average response time
            std::chrono::milliseconds total_time(0);
            for (const auto& time : response_times) {
                total_time += time;
            }

            double avg_response_ms = static_cast<double>(total_time.count()) / iterations;
            result.execution_time = std::chrono::milliseconds(static_cast<int64_t>(avg_response_ms));
            result.operations_per_second = static_cast<size_t>(1000.0 / avg_response_ms);
            result.success = true;
            result.additional_metrics = "Iterations: " + std::to_string(iterations) +
                                      ", Avg: " + std::to_string(avg_response_ms) + "ms";

        } catch (const std::exception& e) {
            result.success = false;
            result.additional_metrics = "Error: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static BenchmarkResult benchmark_mmu_tool_change_speed() {
        BenchmarkResult result;
        result.benchmark_name = "MMU Tool Change Speed";
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto mmu_system = std::make_unique<multimat::EnhancedMMUSystem>();
            auto config = MultiMaterialTestDataGenerator::generate_mmu_configuration();
            mmu_system->initialize(config);

            const size_t tool_changes = 100;
            std::vector<std::chrono::milliseconds> change_times;
            change_times.reserve(tool_changes);

            for (size_t i = 0; i < tool_changes; ++i) {
                multimat::ToolChange change;
                change.from_tool = i % 4;
                change.to_tool = (i + 1) % 4;
                change.layer_height = 0.2f;
                change.purge_volume_mm3 = 50.0f;

                auto op_start = std::chrono::steady_clock::now();
                mmu_system->execute_tool_change(change);
                auto op_end = std::chrono::steady_clock::now();

                change_times.push_back(std::chrono::duration_cast<std::chrono::milliseconds>(op_end - op_start));
            }

            // Calculate average tool change time
            std::chrono::milliseconds total_time(0);
            for (const auto& time : change_times) {
                total_time += time;
            }

            double avg_change_ms = static_cast<double>(total_time.count()) / tool_changes;
            result.execution_time = std::chrono::milliseconds(static_cast<int64_t>(avg_change_ms));
            result.operations_per_second = static_cast<size_t>(1000.0 / avg_change_ms);
            result.success = true;
            result.additional_metrics = "Tool changes: " + std::to_string(tool_changes) +
                                      ", Avg: " + std::to_string(avg_change_ms) + "ms";

        } catch (const std::exception& e) {
            result.success = false;
            result.additional_metrics = "Error: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static BenchmarkResult benchmark_gcode_generation_performance() {
        BenchmarkResult result;
        result.benchmark_name = "G-code Generation Performance";
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto gcode_generator = std::make_unique<output::MultiMaterialGCodeGenerator>();

            output::GCodeConfig config;
            config.layer_height_mm = 0.2f;
            config.print_speed_mm_per_s = 60.0f;
            gcode_generator->initialize(config);

            const size_t test_models = 50;
            std::vector<size_t> gcode_sizes;
            gcode_sizes.reserve(test_models);

            for (size_t i = 0; i < test_models; ++i) {
                auto tool_sequence = MultiMaterialTestDataGenerator::generate_test_tool_sequence(
                    4, 10 + (i % 20)); // Varying complexity

                auto gen_start = std::chrono::steady_clock::now();
                std::string gcode = gcode_generator->generate_multi_material_gcode(tool_sequence);
                auto gen_end = std::chrono::steady_clock::now();

                gcode_sizes.push_back(gcode.length());
            }

            // Calculate average G-code size and generation speed
            size_t total_chars = 0;
            for (const auto& size : gcode_sizes) {
                total_chars += size;
            }

            double avg_chars = static_cast<double>(total_chars) / test_models;
            auto total_time = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start_time);
            double avg_gen_time_ms = static_cast<double>(total_time.count()) / test_models;

            result.execution_time = total_time;
            result.operations_per_second = static_cast<size_t>(1000.0 / avg_gen_time_ms);
            result.success = true;
            result.additional_metrics = "Models: " + std::to_string(test_models) +
                                      ", Avg G-code: " + std::to_string(avg_chars) + " chars, " +
                                      "Avg time: " + std::to_string(avg_gen_time_ms) + "ms";

        } catch (const std::exception& e) {
            result.success = false;
            result.additional_metrics = "Error: " + std::string(e.what());
        }

        return result;
    }
};

/**
 * @brief Stress tests for multi-material systems
 */
class MultiMaterialStressTests {
public:
    static TestExecutionResult test_high_frequency_tool_changes() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto mmu_system = std::make_unique<multimat::EnhancedMMUSystem>();
            auto config = MultiMaterialTestDataGenerator::generate_mmu_configuration();
            mmu_system->initialize(config);

            const size_t rapid_changes = 1000;
            size_t successful_changes = 0;

            for (size_t i = 0; i < rapid_changes; ++i) {
                multimat::ToolChange change;
                change.from_tool = i % 8; // Use more tools than available
                change.to_tool = (i + 1) % 8;
                change.layer_height = 0.1f; // Thin layers
                change.purge_volume_mm3 = 25.0f; // Minimal purge

                if (mmu_system->execute_tool_change(change)) {
                    successful_changes++;
                }

                // Brief pause to simulate real printing
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }

            if (successful_changes < rapid_changes * 0.9) { // Allow 10% failure rate
                result.result = TestResult::FAILED;
                result.message = "High success rate not achieved: " +
                               std::to_string(successful_changes) + "/" + std::to_string(rapid_changes);
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "High frequency tool change test successful (" +
                           std::to_string(successful_changes) + "/" + std::to_string(rapid_changes) + ")";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during high frequency tool changes: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }

    static TestExecutionResult test_memory_usage_with_large_models() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto gcode_generator = std::make_unique<output::MultiMaterialGCodeGenerator>();

            output::GCodeConfig config;
            config.layer_height_mm = 0.2f;
            config.print_speed_mm_per_s = 60.0f;
            gcode_generator->initialize(config);

            // Generate large tool sequences
            const size_t large_sequence_size = 10000;
            auto large_sequence = MultiMaterialTestDataGenerator::generate_test_tool_sequence(
                8, large_sequence_size);

            // Monitor memory usage
            size_t initial_memory = TestUtils::measure_memory_usage();

            std::string gcode = gcode_generator->generate_multi_material_gcode(large_sequence);

            size_t final_memory = TestUtils::measure_memory_usage();
            size_t memory_increase = final_memory - initial_memory;

            if (memory_increase > 100) { // More than 100MB increase
                result.result = TestResult::FAILED;
                result.message = "Excessive memory usage: " + std::to_string(memory_increase) + "MB";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Memory usage test successful (" +
                           std::to_string(memory_increase) + "MB increase, " +
                           std::to_string(gcode.length()) + " G-code chars)";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during memory usage test: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }
};

/**
 * @brief Protocol integration tests
 */
class ProtocolIntegrationTests {
public:
    static TestExecutionResult test_bambu_protocol_simulation() {
        TestExecutionResult result;
        auto start_time = std::chrono::steady_clock::now();

        try {
            auto bambu_protocol = std::make_unique<output::printer::protocols::BambuProtocol>();

            // Test initialization (simulated)
            output::printer::protocols::BambuPrinterInfo printer_info;
            printer_info.ip_address = "192.168.1.100";
            printer_info.port = 8888;
            printer_info.access_code = "test_access_code";
            printer_info.model = "A1 Mini";
            printer_info.serial_number = "TEST001";

            if (!bambu_protocol->initialize(printer_info)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to initialize Bambu protocol";
                return result;
            }

            // Test AMS status retrieval (simulated)
            auto ams_info = bambu_protocol->get_ams_info();
            if (ams_info.slots.empty()) {
                result.result = TestResult::FAILED;
                result.message = "AMS info retrieval failed";
                return result;
            }

            // Test material mapping
            std::map<uint8_t, std::string> material_mapping = {
                {0, "PLA_Red"},
                {1, "PETG_Blue"},
                {2, "ABS_Green"},
                {3, "TPU_Black"}
            };

            if (!bambu_protocol->set_ams_mapping(material_mapping)) {
                result.result = TestResult::FAILED;
                result.message = "Failed to set AMS mapping";
                return result;
            }

            result.result = TestResult::PASSED;
            result.message = "Bambu protocol simulation successful";

        } catch (const std::exception& e) {
            result.result = TestResult::ERROR;
            result.message = "Exception during Bambu protocol test: " + std::string(e.what());
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start_time);

        return result;
    }
};

/**
 * @brief Main multi-material test suite
 */
class MultiMaterialTestSuite {
public:
    MultiMaterialTestSuite() {}
    ~MultiMaterialTestSuite() = default;

    void register_tests(TestSuite& test_suite) {
        // AMS Tests
        TestMetadata ams_init_test;
        ams_init_test.name = "AMS Initialization";
        ams_init_test.description = "Test AMS system initialization and configuration";
        ams_init_test.category = TestCategory::UNIT;
        ams_init_test.severity = TestSeverity::HIGH;
        test_suite.register_test(ams_init_test, AMSTests::test_ams_initialization);

        TestMetadata ams_loading_test;
        ams_loading_test.name = "AMS Filament Loading";
        ams_loading_test.description = "Test AMS filament loading and status management";
        ams_loading_test.category = TestCategory::UNIT;
        ams_loading_test.severity = TestSeverity::HIGH;
        test_suite.register_test(ams_loading_test, AMSTests::test_ams_filament_loading);

        TestMetadata ams_health_test;
        ams_health_test.name = "AMS Health Monitoring";
        ams_health_test.description = "Test AMS health monitoring and maintenance recommendations";
        ams_health_test.category = TestCategory::UNIT;
        ams_health_test.severity = TestSeverity::MEDIUM;
        test_suite.register_test(ams_health_test, AMSTests::test_ams_health_monitoring);

        // MMU Tests
        TestMetadata mmu_init_test;
        mmu_init_test.name = "MMU Initialization";
        mmu_init_test.description = "Test MMU system initialization and configuration";
        mmu_init_test.category = TestCategory::UNIT;
        mmu_init_test.severity = TestSeverity::HIGH;
        test_suite.register_test(mmu_init_test, MMUTests::test_mmu_initialization);

        TestMetadata mmu_tool_change_test;
        mmu_tool_change_test.name = "MMU Tool Change";
        mmu_tool_change_test.description = "Test MMU tool change execution and status tracking";
        mmu_tool_change_test.category = TestCategory::UNIT;
        mmu_tool_change_test.severity = TestSeverity::HIGH;
        test_suite.register_test(mmu_tool_change_test, MMUTests::test_mmu_tool_change);

        TestMetadata mmu_bowden_test;
        mmu_bowden_test.name = "MMU Bowden Compensation";
        mmu_bowden_test.description = "Test MMU bowden compensation calculations";
        mmu_bowden_test.category = TestCategory::UNIT;
        mmu_bowden_test.severity = TestSeverity::MEDIUM;
        test_suite.register_test(mmu_bowden_test, MMUTests::test_mmu_bowden_compensation);

        // G-code Tests
        TestMetadata gcode_init_test;
        gcode_init_test.name = "G-code Generator Initialization";
        gcode_init_test.description = "Test multi-material G-code generator initialization";
        gcode_init_test.category = TestCategory::UNIT;
        gcode_init_test.severity = TestSeverity::HIGH;
        test_suite.register_test(gcode_init_test, GCodeTests::test_gcode_generator_initialization);

        TestMetadata gcode_generation_test;
        gcode_generation_test.name = "Multi-material G-code Generation";
        gcode_generation_test.description = "Test generation of multi-material G-code with tool changes";
        gcode_generation_test.category = TestCategory::UNIT;
        gcode_generation_test.severity = TestSeverity::HIGH;
        test_suite.register_test(gcode_generation_test, GCodeTests::test_multi_material_gcode_generation);

        // Tool Change Optimizer Tests
        TestMetadata optimizer_init_test;
        optimizer_init_test.name = "Tool Change Optimizer Initialization";
        optimizer_init_test.description = "Test tool change optimizer initialization";
        optimizer_init_test.category = TestCategory::UNIT;
        optimizer_init_test.severity = TestSeverity::MEDIUM;
        test_suite.register_test(optimizer_init_test, ToolChangeOptimizerTests::test_optimizer_initialization);

        TestMetadata optimizer_test;
        optimizer_test.name = "Tool Sequence Optimization";
        optimizer_test.description = "Test tool sequence optimization algorithms";
        optimizer_test.category = TestCategory::UNIT;
        optimizer_test.severity = TestSeverity::HIGH;
        test_suite.register_test(optimizer_test, ToolChangeOptimizerTests::test_tool_sequence_optimization);

        // Purge Tower Tests
        TestMetadata purge_test;
        purge_test.name = "Purge Tower Generation";
        purge_test.description = "Test enhanced purge tower generation and planning";
        purge_test.category = TestCategory::UNIT;
        purge_test.severity = TestSeverity::MEDIUM;
        test_suite.register_test(purge_test, PurgeTowerTests::test_purge_tower_generation);

        // Integration Tests
        TestMetadata ams_mmu_integration_test;
        ams_mmu_integration_test.name = "AMS-MMU Integration";
        ams_mmu_integration_test.description = "Test integration between AMS and MMU systems";
        ams_mmu_integration_test.category = TestCategory::INTEGRATION;
        ams_mmu_integration_test.severity = TestSeverity::HIGH;
        test_suite.register_test(ams_mmu_integration_test, MultiMaterialIntegrationTests::test_ams_mmu_integration);

        TestMetadata workflow_test;
        workflow_test.name = "Complete Multi-material Workflow";
        workflow_test.description = "Test end-to-end multi-material slicing workflow";
        workflow_test.category = TestCategory::END_TO_END;
        workflow_test.severity = TestSeverity::CRITICAL;
        test_suite.register_test(workflow_test, MultiMaterialIntegrationTests::test_complete_multi_material_workflow);

        // Protocol Tests
        TestMetadata protocol_test;
        protocol_test.name = "Bambu Protocol Integration";
        protocol_test.description = "Test Bambu protocol integration and communication";
        protocol_test.category = TestCategory::INTEGRATION;
        protocol_test.severity = TestSeverity::MEDIUM;
        test_suite.register_test(protocol_test, ProtocolIntegrationTests::test_bambu_protocol_simulation);

        // Stress Tests
        TestMetadata stress_test;
        stress_test.name = "High Frequency Tool Changes";
        stress_test.description = "Test system performance under high frequency tool changes";
        stress_test.category = TestCategory::STRESS;
        stress_test.severity = TestSeverity::MEDIUM;
        test_suite.register_test(stress_test, MultiMaterialStressTests::test_high_frequency_tool_changes);

        TestMetadata memory_test;
        memory_test.name = "Memory Usage with Large Models";
        memory_test.description = "Test memory usage with large multi-material models";
        memory_test.category = TestCategory::MEMORY;
        memory_test.severity = TestSeverity::MEDIUM;
        test_suite.register_test(memory_test, MultiMaterialStressTests::test_memory_usage_with_large_models);

        // Performance Benchmarks
        test_suite.register_benchmark("AMS Response Time",
                                    MultiMaterialPerformanceBenchmarks::benchmark_ams_response_time);
        test_suite.register_benchmark("MMU Tool Change Speed",
                                    MultiMaterialPerformanceBenchmarks::benchmark_mmu_tool_change_speed);
        test_suite.register_benchmark("G-code Generation Performance",
                                    MultiMaterialPerformanceBenchmarks::benchmark_gcode_generation_performance);
    }
};

/**
 * @brief Convenience function to run all multi-material tests
 */
bool run_multi_material_tests(const MultiMaterialTestConfig& config = MultiMaterialTestConfig()) {
    TestSuite test_suite;
    MultiMaterialTestSuite mm_test_suite;
    mm_test_suite.register_tests(test_suite);

    TestConfig test_config;
    test_config.run_unit_tests = true;
    test_config.run_integration_tests = true;
    test_config.run_performance_tests = config.enable_performance_benchmarks;
    test_config.run_stress_tests = true;
    test_config.run_memory_tests = true;
    test_config.run_end_to_end_tests = true;
    test_config.verbose_output = true;
    test_config.generate_report = true;
    test_config.report_file = "multi_material_test_report.html";

    return test_suite.run_all_tests(test_config);
}

} // namespace testing
} // namespace turbo_snail