/**
 * @file file_format_integration_test.cpp
 * @brief Integration tests for file format loading and processing
 */

#include <gtest/gtest.h>
#include <memory>
#include <fstream>
#include <filesystem>
#include "../test_helpers.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../engine/slice_engine.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../engine/algorithms/adaptive_layer_generator.hpp"
#include "../../engine/toolpath_planner.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class FileFormatIntegrationTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("file_format_test");
        loader_ = std::make_unique<io::MultiFormatLoader>();
        slicer_ = std::make_unique<engine::SliceEngine>();

        // Create test files in various formats
        create_test_files();
    }

    void TearDown() override {
        slicer_.reset();
        loader_.reset();
        temp_dir_.reset();
    }

    void create_test_files() {
        // Create test STL file
        cube_stl_ = create_simple_cube_stl(temp_dir_->get_path("cube.stl"), 20.0);
        sphere_stl_ = create_sphere_stl(temp_dir_->get_path("sphere.stl"), 10.0);

        // Create test OBJ file
        cube_obj_ = create_simple_obj(temp_dir_->get_path("cube.obj"), 15.0);
        complex_obj_ = create_complex_obj(temp_dir_->get_path("complex.obj"), 25.0);

        // Create malformed files for error testing
        create_malformed_files();
    }

    void create_malformed_files() {
        // Create invalid STL (wrong triangle count)
        invalid_stl_ = temp_dir_->create_file("invalid.stl", "invalid stl content");

        // Create incomplete OBJ
        incomplete_obj_ = temp_dir_->create_file("incomplete.obj",
            "# Incomplete OBJ file\n"
            "v 0.0 0.0 0.0\n"
            "v 1.0 0.0 0.0\n"
            "v 1.0 1.0 0.0\n"
            "# Missing vertices and faces\n");

        // Create empty files
        empty_stl_ = temp_dir_->create_file("empty.stl", "");
        empty_obj_ = temp_dir_->create_file("empty.obj", "");
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::MultiFormatLoader> loader_;
    std::unique_ptr<engine::SliceEngine> slicer_;

    std::string cube_stl_;
    std::string sphere_stl_;
    std::string cube_obj_;
    std::string complex_obj_;
    std::string invalid_stl_;
    std::string incomplete_obj_;
    std::string empty_stl_;
    std::string empty_obj_;

    struct FormatTestResult {
        bool success = false;
        std::string format;
        size_t vertex_count = 0;
        size_t face_count = 0;
        double loading_time_ms = 0.0;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
    };

    FormatTestResult test_file_loading(const std::string& filename, const std::string& expected_format) {
        FormatTestResult result;
        result.format = expected_format;

        auto start_time = std::chrono::high_resolution_clock::now();

        try {
            io::LoadingParameters params;
            auto load_result = loader_->load_model(filename, params);

            if (load_result.is_valid()) {
                result.success = true;
                result.vertex_count = load_result.mesh.vertex_count;
                result.face_count = load_result.mesh.face_count;
                result.warnings = load_result.warnings;
            } else {
                result.errors = load_result.errors;
            }

        } catch (const std::exception& e) {
            result.errors.push_back(std::string("Exception: ") + e.what());
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        result.loading_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

        return result;
    }

    bool validate_mesh_geometry(const io::Mesh& mesh, double expected_size) {
        if (mesh.vertices.empty() || mesh.faces.empty()) {
            return false;
        }

        // Check bounding box
        double min_x = std::numeric_limits<double>::max();
        double max_x = -std::numeric_limits<double>::max();
        double min_y = std::numeric_limits<double>::max();
        double max_y = -std::numeric_limits<double>::max();
        double min_z = std::numeric_limits<double>::max();
        double max_z = -std::numeric_limits<double>::max();

        for (const auto& vertex : mesh.vertices) {
            min_x = std::min(min_x, vertex.x);
            max_x = std::max(max_x, vertex.x);
            min_y = std::min(min_y, vertex.y);
            max_y = std::max(max_y, vertex.y);
            min_z = std::min(min_z, vertex.z);
            max_z = std::max(max_z, vertex.z);
        }

        double size_x = max_x - min_x;
        double size_y = max_y - min_y;
        double size_z = max_z - min_z;

        return std::abs(size_x - expected_size) < 1.0 &&
               std::abs(size_y - expected_size) < 1.0 &&
               std::abs(size_z - expected_size) < 1.0;
    }
};

// Test STL file loading
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, STLFormat_CubeLoading) {
    auto result = test_file_loading(cube_stl_, "STL");

    EXPECT_TRUE(result.success) << "Should successfully load STL file";
    EXPECT_EQ(result.format, "STL");
    EXPECT_GT(result.vertex_count, 0) << "Should have vertices";
    EXPECT_GT(result.face_count, 0) << "Should have faces";
    EXPECT_GT(result.loading_time_ms, 0.0) << "Should measure loading time";
    EXPECT_TRUE(result.errors.empty()) << "Should have no errors";
}

// Test OBJ file loading
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, OBJFormat_CubeLoading) {
    auto result = test_file_loading(cube_obj_, "OBJ");

    EXPECT_TRUE(result.success) << "Should successfully load OBJ file";
    EXPECT_EQ(result.format, "OBJ");
    EXPECT_GT(result.vertex_count, 0) << "Should have vertices";
    EXPECT_GT(result.face_count, 0) << "Should have faces";
    EXPECT_GT(result.loading_time_ms, 0.0) << "Should measure loading time";
    EXPECT_TRUE(result.errors.empty()) << "Should have no errors";
}

// Test complex geometry loading
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, ComplexGeometry_Loading) {
    auto sphere_result = test_file_loading(sphere_stl_, "STL");
    auto complex_result = test_file_loading(complex_obj_, "OBJ");

    EXPECT_TRUE(sphere_result.success) << "Should load sphere successfully";
    EXPECT_TRUE(complex_result.success) << "Should load complex OBJ successfully";

    EXPECT_GT(sphere_result.vertex_count, cube_result.vertex_count)
        << "Sphere should have more vertices than cube";
    EXPECT_GT(complex_result.vertex_count, cube_result.vertex_count)
        << "Complex OBJ should have more vertices than cube";
}

// Test format detection
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, FormatDetection_Automatic) {
    // Test that format is detected from file extension
    auto stl_result = test_file_loading(cube_stl_, "STL");
    auto obj_result = test_file_loading(cube_obj_, "OBJ");

    EXPECT_TRUE(stl_result.success) << "STL format should be detected";
    EXPECT_TRUE(obj_result.success) << "OBJ format should be detected";

    // Test format detection from content (renamed files)
    std::string renamed_stl = temp_dir_->get_path("renamed_cube.obj");
    std::filesystem::copy_file(cube_stl_, renamed_stl);

    auto renamed_result = test_file_loading(renamed_stl, "STL");
    EXPECT_TRUE(renamed_result.success) << "Should detect STL format from content";
}

// Test error handling for invalid files
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, ErrorHandling_InvalidFiles) {
    auto invalid_result = test_file_loading(invalid_stl_, "STL");
    auto incomplete_result = test_file_loading(incomplete_obj_, "OBJ");

    EXPECT_FALSE(invalid_result.success) << "Should fail to load invalid STL";
    EXPECT_FALSE(incomplete_result.success) << "Should fail to load incomplete OBJ";
    EXPECT_FALSE(invalid_result.errors.empty()) << "Should have error messages";
    EXPECT_FALSE(incomplete_result.errors.empty()) << "Should have error messages";
}

// Test empty file handling
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, ErrorHandling_EmptyFiles) {
    auto empty_stl_result = test_file_loading(empty_stl_, "STL");
    auto empty_obj_result = test_file_loading(empty_obj_, "OBJ");

    EXPECT_FALSE(empty_stl_result.success) << "Should fail to load empty STL";
    EXPECT_FALSE(empty_obj_result.success) << "Should fail to load empty OBJ";
    EXPECT_FALSE(empty_stl_result.errors.empty()) << "Should have error messages";
    EXPECT_FALSE(empty_obj_result.errors.empty()) << "Should have error messages";
}

// Test mesh geometry validation
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, GeometryValidation_Cube) {
    io::LoadingParameters params;
    auto load_result = loader_->load_model(cube_stl_, params);

    EXPECT_TRUE(load_result.is_valid()) << "Should load cube successfully";
    EXPECT_TRUE(validate_mesh_geometry(load_result.mesh, 20.0)) << "Cube geometry should be valid";
}

// Test non-existent file handling
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, ErrorHandling_NonExistentFile) {
    auto result = test_file_loading("non_existent.stl", "STL");

    EXPECT_FALSE(result.success) << "Should fail to load non-existent file";
    EXPECT_FALSE(result.errors.empty()) << "Should have error messages";
}

// Test file loading performance
TURBOSNAIL_PERFORMANCE_TEST_F(FileFormatIntegrationTest, LoadingPerformance_STL, 100.0) {
    PerformanceTimer timer;
    auto result = test_file_loading(sphere_stl_, "STL");
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LoadingPerformance_STL", elapsed, 100.0);
    EXPECT_TRUE(result.success) << "Should load STL file within time limit";
}

TURBOSNAIL_PERFORMANCE_TEST_F(FileFormatIntegrationTest, LoadingPerformance_OBJ, 100.0) {
    PerformanceTimer timer;
    auto result = test_file_loading(complex_obj_, "OBJ");
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LoadingPerformance_OBJ", elapsed, 100.0);
    EXPECT_TRUE(result.success) << "Should load OBJ file within time limit";
}

// Test batch file loading
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, BatchLoading_MultipleFiles) {
    std::vector<std::string> test_files = {cube_stl_, sphere_stl_, cube_obj_, complex_obj_};
    std::vector<FormatTestResult> results;

    for (const auto& file : test_files) {
        std::string format = (file.find(".stl") != std::string::npos) ? "STL" : "OBJ";
        results.push_back(test_file_loading(file, format));
    }

    // All files should load successfully
    int success_count = 0;
    for (const auto& result : results) {
        if (result.success) success_count++;
    }

    EXPECT_EQ(success_count, test_files.size()) << "All test files should load successfully";

    // Check reasonable loading times
    for (const auto& result : results) {
        EXPECT_GT(result.loading_time_ms, 0.0) << "Should measure loading time";
        EXPECT_LT(result.loading_time_ms, 1000.0) << "Loading should be fast";
    }
}

// Test integration with slicing pipeline
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, SlicingIntegration_LoadAndSlice) {
    io::LoadingParameters params;
    auto load_result = loader_->load_model(sphere_stl_, params);

    EXPECT_TRUE(load_result.is_valid()) << "Should load model successfully";

    // Try to slice the loaded model
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;
    slice_params.nozzle_diameter = 0.4;

    auto slice_result = slicer_->slice_mesh(load_result.mesh, slice_params);

    EXPECT_TRUE(slice_result.is_valid()) << "Should slice loaded model successfully";
    EXPECT_GT(slice_result.layers.size(), 0) << "Should generate layers";
}

// Test memory usage during file loading
TURBOSNAIL_TEST_F(FileFormatIntegrationTest, MemoryUsage_LargeFiles) {
    // Create a larger test file
    std::string large_obj = create_large_complex_obj(temp_dir_->get_path("large.obj"), 50.0);

    size_t memory_before = get_current_memory_usage();
    auto result = test_file_loading(large_obj, "OBJ");
    size_t memory_after = get_current_memory_usage();

    EXPECT_TRUE(result.success) << "Should load large OBJ file";
    EXPECT_LT(memory_after - memory_before, 50 * 1024 * 1024)
        << "Memory usage should be reasonable (< 50MB)";
    EXPECT_GT(result.vertex_count, 1000) << "Should have substantial geometry";
}

// Test concurrent file loading
TURBOSNAIL_CONCURRENCY_TEST_F(FileFormatIntegrationTest, ConcurrentLoading) {
    std::vector<std::string> test_files = {cube_stl_, sphere_stl_, cube_obj_, complex_obj_};
    std::vector<std::future<FormatTestResult>> futures;

    // Launch concurrent loading operations
    for (const auto& file : test_files) {
        std::string format = (file.find(".stl") != std::string::npos) ? "STL" : "OBJ";
        futures.push_back(std::async(std::launch::async, [&]() {
            return test_file_loading(file, format);
        }));
    }

    // Wait for all to complete
    int success_count = 0;
    for (auto& future : futures) {
        auto result = future.get();
        if (result.success) success_count++;
    }

    EXPECT_EQ(success_count, test_files.size()) << "All concurrent loading operations should succeed";
}

// Helper method to create complex OBJ file
private:
    std::string create_complex_obj(const std::string& filename, double size) {
        std::ofstream file(filename);

        file << "# Complex OBJ file for testing\n";
        file << "# Generated for TurboSnail testing\n\n";

        // Create a more complex mesh with multiple components
        for (int component = 0; component < 3; ++component) {
            double offset_x = component * size * 1.5;
            double offset_y = component * size * 0.5;

            // Create vertices for a subdivided cube
            for (int x = 0; x <= 2; ++x) {
                for (int y = 0; y <= 2; ++y) {
                    for (int z = 0; z <= 2; ++z) {
                        file << "v " << (offset_x + x * size/2 - size/2) << " "
                             << (offset_y + y * size/2 - size/2) << " "
                             << (z * size/2 - size/2) << "\n";
                    }
                }
            }
        }

        file << "\n# Faces\n";
        int vertex_offset = 0;

        for (int component = 0; component < 3; ++component) {
            // Create faces for subdivided cube
            for (int x = 0; x < 2; ++x) {
                for (int y = 0; y < 2; ++y) {
                    for (int z = 0; z < 2; ++z) {
                        // Create 6 faces for each small cube
                        int base = vertex_offset + x * 9 + y * 3 + z;

                        // Front face
                        file << "f " << (base + 1) << " " << (base + 2) << " " << (base + 5) << "\n";
                        file << "f " << (base + 1) << " " << (base + 5) << " " << (base + 4) << "\n";
                        // Back face
                        file << "f " << (base + 7) << " " << (base + 8) << " " << (base + 6) << "\n";
                        file << "f " << (base + 7) << " " << (base + 6) << " " << (base + 5) << "\n";
                        // Left face
                        file << "f " << (base + 3) << " " << (base + 7) << " " << (base + 6) << "\n";
                        file << "f " << (base + 3) << " " << (base + 6) << " " << (base + 2) << "\n";
                        // Right face
                        file << "f " << (base + 1) << " " << (base + 4) << " " << (base + 8) << "\n";
                        file << "f " << (base + 1) << " " << (base + 8) << " " << (base + 5) << "\n";
                        // Top face
                        file << "f " << (base + 4) << " " << (base + 7) << " " << (base + 8) << "\n";
                        file << "f " << (base + 4) << " " << (base + 5) << " " << (base + 6) << "\n";
                        // Bottom face
                        file << "f " << (base + 1) << " " << (base + 2) << " " << (base + 3) << "\n";
                        file << "f " << (base + 1) << " " << (base + 3) << " " << (base + 0) << "\n";
                    }
                }
            }
            vertex_offset += 27; // 3x3x3 vertices per component
        }

        file.close();
        return filename;
    }

    std::string create_large_complex_obj(const std::string& filename, double size) {
        std::ofstream file(filename);

        file << "# Large complex OBJ file for stress testing\n";
        file << "# Generated for TurboSnail testing\n\n";

        // Create a very large mesh
        const int divisions = 10;
        for (int x = 0; x <= divisions; ++x) {
            for (int y = 0; y <= divisions; ++y) {
                for (int z = 0; z <= divisions; ++z) {
                    file << "v " << (x * size/divisions - size/2) << " "
                         << (y * size/divisions - size/2) << " "
                         << (z * size/divisions - size/2) << "\n";
                }
            }
        }

        file << "\n# Faces\n";

        // Create many small cubes
        for (int x = 0; x < divisions; ++x) {
            for (int y = 0; y < divisions; ++y) {
                for (int z = 0; z < divisions; ++z) {
                    int base = x * (divisions+1) * (divisions+1) + y * (divisions+1) + z;

                    // Create 12 triangular faces for each cube
                    std::vector<std::vector<int>> cube_faces = {
                        {base, base+1, base+divisions+1}, {base, base+divisions+1, base+(divisions+1)*(divisions+1)},
                        {base+1, base+2, base+divisions+2}, {base+1, base+divisions+2, base+divisions+1},
                        {base+divisions+1, base+divisions+2, base+(divisions+1)*(divisions+1)+(divisions+1)},
                        {base+divisions+1, base+(divisions+1)*(divisions+1)+(divisions+1), base+(divisions+1)*(divisions+1)}
                    };

                    for (const auto& face : cube_faces) {
                        file << "f " << (face[0] + 1) << " " << (face[1] + 1) << " " << (face[2] + 1) << "\n";
                    }
                }
            }
        }

        file.close();
        return filename;
    }
};