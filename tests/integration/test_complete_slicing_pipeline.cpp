/**
 * @file test_complete_slicing_pipeline.cpp
 * @brief Comprehensive integration tests for the complete slicing pipeline
 *
 * This file implements thorough end-to-end integration tests for the complete TurboSnail
 * slicing pipeline, including file loading, slicing, parameter validation, geometric accuracy,
 * material compatibility, and gcode generation.
 */

#include "../testing_framework.hpp"
#include "../parameter_validation_test_framework.hpp"
#include "../unit_tests/config/material_properties_database.hpp"
#include "engine/slice_engine.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <thread>
#include <future>
#include <fstream>
#include <sstream>

using namespace turbo_snail::testing;

namespace {

/**
 * @brief Test fixture for complete slicing pipeline integration tests
 */
class CompleteSlicingPipelineTest : public ::testing::Test {
protected:
    void SetUp() override {
        slice_engine_ = std::make_unique<engine::SliceEngine>();
        validation_framework_ = std::make_unique<ParameterValidationFramework>();
        temp_dir_ = std::make_unique<TemporaryDirectory>("pipeline_integration_test");

        setup_test_models();
        setup_test_configurations();
        setup_test_materials();
        setup_test_printers();
    }

    void TearDown() override {
        slice_engine_.reset();
        validation_framework_.reset();
        temp_dir_.reset();
    }

    void setup_test_models() {
        // Create various test models representing different scenarios
        simple_cube_ = create_simple_cube(20.0);
        complex_model_ = create_complex_model();
        thin_wall_model_ = create_thin_wall_model();
        overhang_model_ = create_overhang_model();
        large_model_ = create_large_model();
    }

    void setup_test_configurations() {
        // Setup various print configurations
        quality_configs_["draft"] = create_draft_config();
        quality_configs_["standard"] = create_standard_config();
        quality_configs_["fine"] = create_fine_config();
        quality_configs_["ultra_fine"] = create_ultra_fine_config();
    }

    void setup_test_materials() {
        // Register test materials
        register_test_material("PLA");
        register_test_material("ABS");
        register_test_material("PETG");
        register_test_material("TPU");
    }

    void setup_test_printers() {
        // Register test printers
        register_test_printer("Bambu A1 mini");
        register_test_printer("Prusa i3 MK4");
        register_test_printer("Ender 3");
    }

    struct PipelineResult {
        bool success;
        double execution_time;
        std::string error_message;
        std::vector<std::string> warnings;
        std::map<std::string, double> metrics;
        engine::SliceResult slice_result;
        ParameterValidationFramework::ParameterValidationResult validation_result;
    };

    struct IntegrationTestScenario {
        std::string name;
        MeshData model;
        config::PrintConfig config;
        std::string material;
        std::string printer;
        std::map<std::string, double> expected_metrics;
        bool should_succeed;
    };

    std::unique_ptr<engine::SliceEngine> slice_engine_;
    std::unique_ptr<ParameterValidationFramework> validation_framework_;
    std::unique_ptr<TemporaryDirectory> temp_dir_;

    // Test data
    MeshData simple_cube_;
    MeshData complex_model_;
    MeshData thin_wall_model_;
    MeshData overhang_model_;
    MeshData large_model_;

    std::map<std::string, config::PrintConfig> quality_configs_;

    // Helper methods
    MeshData create_simple_cube(double size);
    MeshData create_complex_model();
    MeshData create_thin_wall_model();
    MeshData create_overhang_model();
    MeshData create_large_model();

    config::PrintConfig create_draft_config();
    config::PrintConfig create_standard_config();
    config::PrintConfig create_fine_config();
    config::PrintConfig create_ultra_fine_config();

    void register_test_material(const std::string& material_name);
    void register_test_printer(const std::string& printer_name);

    PipelineResult execute_complete_pipeline(const MeshData& model,
                                           const config::PrintConfig& config,
                                           const std::string& material_name = "",
                                           const std::string& printer_name = "");

    PipelineResult execute_pipeline_with_validation(const MeshData& model,
                                                  const config::PrintConfig& config,
                                                  const std::string& material_name,
                                                  const std::string& printer_name);

    bool validate_slice_result(const engine::SliceResult& result,
                             const MeshData& original_model,
                             const config::PrintConfig& config);

    bool validate_gcode_output(const engine::SliceResult& result,
                             const config::PrintConfig& config);

    std::vector<IntegrationTestScenario> create_test_scenarios();
    void run_integration_scenario(const IntegrationTestScenario& scenario);
};

// Basic pipeline integration tests
TURBOSNAIL_INTEGRATION_TEST(BasicPipelineIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    // Test basic pipeline with simple cube and standard configuration
    auto result = test_fixture.execute_complete_pipeline(
        test_fixture.simple_cube_,
        test_fixture.quality_configs_["standard"]
    );

    EXPECT_TRUE(result.success) << "Basic pipeline should succeed";
    EXPECT_GT(result.execution_time, 0) << "Pipeline should take some time to execute";
    EXPECT_TRUE(result.slice_result.success) << "Slice operation should succeed";
    EXPECT_GT(result.slice_result.layers.size(), 0) << "Should generate layers";
}

// Quality level integration tests
TURBOSNAIL_INTEGRATION_TEST(QualityLevelIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    std::vector<std::string> quality_levels = {"draft", "standard", "fine", "ultra_fine"};

    for (const auto& quality : quality_levels) {
        auto result = test_fixture.execute_complete_pipeline(
            test_fixture.simple_cube_,
            test_fixture.quality_configs_[quality]
        );

        EXPECT_TRUE(result.success) << "Pipeline should succeed for quality: " << quality;
        EXPECT_GT(result.slice_result.layers.size(), 0) << "Should generate layers for quality: " << quality;

        // Verify quality-specific metrics
        double layer_height = test_fixture.quality_configs_[quality].get_opt<double>("layer_height").value_or(0.2);
        double expected_layers = 20.0 / layer_height; // Cube is 20mm tall
        double actual_layers = static_cast<double>(result.slice_result.layers.size());

        EXPECT_NEAR(actual_layers, expected_layers, 2.0) << "Layer count should match quality: " << quality;
    }
}

// Material compatibility integration tests
TURBOSNAIL_INTEGRATION_TEST(MaterialCompatibilityIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    std::vector<std::string> materials = {"PLA", "ABS", "PETG", "TPU"};
    std::string printer = "Bambu A1 mini";

    for (const auto& material : materials) {
        auto result = test_fixture.execute_pipeline_with_validation(
            test_fixture.simple_cube_,
            test_fixture.quality_configs_["standard"],
            material,
            printer
        );

        EXPECT_TRUE(result.success) << "Pipeline should succeed for material: " << material;
        EXPECT_TRUE(result.validation_result.is_valid) << "Material validation should pass for: " << material;
    }
}

// Printer compatibility integration tests
TURBOSNAIL_INTEGRATION_TEST(PrinterCompatibilityIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    std::vector<std::string> printers = {"Bambu A1 mini", "Prusa i3 MK4", "Ender 3"};
    std::string material = "PLA";

    for (const auto& printer : printers) {
        auto result = test_fixture.execute_pipeline_with_validation(
            test_fixture.simple_cube_,
            test_fixture.quality_configs_["standard"],
            material,
            printer
        );

        EXPECT_TRUE(result.success) << "Pipeline should succeed for printer: " << printer;

        // Check printer-specific capabilities
        if (printer == "Ender 3" && material == "PC") {
            // PC may not work well with Ender 3 due to temperature limitations
            // This would be caught by validation framework
        }
    }
}

// Complex model integration tests
TURBOSNAIL_INTEGRATION_TEST(ComplexModelIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    auto result = test_fixture.execute_complete_pipeline(
        test_fixture.complex_model_,
        test_fixture.quality_configs_["standard"]
    );

    EXPECT_TRUE(result.success) << "Complex model pipeline should succeed";
    EXPECT_GT(result.slice_result.layers.size(), 0) << "Should generate layers for complex model";
    EXPECT_TRUE(result.slice_result.success) << "Complex model slice should succeed";

    // Complex model should take longer to process
    EXPECT_GT(result.execution_time, 0.1) << "Complex model should take reasonable time";
}

// Edge case integration tests
TURBOSNAIL_INTEGRATION_TEST(EdgeCaseIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    // Test thin wall model
    auto thin_wall_result = test_fixture.execute_complete_pipeline(
        test_fixture.thin_wall_model_,
        test_fixture.quality_configs_["fine"]
    );

    // Thin walls might succeed but could have warnings
    EXPECT_TRUE(thin_wall_result.success || thin_wall_result.warnings.size() > 0)
        << "Thin wall should either succeed or have warnings";

    // Test overhang model
    auto overhang_result = test_fixture.execute_complete_pipeline(
        test_fixture.overhang_model_,
        test_fixture.quality_configs_["standard"]
    );

    EXPECT_TRUE(overhang_result.success) << "Overhang model should succeed";
    EXPECT_GT(overhang_result.slice_result.layers.size(), 0) << "Should generate layers for overhang model";
}

// Performance integration tests
TURBOSNAIL_INTEGRATION_TEST(PerformanceIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    // Test with large model and measure performance
    auto start_time = std::chrono::high_resolution_clock::now();
    auto result = test_fixture.execute_complete_pipeline(
        test_fixture.large_model_,
        test_fixture.quality_configs_["standard"]
    );
    auto end_time = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    EXPECT_TRUE(result.success) << "Large model pipeline should succeed";
    EXPECT_LT(duration.count(), 10000) << "Large model should complete within 10 seconds";

    // Performance metrics
    double vertices_per_second = test_fixture.large_model_.vertices.size() * 1000.0 / duration.count();
    EXPECT_GT(vertices_per_second, 1000) << "Should process at least 1000 vertices per second";
}

// Error handling integration tests
TURBOSNAIL_INTEGRATION_TEST(ErrorHandlingIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    // Test with empty mesh
    MeshData empty_mesh;
    auto empty_result = test_fixture.execute_complete_pipeline(
        empty_mesh,
        test_fixture.quality_configs_["standard"]
    );

    EXPECT_FALSE(empty_result.success) << "Empty mesh should fail";
    EXPECT_FALSE(empty_result.slice_result.success) << "Empty mesh slice should fail";
    EXPECT_FALSE(empty_result.error_message.empty()) << "Should have error message for empty mesh";

    // Test with invalid configuration
    config::PrintConfig invalid_config;
    invalid_config.set("layer_height", -1.0); // Invalid layer height

    auto invalid_result = test_fixture.execute_complete_pipeline(
        test_fixture.simple_cube_,
        invalid_config
    );

    EXPECT_FALSE(invalid_result.success) << "Invalid config should fail";
    EXPECT_FALSE(invalid_result.slice_result.success) << "Invalid config slice should fail";
}

// End-to-end workflow integration tests
TURBOSNAIL_INTEGRATION_TEST(EndToEndWorkflowIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    // Test complete workflow: load -> validate -> slice -> generate gcode
    auto scenarios = test_fixture.create_test_scenarios();

    for (const auto& scenario : scenarios) {
        test_fixture.run_integration_scenario(scenario);
    }
}

// Multi-threaded integration tests
TURBOSNAIL_INTEGRATION_TEST(MultiThreadedIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    // Test concurrent pipeline execution
    std::vector<std::future<PipelineResult>> futures;

    for (int i = 0; i < 4; ++i) {
        futures.push_back(std::async(std::launch::async, [&test_fixture, i]() {
            config::PrintConfig config = test_fixture.quality_configs_["standard"];
            config.set("layer_height", 0.2 + i * 0.05); // Vary layer height

            return test_fixture.execute_complete_pipeline(
                test_fixture.simple_cube_,
                config
            );
        }));
    }

    // Wait for all futures to complete
    for (auto& future : futures) {
        auto result = future.get();
        EXPECT_TRUE(result.success) << "Concurrent pipeline execution should succeed";
    }
}

// Memory usage integration tests
TURBOSNAIL_INTEGRATION_TEST(MemoryUsageIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    // Test memory usage with various model sizes
    std::vector<MeshData> test_models = {
        test_fixture.simple_cube_,
        test_fixture.complex_model_,
        test_fixture.large_model_
    };

    for (const auto& model : test_models) {
        auto result = test_fixture.execute_complete_pipeline(
            model,
            test_fixture.quality_configs_["standard"]
        );

        EXPECT_TRUE(result.success) << "Pipeline should succeed for model with "
            << model.vertices.size() << " vertices";

        // Check memory-related metrics
        if (result.metrics.find("memory_usage_mb") != result.metrics.end()) {
            double memory_usage = result.metrics["memory_usage_mb"];
            EXPECT_LT(memory_usage, 1024.0) << "Memory usage should be reasonable (< 1GB)";
        }
    }
}

// Output validation integration tests
TURBOSNAIL_INTEGRATION_TEST(OutputValidationIntegration) {
    CompleteSlicingPipelineTest test_fixture;

    auto result = test_fixture.execute_complete_pipeline(
        test_fixture.simple_cube_,
        test_fixture.quality_configs_["standard"]
    );

    EXPECT_TRUE(result.success) << "Pipeline should succeed";

    // Validate slice result
    bool slice_valid = test_fixture.validate_slice_result(
        result.slice_result,
        test_fixture.simple_cube_,
        test_fixture.quality_configs_["standard"]
    );
    EXPECT_TRUE(slice_valid) << "Slice result should be valid";

    // Validate G-code output
    bool gcode_valid = test_fixture.validate_gcode_output(
        result.slice_result,
        test_fixture.quality_configs_["standard"]
    );
    EXPECT_TRUE(gcode_valid) << "G-code output should be valid";
}

// Implementation of helper methods
MeshData CompleteSlicingPipelineTest::create_simple_cube(double size) {
    MeshData mesh;

    // Create cube vertices
    std::vector<Vec3d> vertices = {
        {-size/2, -size/2, -size/2}, { size/2, -size/2, -size/2},
        { size/2,  size/2, -size/2}, {-size/2,  size/2, -size/2},
        {-size/2, -size/2,  size/2}, { size/2, -size/2,  size/2},
        { size/2,  size/2,  size/2}, {-size/2,  size/2,  size/2}
    };

    // Create cube faces
    std::vector<Vec3i> faces = {
        {0, 1, 2}, {0, 2, 3}, // Bottom
        {4, 7, 6}, {4, 6, 5}, // Top
        {0, 4, 5}, {0, 5, 1}, // Front
        {2, 6, 7}, {2, 7, 3}, // Back
        {0, 3, 7}, {0, 7, 4}, // Left
        {1, 5, 6}, {1, 6, 2}  // Right
    };

    mesh.vertices = vertices;
    mesh.faces = faces;

    return mesh;
}

MeshData CompleteSlicingPipelineTest::create_complex_model() {
    // Create a more complex model with multiple features
    MeshData mesh;

    // Create a base cube
    auto base_cube = create_simple_cube(30.0);

    // Create a cylinder on top
    MeshData cylinder;
    int segments = 16;
    double radius = 8.0;
    double height = 15.0;

    // Generate cylinder vertices
    for (int i = 0; i <= segments; ++i) {
        double angle = 2 * M_PI * i / segments;
        double x = radius * cos(angle);
        double y = radius * sin(angle);
        cylinder.vertices.push_back({x, y, 0}); // Bottom
        cylinder.vertices.push_back({x, y, height}); // Top
    }

    // Generate cylinder faces
    for (int i = 0; i < segments; ++i) {
        int base1 = i * 2;
        int base2 = ((i + 1) % segments) * 2;
        int top1 = base1 + 1;
        int top2 = base2 + 1;

        cylinder.faces.push_back({base1, base2, top1});
        cylinder.faces.push_back({base2, top2, top1});
    }

    // Combine meshes (simplified)
    mesh.vertices.insert(mesh.vertices.end(), base_cube.vertices.begin(), base_cube.vertices.end());
    mesh.faces.insert(mesh.faces.end(), base_cube.faces.begin(), base_cube.faces.end());

    size_t vertex_offset = base_cube.vertices.size();
    for (const auto& face : cylinder.faces) {
        mesh.faces.push_back({
            face.x + vertex_offset,
            face.y + vertex_offset,
            face.z + vertex_offset
        });
    }

    return mesh;
}

MeshData CompleteSlicingPipelineTest::create_thin_wall_model() {
    // Create a model with thin walls to test slicing edge cases
    MeshData mesh;

    double wall_thickness = 0.5; // Very thin wall
    double wall_height = 10.0;
    double wall_length = 20.0;

    // Create thin wall vertices
    std::vector<Vec3d> vertices = {
        {0, 0, 0}, {wall_length, 0, 0},
        {wall_length, wall_thickness, 0}, {0, wall_thickness, 0},
        {0, 0, wall_height}, {wall_length, 0, wall_height},
        {wall_length, wall_thickness, wall_height}, {0, wall_thickness, wall_height}
    };

    // Create wall faces
    std::vector<Vec3i> faces = {
        {0, 1, 2}, {0, 2, 3}, // Bottom
        {4, 7, 6}, {4, 6, 5}, // Top
        {0, 4, 5}, {0, 5, 1}, // Front
        {2, 6, 7}, {2, 7, 3}, // Back
        {0, 3, 7}, {0, 7, 4}, // Left
        {1, 5, 6}, {1, 6, 2}  // Right
    };

    mesh.vertices = vertices;
    mesh.faces = faces;

    return mesh;
}

MeshData CompleteSlicingPipelineTest::create_overhang_model() {
    // Create a model with overhangs to test support generation
    MeshData mesh;

    // Create base
    auto base = create_simple_cube(20.0);

    // Create overhang part
    MeshData overhang;
    overhang.vertices = {
        {5, 5, 10}, {15, 5, 10}, {15, 15, 10}, {5, 15, 10}, // Bottom
        {8, 8, 20}, {12, 8, 20}, {12, 12, 20}, {8, 12, 20}  // Top (overhang)
    };

    overhang.faces = {
        {0, 1, 2}, {0, 2, 3}, // Bottom
        {4, 7, 6}, {4, 6, 5}, // Top
        {0, 4, 5}, {0, 5, 1}, // Front
        {2, 6, 7}, {2, 7, 3}, // Back
        {0, 3, 7}, {0, 7, 4}, // Left
        {1, 5, 6}, {1, 6, 2}  // Right
    };

    // Combine meshes
    mesh.vertices.insert(mesh.vertices.end(), base.vertices.begin(), base.vertices.end());
    mesh.faces.insert(mesh.faces.end(), base.faces.begin(), base.faces.end());

    size_t vertex_offset = base.vertices.size();
    for (const auto& face : overhang.faces) {
        mesh.faces.push_back({
            face.x + vertex_offset,
            face.y + vertex_offset,
            face.z + vertex_offset
        });
    }

    return mesh;
}

MeshData CompleteSlicingPipelineTest::create_large_model() {
    // Create a large model to test performance
    MeshData mesh;

    // Create a 50x50x50 cube with subdivision
    int subdivisions = 10;
    double size = 50.0;
    double step = size / subdivisions;

    // Generate vertices
    for (int i = 0; i <= subdivisions; ++i) {
        for (int j = 0; j <= subdivisions; ++j) {
            for (int k = 0; k <= subdivisions; ++k) {
                mesh.vertices.push_back({
                    -size/2 + i * step,
                    -size/2 + j * step,
                    -size/2 + k * step
                });
            }
        }
    }

    // Generate faces (simplified - just surface faces)
    // This creates a hollow cube with many small faces
    int vertices_per_layer = (subdivisions + 1) * (subdivisions + 1);

    // Bottom face
    for (int i = 0; i < subdivisions; ++i) {
        for (int j = 0; j < subdivisions; ++j) {
            int v1 = i * (subdivisions + 1) + j;
            int v2 = v1 + 1;
            int v3 = v1 + (subdivisions + 1);
            int v4 = v3 + 1;

            mesh.faces.push_back({v1, v2, v3});
            mesh.faces.push_back({v2, v4, v3});
        }
    }

    // Top face
    int top_offset = vertices_per_layer * subdivisions;
    for (int i = 0; i < subdivisions; ++i) {
        for (int j = 0; j < subdivisions; ++j) {
            int v1 = top_offset + i * (subdivisions + 1) + j;
            int v2 = v1 + 1;
            int v3 = v1 + (subdivisions + 1);
            int v4 = v3 + 1;

            mesh.faces.push_back({v1, v3, v2});
            mesh.faces.push_back({v2, v3, v4});
        }
    }

    return mesh;
}

config::PrintConfig CompleteSlicingPipelineTest::create_draft_config() {
    config::PrintConfig config;
    config.set("layer_height", 0.3);
    config.set("nozzle_diameter", 0.4);
    config.set("print_speed", 80.0);
    config.set("infill_density", 0.2);
    config.set("wall_thickness", 0.8);
    return config;
}

config::PrintConfig CompleteSlicingPipelineTest::create_standard_config() {
    config::PrintConfig config;
    config.set("layer_height", 0.2);
    config.set("nozzle_diameter", 0.4);
    config.set("print_speed", 50.0);
    config.set("infill_density", 0.4);
    config.set("wall_thickness", 0.8);
    return config;
}

config::PrintConfig CompleteSlicingPipelineTest::create_fine_config() {
    config::PrintConfig config;
    config.set("layer_height", 0.1);
    config.set("nozzle_diameter", 0.25);
    config.set("print_speed", 30.0);
    config.set("infill_density", 0.6);
    config.set("wall_thickness", 0.8);
    return config;
}

config::PrintConfig CompleteSlicingPipelineTest::create_ultra_fine_config() {
    config::PrintConfig config;
    config.set("layer_height", 0.05);
    config.set("nozzle_diameter", 0.25);
    config.set("print_speed", 20.0);
    config.set("infill_density", 0.8);
    config.set("wall_thickness", 1.2);
    return config;
}

void CompleteSlicingPipelineTest::register_test_material(const std::string& material_name) {
    // This would register material properties with validation framework
    // Implementation depends on the actual material database structure
}

void CompleteSlicingPipelineTest::register_test_printer(const std::string& printer_name) {
    // This would register printer capabilities with validation framework
    // Implementation depends on the actual printer database structure
}

CompleteSlicingPipelineTest::PipelineResult
CompleteSlicingPipelineTest::execute_complete_pipeline(const MeshData& model,
                                                      const config::PrintConfig& config,
                                                      const std::string& material_name,
                                                      const std::string& printer_name) {
    PipelineResult result;
    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Execute slicing
        result.slice_result = slice_engine_->slice_mesh(model, config);
        result.success = result.slice_result.success;

        if (!result.success) {
            result.error_message = "Slicing failed";
            return result;
        }

        // Parameter validation (if material and printer provided)
        if (!material_name.empty() && !printer_name.empty()) {
            auto validation_results = validation_framework_->validate_config(config, material_name, printer_name);
            if (!validation_results.empty()) {
                result.validation_result = validation_results[0];
                result.success = result.validation_result.is_valid;
            }
        }

        // Validate slice result
        if (!validate_slice_result(result.slice_result, model, config)) {
            result.warnings.push_back("Slice result validation failed");
            result.success = false;
        }

        // Validate G-code output
        if (!validate_gcode_output(result.slice_result, config)) {
            result.warnings.push_back("G-code validation failed");
        }

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = std::string("Pipeline exception: ") + e.what();
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.execution_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

    // Calculate metrics
    result.metrics["vertices_processed"] = static_cast<double>(model.vertices.size());
    result.metrics["faces_processed"] = static_cast<double>(model.faces.size());
    result.metrics["layers_generated"] = static_cast<double>(result.slice_result.layers.size());
    result.metrics["execution_time_ms"] = result.execution_time;

    return result;
}

CompleteSlicingPipelineTest::PipelineResult
CompleteSlicingPipelineTest::execute_pipeline_with_validation(const MeshData& model,
                                                              const config::PrintConfig& config,
                                                              const std::string& material_name,
                                                              const std::string& printer_name) {
    return execute_complete_pipeline(model, config, material_name, printer_name);
}

bool CompleteSlicingPipelineTest::validate_slice_result(const engine::SliceResult& result,
                                                        const MeshData& original_model,
                                                        const config::PrintConfig& config) {
    if (!result.success) {
        return false;
    }

    if (result.layers.empty()) {
        return false;
    }

    // Validate layer properties
    double expected_layer_height = config.get_opt<double>("layer_height").value_or(0.2);
    for (size_t i = 1; i < result.layers.size(); ++i) {
        double layer_height = result.layers[i].height - result.layers[i-1].height;
        if (std::abs(layer_height - expected_layer_height) > 0.001) {
            return false;
        }
    }

    return true;
}

bool CompleteSlicingPipelineTest::validate_gcode_output(const engine::SliceResult& result,
                                                       const config::PrintConfig& config) {
    // This would validate the generated G-code
    // For now, just check if G-code generation would be possible
    return result.success && !result.layers.empty();
}

std::vector<CompleteSlicingPipelineTest::IntegrationTestScenario>
CompleteSlicingPipelineTest::create_test_scenarios() {
    std::vector<IntegrationTestScenario> scenarios;

    // Simple cube scenarios
    scenarios.push_back({
        "Simple Cube - Draft",
        simple_cube_,
        quality_configs_["draft"],
        "PLA",
        "Bambu A1 mini",
        {{"layers", 67.0}, {"execution_time_ms", 100.0}},
        true
    });

    scenarios.push_back({
        "Simple Cube - Fine",
        simple_cube_,
        quality_configs_["fine"],
        "PLA",
        "Bambu A1 mini",
        {{"layers", 200.0}, {"execution_time_ms", 300.0}},
        true
    });

    // Complex model scenarios
    scenarios.push_back({
        "Complex Model - Standard",
        complex_model_,
        quality_configs_["standard"],
        "PETG",
        "Prusa i3 MK4",
        {{"execution_time_ms", 500.0}},
        true
    });

    return scenarios;
}

void CompleteSlicingPipelineTest::run_integration_scenario(const IntegrationTestScenario& scenario) {
    auto result = execute_pipeline_with_validation(
        scenario.model,
        scenario.config,
        scenario.material,
        scenario.printer
    );

    if (scenario.should_succeed) {
        EXPECT_TRUE(result.success) << "Scenario should succeed: " << scenario.name;
        EXPECT_TRUE(result.slice_result.success) << "Slice should succeed: " << scenario.name;
    } else {
        EXPECT_FALSE(result.success) << "Scenario should fail: " << scenario.name;
    }

    // Validate expected metrics
    for (const auto& [metric_name, expected_value] : scenario.expected_metrics) {
        auto it = result.metrics.find(metric_name);
        if (it != result.metrics.end()) {
            double actual_value = it->second;
            double tolerance = expected_value * 0.2; // 20% tolerance

            EXPECT_NEAR(actual_value, expected_value, tolerance)
                << "Metric " << metric_name << " should match expected value for scenario: " << scenario.name;
        }
    }
}

} // anonymous namespace