/**
 * @file test_slicing_performance.cpp
 * @brief Performance benchmarks for slicing operations
 */

#include <gtest/gtest.h>
#include <benchmark/benchmark.h>
#include "../test_helpers.hpp"
#include "../../input/multi_format_loader.hpp"
#include "../../engine/slice_engine.hpp"
#include "../../config/gcode/print_config.hpp"

using namespace turbo_snail;
using namespace turbo_snail::testing;

class SlicingPerformanceTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("slicing_perf_test");
        loader_ = std::make_unique<io::MultiFormatLoader>();
        slicer_ = std::make_unique<engine::SliceEngine>();

        // Create test meshes of different sizes
        create_test_meshes();
    }

    void TearDown() override {
        slicer_.reset();
        loader_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<io::MultiFormatLoader> loader_;
    std::unique_ptr<engine::SliceEngine> slicer_;

    std::vector<std::pair<std::string, size_t>> test_meshes_;

    void create_test_meshes() {
        // Create test meshes with different triangle counts
        std::vector<size_t> triangle_counts = {
            1000,      // Small mesh
            10000,     // Medium mesh
            50000,     // Large mesh
            100000,    // Very large mesh
            200000     // Extra large mesh
        };

        for (size_t count : triangle_counts) {
            std::string filename = temp_dir_->get_path("mesh_" + std::to_string(count) + ".stl");
            create_test_mesh(filename, count);
            test_meshes_.emplace_back(filename, count);
        }
    }

    void create_test_mesh(const std::string& filename, size_t triangle_count) {
        std::ofstream out(filename, std::ios::binary);

        // STL header
        char header[80] = {0};
        snprintf(header, sizeof(header), "Performance Test Mesh - %zu triangles", triangle_count);
        out.write(header, 80);

        uint32_t num_triangles = static_cast<uint32_t>(triangle_count);
        out.write(reinterpret_cast<const char*>(&num_triangles), sizeof(num_triangles));

        // Generate pseudo-random triangles for performance testing
        std::mt19937 gen(12345 + triangle_count);  // Deterministic but varied
        std::uniform_real_distribution<double> dist(-50.0, 50.0);

        for (size_t i = 0; i < triangle_count; ++i) {
            // Random normal
            float normal[3] = {
                static_cast<float>(dist(gen)),
                static_cast<float>(dist(gen)),
                static_cast<float>(dist(gen))
            };
            out.write(reinterpret_cast<const char*>(normal), sizeof(normal));

            // Random vertices forming a triangle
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
};

// Performance benchmark for mesh loading
TURBOSNAIL_TEST_F(SlicingPerformanceTest, Mesh_Loading_Performance) {
    std::vector<double> loading_times;
    std::vector<size_t> triangle_counts;

    for (const auto& [filename, triangle_count] : test_meshes_) {
        auto start_time = std::chrono::high_resolution_clock::now();

        io::LoadingParameters load_params;
        auto result = loader_->load_model(filename, load_params);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

        loading_times.push_back(duration.count());
        triangle_counts.push_back(triangle_count);

        EXPECT_TRUE(result.is_valid()) << "Failed to load mesh with " << triangle_count << " triangles";

        std::cout << "Loaded " << triangle_count << " triangles in " << duration.count() << " μs ("
                  << (triangle_count * 1000000.0 / duration.count()) << " triangles/second)\n";
    }

    // Verify performance scaling is reasonable (should be roughly linear)
    for (size_t i = 1; i < loading_times.size(); ++i) {
        double expected_time = loading_times[i-1] * (static_cast<double>(triangle_counts[i]) / triangle_counts[i-1]);
        double actual_time = loading_times[i];
        double ratio = actual_time / expected_time;

        // Allow for some overhead but should be roughly linear
        EXPECT_LT(ratio, 2.0) << "Loading time scaling should be roughly linear";
    }
}

// Performance benchmark for slicing operations
TURBOSNAIL_TEST_F(SlicingPerformanceTest, Slicing_Performance) {
    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;
    slice_params.wall_thickness = 0.8;
    slice_params.infill_density = 20.0;
    slice_params.print_speed = 60.0;

    std::vector<double> slicing_times;
    std::vector<size_t> triangle_counts;

    for (const auto& [filename, triangle_count] : test_meshes_) {
        // Load mesh first
        io::LoadingParameters load_params;
        auto mesh_result = loader_->load_model(filename, load_params);
        TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

        // Measure slicing performance
        auto start_time = std::chrono::high_resolution_clock::now();
        auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
        auto end_time = std::chrono::high_resolution_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

        slicing_times.push_back(duration.count());
        triangle_counts.push_back(triangle_count);

        EXPECT_TRUE(slice_result.is_valid) << "Failed to slice mesh with " << triangle_count << " triangles";

        std::cout << "Sliced " << triangle_count << " triangles in " << duration.count() << " μs, "
                  << slice_result.layers.size() << " layers ("
                  << (triangle_count * 1000000.0 / duration.count()) << " triangles/second)\n";
    }

    // Analyze performance scaling
    for (size_t i = 1; i < slicing_times.size(); ++i) {
        double expected_time = slicing_times[i-1] * (static_cast<double>(triangle_counts[i]) / triangle_counts[i-1]);
        double actual_time = slicing_times[i];
        double ratio = actual_time / expected_time;

        // Slicing should scale reasonably with triangle count
        EXPECT_LT(ratio, 3.0) << "Slicing time scaling should be reasonable";
    }
}

// Performance benchmark for different layer heights
TURBOSNAIL_TEST_F(SlicingPerformanceTest, Layer_Height_Performance) {
    // Use medium mesh for layer height tests
    auto mesh_info = test_meshes_[2];  // 50k triangles
    io::LoadingParameters load_params;
    auto mesh_result = loader_->load_model(mesh_info.first, load_params);
    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    std::vector<double> layer_heights = {0.05, 0.1, 0.2, 0.3, 0.4, 0.5};
    std::vector<double> slicing_times;
    std::vector<size_t> layer_counts;

    for (double layer_height : layer_heights) {
        engine::SlicingParameters params;
        params.layer_height = layer_height;
        params.wall_thickness = 0.8;
        params.infill_density = 20.0;
        params.print_speed = 60.0;

        auto start_time = std::chrono::high_resolution_clock::now();
        auto slice_result = slicer_->slice_mesh(mesh_result.mesh, params);
        auto end_time = std::chrono::high_resolution_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

        slicing_times.push_back(duration.count());
        layer_counts.push_back(slice_result.layers.size());

        std::cout << "Layer height " << layer_height << "mm: " << duration.count() << " μs, "
                  << slice_result.layers.size() << " layers\n";
    }

    // Verify that more layers (smaller layer height) takes longer
    for (size_t i = 1; i < slicing_times.size(); ++i) {
        if (layer_counts[i] > layer_counts[i-1]) {
            EXPECT_GE(slicing_times[i], slicing_times[i-1] * 0.8)
                << "More layers should generally take more time";
        }
    }
}

// Performance benchmark for different infill densities
TURBOSNAIL_TEST_F(SlicingPerformanceTest, Infill_Density_Performance) {
    // Use medium mesh for infill tests
    auto mesh_info = test_meshes_[2];  // 50k triangles
    io::LoadingParameters load_params;
    auto mesh_result = loader_->load_model(mesh_info.first, load_params);
    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    std::vector<double> infill_densities = {0.0, 10.0, 20.0, 40.0, 60.0, 80.0, 100.0};
    std::vector<double> slicing_times;

    for (double infill_density : infill_densities) {
        engine::SlicingParameters params;
        params.layer_height = 0.2;
        params.wall_thickness = 0.8;
        params.infill_density = infill_density;
        params.print_speed = 60.0;

        auto start_time = std::chrono::high_resolution_clock::now();
        auto slice_result = slicer_->slice_mesh(mesh_result.mesh, params);
        auto end_time = std::chrono::high_resolution_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);

        slicing_times.push_back(duration.count());

        std::cout << "Infill density " << infill_density << "%: " << duration.count() << " μs\n";
    }

    // Higher infill density should generally take longer
    for (size_t i = 1; i < slicing_times.size(); ++i) {
        if (infill_densities[i] > infill_densities[i-1]) {
            EXPECT_GE(slicing_times[i], slicing_times[i-1] * 0.9)
                << "Higher infill density should generally take more time";
        }
    }
}

// Memory usage benchmark
TURBOSNAIL_TEST_F(SlicingPerformanceTest, Memory_Usage_Benchmark) {
    std::vector<size_t> memory_usage;
    std::vector<size_t> triangle_counts;

    for (const auto& [filename, triangle_count] : test_meshes_) {
        io::LoadingParameters load_params;
        auto mesh_result = loader_->load_model(filename, load_params);
        TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

        // Measure memory before slicing
        size_t memory_before = measure_memory_usage();

        engine::SlicingParameters slice_params;
        slice_params.layer_height = 0.2;
        slice_params.wall_thickness = 0.8;
        slice_params.infill_density = 20.0;

        auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);

        // Measure memory after slicing
        size_t memory_after = measure_memory_usage();
        size_t memory_used = memory_after - memory_before;

        memory_usage.push_back(memory_used);
        triangle_counts.push_back(triangle_count);

        EXPECT_TRUE(slice_result.is_valid);

        std::cout << "Mesh with " << triangle_count << " triangles used "
                  << memory_used << " bytes ("
                  << (memory_used / triangle_count) << " bytes/triangle)\n";
    }

    // Memory usage should scale roughly linearly with triangle count
    for (size_t i = 1; i < memory_usage.size(); ++i) {
        double expected_memory = memory_usage[i-1] * (static_cast<double>(triangle_counts[i]) / triangle_counts[i-1]);
        double actual_memory = static_cast<double>(memory_usage[i]);
        double ratio = actual_memory / expected_memory;

        EXPECT_LT(ratio, 2.0) << "Memory usage scaling should be reasonable";
    }
}

// Performance regression test (establishes baseline)
TURBOSNAIL_TEST_F(SlicingPerformanceTest, Performance_Regression_Test) {
    // This test establishes performance baselines for regression detection
    std::map<size_t, double> baseline_times = {
        {1000, 1000.0},     // 1k triangles: ~1ms
        {10000, 5000.0},    // 10k triangles: ~5ms
        {50000, 20000.0},   // 50k triangles: ~20ms
        {100000, 40000.0},  // 100k triangles: ~40ms
        {200000, 80000.0}   // 200k triangles: ~80ms
    };

    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;
    slice_params.wall_thickness = 0.8;
    slice_params.infill_density = 20.0;

    for (const auto& [filename, triangle_count] : test_meshes_) {
        io::LoadingParameters load_params;
        auto mesh_result = loader_->load_model(filename, load_params);
        TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

        // Multiple runs for more accurate measurement
        const int num_runs = 5;
        double total_time = 0.0;

        for (int run = 0; run < num_runs; ++run) {
            auto start_time = std::chrono::high_resolution_clock::now();
            auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
            auto end_time = std::chrono::high_resolution_clock::now();

            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
            total_time += duration.count();
            EXPECT_TRUE(slice_result.is_valid);
        }

        double average_time = total_time / num_runs;
        double baseline_time = baseline_times[triangle_count];

        // Allow 50% performance regression tolerance
        double max_allowed_time = baseline_time * 1.5;

        std::cout << triangle_count << " triangles: " << average_time << " μs (baseline: "
                  << baseline_time << " μs, max allowed: " << max_allowed_time << " μs)\n";

        EXPECT_LT(average_time, max_allowed_time)
            << "Performance regression detected for " << triangle_count << " triangles";
    }
}

// Google Benchmark tests
static void BM_MeshLoading(benchmark::State& state) {
    // Setup for benchmark
    auto temp_dir = std::make_unique<TemporaryDirectory>("bm_mesh_loading");
    auto loader = std::make_unique<io::MultiFormatLoader>();

    size_t triangle_count = state.range(0);
    std::string filename = temp_dir->get_path("benchmark_mesh_" + std::to_string(triangle_count) + ".stl");

    // Create benchmark mesh
    std::ofstream out(filename, std::ios::binary);
    char header[80] = {0};
    out.write(header, 80);
    uint32_t num_triangles = static_cast<uint32_t>(triangle_count);
    out.write(reinterpret_cast<const char*>(&num_triangles), sizeof(num_triangles));

    std::mt19937 gen(12345);
    std::uniform_real_distribution<double> dist(-50.0, 50.0);

    for (size_t i = 0; i < triangle_count; ++i) {
        float normal[3] = {
            static_cast<float>(dist(gen)),
            static_cast<float>(dist(gen)),
            static_cast<float>(dist(gen))
        };
        out.write(reinterpret_cast<const char*>(normal), sizeof(normal));

        for (int j = 0; j < 3; ++j) {
            float vertex[3] = {
                static_cast<float>(dist(gen)),
                static_cast<float>(dist(gen)),
                static_cast<float>(dist(gen))
            };
            out.write(reinterpret_cast<const char*>(vertex), sizeof(vertex));
        }

        uint16_t attr_count = 0;
        out.write(reinterpret_cast<const char*>(&attr_count), sizeof(attr_count));
    }

    io::LoadingParameters load_params;

    // Benchmark loop
    for (auto _ : state) {
        auto result = loader->load_model(filename, load_params);
        benchmark::DoNotOptimize(result.is_valid());
    }

    state.SetItemsProcessed(state.iterations() * triangle_count);
    state.SetBytesProcessed(state.iterations() * triangle_count * 3 * 3 * sizeof(float));  // 3 vertices * 3 coords * float size
}

BENCHMARK(BM_MeshLoading)->RangeMultiplier(10)->Range(1000, 100000);

static void BM_MeshSlicing(benchmark::State& state) {
    // Setup
    auto temp_dir = std::make_unique<TemporaryDirectory>("bm_mesh_slicing");
    auto loader = std::make_unique<io::MultiFormatLoader>();
    auto slicer = std::make_unique<engine::SliceEngine>();

    size_t triangle_count = state.range(0);
    std::string filename = temp_dir->get_path("benchmark_mesh_" + std::to_string(triangle_count) + ".stl");

    // Create benchmark mesh
    std::ofstream out(filename, std::ios::binary);
    char header[80] = {0};
    out.write(header, 80);
    uint32_t num_triangles = static_cast<uint32_t>(triangle_count);
    out.write(reinterpret_cast<const char*>(&num_triangles), sizeof(num_triangles));

    std::mt19937 gen(12345);
    std::uniform_real_distribution<double> dist(-50.0, 50.0);

    for (size_t i = 0; i < triangle_count; ++i) {
        float normal[3] = {
            static_cast<float>(dist(gen)),
            static_cast<float>(dist(gen)),
            static_cast<float>(dist(gen))
        };
        out.write(reinterpret_cast<const char*>(normal), sizeof(normal));

        for (int j = 0; j < 3; ++j) {
            float vertex[3] = {
                static_cast<float>(dist(gen)),
                static_cast<float>(dist(gen)),
                static_cast<float>(dist(gen))
            };
            out.write(reinterpret_cast<const char*>(vertex), sizeof(vertex));
        }

        uint16_t attr_count = 0;
        out.write(reinterpret_cast<const char*>(attr_count), sizeof(attr_count));
    }

    // Load mesh once
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(filename, load_params);

    engine::SlicingParameters slice_params;
    slice_params.layer_height = 0.2;
    slice_params.wall_thickness = 0.8;
    slice_params.infill_density = 20.0;

    // Benchmark loop
    for (auto _ : state) {
        auto result = slicer->slice_mesh(mesh_result.mesh, slice_params);
        benchmark::DoNotOptimize(result.is_valid);
        benchmark::DoNotOptimize(result.layers.size());
    }

    state.SetItemsProcessed(state.iterations() * triangle_count);
}

BENCHMARK(BM_MeshSlicing)->RangeMultiplier(10)->Range(1000, 100000);

// Helper method for memory measurement
size_t SlicingPerformanceTest::measure_memory_usage() {
    // Platform-specific memory measurement
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc));
    return pmc.WorkingSetSize;
#else
    // Linux/macOS memory measurement would go here
    return 0;  // Placeholder
#endif
}