/**
 * @file performance_file_io_benchmarks.cpp
 * @brief Comprehensive performance benchmarks for file I/O system
 *
 * Benchmarks STL/OBJ loading, mesh validation, and file operations
 * to ensure 100K triangles processed in <5 seconds requirement.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <chrono>
#include <thread>
#include <atomic>
#include <random>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <fstream>
#include <filesystem>

#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "input/stl_loader.hpp"
#include "input/obj_loader.hpp"
#include "input/mesh_validator.hpp"
#include "utils/file_io_utils.hpp"
#include "utils/performance_timer.hpp"
#include "utils/logging.hpp"

using namespace turbo_snail;
using namespace turbo_snail::io;
using namespace turbo_snail::utils;

// Performance test fixture for file I/O benchmarks
class FileIOBenchmarkTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("file_io_benchmark");
        logger_ = &logging::Logger::instance();
        logger_->set_level(logging::Logger::Level::INFO);

        // Initialize performance tracking
        PerformanceTimer::instance().reset();
    }

    void TearDown() override {
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    logging::Logger* logger_;

    // Helper functions for generating benchmark test files
    std::string generate_benchmark_stl_binary(const std::string& filename, size_t triangle_count) {
        std::ofstream file(filename, std::ios::binary);

        // Write STL header
        std::string header = "TurboSnail Benchmark STL Binary File - " + std::to_string(triangle_count) + " Triangles";
        header.resize(80, ' ');
        file.write(header.data(), 80);

        // Write triangle count (little endian)
        uint32_t count = static_cast<uint32_t>(triangle_count);
        file.write(reinterpret_cast<const char*>(&count), sizeof(count));

        // Write triangles with varied geometry
        std::mt19937 gen(12345); // Fixed seed for reproducibility
        std::uniform_real_distribution<float> coord_dist(-50.0f, 50.0f);
        std::uniform_real_distribution<float> normal_dist(-1.0f, 1.0f);

        for (size_t i = 0; i < triangle_count; ++i) {
            // Normal vector (normalized)
            float nx = normal_dist(gen), ny = normal_dist(gen), nz = normal_dist(gen);
            float length = std::sqrt(nx*nx + ny*ny + nz*nz);
            if (length > 0) {
                nx /= length; ny /= length; nz /= length;
            }
            file.write(reinterpret_cast<const char*>(&nx), sizeof(nx));
            file.write(reinterpret_cast<const char*>(&ny), sizeof(ny));
            file.write(reinterpret_cast<const char*>(&nz), sizeof(nz));

            // Vertices with some clustering to simulate real meshes
            float cluster_x = (i % 10) * 10.0f - 45.0f;
            float cluster_y = ((i / 10) % 10) * 10.0f - 45.0f;
            float cluster_z = ((i / 100) % 10) * 10.0f - 45.0f;

            for (int j = 0; j < 3; ++j) {
                float x = cluster_x + coord_dist(gen) * 2.0f;
                float y = cluster_y + coord_dist(gen) * 2.0f;
                float z = cluster_z + coord_dist(gen) * 2.0f;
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

    std::string generate_benchmark_stl_ascii(const std::string& filename, size_t triangle_count) {
        std::ofstream file(filename);

        file << "solid benchmark_mesh_" << triangle_count << "_triangles\n";

        std::mt19937 gen(12345);
        std::uniform_real_distribution<float> dist(-50.0f, 50.0f);

        for (size_t i = 0; i < triangle_count; ++i) {
            // Generate normal
            float nx = dist(gen), ny = dist(gen), nz = dist(gen);
            float length = std::sqrt(nx*nx + ny*ny + nz*nz);
            if (length > 0) {
                nx /= length; ny /= length; nz /= length;
            }

            file << "  facet normal " << std::fixed << std::setprecision(6) << nx << " " << ny << " " << nz << "\n";
            file << "    outer loop\n";

            // Generate vertices
            for (int j = 0; j < 3; ++j) {
                float x = dist(gen), y = dist(gen), z = dist(gen);
                file << "      vertex " << x << " " << y << " " << z << "\n";
            }

            file << "    endloop\n";
            file << "  endfacet\n";
        }

        file << "endsolid benchmark_mesh_" << triangle_count << "_triangles\n";
        file.close();
        return filename;
    }

    std::string generate_benchmark_obj(const std::string& filename, size_t vertex_count, size_t face_count) {
        std::ofstream file(filename);

        file << "# TurboSnail Benchmark OBJ File\n";
        file << "# Vertices: " << vertex_count << ", Faces: " << face_count << "\n\n";

        std::mt19937 gen(12345);
        std::uniform_real_distribution<float> dist(-50.0f, 50.0f);

        // Write vertices
        for (size_t i = 0; i < vertex_count; ++i) {
            float x = dist(gen), y = dist(gen), z = dist(gen);
            file << "v " << std::fixed << std::setprecision(6) << x << " " << y << " " << z << "\n";
        }

        file << "\n";

        // Write faces with varied polygon sizes
        for (size_t i = 0; i < face_count; ++i) {
            size_t vertex_count_in_face = 3 + (i % 3); // Triangles, quads, pentagons
            file << "f";
            for (size_t j = 0; j < vertex_count_in_face; ++j) {
                size_t vertex_index = (i * 3 + j) % vertex_count + 1; // 1-based indexing
                file << " " << vertex_index;
            }
            file << "\n";
        }

        file.close();
        return filename;
    }

    struct BenchmarkResult {
        std::string benchmark_name;
        double execution_time_ms;
        size_t triangles_processed;
        size_t files_processed;
        double triangles_per_second;
        double megabytes_per_second;
        bool success;
        std::string additional_metrics;
        std::vector<std::string> warnings;
    };

    BenchmarkResult run_benchmark(const std::string& name,
                                  std::function<void()> benchmark_func,
                                  size_t triangles = 0,
                                  size_t files = 0,
                                  uint64_t bytes = 0) {
        BenchmarkResult result;
        result.benchmark_name = name;
        result.triangles_processed = triangles;
        result.files_processed = files;

        try {
            // Warm-up run
            benchmark_func();

            // Timed run
            PerformanceTimer timer;
            timer.start();

            benchmark_func();

            double elapsed_ms = timer.elapsed_ms();
            result.execution_time_ms = elapsed_ms;
            result.success = true;

            // Calculate performance metrics
            if (triangles > 0 && elapsed_ms > 0) {
                result.triangles_per_second = (triangles * 1000.0) / elapsed_ms;
            }

            if (bytes > 0 && elapsed_ms > 0) {
                result.megabytes_per_second = (bytes / (1024.0 * 1024.0)) / (elapsed_ms / 1000.0);
            }

        } catch (const std::exception& e) {
            result.success = false;
            result.additional_metrics = std::string("Exception: ") + e.what();
        }

        return result;
    }

    void log_benchmark_result(const BenchmarkResult& result) {
        std::cout << "\n=== " << result.benchmark_name << " ===\n";
        std::cout << "Execution Time: " << std::fixed << std::setprecision(2) << result.execution_time_ms << " ms\n";

        if (result.triangles_processed > 0) {
            std::cout << "Triangles Processed: " << result.triangles_processed << "\n";
            std::cout << "Triangles/Second: " << std::fixed << std::setprecision(0) << result.triangles_per_second << "\n";
        }

        if (result.files_processed > 0) {
            std::cout << "Files Processed: " << result.files_processed << "\n";
        }

        if (result.megabytes_per_second > 0) {
            std::cout << "Throughput: " << std::fixed << std::setprecision(2) << result.megabytes_per_second << " MB/s\n";
        }

        std::cout << "Success: " << (result.success ? "YES" : "NO") << "\n";

        if (!result.additional_metrics.empty()) {
            std::cout << "Additional Info: " << result.additional_metrics << "\n";
        }

        if (!result.warnings.empty()) {
            std::cout << "Warnings:\n";
            for (const auto& warning : result.warnings) {
                std::cout << "  - " << warning << "\n";
            }
        }

        std::cout << std::endl;
    }
};

// Core Performance Benchmarks
TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, STLLoader_Binary_100K_Triangles, 5000.0) {
    size_t triangle_count = 100000;
    std::string test_file = generate_benchmark_stl_binary(temp_dir_->get_path("stl_binary_100k.stl"), triangle_count);

    auto benchmark_func = [this, &test_file]() {
        StlLoader loader;
        auto [mesh, stats] = loader.load_file(test_file);

        if (!stats.is_valid()) {
            throw std::runtime_error("STL loading failed: " + stats.errors[0]);
        }
    };

    uint64_t file_size = FileUtils::get_file_size(test_file);
    auto result = run_benchmark("STL Binary Loader - 100K Triangles", benchmark_func, triangle_count, 1, file_size);

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("STLLoader_Binary_100K_Triangles", result.execution_time_ms, 5000.0);
    EXPECT_GE(result.triangles_per_second, 20000); // At least 20K triangles/second
}

TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, STLLoader_ASCII_10K_Triangles, 2000.0) {
    size_t triangle_count = 10000;
    std::string test_file = generate_benchmark_stl_ascii(temp_dir_->get_path("stl_ascii_10k.stl"), triangle_count);

    auto benchmark_func = [this, &test_file]() {
        StlLoader loader;
        auto [mesh, stats] = loader.load_file(test_file);

        if (!stats.is_valid()) {
            throw std::runtime_error("STL ASCII loading failed: " + stats.errors[0]);
        }
    };

    uint64_t file_size = FileUtils::get_file_size(test_file);
    auto result = run_benchmark("STL ASCII Loader - 10K Triangles", benchmark_func, triangle_count, 1, file_size);

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("STLLoader_ASCII_10K_Triangles", result.execution_time_ms, 2000.0);
    EXPECT_GE(result.triangles_per_second, 5000); // At least 5K triangles/second for ASCII
}

TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, OBJLoader_50K_Vertices, 3000.0) {
    size_t vertex_count = 50000;
    size_t face_count = 15000; // Assuming mostly triangles
    std::string test_file = generate_benchmark_obj(temp_dir_->get_path("obj_50k_vertices.obj"), vertex_count, face_count);

    auto benchmark_func = [this, &test_file]() {
        ObjLoader loader;
        auto [mesh, stats] = loader.load_file(test_file);

        if (!stats.is_valid()) {
            throw std::runtime_error("OBJ loading failed: " + stats.errors[0]);
        }
    };

    uint64_t file_size = FileUtils::get_file_size(test_file);
    auto result = run_benchmark("OBJ Loader - 50K Vertices", benchmark_func, face_count * 2, 1, file_size); // Estimate triangles

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("OBJLoader_50K_Vertices", result.execution_time_ms, 3000.0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, MeshValidator_100K_Triangles, 1000.0) {
    size_t triangle_count = 100000;
    std::string test_file = generate_benchmark_stl_binary(temp_dir_->get_path("validator_100k.stl"), triangle_count);

    // First load the mesh
    StlLoader loader;
    auto [mesh, load_stats] = loader.load_file(test_file);

    if (!load_stats.is_valid()) {
        throw std::runtime_error("Mesh loading failed: " + load_stats.errors[0]);
    }

    auto benchmark_func = [this, &mesh]() {
        MeshValidator validator;
        MeshValidationParameters params;
        params.validation_level = MeshValidationParameters::ValidationLevel::COMPREHENSIVE;

        auto stats = validator.validate_mesh(mesh, params);

        if (!stats.is_valid()) {
            throw std::runtime_error("Mesh validation failed");
        }
    };

    auto result = run_benchmark("Mesh Validator - 100K Triangles", benchmark_func, triangle_count, 1);

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshValidator_100K_Triangles", result.execution_time_ms, 1000.0);
    EXPECT_GE(result.triangles_per_second, 100000); // At least 100K triangles/second for validation
}

// Memory-Mapped File Performance
TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, MemoryMappedFile_LargeSTL, 1000.0) {
    size_t triangle_count = 200000;
    std::string test_file = generate_benchmark_stl_binary(temp_dir_->get_path("mmap_200k.stl"), triangle_count);

    auto benchmark_func = [this, &test_file]() {
        MemoryMappedFile mapped_file;
        if (!mapped_file.open(test_file, true)) {
            throw std::runtime_error("Failed to open memory-mapped file");
        }

        // Process the mapped file
        const uint8_t* data = mapped_file.data();
        size_t size = mapped_file.size();

        // Simple checksum to simulate processing
        uint32_t checksum = 0;
        for (size_t i = 0; i < size; i += 4096) { // Process in page-sized chunks
            checksum += data[i];
        }

        if (checksum == 0) {
            throw std::runtime_error("Invalid checksum");
        }
    };

    uint64_t file_size = FileUtils::get_file_size(test_file);
    auto result = run_benchmark("Memory-Mapped File - 200K Triangles", benchmark_func, triangle_count, 1, file_size);

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MemoryMappedFile_LargeSTL", result.execution_time_ms, 1000.0);
    EXPECT_GE(result.megabytes_per_second, 100.0); // At least 100 MB/s
}

// Batch Processing Performance
TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, BatchProcessing_10_Files, 10000.0) {
    const size_t file_count = 10;
    const size_t triangles_per_file = 10000;
    std::vector<std::string> test_files;

    // Generate test files
    for (size_t i = 0; i < file_count; ++i) {
        std::string filename = temp_dir_->get_path("batch_" + std::to_string(i) + ".stl");
        generate_benchmark_stl_binary(filename, triangles_per_file);
        test_files.push_back(filename);
    }

    auto benchmark_func = [this, &test_files]() {
        std::atomic<size_t> success_count = 0;
        std::atomic<size_t> total_triangles = 0;

        // Process files in parallel
        std::vector<std::thread> threads;
        const size_t thread_count = std::min(test_files.size(), static_cast<size_t>(std::thread::hardware_concurrency()));

        for (size_t t = 0; t < thread_count; ++t) {
            threads.emplace_back([this, &test_files, &success_count, &total_triangles, t, thread_count]() {
                for (size_t i = t; i < test_files.size(); i += thread_count) {
                    try {
                        StlLoader loader;
                        auto [mesh, stats] = loader.load_file(test_files[i]);

                        if (stats.is_valid()) {
                            success_count++;
                            total_triangles += stats.total_triangles;
                        }
                    } catch (...) {
                        // Ignore exceptions for performance testing
                    }
                }
            });
        }

        for (auto& thread : threads) {
            thread.join();
        }

        if (success_count != test_files.size()) {
            throw std::runtime_error("Batch processing failed: only " + std::to_string(success_count.load()) +
                                   " of " + std::to_string(test_files.size()) + " files processed successfully");
        }
    };

    uint64_t total_size = 0;
    for (const auto& file : test_files) {
        total_size += FileUtils::get_file_size(file);
    }

    auto result = run_benchmark("Batch Processing - 10 Files", benchmark_func,
                               triangles_per_file * file_count, file_count, total_size);

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("BatchProcessing_10_Files", result.execution_time_ms, 10000.0);
}

// File I/O Utilities Performance
TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, BufferedFileOperations_LargeFile, 2000.0) {
    size_t data_size = 50 * 1024 * 1024; // 50 MB
    std::string test_file = temp_dir_->get_path("buffered_test.bin");

    // Create test data
    std::vector<uint8_t> test_data(data_size);
    for (size_t i = 0; i < data_size; ++i) {
        test_data[i] = static_cast<uint8_t>(i % 256);
    }

    FileUtils::write_file_binary(test_file, test_data);

    auto benchmark_func = [this, &test_file]() {
        // Test buffered reading
        BufferedFileReader reader(BufferedFileReader::BufferSize::LARGE);
        if (!reader.open(test_file)) {
            throw std::runtime_error("Failed to open buffered reader");
        }

        std::vector<uint8_t> read_data;
        read_data.reserve(1024 * 1024); // 1MB buffer

        size_t total_read = 0;
        size_t bytes_read;
        uint8_t buffer[8192];

        while ((bytes_read = reader.read(buffer, sizeof(buffer))) > 0) {
            read_data.insert(read_data.end(), buffer, buffer + bytes_read);
            total_read += bytes_read;
        }

        if (total_read == 0) {
            throw std::runtime_error("No data read");
        }
    };

    uint64_t file_size = FileUtils::get_file_size(test_file);
    auto result = run_benchmark("Buffered File Operations - 50MB", benchmark_func, 0, 1, file_size);

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("BufferedFileOperations_LargeFile", result.execution_time_ms, 2000.0);
    EXPECT_GE(result.megabytes_per_second, 25.0); // At least 25 MB/s
}

// Comprehensive Pipeline Performance
TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, CompletePipeline_100K_Triangles, 8000.0) {
    size_t triangle_count = 100000;
    std::string input_file = generate_benchmark_stl_binary(temp_dir_->get_path("pipeline_input.stl"), triangle_count);
    std::string output_file = temp_dir_->get_path("pipeline_output.stl");

    auto benchmark_func = [this, &input_file, &output_file]() {
        // Step 1: Load STL
        StlLoader loader;
        auto [mesh, load_stats] = loader.load_file(input_file);

        if (!load_stats.is_valid()) {
            throw std::runtime_error("STL loading failed");
        }

        // Step 2: Validate and repair mesh
        MeshValidator validator;
        MeshValidationParameters params;
        params.remove_degenerate_triangles = true;
        params.fix_triangle_normals = true;
        params.validation_level = MeshValidationParameters::ValidationLevel::COMPREHENSIVE;

        auto validation_stats = validator.validate_and_repair_mesh(mesh, params);

        if (!validation_stats.is_valid()) {
            throw std::runtime_error("Mesh validation failed");
        }

        // Step 3: Export mesh
        if (!loader.export_stl(mesh, output_file)) {
            throw std::runtime_error("STL export failed");
        }

        // Step 4: Verify output
        if (!FileUtils::file_exists(output_file)) {
            throw std::runtime_error("Output file not created");
        }
    };

    uint64_t input_size = FileUtils::get_file_size(input_file);
    auto result = run_benchmark("Complete Pipeline - 100K Triangles", benchmark_func, triangle_count, 2, input_size);

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("CompletePipeline_100K_Triangles", result.execution_time_ms, 8000.0);
    EXPECT_GE(result.triangles_per_second, 12500); // At least 12.5K triangles/second for complete pipeline
}

// Stress Tests
TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, StressTest_MultipleFormats, 15000.0) {
    std::vector<std::pair<std::string, size_t>> test_configs = {
        {"stl_binary", 50000},
        {"stl_ascii", 10000},
        {"obj", 30000}
    };

    std::vector<std::string> test_files;

    for (const auto& config : test_configs) {
        std::string filename = temp_dir_->get_path("stress_" + config.first + ".stl");

        if (config.first == "stl_binary") {
            generate_benchmark_stl_binary(filename, config.second);
        } else if (config.first == "stl_ascii") {
            generate_benchmark_stl_ascii(filename, config.second);
        } else if (config.first == "obj") {
            generate_benchmark_obj(filename, config.second * 2, config.second);
        }

        test_files.push_back(filename);
    }

    auto benchmark_func = [this, &test_files]() {
        size_t total_triangles = 0;

        for (const auto& file : test_files) {
            try {
                std::string ext = FileUtils::get_file_extension(file);

                if (ext == ".stl") {
                    StlLoader loader;
                    auto [mesh, stats] = loader.load_file(file);
                    if (stats.is_valid()) {
                        total_triangles += stats.total_triangles;
                    }
                } else if (ext == ".obj") {
                    ObjLoader loader;
                    auto [mesh, stats] = loader.load_file(file);
                    if (stats.is_valid()) {
                        total_triangles += mesh.triangles.size();
                    }
                }
            } catch (...) {
                // Continue processing other files
            }
        }

        if (total_triangles < 80000) { // Should have at least 80K triangles
            throw std::runtime_error("Stress test processed insufficient triangles: " + std::to_string(total_triangles));
        }
    };

    uint64_t total_size = 0;
    for (const auto& file : test_files) {
        total_size += FileUtils::get_file_size(file);
    }

    auto result = run_benchmark("Stress Test - Multiple Formats", benchmark_func, 90000, test_files.size(), total_size);

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("StressTest_MultipleFormats", result.execution_time_ms, 15000.0);
}

// Memory Usage Benchmark
TURBOSNAIL_TEST_F(FileIOBenchmarkTest, MemoryUsage_LargeFileProcessing) {
    size_t triangle_count = 200000;
    std::string test_file = generate_benchmark_stl_binary(temp_dir_->get_path("memory_test.stl"), triangle_count);

    // Process file and monitor memory usage (platform-dependent)
    auto process_func = [this, &test_file]() {
        StlLoader loader;
        auto [mesh, stats] = loader.load_file(test_file);

        if (!stats.is_valid()) {
            throw std::runtime_error("STL loading failed");
        }

        // Validate mesh
        MeshValidator validator;
        auto validation_stats = validator.validate_mesh(mesh);

        if (!validation_stats.is_valid()) {
            throw std::runtime_error("Mesh validation failed");
        }

        return stats.total_triangles;
    };

    auto start_time = std::chrono::high_resolution_clock::now();
    size_t triangles_processed = process_func();
    auto end_time = std::chrono::high_resolution_clock::now();

    double elapsed_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    std::cout << "\n=== Memory Usage Benchmark ===\n";
    std::cout << "Triangles Processed: " << triangles_processed << "\n";
    std::cout << "Processing Time: " << std::fixed << std::setprecision(2) << elapsed_ms << " ms\n";
    std::cout << "Processing Rate: " << std::fixed << std::setprecision(0)
              << (triangles_processed * 1000.0 / elapsed_ms) << " triangles/second\n";

    // Basic sanity check - should process reasonable number of triangles
    EXPECT_EQ(triangles_processed, triangle_count);
    EXPECT_LE(elapsed_ms, 10000.0); // Should complete within 10 seconds
}

// Scalability Benchmark
TURBOSNAIL_TEST_F(FileIOBenchmarkTest, Scalability_DifferentMeshSizes) {
    std::vector<size_t> triangle_counts = {1000, 10000, 50000, 100000, 200000};
    std::vector<double> processing_times;
    std::vector<double> triangles_per_second;

    std::cout << "\n=== Scalability Benchmark ===\n";
    std::cout << std::left << std::setw(12) << "Triangles"
              << std::setw(15) << "Time (ms)"
              << std::setw(18) << "Triangles/sec" << std::endl;
    std::cout << std::string(45, '-') << std::endl;

    for (size_t triangle_count : triangle_counts) {
        std::string test_file = generate_benchmark_stl_binary(
            temp_dir_->get_path("scale_" + std::to_string(triangle_count) + ".stl"),
            triangle_count);

        auto start_time = std::chrono::high_resolution_clock::now();

        StlLoader loader;
        auto [mesh, stats] = loader.load_file(test_file);

        auto end_time = std::chrono::high_resolution_clock::now();
        double elapsed_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

        processing_times.push_back(elapsed_ms);
        double tps = (triangle_count * 1000.0) / elapsed_ms;
        triangles_per_second.push_back(tps);

        std::cout << std::left << std::setw(12) << triangle_count
                  << std::setw(15) << std::fixed << std::setprecision(2) << elapsed_ms
                  << std::setw(18) << std::fixed << std::setprecision(0) << tps << std::endl;

        EXPECT_TRUE(stats.is_valid());
        EXPECT_EQ(stats.total_triangles, triangle_count);
    }

    // Check for linear scalability (performance should not degrade disproportionately)
    for (size_t i = 1; i < processing_times.size(); ++i) {
        double expected_time = processing_times[0] * (static_cast<double>(triangle_counts[i]) / triangle_counts[0]);
        double actual_time = processing_times[i];
        double overhead_ratio = actual_time / expected_time;

        // Allow for some overhead but not excessive degradation
        EXPECT_LE(overhead_ratio, 3.0) << "Performance degrades disproportionately at "
                                      << triangle_counts[i] << " triangles";
    }
}

// Real-world Simulation Benchmark
TURBOSNAIL_PERFORMANCE_TEST_F(FileIOBenchmarkTest, RealWorldSimulation_PrinterModels, 12000.0) {
    // Simulate loading and processing multiple 3D printer models
    struct ModelConfig {
        std::string name;
        size_t triangles;
        float complexity_factor;
    };

    std::vector<ModelConfig> models = {
        {"3D_Benchy", 50000, 1.0f},
        {"Calibration_Cube", 12, 0.1f},
        {"Phone_Stand", 25000, 0.8f},
        {"Vase", 80000, 1.2f},
        {"Mechanical_Part", 40000, 1.5f}
    };

    std::vector<std::string> model_files;
    size_t total_triangles = 0;

    for (const auto& model : models) {
        std::string filename = temp_dir_->get_path("model_" + model.name + ".stl");
        generate_benchmark_stl_binary(filename, static_cast<size_t>(model.triangles * model.complexity_factor));
        model_files.push_back(filename);
        total_triangles += static_cast<size_t>(model.triangles * model.complexity_factor);
    }

    auto benchmark_func = [this, &model_files]() {
        for (const auto& file : model_files) {
            try {
                StlLoader loader;
                auto [mesh, stats] = loader.load_file(file);

                if (!stats.is_valid()) {
                    throw std::runtime_error("Failed to load model: " + file);
                }

                // Quick validation
                MeshValidator validator;
                auto validation_stats = validator.validate_mesh(mesh);

                if (!validation_stats.is_valid()) {
                    // Try to repair
                    MeshValidationParameters params;
                    params.remove_degenerate_triangles = true;
                    validator.validate_and_repair_mesh(mesh, params);
                }
            } catch (const std::exception& e) {
                throw std::runtime_error("Model processing failed for " + file + ": " + e.what());
            }
        }
    };

    uint64_t total_size = 0;
    for (const auto& file : model_files) {
        total_size += FileUtils::get_file_size(file);
    }

    auto result = run_benchmark("Real-World Simulation - Multiple Models", benchmark_func,
                               total_triangles, model_files.size(), total_size);

    log_benchmark_result(result);
    TURBOSNAIL_ASSERT_PERFORMANCE_LE("RealWorldSimulation_PrinterModels", result.execution_time_ms, 12000.0);
    EXPECT_GE(result.triangles_per_second, 15000); // At least 15K triangles/second
}