/**
 * @file comprehensive_performance_benchmarks.cpp
 * @brief Comprehensive performance benchmarking system for TurboSnail
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <thread>
#include <vector>
#include <map>
#include <fstream>
#include <iomanip>
#include "../test_helpers.hpp"
#include "../../engine/slice_engine.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../output/gcode_generator.hpp"
#include "../../engine/algorithms/adaptive_layer_generator.hpp"
#include "../../engine/geometry/advanced_polygon_ops.hpp"
#include "../../engine/performance/memory_pool_optimization.hpp"
#include "../../utils/performance_timer.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class ComprehensivePerformanceBenchmarks : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("performance_benchmarks");
        loader_ = std::make_unique<io::MultiFormatLoader>();
        slicer_ = std::make_unique<engine::SliceEngine>();
        layer_generator_ = std::make_unique<engine::AdvancedLayerGenerator>();
        gcode_generator_ = std::make_unique<engine::GCodeGenerator>();

        // Create benchmark test files
        create_benchmark_test_files();
        setup_performance_tracking();
    }

    void TearDown() override {
        save_benchmark_results();
        cleanup_performance_tracking();
        gcode_generator_.reset();
        layer_generator_.reset();
        slicer_.reset();
        loader_.reset();
        temp_dir_.reset();
    }

    void create_benchmark_test_files() {
        // Create test files of varying complexity
        small_cube_stl_ = create_simple_cube_stl(temp_dir_->get_path("small_cube.stl"), 10.0);
        medium_cube_stl_ = create_simple_cube_stl(temp_dir_->get_path("medium_cube.stl"), 20.0);
        large_cube_stl_ = create_simple_cube_stl(temp_dir_->get_path("large_cube.stl"), 50.0);

        // Create sphere test files
        small_sphere_stl_ = create_sphere_stl(temp_dir_->get_path("small_sphere.stl"), 5.0);
        large_sphere_stl_ = create_sphere_stl(temp_dir_->get_path("large_sphere.stl"), 25.0);

        // Create complex test files
        complex_obj_ = create_complex_obj(temp_dir_->get_path("complex.obj"), 30.0);
        very_complex_obj_ = create_very_complex_obj(temp_dir_->get_path("very_complex.obj"), 40.0);
    }

    void setup_performance_tracking() {
        benchmark_results_.clear();
        start_time_ = std::chrono::high_resolution_clock::now();
    }

    void cleanup_performance_tracking() {
        auto end_time = std::chrono::high_resolution_clock::now();
        total_benchmark_time_ = std::chrono::duration<double>(end_time - start_time_);
    }

    void save_benchmark_results() {
        std::string results_file = temp_dir_->get_path("benchmark_results.json");
        std::ofstream file(results_file);

        file << "{\n";
        file << "  \"benchmark_suite\": \"TurboSnail Performance Benchmarks\",\n";
        file << "  \"timestamp\": \"" << std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count() << "\",\n";
        file << "  \"total_time_seconds\": " << total_benchmark_time_.count() << ",\n";
        file << "  \"results\": [\n";

        bool first = true;
        for (const auto& result : benchmark_results_) {
            if (!first) file << ",\n";
            first = false;

            file << "    {\n";
            file << "      \"test_name\": \"" << result.test_name << "\",\n";
            file << "      \"execution_time_ms\": " << result.execution_time_ms << ",\n";
            file << "      \"memory_usage_mb\": " << result.memory_usage_mb << ",\n";
            file << "      \"cpu_usage_percent\": " << result.cpu_usage_percent << ",\n";
            file << "      \"success\": " << (result.success ? "true" : "false") << ",\n";
            file << "      \"operations_per_second\": " << result.operations_per_second << ",\n";
            file << "      \"additional_metrics\": \"" << result.additional_metrics << "\"\n";
            file << "    }";
        }

        file << "\n  ]\n";
        file << "}\n";
        file.close();
    }

    struct BenchmarkResult {
        std::string test_name;
        double execution_time_ms = 0.0;
        double memory_usage_mb = 0.0;
        double cpu_usage_percent = 0.0;
        bool success = false;
        size_t operations_per_second = 0;
        std::string additional_metrics;
    };

    void record_benchmark_result(const std::string& test_name, double execution_time_ms,
                                bool success, size_t operations_per_second = 0,
                                const std::string& additional_metrics = "") {
        BenchmarkResult result;
        result.test_name = test_name;
        result.execution_time_ms = execution_time_ms;
        result.memory_usage_mb = get_current_memory_usage();
        result.cpu_usage_percent = get_cpu_usage();
        result.success = success;
        result.operations_per_second = operations_per_second;
        result.additional_metrics = additional_metrics;

        benchmark_results_.push_back(result);
    }

    std::string create_complex_obj(const std::string& filename, double size) {
        std::ofstream file(filename);
        file << "# Complex OBJ file for performance testing\n";

        // Create a complex mesh with multiple components
        const int components = 5;
        const int resolution = 4;

        for (int comp = 0; comp < components; ++comp) {
            double offset_x = comp * size * 1.2;
            double offset_y = comp * size * 0.3;

            for (int x = 0; x <= resolution; ++x) {
                for (int y = 0; y <= resolution; ++y) {
                    for (int z = 0; z <= resolution; ++z) {
                        file << "v " << (offset_x + x * size/resolution - size/2) << " "
                             << (offset_y + y * size/resolution - size/2) << " "
                             << (z * size/resolution - size/2) << "\n";
                    }
                }
            }
        }

        file << "\n# Faces\n";
        int vertex_offset = 0;

        for (int comp = 0; comp < components; ++comp) {
            // Create faces for the component
            for (int x = 0; x < resolution; ++x) {
                for (int y = 0; y < resolution; ++y) {
                    for (int z = 0; z < resolution; ++z) {
                        int base = vertex_offset + x * (resolution+1) * (resolution+1) + y * (resolution+1) + z;

                        // Create simplified faces (just a few per cube for performance)
                        file << "f " << (base + 1) << " " << (base + 2) << " " << (base + resolution+2) << "\n";
                        file << "f " << (base + 1) << " " << (base + resolution+2) << " " << (base + resolution+1) << "\n";
                    }
                }
            }
            vertex_offset += (resolution+1) * (resolution+1) * (resolution+1);
        }

        file.close();
        return filename;
    }

    std::string create_very_complex_obj(const std::string& filename, double size) {
        std::ofstream file(filename);
        file << "# Very complex OBJ file for stress testing\n";

        // Create a very large mesh for stress testing
        const int grid_size = 15;

        for (int x = 0; x <= grid_size; ++x) {
            for (int y = 0; y <= grid_size; ++y) {
                for (int z = 0; z <= grid_size; ++z) {
                    file << "v " << (x * size/grid_size - size/2) << " "
                         << (y * size/grid_size - size/2) << " "
                         << (z * size/grid_size - size/2) << "\n";
                }
            }
        }

        file << "\n# Faces\n";

        // Create many small cubes
        for (int x = 0; x < grid_size; ++x) {
            for (int y = 0; y < grid_size; ++y) {
                for (int z = 0; z < grid_size; ++z) {
                    int base = x * (grid_size+1) * (grid_size+1) + y * (grid_size+1) + z;

                    // Create faces
                    file << "f " << (base + 1) << " " << (base + 2) << " " << (base + grid_size+2) << "\n";
                    file << "f " << (base + 1) << " " << (base + grid_size+2) << " " << (base + grid_size+1) << "\n";
                }
            }
        }

        file.close();
        return filename;
    }

    io::Mesh load_test_mesh(const std::string& filename) {
        io::LoadingParameters params;
        auto result = loader_->load_model(filename, params);
        return result.is_valid() ? result.mesh : io::Mesh();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::MultiFormatLoader> loader_;
    std::unique_ptr<engine::SliceEngine> slicer_;
    std::unique_ptr<engine::AdvancedLayerGenerator> layer_generator_;
    std::unique_ptr<engine::GCodeGenerator> gcode_generator_;

    std::string small_cube_stl_;
    std::string medium_cube_stl_;
    std::string large_cube_stl_;
    std::string small_sphere_stl_;
    std::string large_sphere_stl_;
    std::string complex_obj_;
    std::string very_complex_obj_;

    std::vector<BenchmarkResult> benchmark_results_;
    std::chrono::time_point<std::chrono::high_resolution_clock> start_time_;
    std::chrono::duration<double> total_benchmark_time_;
};

// Benchmark mesh loading performance
TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, MeshLoading_STLSmall, 50.0) {
    PerformanceTimer timer;
    auto mesh = load_test_mesh(small_cube_stl_);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshLoading_STLSmall", elapsed, 50.0);
    EXPECT_GT(mesh.vertices.size(), 0);
    record_benchmark_result("MeshLoading_STLSmall", elapsed, true, mesh.vertices.size());
}

TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, MeshLoading_STLLarge, 100.0) {
    PerformanceTimer timer;
    auto mesh = load_test_mesh(large_cube_stl_);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshLoading_STLLarge", elapsed, 100.0);
    EXPECT_GT(mesh.vertices.size(), 0);
    record_benchmark_result("MeshLoading_STLLarge", elapsed, true, mesh.vertices.size());
}

TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, MeshLoading_OBJComplex, 200.0) {
    PerformanceTimer timer;
    auto mesh = load_test_mesh(complex_obj_);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshLoading_OBJComplex", elapsed, 200.0);
    EXPECT_GT(mesh.vertices.size(), 0);
    record_benchmark_result("MeshLoading_OBJComplex", elapsed, true, mesh.vertices.size());
}

// Benchmark mesh slicing performance
TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, MeshSlicing_SmallCube, 100.0) {
    auto mesh = load_test_mesh(small_cube_stl_);
    engine::SlicingParameters params;
    params.layer_height = 0.2;

    PerformanceTimer timer;
    auto slice_result = slicer_->slice_mesh(mesh, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshSlicing_SmallCube", elapsed, 100.0);
    EXPECT_TRUE(slice_result.is_valid());
    record_benchmark_result("MeshSlicing_SmallCube", elapsed, true, slice_result.layers.size());
}

TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, MeshSlicing_LargeSphere, 500.0) {
    auto mesh = load_test_mesh(large_sphere_stl_);
    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.enable_adaptive_layer_height = true;

    PerformanceTimer timer;
    auto slice_result = slicer_->slice_mesh(mesh, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshSlicing_LargeSphere", elapsed, 500.0);
    EXPECT_TRUE(slice_result.is_valid());
    record_benchmark_result("MeshSlicing_LargeSphere", elapsed, true, slice_result.layers.size());
}

TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, MeshSlicing_ComplexOBJ, 1000.0) {
    auto mesh = load_test_mesh(complex_obj_);
    engine::SlicingParameters params;
    params.layer_height = 0.15;
    params.enable_support_detection = true;
    params.enable_surface_detection = true;

    PerformanceTimer timer;
    auto slice_result = slicer_->slice_mesh(mesh, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MeshSlicing_ComplexOBJ", elapsed, 1000.0);
    EXPECT_TRUE(slice_result.is_valid());
    record_benchmark_result("MeshSlicing_ComplexOBJ", elapsed, true, slice_result.layers.size());
}

// Benchmark layer generation performance
TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, LayerGeneration_Adaptive, 300.0) {
    auto mesh = load_test_mesh(large_sphere_stl_);
    engine::SlicingParameters params;
    params.layer_height = 0.2;
    params.enable_adaptive_layer_height = true;
    params.adaptive_quality = engine::AdaptiveQuality::HIGH;

    PerformanceTimer timer;
    auto layer_result = layer_generator_->generate_layers(mesh, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LayerGeneration_Adaptive", elapsed, 300.0);
    EXPECT_TRUE(layer_result.is_valid());
    record_benchmark_result("LayerGeneration_Adaptive", elapsed, true, layer_result.layers.size());
}

TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, LayerGeneration_SupportDetection, 400.0) {
    auto mesh = load_test_mesh(large_sphere_stl_);
    engine::SlicingParameters params;
    params.layer_height = 0.15;
    params.enable_support_detection = true;
    params.support_angle_threshold = 45.0;

    PerformanceTimer timer;
    auto layer_result = layer_generator_->generate_layers(mesh, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("LayerGeneration_SupportDetection", elapsed, 400.0);
    EXPECT_TRUE(layer_result.is_valid());
    record_benchmark_result("LayerGeneration_SupportDetection", elapsed, true, layer_result.layers.size());
}

// Benchmark G-code generation performance
TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, GCodeGeneration_Simple, 50.0) {
    auto mesh = load_test_mesh(small_cube_stl_);
    engine::SlicingParameters params;
    params.layer_height = 0.2;

    auto layer_result = layer_generator_->generate_layers(mesh, params);
    EXPECT_TRUE(layer_result.is_valid());

    engine::ToolpathPlanner planner;
    auto toolpath_result = planner.plan_toolpaths(layer_result.layers, params);
    EXPECT_TRUE(toolpath_result.is_valid());

    PerformanceTimer timer;
    auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("GCodeGeneration_Simple", elapsed, 50.0);
    EXPECT_TRUE(gcode_result.is_valid());
    record_benchmark_result("GCodeGeneration_Simple", elapsed, true, gcode_result.line_count);
}

TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, GCodeGeneration_Complex, 200.0) {
    auto mesh = load_test_mesh(complex_obj_);
    engine::SlicingParameters params;
    params.layer_height = 0.1;
    params.enable_multi_material = true;

    auto layer_result = layer_generator_->generate_layers(mesh, params);
    EXPECT_TRUE(layer_result.is_valid());

    engine::ToolpathPlanner planner;
    auto toolpath_result = planner.plan_toolpaths(layer_result.layers, params);
    EXPECT_TRUE(toolpath_result.is_valid());

    PerformanceTimer timer;
    auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("GCodeGeneration_Complex", elapsed, 200.0);
    EXPECT_TRUE(gcode_result.is_valid());
    record_benchmark_result("GCodeGeneration_Complex", elapsed, true, gcode_result.line_count);
}

// Benchmark memory usage
TURBOSNAIL_TEST_F(ComprehensivePerformanceBenchmarks, MemoryUsage_LargeMesh) {
    size_t baseline_memory = get_current_memory_usage();
    auto mesh = load_test_mesh(very_complex_obj_);
    size_t after_load_memory = get_current_memory_usage();

    engine::SlicingParameters params;
    params.layer_height = 0.1;

    auto layer_result = layer_generator_->generate_layers(mesh, params);
    size_t after_slicing_memory = get_current_memory_usage();

    EXPECT_GT(mesh.vertices.size(), 1000) << "Should load large mesh";
    EXPECT_LT(after_slicing_memory - baseline_memory, 200 * 1024 * 1024)
        << "Memory usage should be reasonable (< 200MB)";

    double memory_increase_mb = (after_slicing_memory - baseline_memory) / (1024.0 * 1024.0);
    record_benchmark_result("MemoryUsage_LargeMesh", 0.0, true, mesh.vertices.size(),
                           std::to_string(memory_increase_mb) + "MB increase");
}

// Benchmark concurrent operations
TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, ConcurrentOperations_MultipleFiles, 1000.0) {
    std::vector<std::string> test_files = {small_cube_stl_, large_sphere_stl_, complex_obj_};
    std::vector<std::future<std::pair<bool, double>>> futures;

    PerformanceTimer timer;

    // Launch concurrent slicing operations
    for (const auto& file : test_files) {
        futures.push_back(std::async(std::launch::async, [&]() {
            try {
                auto mesh = load_test_mesh(file);
                engine::SlicingParameters params;
                params.layer_height = 0.2;

                auto start = std::chrono::high_resolution_clock::now();
                auto result = slicer_->slice_mesh(mesh, params);
                auto end = std::chrono::high_resolution_clock::now();

                double elapsed = std::chrono::duration<double, std::milli>(end - start).count();
                return std::make_pair(result.is_valid(), elapsed);
            } catch (...) {
                return std::make_pair(false, 0.0);
            }
        }));
    }

    // Wait for all operations to complete
    int success_count = 0;
    double total_time = 0.0;
    for (auto& future : futures) {
        auto result = future.get();
        if (result.first) success_count++;
        total_time += result.second;
    }

    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("ConcurrentOperations_MultipleFiles", elapsed, 1000.0);
    EXPECT_EQ(success_count, test_files.size()) << "All concurrent operations should succeed";

    record_benchmark_result("ConcurrentOperations_MultipleFiles", elapsed, true, test_files.size(),
                           std::to_string(success_count) + "/" + std::to_string(test_files.size()) + " successful");
}

// Stress test with very large datasets
TURBOSNAIL_STRESS_TEST_F(ComprehensivePerformanceBenchmarks, StressTest_VeryLargeMesh) {
    size_t baseline_memory = get_current_memory_usage();
    auto mesh = load_test_mesh(very_complex_obj_);

    EXPECT_GT(mesh.vertices.size(), 1000) << "Should have substantial geometry";

    engine::SlicingParameters params;
    params.layer_height = 0.05; // Very thin layers
    params.enable_adaptive_layer_height = true;
    params.enable_support_detection = true;

    PerformanceTimer timer;
    auto layer_result = layer_generator_->generate_layers(mesh, params);
    double elapsed = timer.elapsed_ms();

    EXPECT_TRUE(layer_result.is_valid()) << "Should handle very large mesh without crashing";
    EXPECT_GT(layer_result.layers.size(), 100) << "Should generate many layers";
    EXPECT_LT(elapsed, 5000.0) << "Should complete within reasonable time";

    size_t final_memory = get_current_memory_usage();
    EXPECT_LT(final_memory - baseline_memory, 500 * 1024 * 1024)
        << "Memory usage should be bounded";

    record_benchmark_result("StressTest_VeryLargeMesh", elapsed, true, layer_result.layers.size(),
                           std::to_string(layer_result.layers.size()) + " layers");
}

// Scalability benchmarks
TURBOSNAIL_TEST_F(ComprehensivePerformanceBenchmarks, Scalability_TriangleCount) {
    std::vector<std::pair<std::string, size_t>> test_cases = {
        {"small", 1000},
        {"medium", 10000},
        {"large", 50000}
    };

    for (const auto& [name, target_triangles] : test_cases) {
        // Create test mesh with target triangle count
        io::Mesh test_mesh;
        for (size_t i = 0; i < target_triangles / 12; ++i) {
            double offset = i * 2.0;
            double size = 1.0;

            // Add cube vertices
            for (int j = 0; j < 8; ++j) {
                test_mesh.vertices.push_back({
                    offset + (j & 1 ? size/2 : -size/2),
                    (j & 2 ? size/2 : -size/2),
                    (j & 4 ? size/2 : -size/2)
                });
            }

            size_t base_idx = test_mesh.vertices.size() - 8;
            // Add cube faces (12 triangles)
            std::vector<std::vector<size_t>> cube_faces = {
                {base_idx + 0, base_idx + 1, base_idx + 2}, {base_idx + 0, base_idx + 2, base_idx + 3},
                {base_idx + 4, base_idx + 7, base_idx + 6}, {base_idx + 4, base_idx + 6, base_idx + 5},
                {base_idx + 0, base_idx + 4, base_idx + 5}, {base_idx + 0, base_idx + 5, base_idx + 1},
                {base_idx + 2, base_idx + 6, base_idx + 7}, {base_idx + 2, base_idx + 7, base_idx + 3},
                {base_idx + 0, base_idx + 3, base_idx + 7}, {base_idx + 0, base_idx + 7, base_idx + 4},
                {base_idx + 1, base_idx + 5, base_idx + 6}, {base_idx + 1, base_idx + 6, base_idx + 2}
            };

            test_mesh.faces.insert(test_mesh.faces.end(), cube_faces.begin(), cube_faces.end());
        }

        test_mesh.vertex_count = test_mesh.vertices.size();
        test_mesh.face_count = test_mesh.faces.size();
        test_mesh.is_valid = true;

        engine::SlicingParameters params;
        params.layer_height = 0.2;

        PerformanceTimer timer;
        auto slice_result = slicer_->slice_mesh(test_mesh, params);
        double elapsed = timer.elapsed_ms();

        EXPECT_TRUE(slice_result.is_valid()) << "Should handle " << name << " mesh";

        double triangles_per_second = (test_mesh.faces.size() * 3) / (elapsed / 1000.0);
        record_benchmark_result("Scalability_TriangleCount_" + name, elapsed, true,
                             test_mesh.faces.size() * 3, std::to_string(triangles_per_second) + " triangles/sec");
    }
}

// Overall system performance benchmark
TURBOSNAIL_PERFORMANCE_TEST_F(ComprehensivePerformanceBenchmarks, FullPipeline_Performance, 2000.0) {
    // Test the complete pipeline with a complex model
    auto mesh = load_test_mesh(complex_obj_);
    engine::SlicingParameters params;
    params.layer_height = 0.15;
    params.enable_adaptive_layer_height = true;
    params.enable_support_detection = true;
    params.enable_multi_material = true;

    PerformanceTimer timer;

    // Complete pipeline: Load -> Slice -> Layer Gen -> Toolpath -> G-code
    auto layer_result = layer_generator_->generate_layers(mesh, params);
    EXPECT_TRUE(layer_result.is_valid());

    engine::ToolpathPlanner planner;
    auto toolpath_result = planner.plan_toolpaths(layer_result.layers, params);
    EXPECT_TRUE(toolpath_result.is_valid());

    auto gcode_result = gcode_generator_->generate_gcode(toolpath_result.toolpaths, params);
    EXPECT_TRUE(gcode_result.is_valid());

    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("FullPipeline_Performance", elapsed, 2000.0);

    record_benchmark_result("FullPipeline_Performance", elapsed, true, gcode_result.line_count,
                           std::to_string(layer_result.layers.size()) + " layers, " +
                           std::to_string(gcode_result.line_count) + " lines, " +
                           std::to_string(gcode_result.total_time) + "s print time");
}