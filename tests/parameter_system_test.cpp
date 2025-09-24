/**
 * @file parameter_system_test.cpp
 * @brief Comprehensive testing framework for TurboSnail parameter system
 *
 * Tests the 200+ parameter system with OrcaSlicer compatibility validation,
 * physics-based validation, dependency management, and GUI integration.
 */

#include <gtest/gtest.h>
#include "../../config/param_system/parameter_registry.hpp"
#include "../../config/param_system/parameter_validator.hpp"
#include "../../config/param_system/parameter_system_integration.hpp"
#include "../../config/gcode/print_config.hpp"
#include <unordered_map>
#include <algorithm>
#include <random>

using namespace turbo_snail::config;

class ParameterSystemTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize parameter system
        initialize_parameter_registry();
        DependencyManager::setup_dependencies(ParameterRegistry::instance());
    }

    void TearDown() override {
        // Cleanup if needed
    }

    // Helper to get all registered parameters
    std::vector<std::string> get_all_parameters() {
        return ParameterRegistry::instance().get_all_parameter_keys();
    }

    // Helper to validate parameter count
    void validate_parameter_count(size_t expected_min, size_t expected_max) {
        auto params = get_all_parameters();
        EXPECT_GE(params.size(), expected_min)
            << "Parameter count below minimum expected: " << expected_min;
        EXPECT_LE(params.size(), expected_max)
            << "Parameter count above maximum expected: " << expected_max;
    }
};

// Test 1: Parameter Registration and Basic Functionality
TEST_F(ParameterSystemTest, ParameterRegistration) {
    auto& registry = ParameterRegistry::instance();

    // Test that we have 200+ parameters
    validate_parameter_count(200, 250);

    // Test basic parameter access
    EXPECT_NO_THROW(registry.get_value<double>("layer_height"));
    EXPECT_NO_THROW(registry.get_value<double>("nozzle_temperature"));
    EXPECT_NO_THROW(registry.get_value<double>("print_speed"));

    // Test setting values
    EXPECT_TRUE(registry.set_value("layer_height", 0.15));
    EXPECT_EQ(registry.get_value<double>("layer_height"), 0.15);

    // Test validation
    EXPECT_FALSE(registry.set_value("layer_height", -0.1));  // Invalid negative value
}

// Test 2: Parameter Categories and Organization
TEST_F(ParameterSystemTest, ParameterCategories) {
    auto& registry = ParameterRegistry::instance();

    // Test that all categories have parameters
    std::vector<ParameterCategory> categories = {
        ParameterCategory::BASIC, ParameterCategory::COOLING, ParameterCategory::MOTION,
        ParameterCategory::QUALITY, ParameterCategory::SUPPORT, ParameterCategory::ADHESION,
        ParameterCategory::ADVANCED, ParameterCategory::MATERIAL, ParameterCategory::PRINTER,
        ParameterCategory::EXPERIMENTAL
    };

    for (auto category : categories) {
        auto params = registry.get_parameters_by_category(category);
        EXPECT_GT(params.size(), 0) << "Category " << static_cast<int>(category) << " has no parameters";
    }

    // Test MOTION category has many parameters (should have 50+)
    auto motion_params = registry.get_parameters_by_category(ParameterCategory::MOTION);
    EXPECT_GE(motion_params.size(), 50) << "MOTION category should have 50+ parameters";

    // Test MATERIAL category has many parameters (should have 40+)
    auto material_params = registry.get_parameters_by_category(ParameterCategory::MATERIAL);
    EXPECT_GE(material_params.size(), 40) << "MATERIAL category should have 40+ parameters";
}

// Test 3: Parameter Constraints and Validation
TEST_F(ParameterSystemTest, ParameterConstraints) {
    auto& registry = ParameterRegistry::instance();

    // Test layer height constraints
    auto layer_height_def = registry.get_definition("layer_height");
    ASSERT_NE(layer_height_def, nullptr);

    // Test min constraint
    double min_val = std::get<double>(layer_height_def->constraints.min_value);
    EXPECT_EQ(min_val, 0.05);

    // Test max constraint
    double max_val = std::get<double>(layer_height_def->constraints.max_value);
    EXPECT_EQ(max_val, 0.4);

    // Test constraint validation
    auto valid_result = registry.validate_parameter("layer_height", 0.2);
    EXPECT_TRUE(valid_result);

    auto invalid_result = registry.validate_parameter("layer_height", 1.0);
    EXPECT_FALSE(invalid_result);
    EXPECT_FALSE(invalid_result.errors.empty());
}

// Test 4: Physics-Based Validation
TEST_F(ParameterSystemTest, PhysicsValidation) {
    // Test temperature validation
    auto temp_result = PhysicsValidator::validate_temperature_range("PLA", 210.0, 60.0);
    EXPECT_TRUE(temp_result);

    // Test too low temperature
    auto low_temp_result = PhysicsValidator::validate_temperature_range("PLA", 170.0, 60.0);
    EXPECT_FALSE(low_temp_result);
    EXPECT_TRUE(low_temp_result.has_errors());

    // Test too high temperature
    auto high_temp_result = PhysicsValidator::validate_temperature_range("PLA", 240.0, 60.0);
    EXPECT_FALSE(high_temp_result);
    EXPECT_TRUE(high_temp_result.has_errors());

    // Test speed vs acceleration validation
    auto speed_accel_result = PhysicsValidator::validate_speed_acceleration_relationship(
        100.0, 1500.0, 0.4);
    EXPECT_TRUE(speed_accel_result);

    // Test problematic speed/acceleration combination
    auto problematic_result = PhysicsValidator::validate_speed_acceleration_relationship(
        150.0, 500.0, 0.4);
    EXPECT_FALSE(problematic_result);
    EXPECT_TRUE(problematic_result.has_warnings());
}

// Test 5: Dependency Management
TEST_F(ParameterSystemTest, DependencyManagement) {
    auto& registry = ParameterRegistry::instance();

    // Test material change triggers temperature update
    double original_temp = registry.get_value<double>("nozzle_temperature");
    registry.set_value("selected_material_type", std::string("ABS"));

    // Temperature should have been updated by dependency
    double new_temp = registry.get_value<double>("nozzle_temperature");
    EXPECT_NE(original_temp, new_temp);
    EXPECT_EQ(new_temp, 250.0);  // ABS temperature
}

// Test 6: Comprehensive Parameter Validation
TEST_F(ParameterSystemTest, ComprehensiveValidation) {
    auto result = ParameterValidator::validate_all_parameters();

    // Should have no errors with default values
    EXPECT_TRUE(result.is_valid) << "Default parameter values should be valid";

    // Print summary
    std::cout << result.get_summary() << std::endl;

    // Test parameter change validation
    auto change_result = ParameterValidator::validate_parameter_change(
        "layer_height", std::variant<bool, int, double, std::string>(0.15));
    EXPECT_TRUE(change_result.is_valid);

    // Test invalid change
    auto invalid_change_result = ParameterValidator::validate_parameter_change(
        "layer_height", std::variant<bool, int, double, std::string>(-0.1));
    EXPECT_FALSE(invalid_change_result.is_valid);
}

// Test 7: OrcaSlicer Compatibility
TEST_F(ParameterSystemTest, OrcaSlicerCompatibility) {
    auto& registry = ParameterRegistry::instance();

    // Test for key OrcaSlicer parameters
    std::vector<std::string> orcaslicer_params = {
        "pressure_advance", "linear_advance", "input_shaping_frequency_x",
        "tree_support_branch_angle", "arc_fitting", "adaptive_layer_height",
        "bridge_flow_ratio", "external_perimeter_extrusion_width",
        "retraction_length", "fan_speed_layer_0", "ironing"
    };

    for (const auto& param : orcaslicer_params) {
        auto def = registry.get_definition(param);
        ASSERT_NE(def, nullptr) << "Missing OrcaSlicer parameter: " << param;
    }

    // Test parameter ranges match OrcaSlicer expectations
    auto pressure_advance_def = registry.get_definition("pressure_advance");
    ASSERT_NE(pressure_advance_def, nullptr);

    double pa_min = std::get<double>(pressure_advance_def->constraints.min_value);
    double pa_max = std::get<double>(pressure_advance_def->constraints.max_value);

    EXPECT_EQ(pa_min, 0.0);
    EXPECT_EQ(pa_max, 0.2);
}

// Test 8: Parameter Integration with PrintConfig
TEST_F(ParameterSystemTest, PrintConfigIntegration) {
    // Create PrintConfig and sync with parameter registry
    PrintConfig config;
    auto& registry = ParameterRegistry::instance();

    // Set some parameters
    registry.set_value("layer_height", 0.15);
    registry.set_value("nozzle_temperature", 220.0);
    registry.set_value("print_speed", 60.0);

    // Integration should work without errors
    EXPECT_NO_THROW({
        // Test that parameter values are accessible
        double layer_height = registry.get_value<double>("layer_height");
        double nozzle_temp = registry.get_value<double>("nozzle_temperature");
        double print_speed = registry.get_value<double>("print_speed");

        EXPECT_EQ(layer_height, 0.15);
        EXPECT_EQ(nozzle_temp, 220.0);
        EXPECT_EQ(print_speed, 60.0);
    });
}

// Test 9: Parameter JSON Import/Export
TEST_F(ParameterSystemTest, JsonImportExport) {
    auto& registry = ParameterRegistry::instance();

    // Set some test values
    registry.set_value("layer_height", 0.25);
    registry.set_value("nozzle_temperature", 215.0);
    registry.set_value("print_speed", 55.0);

    // Export to JSON
    auto json_export = registry.export_to_json();
    EXPECT_TRUE(json_export.contains("parameters"));
    EXPECT_GT(json_export["parameters"].size(), 0);

    // Modify values
    registry.set_value("layer_height", 0.3);
    registry.set_value("nozzle_temperature", 230.0);

    // Import back
    EXPECT_TRUE(registry.import_from_json(json_export));

    // Verify values were restored
    EXPECT_EQ(registry.get_value<double>("layer_height"), 0.25);
    EXPECT_EQ(registry.get_value<double>("nozzle_temperature"), 215.0);
}

// Test 10: Performance and Stress Testing
TEST_F(ParameterSystemTest, PerformanceStressTest) {
    auto& registry = ParameterRegistry::instance();

    // Test parameter access performance
    const int iterations = 1000;
    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < iterations; ++i) {
        registry.get_value<double>("layer_height");
        registry.get_value<double>("nozzle_temperature");
        registry.get_value<double>("print_speed");
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    // Should complete in reasonable time (less than 100ms for 3000 accesses)
    EXPECT_LT(duration.count(), 100000)
        << "Parameter access performance test took too long: " << duration.count() << " μs";

    // Test validation performance
    start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < iterations / 10; ++i) {
        ParameterValidator::validate_all_parameters();
    }

    end = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    // Should complete in reasonable time
    EXPECT_LT(duration.count(), 500000)
        << "Validation performance test took too long: " << duration.count() << " μs";
}

// Test 11: Edge Cases and Error Handling
TEST_F(ParameterSystemTest, EdgeCasesAndErrorHandling) {
    auto& registry = ParameterRegistry::instance();

    // Test accessing non-existent parameter
    EXPECT_THROW(registry.get_value<double>("nonexistent_parameter"), std::runtime_error);

    // Test setting invalid parameter types
    EXPECT_FALSE(registry.set_value("layer_height", std::string("invalid")));

    // Test getting definition of non-existent parameter
    auto def = registry.get_definition("nonexistent_parameter");
    EXPECT_EQ(def, nullptr);

    // Test validation with extreme values
    auto extreme_result = registry.validate_parameter("layer_height", 1e6);
    EXPECT_FALSE(extreme_result);

    // Test validation with NaN/inf (if supported)
    // Note: This might need adjustment based on actual NaN handling
}

// Test 12: Parameter Dependencies and Physics Calculations
TEST_F(ParameterSystemTest, ParameterDependenciesAndPhysics) {
    auto& registry = ParameterRegistry::instance();

    // Test physics-based parameter calculation
    double original_bridge_speed = registry.get_value<double>("bridge_speed");

    // Change nozzle diameter (should trigger bridge speed recalculation)
    registry.set_value("nozzle_diameter", 0.6);

    double new_bridge_speed = registry.get_value<double>("bridge_speed");
    EXPECT_NE(original_bridge_speed, new_bridge_speed);

    // Bridge speed should be inversely proportional to nozzle diameter
    EXPECT_NEAR(new_bridge_speed, 25.0 * (0.4 / 0.6), 0.1);

    // Test fan speed dependencies
    registry.set_value("layer_height", 0.1);  // Thin layer
    double fan_speed = registry.get_value<double>("fan_speed");
    EXPECT_GE(fan_speed, 70.0);  // Should increase for thin layers
}

// Main function for the test
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}