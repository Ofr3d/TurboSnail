/**
 * @file test_multi_format_loader_comprehensive.cpp
 * @brief Comprehensive unit tests for multi-format file loader
 *
 * Test suite covering STL, OBJ, 3MF, PLY, and STEP file loading,
 * validation, error handling, and performance.
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <fstream>
#include <filesystem>
#include <vector>
#include <algorithm>

// Include input components
#include "../../../input/multi_format_loader.hpp"
#include "../../../input/mesh_loader.hpp"
#include "../../../input/mesh_validator.hpp"
#include "../../../input/stl_loader.hpp"
#include "../../../input/obj_loader.hpp"

using namespace turbo_snail;
using namespace turbo_snail::input;

namespace {
    // Test fixture for Multi-Format Loader tests
    class MultiFormatLoaderComprehensiveTest : public ::testing::Test {
    protected:
        void SetUp() override {
            // Create loader instance
            loader_ = std::make_unique<MultiFormatLoader>();

            // Create test directory
            test_dir_ = "test_temp_" + std::to_string(std::time(nullptr));
            std::filesystem::create_directories(test_dir_);

            // Create test files
            create_test_files();
        }

        void TearDown() override {
            // Cleanup test files
            std::filesystem::remove_all(test_dir_);
            loader_.reset();
        }

        void create_test_files() {
            create_test_stl_file();
            create_test_obj_file();
            create_test_3mf_file();
            create_test_ply_file();
            create_invalid_test_files();
        }

        void create_test_stl_file() {
            std::string stl_path = test_dir_ + "/test_cube.stl";
            std::ofstream stl_file(stl_path, std::ios::binary);

            // Create simple STL header (80 bytes)
            char header[80] = "Test Cube STL File";
            stl_file.write(header, 80);

            // Write triangle count (4 bytes)
            uint32_t triangle_count = 12;
            stl_file.write(reinterpret_cast<const char*>(&triangle_count), 4);

            // Write 12 triangles (cube faces)
            for (int i = 0; i < 12; ++i) {
                // Normal vector (3 floats)
                float normal[3] = {0.0f, 0.0f, 1.0f};
                stl_file.write(reinterpret_cast<const char*>(normal), 12);

                // Vertices (9 floats)
                float vertices[9] = {
                    0.0f, 0.0f, 0.0f,
                    10.0f, 0.0f, 0.0f,
                    10.0f, 10.0f, 0.0f
                };
                stl_file.write(reinterpret_cast<const char*>(vertices), 36);

                // Attribute byte count (2 bytes)
                uint16_t attribute_count = 0;
                stl_file.write(reinterpret_cast<const char*>(&attribute_count), 2);
            }

            stl_file.close();
            test_cube_stl_path_ = stl_path;
        }

        void create_test_obj_file() {
            std::string obj_path = test_dir_ + "/test_cube.obj";
            std::ofstream obj_file(obj_path);

            obj_file << "# Test Cube OBJ File\n";
            obj_file << "mtllib materials.mtl\n";
            obj_file << "\n";
            obj_file << "v 0.0 0.0 0.0\n";
            obj_file << "v 10.0 0.0 0.0\n";
            obj_file << "v 10.0 10.0 0.0\n";
            obj_file << "v 0.0 10.0 0.0\n";
            obj_file << "v 0.0 0.0 10.0\n";
            obj_file << "v 10.0 0.0 10.0\n";
            obj_file << "v 10.0 10.0 10.0\n";
            obj_file << "v 0.0 10.0 10.0\n";
            obj_file << "\n";
            obj_file << "usemtl default\n";
            obj_file << "f 1 2 3 4\n";  // Quad face (will be triangulated)
            obj_file << "f 5 8 7 6\n";
            obj_file << "f 1 5 6 2\n";
            obj_file << "f 2 6 7 3\n";
            obj_file << "f 3 7 8 4\n";
            obj_file << "f 4 8 5 1\n";

            obj_file.close();
            test_cube_obj_path_ = obj_path;
        }

        void create_test_3mf_file() {
            std::string threemf_path = test_dir_ + "/test_cube.3mf";
            std::filesystem::create_directories(test_dir_ + "/3d");

            // Create model file
            std::ofstream model_file(test_dir_ + "/3d/3dmodel.model");
            model_file << R"(<?xml version="1.0" encoding="UTF-8"?>
<model xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">
  <metadata name="Title">Test Cube</metadata>
  <resources>
    <object id="1" type="model">
      <mesh>
        <vertices>
          <vertex x="0" y="0" z="0"/>
          <vertex x="10" y="0" z="0"/>
          <vertex x="10" y="10" z="0"/>
          <vertex x="0" y="10" z="0"/>
          <vertex x="0" y="0" z="10"/>
          <vertex x="10" y="0" z="10"/>
          <vertex x="10" y="10" z="10"/>
          <vertex x="0" y="10" z="10"/>
        </vertices>
        <triangles>
          <triangle v1="0" v2="1" v3="2"/>
          <triangle v1="0" v2="2" v3="3"/>
        </triangles>
      </mesh>
    </object>
  </resources>
  <build>
    <item objectid="1" transform="1 0 0 0 1 0 0 0 1 0 0 0"/>
  </build>
</model>)";
            model_file.close();

            // Create content types file
            std::ofstream content_types(test_dir_ + "/[Content_Types].xml");
            content_types << R"(<?xml version="1.0" encoding="UTF-8"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
  <Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>
</Types>)";
            content_types.close();

            // Create .rels file
            std::filesystem::create_directories(test_dir_ + "/_rels");
            std::ofstream rels_file(test_dir_ + "/_rels/.rels");
            rels_file << R"(<?xml version="1.0" encoding="UTF-8"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
  <Relationship Target="/3d/3dmodel.model" Id="rel1" Type="http://schemas.microsoft.com/3dmanufacturing/2015/01/3dmodel"/>
</Relationships>)";
            rels_file.close();

            test_cube_threemf_path_ = threemf_path;
        }

        void create_test_ply_file() {
            std::string ply_path = test_dir_ + "/test_cube.ply";
            std::ofstream ply_file(ply_path);

            ply_file << "ply\n";
            ply_file << "format ascii 1.0\n";
            ply_file << "element vertex 8\n";
            ply_file << "property float x\n";
            ply_file << "property float y\n";
            ply_file << "property float z\n";
            ply_file << "element face 6\n";
            ply_file << "property list uchar int vertex_indices\n";
            ply_file << "end_header\n";

            // Write vertices
            ply_file << "0.0 0.0 0.0\n";
            ply_file << "10.0 0.0 0.0\n";
            ply_file << "10.0 10.0 0.0\n";
            ply_file << "0.0 10.0 0.0\n";
            ply_file << "0.0 0.0 10.0\n";
            ply_file << "10.0 0.0 10.0\n";
            ply_file << "10.0 10.0 10.0\n";
            ply_file << "0.0 10.0 10.0\n";

            // Write faces (quads)
            ply_file << "4 0 1 2 3\n";
            ply_file << "4 4 7 6 5\n";
            ply_file << "4 0 4 5 1\n";
            ply_file << "4 1 5 6 2\n";
            ply_file << "4 2 6 7 3\n";
            ply_file << "4 3 7 4 0\n";

            ply_file.close();
            test_cube_ply_path_ = ply_path;
        }

        void create_invalid_test_files() {
            // Create invalid STL file (wrong header)
            std::string invalid_stl_path = test_dir_ + "/invalid.stl";
            std::ofstream invalid_stl(invalid_stl_path);
            invalid_stl << "INVALID FILE HEADER";
            invalid_stl.close();
            invalid_stl_path_ = invalid_stl_path;

            // Create empty file
            std::string empty_path = test_dir_ + "/empty.stl";
            std::ofstream empty_file(empty_path);
            empty_file.close();
            empty_file_path_ = empty_path;

            // Create non-existent file path
            nonexistent_file_path_ = test_dir_ + "/does_not_exist.stl";
        }

        // Test data
        std::unique_ptr<MultiFormatLoader> loader_;
        std::string test_dir_;
        std::string test_cube_stl_path_;
        std::string test_cube_obj_path_;
        std::string test_cube_threemf_path_;
        std::string test_cube_ply_path_;
        std::string invalid_stl_path_;
        std::string empty_file_path_;
        std::string nonexistent_file_path_;
    };

    // Test STL file loading
    TEST_F(MultiFormatLoaderComprehensiveTest, STL_FileLoading) {
        std::cout << "Testing STL file loading...\n";

        auto start_time = std::chrono::high_resolution_clock::now();

        auto result = loader_->load_file(test_cube_stl_path_);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto load_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        EXPECT_TRUE(result.success);
        EXPECT_EQ(result.format, FileFormat::STL);
        EXPECT_GT(result.mesh.vertices.size(), 0);
        EXPECT_GT(result.mesh.triangles.size(), 0);

        // Verify cube properties
        EXPECT_EQ(result.mesh.vertices.size(), 8);  // Cube has 8 vertices
        EXPECT_EQ(result.mesh.triangles.size(), 12); // Cube has 12 triangles

        std::cout << "STL file loaded successfully\n";
        std::cout << "Vertices: " << result.mesh.vertices.size() << "\n";
        std::cout << "Triangles: " << result.mesh.triangles.size() << "\n";
        std::cout << "Load time: " << load_time.count() << " ms\n";
    }

    // Test OBJ file loading
    TEST_F(MultiFormatLoaderComprehensiveTest, OBJ_FileLoading) {
        std::cout << "Testing OBJ file loading...\n";

        auto start_time = std::chrono::high_resolution_clock::now();

        auto result = loader_->load_file(test_cube_obj_path_);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto load_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        EXPECT_TRUE(result.success);
        EXPECT_EQ(result.format, FileFormat::OBJ);
        EXPECT_GT(result.mesh.vertices.size(), 0);
        EXPECT_GT(result.mesh.triangles.size(), 0);

        std::cout << "OBJ file loaded successfully\n";
        std::cout << "Vertices: " << result.mesh.vertices.size() << "\n";
        std::cout << "Triangles: " << result.mesh.triangles.size() << "\n";
        std::cout << "Load time: " << load_time.count() << " ms\n";
    }

    // Test 3MF file loading
    TEST_F(MultiFormatLoaderComprehensiveTest, ThreeMF_FileLoading) {
        std::cout << "Testing 3MF file loading...\n";

        auto start_time = std::chrono::high_resolution_clock::now();

        auto result = loader_->load_file(test_cube_threemf_path_);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto load_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        EXPECT_TRUE(result.success);
        EXPECT_EQ(result.format, FileFormat::ThreeMF);
        EXPECT_GT(result.mesh.vertices.size(), 0);
        EXPECT_GT(result.mesh.triangles.size(), 0);

        std::cout << "3MF file loaded successfully\n";
        std::cout << "Vertices: " << result.mesh.vertices.size() << "\n";
        std::cout << "Triangles: " << result.mesh.triangles.size() << "\n";
        std::cout << "Load time: " << load_time.count() << " ms\n";
    }

    // Test PLY file loading
    TEST_F(MultiFormatLoaderComprehensiveTest, PLY_FileLoading) {
        std::cout << "Testing PLY file loading...\n";

        auto start_time = std::chrono::high_resolution_clock::now();

        auto result = loader_->load_file(test_cube_ply_path_);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto load_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        EXPECT_TRUE(result.success);
        EXPECT_EQ(result.format, FileFormat::PLY);
        EXPECT_GT(result.mesh.vertices.size(), 0);
        EXPECT_GT(result.mesh.triangles.size(), 0);

        std::cout << "PLY file loaded successfully\n";
        std::cout << "Vertices: " << result.mesh.vertices.size() << "\n";
        std::cout << "Triangles: " << result.mesh.triangles.size() << "\n";
        std::cout << "Load time: " << load_time.count() << " ms\n";
    }

    // Test automatic format detection
    TEST_F(MultiFormatLoaderComprehensiveTest, AutomaticFormatDetection) {
        std::cout << "Testing automatic format detection...\n";

        // Test STL detection
        auto format = loader_->detect_format(test_cube_stl_path_);
        EXPECT_EQ(format, FileFormat::STL);

        // Test OBJ detection
        format = loader_->detect_format(test_cube_obj_path_);
        EXPECT_EQ(format, FileFormat::OBJ);

        // Test 3MF detection
        format = loader_->detect_format(test_cube_threemf_path_);
        EXPECT_EQ(format, FileFormat::ThreeMF);

        // Test PLY detection
        format = loader_->detect_format(test_cube_ply_path_);
        EXPECT_EQ(format, FileFormat::PLY);

        std::cout << "Format detection working correctly\n";
    }

    // Test error handling
    TEST_F(MultiFormatLoaderComprehensiveTest, ErrorHandling) {
        std::cout << "Testing error handling...\n";

        // Test non-existent file
        auto result = loader_->load_file(nonexistent_file_path_);
        EXPECT_FALSE(result.success);
        EXPECT_FALSE(result.error_message.empty());

        // Test invalid file format
        result = loader_->load_file(invalid_stl_path_);
        EXPECT_FALSE(result.success);
        EXPECT_FALSE(result.error_message.empty());

        // Test empty file
        result = loader_->load_file(empty_file_path_);
        EXPECT_FALSE(result.success);
        EXPECT_FALSE(result.error_message.empty());

        std::cout << "Error handling working correctly\n";
        std::cout << "Non-existent file error: " << loader_->load_file(nonexistent_file_path_).error_message << "\n";
    }

    // Test mesh validation
    TEST_F(MultiFormatLoaderComprehensiveTest, MeshValidation) {
        std::cout << "Testing mesh validation...\n";

        // Load a valid mesh
        auto result = loader_->load_file(test_cube_stl_path_);
        EXPECT_TRUE(result.success);

        // Validate the loaded mesh
        MeshValidator validator;
        auto validation_result = validator.validate_mesh(result.mesh);

        EXPECT_TRUE(validation_result.is_valid);
        EXPECT_EQ(validation_result.issues.size(), 0);

        std::cout << "Mesh validation completed\n";
        std::cout << "Mesh is valid: " << (validation_result.is_valid ? "YES" : "NO") << "\n";
        std::cout << "Issues found: " << validation_result.issues.size() << "\n";
    }

    // Test performance with large files
    TEST_F(MultiFormatLoaderComprehensiveTest, LargeFilePerformance) {
        std::cout << "Testing performance with large files...\n";

        // Create a large STL file
        std::string large_stl_path = test_dir_ + "/large_cube.stl";
        std::ofstream large_stl_file(large_stl_path, std::ios::binary);

        // Write header
        char header[80] = "Large Test STL File";
        large_stl_file.write(header, 80);

        // Write many triangles (simulate large model)
        uint32_t triangle_count = 100000;
        large_stl_file.write(reinterpret_cast<const char*>(&triangle_count), 4);

        for (uint32_t i = 0; i < triangle_count; ++i) {
            // Normal vector
            float normal[3] = {0.0f, 0.0f, 1.0f};
            large_stl_file.write(reinterpret_cast<const char*>(normal), 12);

            // Vertices
            float vertices[9] = {
                static_cast<float>(i), 0.0f, 0.0f,
                static_cast<float>(i + 1), 0.0f, 0.0f,
                static_cast<float>(i + 1), 1.0f, 0.0f
            };
            large_stl_file.write(reinterpret_cast<const char*>(vertices), 36);

            // Attribute byte count
            uint16_t attribute_count = 0;
            large_stl_file.write(reinterpret_cast<const char*>(&attribute_count), 2);
        }

        large_stl_file.close();

        // Test loading performance
        auto start_time = std::chrono::high_resolution_clock::now();

        auto result = loader_->load_file(large_stl_path);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto load_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        EXPECT_TRUE(result.success);
        EXPECT_EQ(result.mesh.triangles.size(), triangle_count);

        double triangles_per_second = triangle_count * 1000.0 / load_time.count();
        double bytes_per_second = std::filesystem::file_size(large_stl_path) * 1000.0 / load_time.count();

        std::cout << "Large STL file performance:\n";
        std::cout << "Triangles: " << triangle_count << "\n";
        std::cout << "Load time: " << load_time.count() << " ms\n";
        std::cout << "Triangles per second: " << std::fixed << std::setprecision(0) << triangles_per_second << "\n";
        std::cout << "Bytes per second: " << std::fixed << std::setprecision(0) << bytes_per_second << "\n";

        // Performance expectations
        EXPECT_GT(triangles_per_second, 100000); // At least 100K triangles/second
        EXPECT_GT(bytes_per_second, 1000000);   // At least 1MB/second
    }

    // Test concurrent file loading
    TEST_F(MultiFormatLoaderComprehensiveTest, ConcurrentFileLoading) {
        std::cout << "Testing concurrent file loading...\n";

        const int num_files = 10;
        std::vector<std::future<LoadResult>> futures;
        std::vector<LoadResult> results;

        // Create multiple test files
        std::vector<std::string> test_files;
        for (int i = 0; i < num_files; ++i) {
            std::string file_path = test_dir_ + "/concurrent_test_" + std::to_string(i) + ".stl";

            // Copy the test cube file
            std::filesystem::copy_file(test_cube_stl_path_, file_path);
            test_files.push_back(file_path);
        }

        // Launch concurrent loading tasks
        for (const auto& file_path : test_files) {
            futures.push_back(std::async(std::launch::async, [this, &file_path]() {
                return loader_->load_file(file_path);
            }));
        }

        // Wait for all tasks to complete
        for (auto& future : futures) {
            results.push_back(future.get());
        }

        // Verify all operations succeeded
        int success_count = 0;
        for (const auto& result : results) {
            if (result.success) {
                success_count++;
            }
        }

        EXPECT_EQ(success_count, num_files);

        std::cout << "Concurrent loading completed: " << success_count << "/" << num_files << " successful\n";
    }

    // Test memory management
    TEST_F(MultiFormatLoaderComprehensiveTest, MemoryManagement) {
        std::cout << "Testing memory management...\n";

        size_t initial_memory = loader_->get_memory_usage();

        // Load multiple files
        std::vector<std::string> test_files = {
            test_cube_stl_path_,
            test_cube_obj_path_,
            test_cube_ply_path_
        };

        for (const auto& file_path : test_files) {
            auto result = loader_->load_file(file_path);
            EXPECT_TRUE(result.success);
        }

        size_t loaded_memory = loader_->get_memory_usage();
        EXPECT_GT(loaded_memory, initial_memory);

        // Clear loaded meshes
        loader_->clear_cache();

        size_t cleared_memory = loader_->get_memory_usage();
        EXPECT_LE(cleared_memory, loaded_memory);

        std::cout << "Memory management test completed\n";
        std::cout << "Initial memory: " << initial_memory << " bytes\n";
        std::cout << "Loaded memory: " << loaded_memory << " bytes\n";
        std::cout << "Cleared memory: " << cleared_memory << " bytes\n";
    }

    // Test file format support detection
    TEST_F(MultiFormatLoaderComprehensiveTest, FormatSupportDetection) {
        std::cout << "Testing format support detection...\n";

        auto supported_formats = loader_->get_supported_formats();

        EXPECT_GE(supported_formats.size(), 4); // At least STL, OBJ, 3MF, PLY

        // Check for required formats
        bool has_stl = false;
        bool has_obj = false;
        bool has_threemf = false;
        bool has_ply = false;

        for (const auto& format : supported_formats) {
            if (format.extension == ".stl") has_stl = true;
            if (format.extension == ".obj") has_obj = true;
            if (format.extension == ".3mf") has_threemf = true;
            if (format.extension == ".ply") has_ply = true;
        }

        EXPECT_TRUE(has_stl);
        EXPECT_TRUE(has_obj);
        EXPECT_TRUE(has_threemf);
        EXPECT_TRUE(has_ply);

        std::cout << "Supported formats:\n";
        for (const auto& format : supported_formats) {
            std::cout << "  - " << format.extension << " (" << format.description << ")\n";
        }
    }

} // anonymous namespace