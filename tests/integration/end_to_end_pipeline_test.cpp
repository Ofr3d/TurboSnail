/**
 * @file end_to_end_pipeline_test.cpp
 * @brief End-to-end integration tests for the complete TurboSnail slicing pipeline
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <fstream>
#include <filesystem>
#include "../test_helpers.hpp"
#include "../../engine/slice_engine.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../engine/algorithms/adaptive_layer_generator.hpp"
#include "../../engine/toolpath_planner.hpp"
#include "../../config/materials/material_profile.hpp"
#include "../../config/printers/printer_profile.hpp"
#include "../../utils/logging.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class EndToEndPipelineTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("e2e_pipeline_test");

        // Initialize core components
        loader_ = std::make_unique<io::MultiFormatLoader>();
        slicer_ = std::make_unique<engine::SliceEngine>();
        layer_generator_ = std::make_unique<engine::AdvancedLayerGenerator>();
        toolpath_planner_ = std::make_unique<engine::ToolpathPlanner>();
        gcode_generator_ = std::make_unique<engine::GCodeGenerator>();

        // Create test files
        cube_stl_ = create_simple_cube_stl(temp_dir_->get_path("cube.stl"), 20.0);
        sphere_stl_ = create_sphere_stl(temp_dir_->get_path("sphere.stl"), 10.0);
        complex_obj_ = create_simple_obj(temp_dir_->get_path("complex.obj"), 15.0);

        // Setup test configurations
        setup_test_configurations();
    }

    void TearDown() override {
        gcode_generator_.reset();
        toolpath_planner_.reset();
        layer_generator_.reset();
        slicer_.reset();
        loader_.reset();
        temp_dir_.reset();
    }

    void setup_test_configurations() {
        // Create material profile
        material_profile_ = std::make_unique<config::MaterialProfile>();
        material_profile_->name = "PLA";
        material_profile_->filament_diameter = 1.75;
        material_profile_->nozzle_temperature = 200.0;
        material_profile_->bed_temperature = 60.0;
        material_profile_->print_speed = 50.0;
        material_profile_->density = 1.24;

        // Create printer profile
        printer_profile_ = std::make_unique<config::PrinterProfile>();
        printer_profile_->name = "Generic";
        printer_profile_->bed_size_x = 220.0;
        printer_profile_->bed_size_y = 220.0;
        printer_profile_->bed_size_z = 250.0;
        printer_profile_->nozzle_diameter = 0.4;
        printer_profile_->has_heated_bed = true;
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::MultiFormatLoader> loader_;
    std::unique_ptr<engine::SliceEngine> slicer_;
    std::unique_ptr<engine::AdvancedLayerGenerator> layer_generator_;
    std::unique_ptr<engine::ToolpathPlanner> toolpath_planner_;
    std::unique_ptr<engine::GCodeGenerator> gcode_generator_;

    std::unique_ptr<config::MaterialProfile> material_profile_;
    std::unique_ptr<config::PrinterProfile> printer_profile_;

    std::string cube_stl_;
    std::string sphere_stl_;
    std::string complex_obj_;

    struct PipelineResult {
        bool success = false;
        double execution_time_ms = 0.0;
        size_t layers_generated = 0;
        size_t gcode_lines = 0;
        double estimated_print_time = 0.0;
        double filament_usage_mm = 0.0;
        std::string gcode_filename;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
    };

    PipelineResult run_complete_pipeline(const std::string& input_file,
                                       const engine::SlicingParameters& params) {
        PipelineResult result;
        auto start_time = std::chrono::high_resolution_clock::now();

        try {
            // Step 1: Load model
            auto load_result = loader_->load_model(input_file);
            if (!load_result.is_valid()) {
                result.errors.push_back("Failed to load model: " + input_file);
                return result;
            }

            // Step 2: Slice model
            auto slice_result = slicer_->slice_mesh(load_result.mesh, params);
            if (!slice_result.is_valid()) {
                result.errors.push_back("Slicing failed");
                result.errors.insert(result.errors.end(),
                                   slice_result.errors.begin(), slice_result.errors.end());
                return result;
            }

            // Step 3: Generate layers
            auto layer_result = layer_generator_->generate_layers(load_result.mesh, params);
            if (!layer_result.is_valid()) {
                result.errors.push_back("Layer generation failed");
                result.errors.insert(result.errors.end(),
                                   layer_result.errors.begin(), layer_result.errors.end());
                return result;
            }

            // Step 4: Plan toolpaths
            auto toolpath_result = toolpath_planner_->plan_toolpaths(layer_result.layers, params);
            if (!toolpath_result.is_valid()) {
                result.errors.push_back("Toolpath planning failed");
                return result;
            }

            // Step 5: Generate G-code
            auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);
            if (!gcode_result.is_valid()) {
                result.errors.push_back("G-code generation failed");
                return result;
            }

            // Step 6: Save G-code file
            std::string output_file = temp_dir_->get_path(
                std::filesystem::path(input_file).stem().string() + "_output.gcode");
            std::ofstream gcode_file(output_file);
            gcode_file << gcode_result.gcode;
            gcode_file.close();

            // Collect results
            result.success = true;
            result.layers_generated = layer_result.layers.size();
            result.gcode_lines = gcode_result.line_count;
            result.estimated_print_time = gcode_result.total_time;
            result.filament_usage_mm = gcode_result.filament_usage;
            result.gcode_filename = output_file;

            if (!gcode_result.warnings.empty()) {
                result.warnings.insert(result.warnings.end(),
                                     gcode_result.warnings.begin(), gcode_result.warnings.end());
            }

        } catch (const std::exception& e) {
            result.errors.push_back(std::string("Pipeline exception: ") + e.what());
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        result.execution_time_ms = std::chrono::duration<double, std::milli>(
            end_time - start_time).count();

        return result;
    }

    engine::SlicingParameters create_standard_parameters() {
        engine::SlicingParameters params;
        params.layer_height = 0.2;
        params.first_layer_height = 0.25;
        params.nozzle_diameter = 0.4;
        params.filament_diameter = 1.75;
        params.extrusion_width = 0.48;
        params.print_speed = 50.0;
        params.travel_speed = 150.0;
        params.retraction_speed = 25.0;
        params.retraction_distance = 1.0;
        params.support_angle_threshold = 45.0;
        params.enable_support_detection = true;
        params.material_count = 1;
        params.default_material = 0;
        return params;
    }

    bool validate_gcode_file(const std::string& filename, const PipelineResult& expected) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        std::string line;
        bool has_movement = false;
        bool has_extrusion = false;
        bool has_temperature = false;
        int line_count = 0;

        while (std::getline(file, line)) {
            line_count++;

            if (line.find("G0") == 0 || line.find("G1") == 0) {
                has_movement = true;
                if (line.find('E') != std::string::npos) {
                    has_extrusion = true;
                }
            }

            if (line.find("M104") == 0 || line.find("M109") == 0 ||
                line.find("M140") == 0 || line.find("M190") == 0) {
                has_temperature = true;
            }
        }

        return has_movement && has_extrusion && has_temperature &&
               line_count == static_cast<int>(expected.gcode_lines);
    }
};

// Test complete pipeline with simple cube
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_SimpleCube) {
    auto params = create_standard_parameters();
    auto result = run_complete_pipeline(cube_stl_, params);

    EXPECT_TRUE(result.success) << "Pipeline should succeed for simple cube";
    EXPECT_GT(result.layers_generated, 0) << "Should generate layers";
    EXPECT_GT(result.gcode_lines, 100) << "Should generate substantial G-code";
    EXPECT_GT(result.estimated_print_time, 0.0) << "Should estimate print time";
    EXPECT_GT(result.filament_usage_mm, 0.0) << "Should estimate filament usage";
    EXPECT_GT(result.execution_time_ms, 0.0) << "Should measure execution time";
    EXPECT_TRUE(result.errors.empty()) << "Should have no errors";
    EXPECT_TRUE(validate_gcode_file(result.gcode_filename, result)) << "G-code file should be valid";
}

// Test complete pipeline with sphere
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_Sphere) {
    auto params = create_standard_parameters();
    params.enable_adaptive_layer_height = true;
    params.adaptive_quality = engine::AdaptiveQuality::HIGH;

    auto result = run_complete_pipeline(sphere_stl_, params);

    EXPECT_TRUE(result.success) << "Pipeline should succeed for sphere";
    EXPECT_GT(result.layers_generated, 0) << "Should generate layers";
    EXPECT_GT(result.gcode_lines, 100) << "Should generate substantial G-code";
    EXPECT_TRUE(result.errors.empty()) << "Should have no errors";
}

// Test complete pipeline with OBJ file
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_OBJFile) {
    auto params = create_standard_parameters();

    auto result = run_complete_pipeline(complex_obj_, params);

    EXPECT_TRUE(result.success) << "Pipeline should succeed for OBJ file";
    EXPECT_GT(result.layers_generated, 0) << "Should generate layers";
    EXPECT_GT(result.gcode_lines, 100) << "Should generate substantial G-code";
    EXPECT_TRUE(result.errors.empty()) << "Should have no errors";
}

// Test pipeline with different quality settings
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_QualityVariations) {
    struct QualityTest {
        std::string name;
        double layer_height;
        size_t min_expected_layers;
        size_t min_expected_gcode_lines;
    };

    std::vector<QualityTest> quality_tests = {
        {"Draft", 0.3, 34, 200},
        {"Standard", 0.2, 50, 300},
        {"Fine", 0.1, 100, 500},
        {"Ultra", 0.05, 200, 800}
    };

    for (const auto& test : quality_tests) {
        auto params = create_standard_parameters();
        params.layer_height = test.layer_height;
        params.first_layer_height = test.layer_height;

        auto result = run_complete_pipeline(cube_stl_, params);

        EXPECT_TRUE(result.success) << "Pipeline should succeed for " << test.name << " quality";
        EXPECT_GE(result.layers_generated, test.min_expected_layers)
            << "Should generate enough layers for " << test.name;
        EXPECT_GE(result.gcode_lines, test.min_expected_gcode_lines)
            << "Should generate enough G-code for " << test.name;
        EXPECT_TRUE(result.errors.empty()) << "Should have no errors for " << test.name;
    }
}

// Test pipeline with support generation
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_SupportGeneration) {
    auto params = create_standard_parameters();
    params.enable_support_detection = true;
    params.support_angle_threshold = 30.0;
    params.support_pattern = engine::SupportPattern::TREE;

    auto result = run_complete_pipeline(sphere_stl_, params);

    EXPECT_TRUE(result.success) << "Pipeline should succeed with support generation";
    EXPECT_GT(result.layers_generated, 0) << "Should generate layers";
    EXPECT_TRUE(result.errors.empty()) << "Should have no errors";
}

// Test pipeline error handling
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_ErrorHandling) {
    // Test with non-existent file
    auto params = create_standard_parameters();
    auto result = run_complete_pipeline("non_existent.stl", params);

    EXPECT_FALSE(result.success) << "Pipeline should fail with non-existent file";
    EXPECT_FALSE(result.errors.empty()) << "Should have error messages";

    // Test with invalid parameters
    engine::SlicingParameters invalid_params = create_standard_parameters();
    invalid_params.layer_height = 0.0; // Invalid

    auto invalid_result = run_complete_pipeline(cube_stl_, invalid_params);
    EXPECT_FALSE(invalid_result.success) << "Pipeline should fail with invalid parameters";
    EXPECT_FALSE(invalid_result.errors.empty()) << "Should have error messages";
}

// Test pipeline performance
TURBOSNAIL_PERFORMANCE_TEST_F(EndToEndPipelineTest, CompletePipeline_Performance, 2000.0) {
    auto params = create_standard_parameters();
    params.enable_adaptive_layer_height = true;
    params.enable_support_detection = true;

    PerformanceTimer timer;
    auto result = run_complete_pipeline(sphere_stl_, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("CompletePipeline_Performance", elapsed, 2000.0);

    EXPECT_TRUE(result.success) << "Pipeline should succeed within time limit";
    EXPECT_GT(result.layers_generated, 0) << "Should generate layers";
}

// Test pipeline memory efficiency
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_MemoryEfficiency) {
    // Create a larger mesh to test memory usage
    std::string large_obj = create_complex_obj(temp_dir_->get_path("large.obj"), 25.0);

    auto params = create_standard_parameters();
    params.layer_height = 0.1; // More layers

    size_t memory_before = get_current_memory_usage();
    auto result = run_complete_pipeline(large_obj, params);
    size_t memory_after = get_current_memory_usage();

    EXPECT_TRUE(result.success) << "Pipeline should succeed with large mesh";
    EXPECT_LT(memory_after - memory_before, 100 * 1024 * 1024)
        << "Memory usage should be reasonable (< 100MB)";
}

// Test pipeline with multi-material
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_MultiMaterial) {
    auto params = create_standard_parameters();
    params.enable_multi_material = true;
    params.material_count = 2;
    params.default_material = 0;
    params.filament_diameter = 1.75;

    auto result = run_complete_pipeline(cube_stl_, params);

    EXPECT_TRUE(result.success) << "Pipeline should succeed with multi-material";
    EXPECT_GT(result.gcode_lines, 0) << "Should generate G-code";
    EXPECT_TRUE(result.errors.empty()) << "Should have no errors";

    // Check for tool change commands in G-code
    std::ifstream gcode_file(result.gcode_filename);
    std::string line;
    bool has_tool_change = false;
    while (std::getline(gcode_file, line)) {
        if (line.find('T') == 0 && line.length() > 1) {
            has_tool_change = true;
            break;
        }
    }
    EXPECT_TRUE(has_tool_change) << "Should have tool change commands for multi-material";
}

// Test pipeline output validation
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_OutputValidation) {
    auto params = create_standard_parameters();
    auto result = run_complete_pipeline(cube_stl_, params);

    EXPECT_TRUE(result.success) << "Pipeline should succeed";

    // Validate output file exists
    EXPECT_TRUE(std::filesystem::exists(result.gcode_filename)) << "G-code file should exist";

    // Validate G-code content
    std::ifstream gcode_file(result.gcode_filename);
    std::string content((std::istreambuf_iterator<char>(gcode_file)),
                       std::istreambuf_iterator<char>());

    // Check for essential G-code components
    EXPECT_TRUE(content.find("G21") != std::string::npos) << "Should set units to millimeters";
    EXPECT_TRUE(content.find("G90") != std::string::npos) << "Should use absolute positioning";
    EXPECT_TRUE(content.find("G28") != std::string::npos) << "Should home axes";
    EXPECT_TRUE(content.find("G1") != std::string::npos) << "Should have movement commands";
    EXPECT_TRUE(content.find("M104") != std::string::npos || content.find("M109") != std::string::npos)
        << "Should set nozzle temperature";
    EXPECT_TRUE(content.find("M140") != std::string::npos || content.find("M190") != std::string::npos)
        << "Should set bed temperature";
    EXPECT_TRUE(content.find("M84") != std::string::npos) << "Should disable steppers at end";
}

// Test pipeline with different printer profiles
TURBOSNAIL_TEST_F(EndToEndPipelineTest, CompletePipeline_PrinterProfiles) {
    std::vector<std::pair<std::string, double>> printer_configs = {
        {"Generic", 0.4},
        {"Fine", 0.25},
        {"Large", 0.8}
    };

    for (const auto& [name, nozzle_diameter] : printer_configs) {
        auto params = create_standard_parameters();
        params.nozzle_diameter = nozzle_diameter;
        params.extrusion_width = nozzle_diameter * 1.2;

        auto result = run_complete_pipeline(cube_stl_, params);

        EXPECT_TRUE(result.success) << "Pipeline should succeed for " << name << " printer profile";
        EXPECT_GT(result.layers_generated, 0) << "Should generate layers";
        EXPECT_TRUE(result.errors.empty()) << "Should have no errors for " << name;
    }
}

// Stress test pipeline
TURBOSNAIL_STRESS_TEST_F(EndToEndPipelineTest, CompletePipeline_StressTest) {
    // Run pipeline multiple times to test stability
    const int iterations = 10;
    std::vector<PipelineResult> results;

    for (int i = 0; i < iterations; ++i) {
        auto params = create_standard_parameters();
        params.layer_height = 0.1 + (i * 0.02); // Vary parameters slightly

        auto result = run_complete_pipeline(cube_stl_, params);
        results.push_back(result);
    }

    // All should succeed
    int success_count = 0;
    for (const auto& result : results) {
        if (result.success) success_count++;
    }

    EXPECT_EQ(success_count, iterations) << "All pipeline iterations should succeed";

    // Check performance consistency
    double avg_time = 0.0;
    double max_time = 0.0;
    double min_time = std::numeric_limits<double>::max();

    for (const auto& result : results) {
        avg_time += result.execution_time_ms;
        max_time = std::max(max_time, result.execution_time_ms);
        min_time = std::min(min_time, result.execution_time_ms);
    }
    avg_time /= iterations;

    EXPECT_LT(max_time / min_time, 3.0) << "Performance should be consistent (within 3x)";
}