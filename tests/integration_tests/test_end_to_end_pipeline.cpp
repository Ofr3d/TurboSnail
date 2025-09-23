/**
 * @file test_end_to_end_pipeline.cpp
 * @brief Integration tests for end-to-end TurboSnail pipeline
 */

#include <gtest/gtest.h>
#include "../test_helpers.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../engine/slice_engine.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../config/gcode/print_config.hpp"
#include "../../application/slicer_app.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class EndToEndPipelineTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("e2e_pipeline_test");

        // Initialize core components
        loader_ = std::make_unique<io::MultiFormatLoader>();
        slicer_ = std::make_unique<engine::SliceEngine>();
        gcode_gen_ = std::make_unique<output::GCodeGenerator>();

        // Create test mesh files
        create_test_meshes();
    }

    void TearDown() override {
        gcode_gen_.reset();
        slicer_.reset();
        loader_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::MultiFormatLoader> loader_;
    std::unique_ptr<engine::SliceEngine> slicer_;
    std::unique_ptr<output::GCodeGenerator> gcode_gen_;

    std::string cube_stl_path_;
    std::string sphere_stl_path_;
    std::string complex_stl_path_;

    void create_test_meshes() {
        // Create test cube
        cube_stl_path_ = temp_dir_->get_path("test_cube.stl");
        create_cube_stl(cube_stl_path_, 20.0);

        // Create test sphere
        sphere_stl_path_ = temp_dir_->get_path("test_sphere.stl");
        create_sphere_stl(sphere_stl_path_, 10.0);

        // Create complex test mesh
        complex_stl_path_ = temp_dir_->get_path("test_complex.stl");
        create_complex_stl(complex_stl_path_);
    }
};

// Test complete STL to G-code pipeline
TURBOSNAIL_TEST_F(EndToEndPipelineTest, Complete_STL_to_GCode_Pipeline) {
    // Configure print settings
    config::PrintConfig print_config;
    print_config.layer_height = 0.2;
    print_config.wall_thickness = 0.8;
    print_config.infill_density = 20.0;
    print_config.print_speed = 60.0;
    print_config.nozzle_diameter = 0.4;
    print_config.material_name = "PLA";

    // Load mesh
    io::LoadingParameters load_params;
    auto mesh_result = loader_->load_model(cube_stl_path_, load_params);
    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Slice mesh
    engine::SlicingParameters slice_params = config::convert_to_slicing_params(print_config);
    auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
    TURBOSNAIL_ASSERT_SUCCESS(slice_result.is_valid);

    // Generate G-code
    output::GCodeGenerationParameters gcode_params = config::convert_to_gcode_params(print_config);
    auto gcode_result = gcode_gen_->generate_gcode(slice_result.layers, gcode_params);
    TURBOSNAIL_ASSERT_SUCCESS(gcode_result.is_valid);

    // Validate results
    EXPECT_GT(gcode_result.gcode_lines, 100);
    EXPECT_GT(gcode_result.estimated_print_time_seconds, 60.0);
    EXPECT_GT(gcode_result.filament_usage_mm, 100.0);

    // Save output for inspection
    std::string output_file = temp_dir_->get_path("cube_output.gcode");
    gcode_gen_->save_gcode(gcode_result.gcode, output_file);
    EXPECT_TRUE(std::filesystem::exists(output_file));
    EXPECT_GT(std::filesystem::file_size(output_file), 1000);
}

// Test multi-format support
TURBOSNAIL_TEST_F(EndToEndPipelineTest, Multi_Format_Support) {
    struct FormatTest {
        std::string extension;
        std::string description;
        bool should_succeed;
    };

    std::vector<FormatTest> format_tests = {
        {".stl", "STL format", true},
        {".obj", "OBJ format", true},
        {".3mf", "3MF format", true},
        {".ply", "PLY format", true},
        {".step", "STEP format", false}  // May not be supported
    };

    for (const auto& test : format_tests) {
        std::string test_file = temp_dir_->get_path("test" + test.extension);

        if (test.extension == ".stl") {
            create_cube_stl(test_file, 10.0);
        } else if (test.extension == ".obj") {
            create_cube_obj(test_file, 10.0);
        } else if (test.extension == ".3mf") {
            create_cube_3mf(test_file, 10.0);
        } else if (test.extension == ".ply") {
            create_cube_ply(test_file, 10.0);
        } else {
            continue;  // Skip unsupported formats
        }

        io::LoadingParameters load_params;
        auto mesh_result = loader_->load_model(test_file, load_params);

        if (test.should_succeed) {
            TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid()) << "Failed to load " << test.description;

            if (mesh_result.is_valid()) {
                // Try to process the loaded mesh
                engine::SlicingParameters slice_params;
                slice_params.layer_height = 0.2;
                auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);

                // Should succeed for supported formats
                EXPECT_TRUE(slice_result.is_valid) << "Failed to slice " << test.description;
            }
        }
    }
}

// Test different material configurations
TURBOSNAIL_TEST_F(EndToEndPipelineTest, Different_Material_Configurations) {
    std::vector<std::string> materials = {"PLA", "ABS", "PETG", "TPU"};
    std::string test_mesh = cube_stl_path_;

    io::LoadingParameters load_params;
    auto mesh_result = loader_->load_model(test_mesh, load_params);
    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    for (const auto& material : materials) {
        // Configure for material
        config::PrintConfig material_config;
        material_config.layer_height = 0.2;
        material_config.material_name = material;

        // Apply material-specific settings
        if (material == "PLA") {
            material_config.nozzle_temperature = 200.0;
            material_config.bed_temperature = 60.0;
            material_config.print_speed = 60.0;
        } else if (material == "ABS") {
            material_config.nozzle_temperature = 240.0;
            material_config.bed_temperature = 100.0;
            material_config.print_speed = 50.0;
        } else if (material == "PETG") {
            material_config.nozzle_temperature = 230.0;
            material_config.bed_temperature = 80.0;
            material_config.print_speed = 55.0;
        } else if (material == "TPU") {
            material_config.nozzle_temperature = 220.0;
            material_config.bed_temperature = 50.0;
            material_config.print_speed = 30.0;  // Slower for flexible material
        }

        // Slice with material settings
        engine::SlicingParameters slice_params = config::convert_to_slicing_params(material_config);
        auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
        TURBOSNAIL_ASSERT_SUCCESS(slice_result.is_valid);

        // Generate G-code
        output::GCodeGenerationParameters gcode_params = config::convert_to_gcode_params(material_config);
        auto gcode_result = gcode_gen_->generate_gcode(slice_result.layers, gcode_params);
        TURBOSNAIL_ASSERT_SUCCESS(gcode_result.is_valid);

        // Verify material-specific settings are reflected in G-code
        std::string output_file = temp_dir_->get_path(material + "_output.gcode");
        gcode_gen_->save_gcode(gcode_result.gcode, output_file);

        // Check for temperature settings in G-code
        std::ifstream file(output_file);
        std::string content((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());

        // Should contain temperature commands
        EXPECT_NE(content.find("M104"), std::string::npos) << "No nozzle temperature found for " << material;
        EXPECT_NE(content.find("M140"), std::string::npos) << "No bed temperature found for " << material;
    }
}

// Test quality level variations
TURBOSNAIL_TEST_F(EndToEndPipelineTest, Quality_Level_Variations) {
    std::vector<std::pair<std::string, double>> quality_levels = {
        {"Draft", 0.3},
        {"Standard", 0.2},
        {"Fine", 0.1},
        {"Ultra Fine", 0.05}
    };

    io::LoadingParameters load_params;
    auto mesh_result = loader_->load_model(sphere_stl_path_, load_params);
    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    std::vector<double> print_times;
    std::vector<size_t> gcode_lines;

    for (const auto& quality : quality_levels) {
        config::PrintConfig quality_config;
        quality_config.layer_height = quality.second;
        quality_config.wall_thickness = 0.8;
        quality_config.infill_density = 20.0;
        quality_config.print_speed = 60.0;

        // Slice with quality settings
        engine::SlicingParameters slice_params = config::convert_to_slicing_params(quality_config);
        auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
        TURBOSNAIL_ASSERT_SUCCESS(slice_result.is_valid);

        // Generate G-code
        output::GCodeGenerationParameters gcode_params = config::convert_to_gcode_params(quality_config);
        auto gcode_result = gcode_gen_->generate_gcode(slice_result.layers, gcode_params);
        TURBOSNAIL_ASSERT_SUCCESS(gcode_result.is_valid);

        print_times.push_back(gcode_result.estimated_print_time_seconds);
        gcode_lines.push_back(gcode_result.gcode_lines);

        // Higher quality should take longer and produce more G-code
        std::cout << quality.first << ": " << gcode_result.estimated_print_time_seconds
                  << "s, " << gcode_result.gcode_lines << " lines\n";
    }

    // Verify that higher quality produces more G-code lines
    for (size_t i = 1; i < gcode_lines.size(); ++i) {
        EXPECT_GE(gcode_lines[i], gcode_lines[i-1])
            << "Higher quality should produce more G-code lines";
    }
}

// Test error handling and recovery
TURBOSNAIL_TEST_F(EndToEndPipelineTest, Error_Handling_and_Recovery) {
    // Test with invalid mesh file
    io::LoadingParameters load_params;
    auto invalid_result = loader_->load_model("nonexistent_file.stl", load_params);
    EXPECT_FALSE(invalid_result.is_valid());
    EXPECT_FALSE(invalid_result.error_message.empty());

    // Test with corrupt mesh
    std::string corrupt_file = temp_dir_->get_path("corrupt.stl");
    create_corrupt_stl(corrupt_file);

    auto corrupt_result = loader_->load_model(corrupt_file, load_params);
    EXPECT_FALSE(corrupt_result.is_valid());

    // Test with invalid slicing parameters
    io::LoadingParameters valid_load_params;
    auto valid_mesh_result = loader_->load_model(cube_stl_path_, valid_load_params);
    TURBOSNAIL_ASSERT_SUCCESS(valid_mesh_result.is_valid());

    engine::SlicingParameters invalid_slice_params;
    invalid_slice_params.layer_height = -0.1;  // Invalid negative height

    auto invalid_slice_result = slicer_->slice_mesh(valid_mesh_result.mesh, invalid_slice_params);
    EXPECT_FALSE(invalid_slice_result.is_valid);

    // Test mesh repair functionality
    auto repair_result = slicer_->repair_mesh(valid_mesh_result.mesh);
    EXPECT_TRUE(repair_result.success);
}

// Test performance with complex geometry
TURBOSNAIL_TEST_F(EndToEndPipelineTest, Complex_Geometry_Performance) {
    // Load complex mesh
    io::LoadingParameters load_params;
    auto mesh_result = loader_->load_model(complex_stl_path_, load_params);
    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    std::cout << "Complex mesh has " << mesh_result.mesh.triangles.size() << " triangles\n";

    // Measure performance
    auto start_time = std::chrono::high_resolution_clock::now();

    // Slice complex mesh
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;
    slice_params.wall_thickness = 0.8;
    slice_params.infill_density = 20.0;

    auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
    TURBOSNAIL_ASSERT_SUCCESS(slice_result.is_valid);

    // Generate G-code
    output::GCodeGenerationParameters gcode_params;
    gcode_params.layer_height = 0.2;
    gcode_params.wall_thickness = 0.8;

    auto gcode_result = gcode_gen_->generate_gcode(slice_result.layers, gcode_params);
    TURBOSNAIL_ASSERT_SUCCESS(gcode_result.is_valid);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Performance should be reasonable for the mesh size
    EXPECT_LT(duration.count(), 10000) << "Complex mesh processing took too long: " << duration.count() << "ms";

    std::cout << "Complex mesh processed in " << duration.count() << "ms\n";
    std::cout << "Generated " << gcode_result.gcode_lines << " G-code lines\n";
}

// Test full application integration
TURBOSNAIL_TEST_F(EndToEndPipelineTest, Full_Application_Integration) {
    // Test the complete application workflow
    application::SlicerApp app;

    // Initialize application
    bool initialized = app.initialize();
    EXPECT_TRUE(initialized);

    // Load configuration
    config::PrintConfig app_config;
    app_config.layer_height = 0.2;
    app_config.wall_thickness = 0.8;
    app_config.infill_density = 20.0;
    app_config.print_speed = 60.0;
    app_config.material_name = "PLA";

    app.set_config(app_config);

    // Process file through application
    std::string input_file = cube_stl_path_;
    std::string output_file = temp_dir_->get_path("app_output.gcode");

    auto result = app.process_file(input_file, output_file);
    EXPECT_TRUE(result.success);

    // Verify output
    EXPECT_TRUE(std::filesystem::exists(output_file));
    EXPECT_GT(std::filesystem::file_size(output_file), 1000);

    // Check if G-code is valid
    bool gcode_valid = validate_gcode_file(output_file);
    EXPECT_TRUE(gcode_valid) << "Generated G-code should be valid";

    // Cleanup
    app.cleanup();
}

// Test configuration persistence
TURBOSNAIL_TEST_F(EndToEndPipelineTest, Configuration_Persistence) {
    // Create configuration
    config::PrintConfig test_config;
    test_config.layer_height = 0.15;
    test_config.wall_thickness = 1.2;
    test_config.infill_density = 35.0;
    test_config.print_speed = 45.0;
    test_config.nozzle_temperature = 210.0;
    test_config.bed_temperature = 65.0;
    test_config.material_name = "Custom PLA";
    test_config.quality_preset = "Fine";

    // Save configuration
    std::string config_file = temp_dir_->get_path("test_config.json");
    bool saved = config::save_config(test_config, config_file);
    EXPECT_TRUE(saved);
    EXPECT_TRUE(std::filesystem::exists(config_file));

    // Load configuration
    config::PrintConfig loaded_config;
    bool loaded = config::load_config(loaded_config, config_file);
    EXPECT_TRUE(loaded);

    // Verify loaded configuration matches saved
    EXPECT_NEAR(loaded_config.layer_height, test_config.layer_height, 1e-6);
    EXPECT_NEAR(loaded_config.wall_thickness, test_config.wall_thickness, 1e-6);
    EXPECT_NEAR(loaded_config.infill_density, test_config.infill_density, 1e-6);
    EXPECT_NEAR(loaded_config.print_speed, test_config.print_speed, 1e-6);
    EXPECT_NEAR(loaded_config.nozzle_temperature, test_config.nozzle_temperature, 1e-6);
    EXPECT_NEAR(loaded_config.bed_temperature, test_config.bed_temperature, 1e-6);
    EXPECT_EQ(loaded_config.material_name, test_config.material_name);
    EXPECT_EQ(loaded_config.quality_preset, test_config.quality_preset);

    // Use loaded configuration in pipeline
    io::LoadingParameters load_params;
    auto mesh_result = loader_->load_model(cube_stl_path_, load_params);
    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters slice_params = config::convert_to_slicing_params(loaded_config);
    auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
    TURBOSNAIL_ASSERT_SUCCESS(slice_result.is_valid);

    output::GCodeGenerationParameters gcode_params = config::convert_to_gcode_params(loaded_config);
    auto gcode_result = gcode_gen_->generate_gcode(slice_result.layers, gcode_params);
    TURBOSNAIL_ASSERT_SUCCESS(gcode_result.is_valid);
}

// Helper methods for test mesh generation
void EndToEndPipelineTest::create_cube_stl(const std::string& filename, double size) {
    // Generate a simple cube STL file
    std::ofstream out(filename, std::ios::binary);

    // STL header
    char header[80] = {0};
    strcpy(header, "Test Cube STL File");
    out.write(header, 80);

    // Number of triangles (12 for a cube)
    uint32_t num_triangles = 12;
    out.write(reinterpret_cast<const char*>(&num_triangles), sizeof(num_triangles));

    // Cube vertices
    double half = size / 2.0;
    std::vector<std::array<double, 3>> vertices = {
        {-half, -half, -half}, {half, -half, -half}, {half, half, -half},
        {-half, half, -half}, {-half, -half, half}, {half, -half, half},
        {half, half, half}, {-half, half, half}
    };

    // Cube faces (12 triangles)
    std::vector<std::array<int, 3>> faces = {
        {0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7},
        {0, 1, 5}, {0, 5, 4}, {2, 3, 7}, {2, 7, 6},
        {0, 4, 7}, {0, 7, 3}, {1, 2, 6}, {1, 6, 5}
    };

    // Write triangles
    for (const auto& face : faces) {
        // Normal (can be calculated, but we'll use simple normals)
        float normal[3] = {0.0f, 0.0f, 1.0f};
        out.write(reinterpret_cast<const char*>(normal), sizeof(normal));

        // Vertices
        for (int idx : face) {
            float vertex[3] = {
                static_cast<float>(vertices[idx][0]),
                static_cast<float>(vertices[idx][1]),
                static_cast<float>(vertices[idx][2])
            };
            out.write(reinterpret_cast<const char*>(vertex), sizeof(vertex));
        }

        // Attribute byte count
        uint16_t attr_count = 0;
        out.write(reinterpret_cast<const char*>(&attr_count), sizeof(attr_count));
    }
}

void EndToEndPipelineTest::create_sphere_stl(const std::string& filename, double radius) {
    // Create a simple sphere approximation using STL format
    std::ofstream out(filename, std::ios::binary);

    // STL header
    char header[80] = {0};
    strcpy(header, "Test Sphere STL File");
    out.write(header, 80);

    // Generate sphere triangles (simplified icosphere)
    int subdivisions = 2;
    int num_triangles = 20 * std::pow(4, subdivisions);  // 20 triangles * 4^subdivisions
    uint32_t num_tris = static_cast<uint32_t>(num_triangles);
    out.write(reinterpret_cast<const char*>(&num_tris), sizeof(num_tris));

    // Generate icosphere vertices and triangles (simplified)
    // For this test, we'll create a basic octahedron
    std::vector<std::array<double, 3>> vertices = {
        {0, 0, radius}, {0, 0, -radius},
        {radius, 0, 0}, {-radius, 0, 0},
        {0, radius, 0}, {0, -radius, 0}
    };

    std::vector<std::array<int, 3>> faces = {
        {0, 2, 4}, {0, 4, 3}, {0, 3, 5}, {0, 5, 2},
        {1, 4, 2}, {1, 3, 4}, {1, 5, 3}, {1, 2, 5}
    };

    // Write triangles
    for (const auto& face : faces) {
        // Calculate normal
        auto v1 = vertices[face[1]];
        auto v2 = vertices[face[2]];
        auto v0 = vertices[face[0]];

        double normal[3] = {
            (v1[1] - v0[1]) * (v2[2] - v0[2]) - (v1[2] - v0[2]) * (v2[1] - v0[1]),
            (v1[2] - v0[2]) * (v2[0] - v0[0]) - (v1[0] - v0[0]) * (v2[2] - v0[2]),
            (v1[0] - v0[0]) * (v2[1] - v0[1]) - (v1[1] - v0[1]) * (v2[0] - v0[0])
        };

        // Normalize
        double length = std::sqrt(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
        if (length > 0) {
            normal[0] /= length;
            normal[1] /= length;
            normal[2] /= length;
        }

        float normal_f[3] = {
            static_cast<float>(normal[0]),
            static_cast<float>(normal[1]),
            static_cast<float>(normal[2])
        };
        out.write(reinterpret_cast<const char*>(normal_f), sizeof(normal_f));

        // Vertices
        for (int idx : face) {
            float vertex[3] = {
                static_cast<float>(vertices[idx][0]),
                static_cast<float>(vertices[idx][1]),
                static_cast<float>(vertices[idx][2])
            };
            out.write(reinterpret_cast<const char*>(vertex), sizeof(vertex));
        }

        // Attribute byte count
        uint16_t attr_count = 0;
        out.write(reinterpret_cast<const char*>(&attr_count), sizeof(attr_count));
    }
}

void EndToEndPipelineTest::create_complex_stl(const std::string& filename) {
    // Create a more complex mesh for testing
    std::ofstream out(filename, std::ios::binary);

    // STL header
    char header[80] = {0};
    strcpy(header, "Complex Test STL File");
    out.write(header, 80);

    // Create a more complex model with ~1000 triangles
    uint32_t num_triangles = 1000;
    out.write(reinterpret_cast<const char*>(&num_triangles), sizeof(num_triangles));

    // Generate random-looking but deterministic triangles
    std::mt19937 gen(12345);  // Fixed seed for reproducibility
    std::uniform_real_distribution<double> dist(-10.0, 10.0);

    for (uint32_t i = 0; i < num_triangles; ++i) {
        // Random normal
        float normal[3] = {
            static_cast<float>(dist(gen)),
            static_cast<float>(dist(gen)),
            static_cast<float>(dist(gen))
        };
        out.write(reinterpret_cast<const char*>(normal), sizeof(normal));

        // Random vertices
        for (int j = 0; j < 3; ++j) {
            float vertex[3] = {
                static_cast<float>(dist(gen)),
                static_cast<float>(dist(gen)),
                static_cast<float>(dist(gen))
            };
            out.write(reinterpret_cast<const char*>(vertex), sizeof(vertex));
        }

        // Attribute byte count
        uint16_t attr_count = 0;
        out.write(reinterpret_cast<const char*>(&attr_count), sizeof(attr_count));
    }
}

void EndToEndPipelineTest::create_corrupt_stl(const std::string& filename) {
    // Create a corrupt STL file for testing error handling
    std::ofstream out(filename, std::ios::binary);

    // Write incomplete/corrupt data
    char header[80] = {0};
    strcpy(header, "Corrupt STL File");
    out.write(header, 80);

    // Write wrong number of triangles
    uint32_t wrong_num = 999999;
    out.write(reinterpret_cast<const char*>(&wrong_num), sizeof(wrong_num));

    // Write incomplete triangle data
    float partial_data[10] = {1.0f, 2.0f, 3.0f};
    out.write(reinterpret_cast<const char*>(partial_data), sizeof(partial_data));

    // Don't write complete data - this creates a corrupt file
}

void EndToEndPipelineTest::create_cube_obj(const std::string& filename, double size) {
    // Create a simple OBJ file
    std::ofstream out(filename);

    out << "# Test Cube OBJ File\n";
    out << "o test_cube\n";

    double half = size / 2.0;
    // Vertices
    out << "v " << -half << " " << -half << " " << -half << "\n";
    out << "v " << half << " " << -half << " " << -half << "\n";
    out << "v " << half << " " << half << " " << -half << "\n";
    out << "v " << -half << " " << half << " " << -half << "\n";
    out << "v " << -half << " " << -half << " " << half << "\n";
    out << "v " << half << " " << -half << " " << half << "\n";
    out << "v " << half << " " << half << " " << half << "\n";
    out << "v " << -half << " " << half << " " << half << "\n";

    // Faces (using 1-based indexing)
    out << "f 1 2 3\n";
    out << "f 1 3 4\n";
    out << "f 5 6 7\n";
    out << "f 5 7 8\n";
    out << "f 1 5 8\n";
    out << "f 1 8 4\n";
    out << "f 2 6 7\n";
    out << "f 2 7 3\n";
    out << "f 1 2 6\n";
    out << "f 1 6 5\n";
    out << "f 4 3 7\n";
    out << "f 4 7 8\n";
}

void EndToEndPipelineTest::create_cube_3mf(const std::string& filename, double size) {
    // Create a simple 3MF file (simplified)
    std::ofstream out(filename, std::ios::binary);

    // Write basic 3MF structure
    std::string content = R"(<?xml version="1.0" encoding="UTF-8"?>
<model xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">
  <resources>
    <object id="1" type="model">
      <mesh>
        <vertices>
          <vertex x=")" + std::to_string(-size/2) + R"(" y=")" + std::to_string(-size/2) + R"(" z=")" + std::to_string(-size/2) + R"(" />
          <vertex x=")" + std::to_string(size/2) + R"(" y=")" + std::to_string(-size/2) + R"(" z=")" + std::to_string(-size/2) + R"(" />
        </vertices>
        <triangles>
          <triangle v1="1" v2="2" v3="3" />
        </triangles>
      </mesh>
    </object>
  </resources>
  <build>
    <item objectid="1" />
  </build>
</model>)";

    out.write(content.c_str(), content.size());
}

void EndToEndPipelineTest::create_cube_ply(const std::string& filename, double size) {
    // Create a simple PLY file
    std::ofstream out(filename);

    out << "ply\n";
    out << "format ascii 1.0\n";
    out << "element vertex 8\n";
    out << "property float x\n";
    out << "property float y\n";
    out << "property float z\n";
    out << "element face 12\n";
    out << "property list uchar int vertex_indices\n";
    out << "end_header\n";

    double half = size / 2.0;
    // Vertices
    out << -half << " " << -half << " " << -half << "\n";
    out << half << " " << -half << " " << -half << "\n";
    out << half << " " << half << " " << -half << "\n";
    out << -half << " " << half << " " << -half << "\n";
    out << -half << " " << -half << " " << half << "\n";
    out << half << " " << -half << " " << half << "\n";
    out << half << " " << half << " " << half << "\n";
    out << -half << " " << half << " " << half << "\n";

    // Faces
    out << "3 0 1 2\n";
    out << "3 0 2 3\n";
    out << "3 4 5 6\n";
    out << "3 4 6 7\n";
    out << "3 0 4 7\n";
    out << "3 0 7 3\n";
    out << "3 1 5 6\n";
    out << "3 1 6 2\n";
    out << "3 0 1 5\n";
    out << "3 0 5 4\n";
    out << "3 3 2 6\n";
    out << "3 3 6 7\n";
}

bool EndToEndPipelineTest::validate_gcode_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;

    std::string line;
    bool has_start = false;
    bool has_end = false;
    int line_count = 0;

    while (std::getline(file, line)) {
        line_count++;

        // Trim whitespace
        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);

        if (line.empty() || line[0] == ';') continue;

        // Check for start/end markers
        if (line.find("G28") != std::string::npos || line.find("G1 Z") != std::string::npos) {
            has_start = true;
        }
        if (line.find("M84") != std::string::npos || line.find("G1 Z") != std::string::npos) {
            has_end = true;
        }

        // Basic G-code syntax validation
        if (line[0] != 'G' && line[0] != 'M' && line[0] != 'T') {
            return false;  // Invalid G-code line
        }
    }

    return has_start && has_end && line_count > 10;
}