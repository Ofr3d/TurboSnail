/**
 * @file test_comprehensive_file_io.cpp
 * @brief Comprehensive test suite for file I/O operations
 */

#include <gtest/gtest.h>
#include <memory>
#include <fstream>
#include <filesystem>
#include <chrono>

#include "../../../input/multi_format_loader.hpp"
#include "../../../input/mesh_loader.hpp"
#include "../../../input/mesh.hpp"
#include "../../../output/gcode_generator.hpp"
#include "../../../utils/performance_timer.hpp"

using namespace turbo_snail;

namespace {
    class ComprehensiveFileIOTest : public ::testing::Test {
    protected:
        void SetUp() override {
            // Create test directory
            test_dir_ = "test_file_io_output";
            std::filesystem::create_directories(test_dir_);

            // Initialize components
            loader_ = std::make_unique<MultiFormatLoader>();
            generator_ = std::make_unique<GCodeGenerator>();
        }

        void TearDown() override {
            // Clean up test files
            std::filesystem::remove_all(test_dir_);
        }

        std::string get_test_path(const std::string& filename) {
            return std::filesystem::path(test_dir_) / filename;
        }

        void create_test_stl_file(const std::string& filename, bool binary = true) {
            std::string path = get_test_path(filename);
            std::ofstream file(path, std::ios::binary);

            if (binary) {
                // Write binary STL header
                char header[80] = {0};
                file.write(header, 80);

                // Write triangle count (1)
                uint32_t triangle_count = 1;
                file.write(reinterpret_cast<const char*>(&triangle_count), sizeof(triangle_count));

                // Write triangle data
                float normal[3] = {0.0f, 0.0f, 1.0f};
                float v1[3] = {0.0f, 0.0f, 0.0f};
                float v2[3] = {10.0f, 0.0f, 0.0f};
                float v3[3] = {10.0f, 10.0f, 0.0f};
                uint16_t attribute = 0;

                file.write(reinterpret_cast<const char*>(normal), sizeof(normal));
                file.write(reinterpret_cast<const char*>(v1), sizeof(v1));
                file.write(reinterpret_cast<const char*>(v2), sizeof(v2));
                file.write(reinterpret_cast<const char*>(v3), sizeof(v3));
                file.write(reinterpret_cast<const char*>(&attribute), sizeof(attribute));
            } else {
                // Write ASCII STL
                file << "solid test_cube\n";
                file << "  facet normal 0.0 0.0 1.0\n";
                file << "    outer loop\n";
                file << "      vertex 0.0 0.0 0.0\n";
                file << "      vertex 10.0 0.0 0.0\n";
                file << "      vertex 10.0 10.0 0.0\n";
                file << "    endloop\n";
                file << "  endfacet\n";
                file << "endsolid test_cube\n";
            }
        }

        void create_test_obj_file(const std::string& filename) {
            std::string path = get_test_path(filename);
            std::ofstream file(path);

            file << "# Test cube OBJ\n";
            file << "mtllib materials.mtl\n";
            file << "o Cube\n";
            file << "v 0.0 0.0 0.0\n";
            file << "v 10.0 0.0 0.0\n";
            file << "v 10.0 10.0 0.0\n";
            file << "v 0.0 10.0 0.0\n";
            file << "v 0.0 0.0 10.0\n";
            file << "v 10.0 0.0 10.0\n";
            file << "v 10.0 10.0 10.0\n";
            file << "v 0.0 10.0 10.0\n";
            file << "vt 0.0 0.0\n";
            file << "vt 1.0 0.0\n";
            file << "vt 1.0 1.0\n";
            file << "vt 0.0 1.0\n";
            file << "vn 0.0 0.0 1.0\n";
            file << "usemtl Material\n";
            file << "s off\n";
            file << "f 1/1/1 2/2/1 3/3/1 4/4/1\n";
            file << "f 5/1/1 6/2/1 7/3/1 8/4/1\n";
            file << "f 1/1/1 2/2/1 6/3/1 5/4/1\n";
            file << "f 2/1/1 3/2/1 7/3/1 6/4/1\n";
            file << "f 3/1/1 4/2/1 8/3/1 7/4/1\n";
            file << "f 4/1/1 1/2/1 5/3/1 8/4/1\n";
        }

        void create_test_3mf_file(const std::string& filename) {
            std::string path = get_test_path(filename);
            std::filesystem::create_directories(path + "_temp");

            // Create 3MF structure
            std::ofstream rels((std::filesystem::path(path + "_temp") / "_rels/.rels").string());
            rels << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
            rels << "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">\n";
            rels << "  <Relationship Target=\"/3D/3dmodel.model\" Id=\"rel0\" Type=\"http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel\"/>\n";
            rels << "</Relationships>\n";
            rels.close();

            std::ofstream model((std::filesystem::path(path + "_temp") / "3D/3dmodel.model").string());
            model << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
            model << "<model unit=\"millimeter\" xml:lang=\"en-US\" xmlns=\"http://schemas.microsoft.com/3dmanufacturing/core/2015/02\">\n";
            model << "  <resources>\n";
            model << "    <object id=\"1\" type=\"model\">\n";
            model << "      <mesh>\n";
            model << "        <vertices>\n";
            model << "          <vertex x=\"0\" y=\"0\" z=\"0\"/>\n";
            model << "          <vertex x=\"10\" y=\"0\" z=\"0\"/>\n";
            model << "          <vertex x=\"10\" y=\"10\" z=\"0\"/>\n";
            model << "          <vertex x=\"0\" y=\"10\" z=\"0\"/>\n";
            model << "        </vertices>\n";
            model << "        <triangles>\n";
            model << "          <triangle v1=\"0\" v2=\"1\" v3=\"2\"/>\n";
            model << "          <triangle v1=\"0\" v2=\"2\" v3=\"3\"/>\n";
            model << "        </triangles>\n";
            model << "      </mesh>\n";
            model << "    </object>\n";
            model << "  </resources>\n";
            model << "  <build>\n";
            model << "    <item objectid=\"1\" transform=\"1 0 0 0 1 0 0 0 1 0 0 0\"/>\n";
            model << "  </build>\n";
            model << "</model>\n";
            model.close();

            // Create the 3MF archive (simplified - in reality would use zip library)
            std::filesystem::rename(path + "_temp", path);
        }

        std::string test_dir_;
        std::unique_ptr<MultiFormatLoader> loader_;
        std::unique_ptr<GCodeGenerator> generator_;
    };

    // Basic file loading tests
    TEST_F(ComprehensiveFileIOTest, LoadBinarySTL) {
        create_test_stl_file("test_binary.stl", true);

        PerformanceTimer timer;
        timer.start();

        auto mesh = loader_->load_file(get_test_path("test_binary.stl"));

        timer.stop();

        ASSERT_NE(mesh, nullptr);
        EXPECT_EQ(mesh->get_vertex_count(), 3);
        EXPECT_EQ(mesh->get_face_count(), 1);

        std::cout << "Binary STL loading time: " << timer.get_duration().count() << "ms\n";
    }

    TEST_F(ComprehensiveFileIOTest, LoadASCIISTL) {
        create_test_stl_file("test_ascii.stl", false);

        auto mesh = loader_->load_file(get_test_path("test_ascii.stl"));

        ASSERT_NE(mesh, nullptr);
        EXPECT_EQ(mesh->get_vertex_count(), 3);
        EXPECT_EQ(mesh->get_face_count(), 1);
    }

    TEST_F(ComprehensiveFileIOTest, LoadOBJ) {
        create_test_obj_file("test.obj");

        auto mesh = loader_->load_file(get_test_path("test.obj"));

        ASSERT_NE(mesh, nullptr);
        EXPECT_EQ(mesh->get_vertex_count(), 8);
        EXPECT_EQ(mesh->get_face_count(), 6);
    }

    TEST_F(ComprehensiveFileIOTest, AutoDetectFormat) {
        create_test_stl_file("test.stl", true);
        create_test_obj_file("test.obj");

        auto stl_mesh = loader_->load_file(get_test_path("test.stl"));
        auto obj_mesh = loader_->load_file(get_test_path("test.obj"));

        ASSERT_NE(stl_mesh, nullptr);
        ASSERT_NE(obj_mesh, nullptr);

        EXPECT_EQ(stl_mesh->get_face_count(), 1);
        EXPECT_EQ(obj_mesh->get_face_count(), 6);
    }

    // Error handling tests
    TEST_F(ComprehensiveFileIOTest, NonexistentFile) {
        auto mesh = loader_->load_file(get_test_path("nonexistent.stl"));

        EXPECT_EQ(mesh, nullptr);
    }

    TEST_F(ComprehensiveFileIOTest, CorruptedFile) {
        std::string path = get_test_path("corrupted.stl");
        std::ofstream file(path);
        file << "This is not a valid STL file";
        file.close();

        auto mesh = loader_->load_file(path);

        EXPECT_EQ(mesh, nullptr);
    }

    TEST_F(ComprehensiveFileIOTest, EmptyFile) {
        std::string path = get_test_path("empty.stl");
        std::ofstream file(path);
        file.close();

        auto mesh = loader_->load_file(path);

        EXPECT_EQ(mesh, nullptr);
    }

    // Large file handling tests
    TEST_F(ComprehensiveFileIOTest, LargeFileHandling) {
        std::string path = get_test_path("large.stl");
        std::ofstream file(path, std::ios::binary);

        // Write STL header
        char header[80] = {0};
        file.write(header, 80);

        // Write many triangles
        uint32_t triangle_count = 100000;
        file.write(reinterpret_cast<const char*>(&triangle_count), sizeof(triangle_count));

        for (uint32_t i = 0; i < triangle_count; ++i) {
            float normal[3] = {0.0f, 0.0f, 1.0f};
            float v1[3] = {0.0f, 0.0f, 0.0f};
            float v2[3] = {10.0f, 0.0f, 0.0f};
            float v3[3] = {10.0f, 10.0f, 0.0f};
            uint16_t attribute = 0;

            file.write(reinterpret_cast<const char*>(normal), sizeof(normal));
            file.write(reinterpret_cast<const char*>(v1), sizeof(v1));
            file.write(reinterpret_cast<const char*>(v2), sizeof(v2));
            file.write(reinterpret_cast<const char*>(v3), sizeof(v3));
            file.write(reinterpret_cast<const char*>(&attribute), sizeof(attribute));
        }

        file.close();

        PerformanceTimer timer;
        timer.start();

        auto mesh = loader_->load_file(path);

        timer.stop();

        ASSERT_NE(mesh, nullptr);
        EXPECT_EQ(mesh->get_vertex_count(), triangle_count * 3);
        EXPECT_EQ(mesh->get_face_count(), triangle_count);

        std::cout << "Large file (" << triangle_count << " triangles) loading time: "
                  << timer.get_duration().count() << "ms\n";

        // Should load within reasonable time
        EXPECT_LT(timer.get_duration(), std::chrono::milliseconds(5000));
    }

    // Memory management tests
    TEST_F(ComprehensiveFileIOTest, MemoryLeakDetection) {
        size_t initial_memory = get_current_memory_usage();

        for (int i = 0; i < 100; ++i) {
            create_test_stl_file("memory_test_" + std::to_string(i) + ".stl");
            auto mesh = loader_->load_file(get_test_path("memory_test_" + std::to_string(i) + ".stl"));
            // mesh should be automatically cleaned up
        }

        size_t final_memory = get_current_memory_usage();
        size_t memory_increase = final_memory - initial_memory;

        EXPECT_LT(memory_increase, 50 * 1024 * 1024); // 50MB limit
    }

    // Performance benchmarking
    TEST_F(ComprehensiveFileIOTest, PerformanceBenchmark) {
        std::vector<std::pair<std::string, size_t>> test_cases = {
            {"small.stl", 1000},
            {"medium.stl", 10000},
            {"large.stl", 100000}
        };

        for (const auto& test_case : test_cases) {
            std::string path = get_test_path(test_case.first);
            create_large_stl_file(path, test_case.second);

            PerformanceTimer timer;
            timer.start();

            auto mesh = loader_->load_file(path);

            timer.stop();

            ASSERT_NE(mesh, nullptr);
            EXPECT_EQ(mesh->get_face_count(), test_case.second);

            std::cout << test_case.first << " (" << test_case.second << " faces): "
                      << timer.get_duration().count() << "ms, "
                      << mesh->get_vertex_count() << " vertices\n";
        }
    }

    // Thread safety tests
    TEST_F(ComprehensiveFileIOTest, ConcurrentFileLoading) {
        const int thread_count = 4;
        const int files_per_thread = 5;

        std::vector<std::thread> threads;
        std::vector<std::shared_ptr<Mesh>> results(thread_count * files_per_thread);

        auto worker = [&](int thread_id) {
            for (int i = 0; i < files_per_thread; ++i) {
                std::string filename = "concurrent_test_" + std::to_string(thread_id) + "_" + std::to_string(i) + ".stl";
                create_test_stl_file(filename);

                auto mesh = loader_->load_file(get_test_path(filename));
                results[thread_id * files_per_thread + i] = mesh;

                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        };

        // Start threads
        for (int i = 0; i < thread_count; ++i) {
            threads.emplace_back(worker, i);
        }

        // Wait for completion
        for (auto& thread : threads) {
            thread.join();
        }

        // Verify all results
        for (const auto& mesh : results) {
            ASSERT_NE(mesh, nullptr);
            EXPECT_EQ(mesh->get_face_count(), 1);
        }
    }

    // File format validation tests
    TEST_F(ComprehensiveFileIOTest, FormatValidation) {
        // Test various STL format edge cases
        std::vector<std::string> test_files = {
            "valid_binary.stl",
            "valid_ascii.stl",
            "invalid_binary.stl",
            "invalid_ascii.stl",
            "partial.stl"
        };

        // Create valid files
        create_test_stl_file("valid_binary.stl", true);
        create_test_stl_file("valid_ascii.stl", false);

        // Create invalid files
        create_invalid_stl_files();

        std::vector<bool> expected_success = {true, true, false, false, false};
        std::vector<bool> actual_results;

        for (const auto& filename : test_files) {
            auto mesh = loader_->load_file(get_test_path(filename));
            actual_results.push_back(mesh != nullptr);
        }

        EXPECT_EQ(actual_results, expected_success);
    }

    // G-code generation tests
    TEST_F(ComprehensiveFileIOTest, GCodeGeneration) {
        create_test_stl_file("gcode_test.stl");
        auto mesh = loader_->load_file(get_test_path("gcode_test.stl"));

        ASSERT_NE(mesh, nullptr);

        GCodeConfig config;
        config.layer_height = 0.2;
        config.print_speed = 50.0;
        config.travel_speed = 150.0;
        config.extrusion_width = 0.4;
        config.nozzle_temperature = 200.0;
        config.bed_temperature = 60.0;

        std::string gcode = generator_->generate_gcode(mesh, config);

        EXPECT_FALSE(gcode.empty());
        EXPECT_TRUE(gcode.find("G1") != std::string::npos); // Should contain movement commands
        EXPECT_TRUE(gcode.find("M104") != std::string::npos || // Temperature command
                   gcode.find("M140") != std::string::npos);
    }

    TEST_F(ComprehensiveFileIOTest, GCodeFileOutput) {
        create_test_stl_file("gcode_output_test.stl");
        auto mesh = loader_->load_file(get_test_path("gcode_output_test.stl"));

        ASSERT_NE(mesh, nullptr);

        GCodeConfig config;
        config.layer_height = 0.2;
        config.print_speed = 50.0;

        std::string output_path = get_test_path("output.gcode");
        bool success = generator_->generate_gcode_file(mesh, config, output_path);

        EXPECT_TRUE(success);
        EXPECT_TRUE(std::filesystem::exists(output_path));

        // Verify file content
        std::ifstream file(output_path);
        std::string content((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());

        EXPECT_FALSE(content.empty());
        EXPECT_TRUE(content.find("G1") != std::string::npos);
    }

    // Batch processing tests
    TEST_F(ComprehensiveFileIOTest, BatchProcessing) {
        std::vector<std::string> input_files;
        std::vector<std::string> output_files;

        // Create multiple test files
        for (int i = 0; i < 5; ++i) {
            std::string input_file = "batch_input_" + std::to_string(i) + ".stl";
            std::string output_file = "batch_output_" + std::to_string(i) + ".gcode";

            create_test_stl_file(input_file);
            input_files.push_back(get_test_path(input_file));
            output_files.push_back(get_test_path(output_file));
        }

        PerformanceTimer timer;
        timer.start();

        // Process all files
        for (size_t i = 0; i < input_files.size(); ++i) {
            auto mesh = loader_->load_file(input_files[i]);
            ASSERT_NE(mesh, nullptr);

            GCodeConfig config;
            config.layer_height = 0.2;
            config.print_speed = 50.0;

            bool success = generator_->generate_gcode_file(mesh, config, output_files[i]);
            EXPECT_TRUE(success);
            EXPECT_TRUE(std::filesystem::exists(output_files[i]));
        }

        timer.stop();

        std::cout << "Batch processing time: " << timer.get_duration().count() << "ms\n";
    }

    // File format conversion tests
    TEST_F(ComprehensiveFileIOTest, FormatConversion) {
        create_test_stl_file("convert_test.stl");
        auto mesh = loader_->load_file(get_test_path("convert_test.stl"));

        ASSERT_NE(mesh, nullptr);

        // Test converting to different formats
        std::vector<std::string> output_formats = {".obj", ".ply", ".stl"};

        for (const auto& format : output_formats) {
            std::string output_path = get_test_path("converted" + format);

            bool success = save_mesh_as_format(mesh, output_path, format);
            if (success) {
                EXPECT_TRUE(std::filesystem::exists(output_path));

                // Verify we can load it back
                auto loaded_mesh = loader_->load_file(output_path);
                EXPECT_NE(loaded_mesh, nullptr);
            }
        }
    }

    // Helper functions
    void create_large_stl_file(const std::string& path, size_t triangle_count) {
        std::ofstream file(path, std::ios::binary);

        // Write STL header
        char header[80] = {0};
        file.write(header, 80);

        // Write triangle count
        uint32_t count = static_cast<uint32_t>(triangle_count);
        file.write(reinterpret_cast<const char*>(&count), sizeof(count));

        // Write triangle data
        for (size_t i = 0; i < triangle_count; ++i) {
            float normal[3] = {0.0f, 0.0f, 1.0f};
            float v1[3] = {
                static_cast<float>(i * 0.1f),
                static_cast<float>(i * 0.1f),
                0.0f
            };
            float v2[3] = {
                static_cast<float>(i * 0.1f + 10.0f),
                static_cast<float>(i * 0.1f),
                0.0f
            };
            float v3[3] = {
                static_cast<float>(i * 0.1f + 10.0f),
                static_cast<float>(i * 0.1f + 10.0f),
                0.0f
            };
            uint16_t attribute = 0;

            file.write(reinterpret_cast<const char*>(normal), sizeof(normal));
            file.write(reinterpret_cast<const char*>(v1), sizeof(v1));
            file.write(reinterpret_cast<const char*>(v2), sizeof(v2));
            file.write(reinterpret_cast<const char*>(v3), sizeof(v3));
            file.write(reinterpret_cast<const char*>(&attribute), sizeof(attribute));
        }
    }

    void create_invalid_stl_files() {
        // Invalid binary STL (wrong triangle count)
        std::string path = get_test_path("invalid_binary.stl");
        std::ofstream file(path, std::ios::binary);
        char header[80] = {0};
        file.write(header, 80);
        uint32_t invalid_count = 0xFFFFFFFF;
        file.write(reinterpret_cast<const char*>(&invalid_count), sizeof(invalid_count));
        file.close();

        // Invalid ASCII STL (malformed)
        path = get_test_path("invalid_ascii.stl");
        file.open(path);
        file << "solid test\n";
        file << "  facet normal 0.0 0.0 1.0\n";
        file << "    outer loop\n";
        file << "      vertex 0.0 0.0 0.0\n";
        file << "      vertex 10.0 0.0 0.0\n";
        file << "    endloop\n"; // Missing vertex
        file << "  endfacet\n";
        file << "endsolid test\n";
        file.close();

        // Partial file
        path = get_test_path("partial.stl");
        file.open(path, std::ios::binary);
        file.write(header, 40); // Incomplete header
        file.close();
    }

    bool save_mesh_as_format(std::shared_ptr<Mesh> mesh, const std::string& path, const std::string& format) {
        // This is a placeholder for format conversion functionality
        // In a real implementation, this would save the mesh in different formats
        std::ofstream file(path);
        if (!file.is_open()) {
            return false;
        }

        if (format == ".obj") {
            file << "# Converted mesh\n";
            for (size_t i = 0; i < mesh->get_vertex_count(); ++i) {
                auto v = mesh->get_vertex(i);
                file << "v " << v.x << " " << v.y << " " << v.z << "\n";
            }
        } else {
            file << "# Mesh data for " << format << "\n";
        }

        return true;
    }

    size_t get_current_memory_usage() {
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            return pmc.WorkingSetSize;
        }
        return 0;
    }

} // anonymous namespace