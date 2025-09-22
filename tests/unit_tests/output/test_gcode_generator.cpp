/**
 * @file test_gcode_generator.cpp
 * @brief Unit tests for G-code generator
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "output/gcode_generator.hpp"

using namespace turbo_snail::testing;

class GCodeGeneratorTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("gcode_test");
        generator_ = std::make_unique<output::GCodeGenerator>();

        // Create test meshes
        cube_stl_ = generate_cube_stl(temp_dir_->get_path("test_cube.stl"), 10.0);
        sphere_stl_ = generate_sphere_stl(temp_dir_->get_path("test_sphere.stl"), 5.0);
    }

    void TearDown() override {
        generator_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<output::GCodeGenerator> generator_;
    std::string cube_stl_;
    std::string sphere_stl_;
};

// Test GCodeGenerator initialization
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_Initialization) {
    EXPECT_TRUE(generator_->is_initialized());
    EXPECT_EQ(generator_->get_status(), output::GeneratorStatus::READY);
    EXPECT_TRUE(generator_->get_capabilities().is_valid());
}

// Test G-code generation parameters
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_Parameters) {
    auto params = generator_->get_default_parameters();

    // Test default parameters
    EXPECT_NEAR(params.layer_height, 0.2, 1e-6);
    EXPECT_NEAR(params.nozzle_diameter, 0.4, 1e-6);
    EXPECT_NEAR(params.filament_diameter, 1.75, 1e-6);
    EXPECT_NEAR(params.extrusion_multiplier, 1.0, 1e-6);
    EXPECT_NEAR(params.print_speed, 50.0, 1e-6);
    EXPECT_NEAR(params.retraction_speed, 40.0, 1e-6);

    // Test parameter validation
    EXPECT_TRUE(params.is_valid());

    // Test invalid parameters
    output::GCodeParameters invalid;
    invalid.layer_height = 0.0;
    EXPECT_FALSE(invalid.is_valid());
}

// Test Basic G-code generation
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_BasicGeneration) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Generate slicing layers
    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    // Generate G-code
    auto params = generator_->get_default_parameters();
    auto result = generator_->generate_gcode(slice_result, params);

    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.gcode_lines.size(), 0);
    EXPECT_GT(result.estimated_print_time_ms, 0);
    EXPECT_GT(result.estimated_filament_usage_mm, 0.0);
    EXPECT_GT(result.estimated_filament_usage_g, 0.0);

    // Test G-code content
    std::string gcode_content = generator_->generate_gcode_string(slice_result, params);
    EXPECT_GT(gcode_content.length(), 0);
    EXPECT_TRUE(gcode_content.find("G1") != std::string::npos); // Movement command
}

// Test G-code header and footer
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_HeaderFooter) {
    auto params = generator_->get_default_parameters();

    // Test header generation
    auto header = generator_->generate_header(params);
    EXPECT_GT(header.length(), 0);
    EXPECT_TRUE(header.find("G21") != std::string::npos); // Set units to mm
    EXPECT_TRUE(header.find("G90") != std::string::npos); // Absolute positioning
    EXPECT_TRUE(header.find("M82") != std::string::npos); // Absolute extrusion

    // Test footer generation
    auto footer = generator_->generate_footer(params);
    EXPECT_GT(footer.length(), 0);
    EXPECT_TRUE(footer.find("G28") != std::string::npos || // Home all axes
                footer.find("M84") != std::string::npos);   // Disable motors
}

// Test G-code commands
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_Commands) {
    // Test movement command
    auto move_command = generator_->generate_move_command({10.0, 20.0, 30.0}, 50.0, false);
    EXPECT_GT(move_command.length(), 0);
    EXPECT_TRUE(move_command.find("G1") != std::string::npos);
    EXPECT_TRUE(move_command.find("X10") != std::string::npos);
    EXPECT_TRUE(move_command.find("Y20") != std::string::npos);
    EXPECT_TRUE(move_command.find("Z30") != std::string::npos);

    // Test extrusion command
    auto extrude_command = generator_->generate_extrude_command({10.0, 20.0, 30.0}, 5.0, 50.0);
    EXPECT_GT(extrude_command.length(), 0);
    EXPECT_TRUE(extrude_command.find("G1") != std::string::npos);
    EXPECT_TRUE(extrude_command.find("E") != std::string::npos);

    // Test retraction command
    auto retract_command = generator_->generate_retraction_command();
    EXPECT_GT(retract_command.length(), 0);
    EXPECT_TRUE(retract_command.find("G1") != std::string::npos);
    EXPECT_TRUE(retract_command.find("E-") != std::string::npos);

    // Test temperature command
    auto temp_command = generator_->generate_temperature_command(200.0);
    EXPECT_GT(temp_command.length(), 0);
    EXPECT_TRUE(temp_command.find("M104") != std::string::npos || // Set extruder temp
                temp_command.find("M109") != std::string::npos); // Set extruder temp and wait
}

// Test Layer G-code generation
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_LayerGeneration) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Generate slicing layers
    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    auto params = generator_->get_default_parameters();

    // Test individual layer generation
    if (!slice_result.layers.empty()) {
        const auto& layer = slice_result.layers[0];
        auto layer_gcode = generator_->generate_layer_gcode(layer, params);

        EXPECT_GT(layer_gcode.length(), 0);
        EXPECT_TRUE(layer_gcode.find("G1 Z") != std::string::npos); // Layer change

        // Check for appropriate layer start/end
        EXPECT_TRUE(layer_gcode.find(";LAYER:") != std::string::npos ||
                   layer_gcode.find(";LAYER_CHANGE") != std::string::npos);
    }
}

// Test Material-specific G-code
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_MaterialSettings) {
    auto params = generator_->get_default_parameters();

    // Test PLA material settings
    params.material_type = output::MaterialType::PLA;
    params.nozzle_temperature = 200.0;
    params.bed_temperature = 60.0;

    auto pla_settings = generator_->generate_material_settings(params);
    EXPECT_GT(pla_settings.length(), 0);
    EXPECT_TRUE(pla_settings.find("200") != std::string::npos); // Temperature
    EXPECT_TRUE(pla_settings.find("60") != std::string::npos);  // Bed temperature

    // Test ABS material settings
    params.material_type = output::MaterialType::ABS;
    params.nozzle_temperature = 250.0;
    params.bed_temperature = 110.0;

    auto abs_settings = generator_->generate_material_settings(params);
    EXPECT_GT(abs_settings.length(), 0);
    EXPECT_TRUE(abs_settings.find("250") != std::string::npos); // Temperature
    EXPECT_TRUE(abs_settings.find("110") != std::string::npos); // Bed temperature
}

// Test Print optimization
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_Optimization) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Generate slicing layers
    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    // Test G-code with optimization enabled
    auto params = generator_->get_default_parameters();
    params.enable_optimization = true;
    params.optimize_travel_moves = true;
    params.reduce_retraction = true;

    auto optimized_result = generator_->generate_gcode(slice_result, params);
    EXPECT_TRUE(optimized_result.is_valid());
    EXPECT_GT(optimized_result.gcode_lines.size(), 0);

    // Test optimization metrics
    auto metrics = generator_->get_optimization_metrics(optimized_result);
    EXPECT_GT(metrics.travel_reduction_percent, 0.0);
    EXPECT_GT(metrics.retraction_reduction_percent, 0.0);
    EXPECT_GT(metrics.time_reduction_percent, 0.0);
}

// Test Multi-material G-code
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_MultiMaterial) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Generate slicing layers with multi-material
    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;
    slice_params.enable_multi_material = true;
    slice_params.material_count = 2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    // Configure multi-material parameters
    auto params = generator_->get_default_parameters();
    params.multi_material_enabled = true;
    params.material_count = 2;
    params.tool_change_commands = {"T0", "T1"};

    auto multi_material_result = generator_->generate_gcode(slice_result, params);
    EXPECT_TRUE(multi_material_result.is_valid());
    EXPECT_GT(multi_material_result.gcode_lines.size(), 0);

    // Check for tool change commands
    std::string gcode_content = generator_->generate_gcode_string(slice_result, params);
    EXPECT_TRUE(gcode_content.find("T0") != std::string::npos ||
                gcode_content.find("T1") != std::string::npos);
}

// Test Speed and acceleration
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_SpeedSettings) {
    auto params = generator_->get_default_parameters();

    // Configure speed settings
    params.print_speed = 60.0;
    params.travel_speed = 120.0;
    params.first_layer_speed = 30.0;
    params.outer_perimeter_speed = 40.0;
    params.inner_perimeter_speed = 50.0;
    params.infill_speed = 80.0;
    params.max_acceleration = 1000.0;
    params.max_jerk = 8.0;

    auto speed_commands = generator_->generate_speed_settings(params);
    EXPECT_GT(speed_commands.length(), 0);
    EXPECT_TRUE(speed_commands.find("M204") != std::string::npos || // Set acceleration
                speed_commands.find("M205") != std::string::npos); // Set jerk
}

// Test Cooling and fan control
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_CoolingSettings) {
    auto params = generator_->get_default_parameters();

    // Configure cooling settings
    params.cooling_enabled = true;
    params.fan_speed = 100;
    params.min_fan_speed = 0;
    params.fan_full_height = 0.5; // mm

    auto cooling_commands = generator_->generate_cooling_settings(params);
    EXPECT_GT(cooling_commands.length(), 0);
    EXPECT_TRUE(cooling_commands.find("M106") != std::string::npos); // Fan on
}

// Test Bed leveling and calibration
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_Calibration) {
    auto params = generator_->get_default_parameters();

    // Test bed leveling commands
    auto bed_leveling = generator_->generate_bed_leveling_commands(params);
    EXPECT_GT(bed_leveling.length(), 0);
    EXPECT_TRUE(bed_leveling.find("G29") != std::string::npos || // Auto bed leveling
                bed_leveling.find("M420") != std::string::npos); // Enable bed leveling

    // Test calibration commands
    auto calibration = generator_->generate_calibration_commands(params);
    EXPECT_GT(calibration.length(), 0);
}

// Test Error handling
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_ErrorHandling) {
    // Test generation with invalid layers
    engine::SlicingResult invalid_result;
    auto params = generator_->get_default_parameters();

    auto invalid_gcode = generator_->generate_gcode(invalid_result, params);
    EXPECT_FALSE(invalid_gcode.is_valid());
    EXPECT_FALSE(invalid_gcode.errors.empty());

    // Test generation with invalid parameters
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    output::GCodeParameters invalid_params;
    invalid_params.layer_height = 0.0;

    auto invalid_params_result = generator_->generate_gcode(slice_result, invalid_params);
    EXPECT_FALSE(invalid_params_result.is_valid());
    EXPECT_FALSE(invalid_params_result.errors.empty());
}

// Test G-code validation
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_Validation) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Generate slicing layers
    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    auto params = generator_->get_default_parameters();
    auto result = generator_->generate_gcode(slice_result, params);

    // Validate generated G-code
    auto validation = generator_->validate_gcode(result.gcode_lines);
    EXPECT_TRUE(validation.is_valid);
    EXPECT_GT(validation.command_count, 0);
    EXPECT_GT(validation.movement_commands, 0);
    EXPECT_GT(validation.extrusion_commands, 0);

    // Check for required commands
    EXPECT_TRUE(validation.has_start_gcode);
    EXPECT_TRUE(validation.has_end_gcode);
    EXPECT_TRUE(validation.has_temperature_commands);
}

// Test G-code file output
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_FileOutput) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Generate slicing layers
    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    auto params = generator_->get_default_parameters();
    auto result = generator_->generate_gcode(slice_result, params);

    // Save G-code to file
    std::string output_file = temp_dir_->get_path("output.gcode");
    EXPECT_TRUE(generator_->save_gcode_to_file(result, output_file));

    // Verify file was created and is readable
    EXPECT_TRUE(std::filesystem::exists(output_file));
    EXPECT_GT(std::filesystem::file_size(output_file), 0);

    // Load and validate saved file
    auto loaded_result = generator_->load_gcode_from_file(output_file);
    EXPECT_TRUE(loaded_result.is_valid());
    EXPECT_GT(loaded_result.gcode_lines.size(), 0);
}

// Test G-code analysis
TURBOSNAIL_TEST_F(GCodeGeneratorTest, GCodeGenerator_Analysis) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Generate slicing layers
    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    auto params = generator_->get_default_parameters();
    auto result = generator_->generate_gcode(slice_result, params);

    // Analyze G-code
    auto analysis = generator_->analyze_gcode(result.gcode_lines);
    EXPECT_TRUE(analysis.is_valid);
    EXPECT_GT(analysis.total_commands, 0);
    EXPECT_GT(analysis.total_lines, 0);
    EXPECT_GT(analysis.estimated_print_time_ms, 0);
    EXPECT_GT(analysis.estimated_filament_usage_mm, 0.0);
    EXPECT_GT(analysis.max_speed, 0.0);
    EXPECT_GT(analysis.max_acceleration, 0.0);

    // Check layer information
    EXPECT_GT(analysis.layer_count, 0);
    EXPECT_GT(analysis.average_layer_time_ms, 0.0);
}

// Test Performance benchmarks
TURBOSNAIL_PERFORMANCE_TEST_F(GCodeGeneratorTest, GCodeGenerationPerformance, 100.0) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Generate slicing layers
    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    auto params = generator_->get_default_parameters();

    PerformanceTimer timer;
    auto result = generator_->generate_gcode(slice_result, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("GCodeGenerationPerformance", elapsed, 100.0);
    EXPECT_TRUE(result.is_valid());
}

TURBOSNAIL_PERFORMANCE_TEST_F(GCodeGeneratorTest, GCodeAnalysisPerformance, 50.0) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Generate slicing layers
    auto slicer = std::make_unique<engine::AdvancedLayerGenerator>();
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;

    auto slice_result = slicer->generate_layers(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());

    auto params = generator_->get_default_parameters();
    auto result = generator_->generate_gcode(slice_result, params);

    PerformanceTimer timer;
    auto analysis = generator_->analyze_gcode(result.gcode_lines);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("GCodeAnalysisPerformance", elapsed, 50.0);
    EXPECT_TRUE(analysis.is_valid);
}