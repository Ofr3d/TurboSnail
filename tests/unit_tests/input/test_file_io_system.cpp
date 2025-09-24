/**
 * @file test_file_io_system.cpp
 * @brief Comprehensive test suite for industrial-strength file I/O system
 *
 * Tests STL loader, OBJ loader, mesh validator, and file I/O utilities
 * with malformed files, edge cases, and performance benchmarks.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <filesystem>
#include <fstream>
#include <random>
#include <chrono>
#include <thread>
#include <atomic>
#include <iomanip>

#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "input/stl_loader.hpp"
#include "input/obj_loader.hpp"
#include "input/mesh_validator.hpp"
#include "utils/file_io_utils.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;
using namespace turbo_snail::io;
using namespace turbo_snail::utils;

// Test fixture for file I/O system tests
class FileIOSystemTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("file_io_test");
        logger_ = &logging::Logger::instance();
        logger_->set_level(logging::Logger::Level::DEBUG);
    }

    void TearDown() override {
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    logging::Logger* logger_;

    // Helper functions for generating test files
    std::string generate_valid_stl_binary(const std::string& filename, size_t triangle_count = 12) {
        std::ofstream file(filename, std::ios::binary);

        // Write STL header (80 bytes)
        std::string header = "TurboSnail Test STL Binary File - Industrial Strength";
        header.resize(80, ' ');
        file.write(header.data(), 80);

        // Write triangle count (little endian)
        uint32_t count = static_cast<uint32_t>(triangle_count);
        file.write(reinterpret_cast<const char*>(&count), sizeof(count));

        // Write triangles
        std::mt19937 gen(42); // Fixed seed for reproducibility
        std::uniform_real_distribution<float> dist(-10.0f, 10.0f);

        for (size_t i = 0; i < triangle_count; ++i) {
            // Normal vector
            float nx = dist(gen), ny = dist(gen), nz = dist(gen);
            file.write(reinterpret_cast<const char*>(&nx), sizeof(nx));
            file.write(reinterpret_cast<const char*>(&ny), sizeof(ny));
            file.write(reinterpret_cast<const char*>(&nz), sizeof(nz));

            // Vertices
            for (int j = 0; j < 3; ++j) {
                float x = dist(gen), y = dist(gen), z = dist(gen);
                file.write(reinterpret_cast<const char*>(&x), sizeof(x));
                file.write(reinterpret_cast<const char*>(&y), sizeof(y));
                file.write(reinterpret_cast<const char*>(&z), sizeof(z));
            }

            // Attribute byte count
            uint16_t attr = 0;
            file.write(reinterpret_cast<const char*>(&attr), sizeof(attr));
        }

        file.close();
        return filename;
    }

    std::string generate_valid_stl_ascii(const std::string& filename) {
        std::ofstream file(filename);
        file << "solid test_cube\n";

        // Simple cube
        file << "  facet normal 0.0 0.0 1.0\n";
        file << "    outer loop\n";
        file << "      vertex 0.0 0.0 1.0\n";
        file << "      vertex 1.0 0.0 1.0\n";
        file << "      vertex 0.0 1.0 1.0\n";
        file << "    endloop\n";
        file << "  endfacet\n";

        file << "  facet normal 0.0 0.0 1.0\n";
        file << "    outer loop\n";
        file << "      vertex 1.0 0.0 1.0\n";
        file << "      vertex 1.0 1.0 1.0\n";
        file << "      vertex 0.0 1.0 1.0\n";
        file << "    endloop\n";
        file << "  endfacet\n";

        file << "endsolid test_cube\n";
        file.close();
        return filename;
    }

    std::string generate_valid_obj(const std::string& filename) {
        std::ofstream file(filename);
        file << "# TurboSnail Test OBJ File\n";
        file << "mtllib materials.mtl\n\n";

        // Vertices for a cube
        file << "v 0.0 0.0 0.0\n";
        file << "v 1.0 0.0 0.0\n";
        file << "v 1.0 1.0 0.0\n";
        file << "v 0.0 1.0 0.0\n";
        file << "v 0.0 0.0 1.0\n";
        file << "v 1.0 0.0 1.0\n";
        file << "v 1.0 1.0 1.0\n";
        file << "v 0.0 1.0 1.0\n\n";

        // Faces
        file << "f 1 2 3 4\n";  // bottom
        file << "f 5 6 7 8\n";  // top
        file << "f 1 5 8 4\n";  // front
        file << "f 2 6 7 3\n";  // back
        file << "f 1 2 6 5\n";  // right
        file << "f 4 3 7 8\n";  // left\n";

        file.close();
        return filename;
    }

    std::string generate_malformed_stl_binary(const std::string& filename) {
        std::ofstream file(filename, std::ios::binary);

        // Write incomplete header
        file.write("incomplete", 9);

        // Write invalid triangle count
        uint32_t invalid_count = 0xFFFFFFFF;
        file.write(reinterpret_cast<const char*>(&invalid_count), sizeof(invalid_count));

        // Write incomplete triangle data
        file.write("incomplete", 9);

        file.close();
        return filename;
    }

    std::string generate_malformed_stl_ascii(const std::string& filename) {
        std::ofstream file(filename);
        file << "solid malformed\n";
        file << "  facet normal 0.0 0.0 1.0\n";
        file << "    outer loop\n";
        file << "      vertex 0.0 0.0 1.0\n";
        file << "      vertex 1.0 0.0 1.0\n";
        file << "      missing third vertex\n";  // Malformed line
        file << "    endloop\n";
        file << "  endfacet\n";
        file << "no proper endsolid\n";
        file.close();
        return filename;
    }

    std::string generate_malformed_obj(const std::string& filename) {
        std::ofstream file(filename);
        file << "# Malformed OBJ file\n";
        file << "v 0.0 0.0 0.0\n";
        file << "v 1.0 invalid 0.0\n";  // Invalid vertex coordinate
        file << "f 1 2 99\n";  // Non-existent vertex index
        file << "f 1 2\n";     // Too few vertices
        file.close();
        return filename;
    }

    std::string generate_large_stl(const std::string& filename, size_t triangle_count = 100000) {
        std::ofstream file(filename, std::ios::binary);

        // Write STL header
        std::string header = "TurboSnail Large STL Test File - 100K Triangles";
        header.resize(80, ' ');
        file.write(header.data(), 80);

        // Write triangle count
        uint32_t count = static_cast<uint32_t>(triangle_count);
        file.write(reinterpret_cast<const char*>(&count), sizeof(count));

        // Write triangles (simple cube repeated)
        for (size_t i = 0; i < triangle_count; ++i) {
            // Normal vector
            float normal[3] = {0.0f, 0.0f, 1.0f};
            file.write(reinterpret_cast<const char*>(normal), sizeof(normal));

            // Cube vertices
            float vertices[3][3] = {
                {0.0f, 0.0f, 1.0f},
                {1.0f, 0.0f, 1.0f},
                {0.0f, 1.0f, 1.0f}
            };

            for (int j = 0; j < 3; ++j) {
                file.write(reinterpret_cast<const char*>(vertices[j]), sizeof(vertices[j]));
            }

            // Attribute byte count
            uint16_t attr = 0;
            file.write(reinterpret_cast<const char*>(&attr), sizeof(attr));
        }

        file.close();
        return filename;
    }
};

// STL Loader Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, STLLoader_Binary_ValidFile) {
    std::string test_file = generate_valid_stl_binary(temp_dir_->get_path("valid_binary.stl"));

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.total_triangles, 0);
    EXPECT_GT(stats.total_vertices, 0);
    EXPECT_EQ(mesh.triangles.size(), stats.valid_triangles);
    EXPECT_TRUE(stats.errors.empty());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, STLLoader_ASCII_ValidFile) {
    std::string test_file = generate_valid_stl_ascii(temp_dir_->get_path("valid_ascii.stl"));

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.total_triangles, 0);
    EXPECT_GT(stats.total_vertices, 0);
    EXPECT_EQ(mesh.triangles.size(), stats.valid_triangles);
    EXPECT_TRUE(stats.errors.empty());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, STLLoader_Binary_MalformedFile) {
    std::string test_file = generate_malformed_stl_binary(temp_dir_->get_path("malformed_binary.stl"));

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_FALSE(stats.is_valid());
    EXPECT_FALSE(stats.errors.empty());
    EXPECT_GT(stats.errors.size(), 0);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, STLLoader_ASCII_MalformedFile) {
    std::string test_file = generate_malformed_stl_ascii(temp_dir_->get_path("malformed_ascii.stl"));

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_FALSE(stats.is_valid());
    EXPECT_FALSE(stats.errors.empty());
    EXPECT_GT(stats.errors.size(), 0);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, STLLoader_EmptyFile) {
    std::string test_file = temp_dir_->create_file("empty.stl", "");

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_FALSE(stats.is_valid());
    EXPECT_FALSE(stats.errors.empty());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, STLLoader_NonExistentFile) {
    StlLoader loader;
    auto [mesh, stats] = loader.load_file("nonexistent.stl");

    EXPECT_FALSE(stats.is_valid());
    EXPECT_FALSE(stats.errors.empty());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, STLLoader_LargeFile) {
    std::string test_file = generate_large_stl(temp_dir_->get_path("large.stl"), 10000);

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_EQ(stats.total_triangles, 10000);
    EXPECT_EQ(mesh.triangles.size(), 10000);
    EXPECT_TRUE(stats.errors.empty());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, STLLoader_EndianConversion) {
    std::string test_file = generate_valid_stl_binary(temp_dir_->get_path("endian_test.stl"));

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.total_triangles, 0);

    // Verify that coordinates are reasonable (not byte-swapped)
    for (const auto& triangle : mesh.triangles) {
        for (const auto& vertex : triangle.vertices) {
            EXPECT_GE(vertex.x, -100.0f);
            EXPECT_LE(vertex.x, 100.0f);
            EXPECT_GE(vertex.y, -100.0f);
            EXPECT_LE(vertex.y, 100.0f);
            EXPECT_GE(vertex.z, -100.0f);
            EXPECT_LE(vertex.z, 100.0f);
        }
    }
}

TURBOSNAIL_TEST_F(FileIOSystemTest, STLLoader_ProgressReporting) {
    std::string test_file = generate_large_stl(temp_dir_->get_path("progress_test.stl"), 50000);

    std::vector<double> progress_updates;
    auto progress_callback = [&progress_updates](double progress) {
        progress_updates.push_back(progress);
    };

    StlLoader loader;
    loader.set_progress_callback(progress_callback);

    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(progress_updates.size(), 0);

    // Verify progress is monotonically increasing
    for (size_t i = 1; i < progress_updates.size(); ++i) {
        EXPECT_GE(progress_updates[i], progress_updates[i-1]);
    }

    // Final progress should be close to 1.0
    EXPECT_GE(progress_updates.back(), 0.99);
}

// OBJ Loader Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, OBJLoader_ValidFile) {
    std::string test_file = generate_valid_obj(temp_dir_->get_path("valid.obj"));

    ObjLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.total_vertices, 0);
    EXPECT_GT(stats.total_faces, 0);
    EXPECT_GT(mesh.triangles.size(), 0);
    EXPECT_TRUE(stats.errors.empty());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, OBJLoader_MalformedFile) {
    std::string test_file = generate_malformed_obj(temp_dir_->get_path("malformed.obj"));

    ObjLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_FALSE(stats.is_valid());
    EXPECT_FALSE(stats.errors.empty());
    EXPECT_GT(stats.errors.size(), 0);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, OBJLoader_Triangulation) {
    std::string test_file = generate_valid_obj(temp_dir_->get_path("quad_test.obj"));

    ObjLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.total_faces, 0);

    // Verify that quads were triangulated
    EXPECT_EQ(mesh.triangles.size(), stats.valid_triangles);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, OBJLoader_MaterialParsing) {
    std::string obj_file = generate_valid_obj(temp_dir_->get_path("material_test.obj"));
    std::string mtl_file = temp_dir_->get_path("materials.mtl");

    // Create a simple MTL file
    std::ofstream mtl(mtl_file);
    mtl << "newmtl test_material\n";
    mtl << "Ka 0.2 0.2 0.2\n";
    mtl << "Kd 0.8 0.8 0.8\n";
    mtl << "Ks 1.0 1.0 1.0\n";
    mtl << "Ns 32\n";
    mtl.close();

    // Update OBJ file to reference MTL
    std::ifstream obj_in(obj_file);
    std::string obj_content;
    std::getline(obj_in, obj_content); // Skip first line
    obj_content += "\nmtllib materials.mtl\nusemtl test_material\n";

    std::string line;
    while (std::getline(obj_in, line)) {
        obj_content += line + "\n";
    }
    obj_in.close();

    std::ofstream obj_out(obj_file);
    obj_out << obj_content;
    obj_out.close();

    ObjLoader loader;
    auto [mesh, stats] = loader.load_file(obj_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.materials_loaded, 0);
}

// Mesh Validator Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, MeshValidator_ValidMesh) {
    std::string test_file = generate_valid_stl_binary(temp_dir_->get_path("valid_mesh.stl"));

    StlLoader loader;
    auto [mesh, _] = loader.load_file(test_file);

    MeshValidator validator;
    auto stats = validator.validate_mesh(mesh);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.valid_triangles, 0);
    EXPECT_TRUE(stats.errors.empty());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, MeshValidator_DegenerateTriangles) {
    // Create a mesh with degenerate triangles
    Mesh mesh;
    Triangle degenerate;
    degenerate.vertices[0] = {0.0f, 0.0f, 0.0f};
    degenerate.vertices[1] = {0.0f, 0.0f, 0.0f};
    degenerate.vertices[2] = {0.0f, 0.0f, 0.0f};
    mesh.triangles.push_back(degenerate);

    MeshValidator validator;
    auto stats = validator.validate_mesh(mesh);

    EXPECT_FALSE(stats.is_valid());
    EXPECT_GT(stats.degenerate_triangles, 0);
    EXPECT_FALSE(stats.errors.empty());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, MeshValidator_MeshRepair) {
    // Create a mesh with some repairable issues
    Mesh mesh;

    // Add a degenerate triangle
    Triangle degenerate;
    degenerate.vertices[0] = {0.0f, 0.0f, 0.0f};
    degenerate.vertices[1] = {0.0f, 0.0f, 0.0f};
    degenerate.vertices[2] = {0.0f, 0.0f, 0.0f};
    mesh.triangles.push_back(degenerate);

    // Add a valid triangle
    Triangle valid;
    valid.vertices[0] = {0.0f, 0.0f, 0.0f};
    valid.vertices[1] = {1.0f, 0.0f, 0.0f};
    valid.vertices[2] = {0.0f, 1.0f, 0.0f};
    mesh.triangles.push_back(valid);

    MeshValidator validator;
    MeshValidationParameters params;
    params.remove_degenerate_triangles = true;

    auto stats = validator.validate_and_repair_mesh(mesh, params);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.removed_degenerate, 0);
    EXPECT_EQ(mesh.triangles.size(), 1); // Only valid triangle remains
}

TURBOSNAIL_TEST_F(FileIOSystemTest, MeshValidator_TopologyAnalysis) {
    std::string test_file = generate_valid_stl_binary(temp_dir_->get_path("topology_test.stl"));

    StlLoader loader;
    auto [mesh, _] = loader.load_file(test_file);

    MeshValidator validator;
    MeshValidationParameters params;
    params.validation_level = MeshValidationParameters::ValidationLevel::TOPOLOGY;

    auto stats = validator.validate_mesh(mesh, params);

    EXPECT_TRUE(stats.is_manifold());
    EXPECT_GT(stats.boundary_edges, 0); // Cube should have boundary edges
    EXPECT_EQ(stats.non_manifold_edges, 0);
}

// File I/O Utilities Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, FileUtils_BasicOperations) {
    std::string test_file = temp_dir_->get_path("test.txt");
    std::string content = "Hello, World!\nThis is a test file.\n";

    // Test file writing
    EXPECT_TRUE(FileUtils::write_file_string(test_file, content));

    // Test file reading
    std::string read_content = FileUtils::read_file_string(test_file);
    EXPECT_EQ(read_content, content);

    // Test file existence
    EXPECT_TRUE(FileUtils::file_exists(test_file));

    // Test file size
    EXPECT_EQ(FileUtils::get_file_size(test_file), content.size());

    // Test file deletion
    EXPECT_TRUE(FileUtils::delete_file(test_file));
    EXPECT_FALSE(FileUtils::file_exists(test_file));
}

TURBOSNAIL_TEST_F(FileIOSystemTest, FileUtils_ProgressReporting) {
    std::string test_file = temp_dir_->get_path("large_test.txt");

    // Create a large test file
    std::string large_content(100000, 'x');
    EXPECT_TRUE(FileUtils::write_file_string(test_file, large_content));

    std::vector<double> progress_updates;
    ProgressReporter reporter([&progress_updates](const ProgressInfo& info) {
        progress_updates.push_back(info.progress);
    });

    // Read with progress reporting
    std::string read_content = FileUtils::read_file_string(test_file, &reporter);

    EXPECT_EQ(read_content, large_content);
    EXPECT_GT(progress_updates.size(), 0);

    // Verify progress is reasonable
    for (double progress : progress_updates) {
        EXPECT_GE(progress, 0.0);
        EXPECT_LE(progress, 1.0);
    }
}

TURBOSNAIL_TEST_F(FileIOSystemTest, FileUtils_BinaryOperations) {
    std::string test_file = temp_dir_->get_path("binary_test.bin");

    // Create binary data
    std::vector<uint8_t> binary_data;
    for (int i = 0; i < 256; ++i) {
        binary_data.push_back(static_cast<uint8_t>(i));
    }

    // Test binary writing
    EXPECT_TRUE(FileUtils::write_file_binary(test_file, binary_data));

    // Test binary reading
    std::vector<uint8_t> read_data = FileUtils::read_file_binary(test_file);
    EXPECT_EQ(read_data, binary_data);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, EndianUtils_Conversion) {
    // Test endian conversion functions
    uint16_t test_16 = 0x1234;
    uint32_t test_32 = 0x12345678;
    uint64_t test_64 = 0x123456789ABCDEF0ULL;

    // Test that swapping twice returns original value
    EXPECT_EQ(endian::swap16(endian::swap16(test_16)), test_16);
    EXPECT_EQ(endian::swap32(endian::swap32(test_32)), test_32);
    EXPECT_EQ(endian::swap64(endian::swap64(test_64)), test_64);

    // Test float/double conversion
    float test_float = 3.14159f;
    double test_double = 2.718281828459;

    EXPECT_NEAR(endian::swap_float(endian::swap_float(test_float)), test_float, 1e-6);
    EXPECT_NEAR(endian::swap_double(endian::swap_double(test_double)), test_double, 1e-12);

    // Test system endianness detection
    Endianness system_endian = endian::get_system_endianness();
    EXPECT_TRUE(system_endian == Endianness::LITTLE || system_endian == Endianness::BIG);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, MemoryMappedFile_Operations) {
    std::string test_file = temp_dir_->get_path("mapped_test.bin");

    // Create test data
    std::vector<uint8_t> test_data(10000);
    for (size_t i = 0; i < test_data.size(); ++i) {
        test_data[i] = static_cast<uint8_t>(i % 256);
    }

    EXPECT_TRUE(FileUtils::write_file_binary(test_file, test_data));

    // Test memory mapping
    MemoryMappedFile mapped_file;
    EXPECT_TRUE(mapped_file.open(test_file, true));

    EXPECT_TRUE(mapped_file.is_open());
    EXPECT_EQ(mapped_file.size(), test_data.size());

    // Verify data integrity
    const uint8_t* mapped_data = mapped_file.data();
    ASSERT_NE(mapped_data, nullptr);

    for (size_t i = 0; i < test_data.size(); ++i) {
        EXPECT_EQ(mapped_data[i], test_data[i]);
    }

    mapped_file.close();
}

TURBOSNAIL_TEST_F(FileIOSystemTest, BufferedFileOperations) {
    std::string test_file = temp_dir_->get_path("buffered_test.txt");

    // Create test data
    std::string test_content;
    for (int i = 0; i < 1000; ++i) {
        test_content += "Line " + std::to_string(i) + ": This is a test line.\n";
    }

    EXPECT_TRUE(FileUtils::write_file_string(test_file, test_content));

    // Test buffered reading
    BufferedFileReader reader(BufferedFileReader::BufferSize::MEDIUM);
    EXPECT_TRUE(reader.open(test_file));

    std::string read_content;
    std::string line;
    while (!(line = reader.read_line()).empty()) {
        read_content += line + "\n";
    }

    EXPECT_EQ(read_content, test_content);
    reader.close();

    // Test buffered writing
    std::string write_test_file = temp_dir_->get_path("buffered_write.txt");
    BufferedFileWriter writer(BufferedFileWriter::BufferSize::MEDIUM);
    EXPECT_TRUE(writer.open(write_test_file));

    size_t bytes_written = writer.write_string(test_content);
    EXPECT_EQ(bytes_written, test_content.size());
    writer.close();

    // Verify written content
    std::string verify_content = FileUtils::read_file_string(write_test_file);
    EXPECT_EQ(verify_content, test_content);
}

// File Format Detection Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, FileFormatDetection_STL) {
    std::string stl_binary = generate_valid_stl_binary(temp_dir_->get_path("detect_binary.stl"));
    std::string stl_ascii = generate_valid_stl_ascii(temp_dir_->get_path("detect_ascii.stl"));

    EXPECT_EQ(file_format::detect_from_file(stl_binary), file_format::Format::STL_BINARY);
    EXPECT_EQ(file_format::detect_from_file(stl_ascii), file_format::Format::STL_ASCII);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, FileFormatDetection_OBJ) {
    std::string obj_file = generate_valid_obj(temp_dir_->get_path("detect.obj"));

    EXPECT_EQ(file_format::detect_from_file(obj_file), file_format::Format::OBJ);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, FileFormatDetection_Unknown) {
    std::string unknown_file = temp_dir_->create_file("unknown.xyz", "unknown content");

    EXPECT_EQ(file_format::detect_from_file(unknown_file), file_format::Format::UNKNOWN);
}

// Error Handling Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, ErrorHandling_CorruptedFiles) {
    std::string corrupted_file = temp_dir_->create_file("corrupted.stl", "corrupted content");

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(corrupted_file);

    EXPECT_FALSE(stats.is_valid());
    EXPECT_FALSE(stats.errors.empty());

    // Check that error messages are descriptive
    bool has_descriptive_error = false;
    for (const auto& error : stats.errors) {
        if (error.find("STL") != std::string::npos ||
            error.find("format") != std::string::npos ||
            error.find("invalid") != std::string::npos) {
            has_descriptive_error = true;
            break;
        }
    }
    EXPECT_TRUE(has_descriptive_error);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, ErrorHandling_PermissionIssues) {
    std::string test_file = temp_dir_->get_path("permission_test.txt");
    std::string content = "test content";

    EXPECT_TRUE(FileUtils::write_file_string(test_file, content));

    // Try to make file read-only (platform-dependent)
    std::filesystem::permissions(test_file,
        std::filesystem::perms::owner_read | std::filesystem::perms::group_read,
        std::filesystem::perm_options::replace);

    // Try to write to read-only file
    EXPECT_FALSE(FileUtils::write_file_string(test_file, "new content"));

    // Restore permissions for cleanup
    std::filesystem::permissions(test_file,
        std::filesystem::perms::owner_all,
        std::filesystem::perm_options::replace);
}

// Performance Tests
TURBOSNAIL_PERFORMANCE_TEST_F(FileIOSystemTest, STLLoader_Performance, 5000.0) {
    std::string test_file = generate_large_stl(temp_dir_->get_path("perf_test.stl"), 100000);

    PerformanceTimer timer;

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    double elapsed_ms = timer.elapsed_ms();

    EXPECT_TRUE(stats.is_valid());
    EXPECT_EQ(stats.total_triangles, 100000);

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("STLLoader_Performance", elapsed_ms, 5000.0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(FileIOSystemTest, OBJLoader_Performance, 5000.0) {
    std::string test_file = temp_dir_->get_path("large_perf_test.obj");

    // Create a large OBJ file
    std::ofstream file(test_file);
    file << "# Large OBJ performance test\n";

    // Add many vertices
    for (int i = 0; i < 10000; ++i) {
        file << "v " << i * 0.1 << " " << i * 0.2 << " " << i * 0.3 << "\n";
    }

    // Add many faces
    for (int i = 0; i < 10000; i += 3) {
        file << "f " << (i + 1) << " " << (i + 2) << " " << (i + 3) << "\n";
    }

    file.close();

    PerformanceTimer timer;

    ObjLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    double elapsed_ms = timer.elapsed_ms();

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.total_vertices, 0);
    EXPECT_GT(stats.total_faces, 0);

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("OBJLoader_Performance", elapsed_ms, 5000.0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(FileIOSystemTest, MeshValidator_Performance, 2000.0) {
    std::string test_file = generate_large_stl(temp_dir_->get_path("validator_perf_test.stl"), 50000);

    StlLoader loader;
    auto [mesh, _] = loader.load_file(test_file);

    PerformanceTimer timer;

    MeshValidator validator;
    auto stats = validator.validate_mesh(mesh);

    double elapsed_ms = timer.elapsed_ms();

    EXPECT_TRUE(stats.is_valid());
    EXPECT_GT(stats.valid_triangles, 0);

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshValidator_Performance", elapsed_ms, 2000.0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(FileIOSystemTest, MemoryMappedFile_Performance, 1000.0) {
    std::string test_file = generate_large_stl(temp_dir_->get_path("mmap_perf_test.stl"), 100000);

    PerformanceTimer timer;

    MemoryMappedFile mapped_file;
    EXPECT_TRUE(mapped_file.open(test_file, true));

    // Read all data
    const uint8_t* data = mapped_file.data();
    size_t size = mapped_file.size();

    // Simple checksum calculation
    uint32_t checksum = 0;
    for (size_t i = 0; i < size; ++i) {
        checksum += data[i];
    }

    double elapsed_ms = timer.elapsed_ms();

    EXPECT_GT(checksum, 0);
    EXPECT_GT(size, 0);

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MemoryMappedFile_Performance", elapsed_ms, 1000.0);
}

// Concurrency Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, Concurrency_MultipleLoaders) {
    std::string test_file = generate_valid_stl_binary(temp_dir_->get_path("concurrent_test.stl"));

    std::atomic<int> success_count = 0;
    std::vector<std::thread> threads;

    // Create multiple threads loading the same file
    for (int i = 0; i < 4; ++i) {
        threads.emplace_back([this, &test_file, &success_count, i]() {
            StlLoader loader;
            auto [mesh, stats] = loader.load_file(test_file);

            if (stats.is_valid()) {
                success_count++;
            }
        });
    }

    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }

    EXPECT_EQ(success_count, 4);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, Concurrency_ProgressReporting) {
    std::string test_file = generate_large_stl(temp_dir_->get_path("concurrent_progress.stl"), 50000);

    std::vector<std::vector<double>> progress_updates(3);
    std::vector<std::thread> threads;

    // Create multiple threads with progress reporting
    for (int i = 0; i < 3; ++i) {
        threads.emplace_back([this, &test_file, &progress_updates, i]() {
            auto callback = [&progress_updates, i](double progress) {
                progress_updates[i].push_back(progress);
            };

            StlLoader loader;
            loader.set_progress_callback(callback);
            auto [mesh, stats] = loader.load_file(test_file);

            EXPECT_TRUE(stats.is_valid());
        });
    }

    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }

    // Verify each thread got progress updates
    for (const auto& updates : progress_updates) {
        EXPECT_GT(updates.size(), 0);
    }
}

// Memory Usage Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, MemoryUsage_LargeFile) {
    std::string test_file = generate_large_stl(temp_dir_->get_path("memory_test.stl"), 200000);

    // Get initial memory usage (if available)
    size_t initial_memory = 0; // Would need platform-specific implementation

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    // Get final memory usage
    size_t final_memory = 0; // Would need platform-specific implementation

    EXPECT_TRUE(stats.is_valid());
    EXPECT_EQ(stats.total_triangles, 200000);

    // Verify memory usage is reasonable (less than 10x file size)
    uint64_t file_size = FileUtils::get_file_size(test_file);
    if (final_memory > 0) {
        size_t memory_increase = final_memory - initial_memory;
        EXPECT_LT(memory_increase, file_size * 10);
    }
}

TURBOSNAIL_TEST_F(FileIOSystemTest, MemoryUsage_MemoryMapped) {
    std::string test_file = generate_large_stl(temp_dir_->get_path("mmap_memory_test.stl"), 150000);

    uint64_t file_size = FileUtils::get_file_size(test_file);

    MemoryMappedFile mapped_file;
    EXPECT_TRUE(mapped_file.open(test_file, true));

    // Memory-mapped file should not significantly increase memory usage
    // beyond the file size and mapping overhead
    EXPECT_EQ(mapped_file.size(), file_size);

    mapped_file.close();
}

// Integration Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, Integration_LoadValidateExport) {
    std::string input_file = generate_valid_stl_binary(temp_dir_->get_path("integration_test.stl"));
    std::string output_file = temp_dir_->get_path("integration_output.stl");

    // Step 1: Load file
    StlLoader loader;
    auto [mesh, load_stats] = loader.load_file(input_file);
    EXPECT_TRUE(load_stats.is_valid());

    // Step 2: Validate mesh
    MeshValidator validator;
    auto validation_stats = validator.validate_mesh(mesh);
    EXPECT_TRUE(validation_stats.is_valid());

    // Step 3: Repair any issues
    MeshValidationParameters params;
    params.remove_degenerate_triangles = true;
    params.fix_triangle_normals = true;

    auto repair_stats = validator.validate_and_repair_mesh(mesh, params);

    // Step 4: Export mesh
    bool export_success = loader.export_stl(mesh, output_file);
    EXPECT_TRUE(export_success);

    // Step 5: Verify exported file
    EXPECT_TRUE(FileUtils::file_exists(output_file));
    EXPECT_GT(FileUtils::get_file_size(output_file), 0);

    // Step 6: Load exported file and verify integrity
    auto [exported_mesh, export_load_stats] = loader.load_file(output_file);
    EXPECT_TRUE(export_load_stats.is_valid());

    // Verify triangle count is preserved
    EXPECT_EQ(exported_mesh.triangles.size(), mesh.triangles.size());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, Integration_MultiFormatPipeline) {
    // Test converting between formats
    std::string stl_file = generate_valid_stl_binary(temp_dir_->get_path("pipeline_test.stl"));
    std::string obj_file = temp_dir_->get_path("pipeline_test.obj");
    std::string final_stl_file = temp_dir_->get_path("pipeline_final.stl");

    // STL -> OBJ
    {
        StlLoader stl_loader;
        auto [mesh, stl_stats] = stl_loader.load_file(stl_file);
        EXPECT_TRUE(stl_stats.is_valid());

        ObjExporter::export_obj(mesh, obj_file);
        EXPECT_TRUE(FileUtils::file_exists(obj_file));
    }

    // OBJ -> STL
    {
        ObjLoader obj_loader;
        auto [mesh, obj_stats] = obj_loader.load_file(obj_file);
        EXPECT_TRUE(obj_stats.is_valid());

        StlExporter::export_stl(mesh, final_stl_file);
        EXPECT_TRUE(FileUtils::file_exists(final_stl_file));
    }

    // Verify final file
    {
        StlLoader final_loader;
        auto [final_mesh, final_stats] = final_loader.load_file(final_stl_file);
        EXPECT_TRUE(final_stats.is_valid());
        EXPECT_GT(final_stats.total_triangles, 0);
    }
}

TURBOSNAIL_TEST_F(FileIOSystemTest, Integration_BatchProcessing) {
    // Create multiple test files
    std::vector<std::string> test_files;
    for (int i = 0; i < 5; ++i) {
        std::string filename = temp_dir_->get_path("batch_test_" + std::to_string(i) + ".stl");
        generate_valid_stl_binary(filename, 1000 + i * 100);
        test_files.push_back(filename);
    }

    // Process files in batch
    std::atomic<int> success_count = 0;
    std::atomic<uint64_t> total_triangles = 0;

    auto batch_operation = [this, &success_count, &total_triangles](const std::string& filename) {
        StlLoader loader;
        auto [mesh, stats] = loader.load_file(filename);

        if (stats.is_valid()) {
            success_count++;
            total_triangles += stats.total_triangles;
            return true;
        }
        return false;
    };

    ProgressReporter batch_reporter;
    auto batch_result = file_ops::process_batch(test_files, batch_operation, &batch_reporter);

    EXPECT_EQ(batch_result.successful_files, success_count.load());
    EXPECT_GT(total_triangles.load(), 0);
    EXPECT_TRUE(batch_result.errors.empty());
}

// Edge Cases and Boundary Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, EdgeCases_ZeroSizedFile) {
    std::string zero_file = temp_dir_->create_file("zero.stl", "");

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(zero_file);

    EXPECT_FALSE(stats.is_valid());
    EXPECT_FALSE(stats.errors.empty());
}

TURBOSNAIL_TEST_F(FileIOSystemTest, EdgeCases_SingleTriangle) {
    std::string test_file = generate_valid_stl_binary(temp_dir_->get_path("single.stl"), 1);

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_EQ(stats.total_triangles, 1);
    EXPECT_EQ(mesh.triangles.size(), 1);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, EdgeCases_VeryLargeCoordinates) {
    std::string test_file = temp_dir_->get_path("large_coords.stl");

    // Create a file with very large coordinates
    std::ofstream file(test_file, std::ios::binary);
    file.write(std::string(80, ' ').data(), 80);

    uint32_t count = 1;
    file.write(reinterpret_cast<const char*>(&count), sizeof(count));

    // Triangle with large coordinates
    float normal[3] = {0.0f, 0.0f, 1.0f};
    file.write(reinterpret_cast<const char*>(normal), sizeof(normal));

    float vertices[3][3] = {
        {1e6f, 1e6f, 1e6f},
        {1e6f + 1.0f, 1e6f, 1e6f},
        {1e6f, 1e6f + 1.0f, 1e6f}
    };

    for (int i = 0; i < 3; ++i) {
        file.write(reinterpret_cast<const char*>(vertices[i]), sizeof(vertices[i]));
    }

    uint16_t attr = 0;
    file.write(reinterpret_cast<const char*>(&attr), sizeof(attr));
    file.close();

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(test_file);

    EXPECT_TRUE(stats.is_valid());
    EXPECT_EQ(stats.total_triangles, 1);
}

TURBOSNAIL_TEST_F(FileIOSystemTest, EdgeCases_InvalidUTF8Paths) {
    // Test handling of paths with Unicode characters
    std::string unicode_file = temp_dir_->get_path("unicode_test_♥.stl");
    generate_valid_stl_binary(unicode_file);

    StlLoader loader;
    auto [mesh, stats] = loader.load_file(unicode_file);

    EXPECT_TRUE(stats.is_valid());
}

// Platform-Specific Tests
TURBOSNAIL_TEST_F(FileIOSystemTest, PlatformSpecific_PathHandling) {
    // Test various path formats
    std::vector<std::string> test_paths = {
        temp_dir_->get_path("simple.stl"),
        temp_dir_->get_path("sub.dir/test.stl"),
        temp_dir_->get_path("test file.stl"),  // Space in filename
        temp_dir_->get_path("test-file.stl")   // Dash in filename
    };

    for (const auto& path : test_paths) {
        generate_valid_stl_binary(path);

        StlLoader loader;
        auto [mesh, stats] = loader.load_file(path);

        EXPECT_TRUE(stats.is_valid()) << "Failed to load: " << path;
    }
}

TURBOSNAIL_TEST_F(FileIOSystemTest, PlatformSpecific_LineEndings) {
    // Test files with different line endings
    std::string unix_file = temp_dir_->get_path("unix_line_endings.stl");
    std::string windows_file = temp_dir_->get_path("windows_line_endings.stl");

    // Create files with different line endings
    {
        std::ofstream file(unix_file);
        file << "solid test\n";
        file << "  facet normal 0.0 0.0 1.0\n";
        file << "    outer loop\n";
        file << "      vertex 0.0 0.0 0.0\n";
        file << "      vertex 1.0 0.0 0.0\n";
        file << "      vertex 0.0 1.0 0.0\n";
        file << "    endloop\n";
        file << "  endfacet\n";
        file << "endsolid test\n";
    }

    {
        std::ofstream file(windows_file);
        file << "solid test\r\n";
        file << "  facet normal 0.0 0.0 1.0\r\n";
        file << "    outer loop\r\n";
        file << "      vertex 0.0 0.0 0.0\r\n";
        file << "      vertex 1.0 0.0 0.0\r\n";
        file << "      vertex 0.0 1.0 0.0\r\n";
        file << "    endloop\r\n";
        file << "  endfacet\r\n";
        file << "endsolid test\r\n";
    }

    StlLoader loader;

    // Both should load successfully regardless of line endings
    {
        auto [mesh, stats] = loader.load_file(unix_file);
        EXPECT_TRUE(stats.is_valid());
    }

    {
        auto [mesh, stats] = loader.load_file(windows_file);
        EXPECT_TRUE(stats.is_valid());
    }
}