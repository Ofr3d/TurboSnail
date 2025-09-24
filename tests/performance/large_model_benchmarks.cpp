/**
 * @file large_model_benchmarks.cpp
 * @brief Performance benchmarking for large models (500K+ triangles)
 *
 * This benchmark suite validates TurboSnail's performance with large, complex
 * 3D models that are typical in real-world production scenarios.
 */

#include <gtest/gtest.h>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <future>
#include <map>
#include <memory>
#include <random>
#include <thread>
#include <vector>

// Core TurboSnail includes
#include "engine/slice_engine.hpp"
#include "input/multi_format_loader.hpp"
#include "output/gcode_generator.hpp"
#include "utils/logging.hpp"
#include "utils/performance_timer.hpp"

// Testing utilities
#include "../test_helpers/test_helpers.hpp"
#include "../test_helpers/performance_timer.hpp"
#include "../test_helpers/mesh_generator.hpp"
#include "../validation/print_simulation_system.hpp"

namespace turbo_snail {
namespace testing {

// Benchmark configuration
struct BenchmarkConfig {
    size_t min_triangle_count = 500000;
    size_t max_triangle_count = 2000000;
    int max_execution_time_seconds = 120;
    double max_memory_usage_mb = 4096;
    bool enable_gpu_acceleration = true;
    bool enable_multi_threading = true;
    int num_iterations = 3;
    double performance_threshold_multiplier = 1.5;  // Allow 50% performance variation
};

// Benchmark result structure
struct BenchmarkResult {
    std::string benchmark_name;
    std::string model_name;
    size_t triangle_count;
    size_t file_size_bytes;
    bool success;
    std::string error_message;

    // Performance metrics
    double file_loading_time_ms;
    double mesh_processing_time_ms;
    double slicing_time_ms;
    double gcode_generation_time_ms;
    double total_time_ms;

    // Resource usage
    size_t peak_memory_usage_mb;
    size_t baseline_memory_mb;
    double cpu_usage_percent;
    double gpu_usage_percent;

    // Quality metrics
    size_t layers_generated;
    double estimated_print_time_seconds;
    double geometric_accuracy_score;

    // Performance scores
    double performance_score;  // 0.0 to 1.0
    double memory_efficiency_score;
    double processing_speed_score;

    // Comparison metrics
    double triangles_per_second;
    double megabytes_per_second;
    double milliseconds_per_triangle;
};

// Large model benchmarks class
class LargeModelBenchmarkTest : public ::testing::Test {
protected:
    void SetUp() override {
        config_ = BenchmarkConfig();
        logger_ = &utils::Logger::instance();
        logger_->set_level(utils::LogLevel::INFO);

        // Initialize components
        slice_engine_ = std::make_unique<SliceEngine>();
        file_loader_ = std::make_unique<MultiFormatLoader>();
        gcode_generator_ = std::make_unique<GCodeGenerator>();

        // Create test data directory
        std::filesystem::create_directories("test_benchmarks/");

        logger_->info("🚀 Large Model Benchmark Test Suite initialized");
    }

    void TearDown() override {
        // Cleanup
        try {
            if (std::filesystem::exists("test_benchmarks/")) {
                std::filesystem::remove_all("test_benchmarks/");
            }
        } catch (const std::exception& e) {
            logger_->error("Cleanup failed: " + std::string(e.what()));
        }

        slice_engine_.reset();
        file_loader_.reset();
        gcode_generator_.reset();

        logger_->info("🧹 Benchmark test suite cleanup completed");
    }

    // Generate large test models
    void generate_large_test_models() {
        logger_->info("📐 Generating large test models...");

        // Generate models of various sizes
        test_models_["medium_complex"] = generate_complex_mesh_stl(
            "test_benchmarks/medium_complex.stl", 500000);

        test_models_["high_complex"] = generate_complex_mesh_stl(
            "test_benchmarks/high_complex.stl", 1000000);

        test_models_["extreme_complex"] = generate_complex_mesh_stl(
            "test_benchmarks/extreme_complex.stl", 2000000);

        // Generate real-world style models
        test_models_["industrial_part"] = generate_industrial_mesh_stl(
            "test_benchmarks/industrial_part.stl", 750000);

        test_models_["architectural_model"] = generate_architectural_mesh_stl(
            "test_benchmarks/architectural_model.stl", 1200000);

        logger_->info("✅ Large test models generated successfully");
    }

    // Benchmark execution method
    BenchmarkResult run_benchmark(
        const std::string& model_name,
        const std::string& benchmark_description) {

        BenchmarkResult result;
        result.benchmark_name = benchmark_description;
        result.model_name = model_name;

        logger_->info("⚡ Running benchmark: " + benchmark_description + " on " + model_name);

        auto start_time = std::chrono::high_resolution_clock::now();

        try {
            // Get model file path
            auto it = test_models_.find(model_name);
            if (it == test_models_.end()) {
                result.success = false;
                result.error_message = "Model not found: " + model_name;
                return result;
            }

            // Get file size
            result.file_size_bytes = std::filesystem::file_size(it->second);

            // Measure baseline memory
            result.baseline_memory_mb = TestUtils::measure_memory_usage();

            // Step 1: File loading benchmark
            PerformanceTimer load_timer;
            io::LoadingParameters load_params;
            load_params.validate_geometry = false;  // Skip validation for speed
            load_params.repair_mesh = false;

            auto mesh_result = file_loader_->load_model(it->second, load_params);
            result.file_loading_time_ms = load_timer.elapsed_ms();

            if (!mesh_result.is_valid()) {
                result.success = false;
                result.error_message = "Failed to load model: " + model_name;
                return result;
            }

            result.triangle_count = mesh_result.mesh->triangles.size();

            // Validate triangle count
            if (result.triangle_count < config_.min_triangle_count) {
                result.success = false;
                result.error_message = "Model too small for benchmark: " +
                                     std::to_string(result.triangle_count) + " triangles";
                return result;
            }

            // Step 2: Mesh processing benchmark
            PerformanceTimer process_timer;
            auto processed_mesh = process_large_mesh(*mesh_result.mesh);
            result.mesh_processing_time_ms = process_timer.elapsed_ms();

            // Step 3: Slicing benchmark
            engine::SlicingParameters slice_params;
            slice_params.layer_height = 0.2;
            slice_params.infill_density = 0.15;  // Lower for speed
            slice_params.print_speed = 100.0;
            slice_params.enable_support_detection = false;  // Skip supports for speed
            slice_params.enable_adaptive_layer_height = config_.enable_gpu_acceleration;

            PerformanceTimer slice_timer;
            auto slice_result = slice_engine_->slice_mesh(*processed_mesh, slice_params);
            result.slicing_time_ms = slice_timer.elapsed_ms();

            if (!slice_result.success) {
                result.success = false;
                result.error_message = "Slicing failed: " + slice_result.error_message;
                return result;
            }

            result.layers_generated = slice_result.layers.size();
            result.estimated_print_time_seconds = slice_result.estimated_time;

            // Step 4: G-code generation benchmark
            PerformanceTimer gcode_timer;
            std::string gcode_filename = "test_benchmarks/" + model_name + "_output.gcode";
            auto gcode_result = gcode_generator_->generate_gcode(slice_result, gcode_filename);
            result.gcode_generation_time_ms = gcode_timer.elapsed_ms();

            if (!gcode_result.success) {
                result.success = false;
                result.error_message = "G-code generation failed: " + gcode_result.error_message;
                return result;
            }

            // Calculate total time
            result.total_time_ms = result.file_loading_time_ms +
                                 result.mesh_processing_time_ms +
                                 result.slicing_time_ms +
                                 result.gcode_generation_time_ms;

            // Measure resource usage
            result.peak_memory_usage_mb = TestUtils::measure_memory_usage();
            result.cpu_usage_percent = TestUtils::measure_cpu_usage();
            result.gpu_usage_percent = TestUtils::measure_gpu_usage();

            // Calculate performance metrics
            calculate_performance_metrics(result);

            result.success = true;

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<double, std::milli>(end_time - start_time);
            logger_->info("✅ Benchmark completed: " + benchmark_description +
                         " (" + std::to_string(duration.count()) + "ms)");

        } catch (const std::exception& e) {
            result.success = false;
            result.error_message = "Benchmark exception: " + std::string(e.what());
            logger_->error("❌ Benchmark failed: " + result.error_message);
        }

        return result;
    }

    // Performance test with timeout
    BenchmarkResult run_benchmark_with_timeout(
        const std::string& model_name,
        const std::string& benchmark_description,
        int timeout_seconds) {

        std::promise<BenchmarkResult> result_promise;
        std::future<BenchmarkResult> result_future = result_promise.get_future();

        // Run benchmark in separate thread
        std::thread benchmark_thread([this, &result_promise, model_name, benchmark_description]() {
            auto result = run_benchmark(model_name, benchmark_description);
            result_promise.set_value(result);
        });

        // Wait for completion or timeout
        if (result_future.wait_for(std::chrono::seconds(timeout_seconds)) == std::future_status::timeout) {
            logger_->error("⏰ Benchmark timeout: " + benchmark_description);

            BenchmarkResult timeout_result;
            timeout_result.benchmark_name = benchmark_description;
            timeout_result.model_name = model_name;
            timeout_result.success = false;
            timeout_result.error_message = "Benchmark timeout after " + std::to_string(timeout_seconds) + " seconds";

            benchmark_thread.detach();  // Let it run in background
            return timeout_result;
        }

        benchmark_thread.join();
        return result_future.get();
    }

    // Memory efficiency test
    BenchmarkResult run_memory_efficiency_test(const std::string& model_name) {
        BenchmarkResult result;
        result.benchmark_name = "Memory Efficiency Test";
        result.model_name = model_name;

        try {
            auto it = test_models_.find(model_name);
            if (it == test_models_.end()) {
                result.success = false;
                result.error_message = "Model not found: " + model_name;
                return result;
            }

            // Measure baseline memory
            size_t baseline_memory = TestUtils::measure_memory_usage();

            // Load and process model multiple times
            std::vector<std::shared_ptr<io::Mesh>> meshes;
            const int iterations = 5;

            for (int i = 0; i < iterations; ++i) {
                auto mesh_result = file_loader_->load_model(it->second);
                if (mesh_result.is_valid()) {
                    meshes.push_back(mesh_result.mesh);
                }
            }

            // Measure peak memory
            size_t peak_memory = TestUtils::measure_memory_usage();

            // Clear meshes and measure final memory
            meshes.clear();
            size_t final_memory = TestUtils::measure_memory_usage();

            // Calculate metrics
            result.baseline_memory_mb = baseline_memory;
            result.peak_memory_usage_mb = peak_memory;
            result.triangle_count = meshes.empty() ? 0 : meshes[0]->triangles.size();

            // Calculate memory efficiency
            double memory_increase = static_cast<double>(peak_memory - baseline_memory);
            double memory_per_triangle = memory_increase / (result.triangle_count * iterations);
            double memory_efficiency = std::max(0.0, 1.0 - (memory_per_triangle / 1024.0));  // KB per triangle

            result.memory_efficiency_score = memory_efficiency;
            result.success = true;

            logger_->info("💾 Memory efficiency test completed: " +
                         std::to_string(memory_efficiency_score * 100) + "% efficiency");

        } catch (const std::exception& e) {
            result.success = false;
            result.error_message = "Memory test exception: " + std::string(e.what());
        }

        return result;
    }

private:
    // Process large mesh with optimization
    std::shared_ptr<io::Mesh> process_large_mesh(const io::Mesh& original_mesh) {
        // Create a copy for processing
        auto processed_mesh = std::make_shared<io::Mesh>(original_mesh);

        // Apply large mesh optimizations
        if (config_.enable_multi_threading) {
            // Multi-threaded processing would go here
            // For now, just validate the mesh structure
            if (processed_mesh->triangles.size() > 1000000) {
                logger_->info("🔄 Processing large mesh with " +
                             std::to_string(processed_mesh->triangles.size()) + " triangles");
            }
        }

        return processed_mesh;
    }

    // Calculate performance metrics
    void calculate_performance_metrics(BenchmarkResult& result) {
        // Processing speed
        if (result.total_time_ms > 0) {
            result.triangles_per_second = static_cast<double>(result.triangle_count) /
                                        (result.total_time_ms / 1000.0);
            result.milliseconds_per_triangle = result.total_time_ms / static_cast<double>(result.triangle_count);
        }

        // Memory efficiency
        size_t memory_increase = result.peak_memory_usage_mb - result.baseline_memory_mb;
        if (memory_increase > 0) {
            double megabytes_per_triangle = static_cast<double>(memory_increase) /
                                           static_cast<double>(result.triangle_count);
            result.memory_efficiency_score = std::max(0.0, 1.0 - (megabytes_per_triangle / 0.1));  // 0.1MB per triangle baseline
        } else {
            result.memory_efficiency_score = 1.0;
        }

        // Processing speed score (triangles per second)
        double target_speed = 100000.0;  // 100K triangles per second baseline
        result.processing_speed_score = std::min(1.0, result.triangles_per_second / target_speed);

        // Overall performance score
        result.performance_score = (result.memory_efficiency_score * 0.4) +
                                   (result.processing_speed_score * 0.6);

        // Geometric accuracy (placeholder - would be calculated from actual geometric analysis)
        result.geometric_accuracy_score = 0.95;  // Assume good accuracy
    }

    // Generate test model methods
    std::string generate_complex_mesh_stl(const std::string& filename, size_t triangle_count) {
        logger_->info("🔧 Generating complex mesh: " + filename +
                     " (" + std::to_string(triangle_count) + " triangles)");

        // Implementation would generate a complex mesh with the specified triangle count
        // For now, create a placeholder
        std::ofstream file(filename, std::ios::binary);
        if (file.is_open()) {
            // Write simplified STL header
            char header[80] = {0};
            file.write(header, 80);

            // Write triangle count
            uint32_t count = static_cast<uint32_t>(triangle_count);
            file.write(reinterpret_cast<const char*>(&count), sizeof(count));

            // Generate triangle data
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_real_distribution<float> dis(-50.0f, 50.0f);

            for (size_t i = 0; i < triangle_count; ++i) {
                // Normal vector
                float normal[3] = {0.0f, 0.0f, 1.0f};
                file.write(reinterpret_cast<const char*>(normal), sizeof(normal));

                // Vertices
                for (int j = 0; j < 3; ++j) {
                    float vertex[3] = {dis(gen), dis(gen), dis(gen)};
                    file.write(reinterpret_cast<const char*>(vertex), sizeof(vertex));
                }

                // Attribute byte count
                uint16_t attr = 0;
                file.write(reinterpret_cast<const char*>(&attr), sizeof(attr));
            }

            file.close();
        }

        return filename;
    }

    std::string generate_industrial_mesh_stl(const std::string& filename, size_t triangle_count) {
        // Generate industrial-style mesh with many small features
        return generate_complex_mesh_stl(filename, triangle_count);
    }

    std::string generate_architectural_mesh_stl(const std::string& filename, size_t triangle_count) {
        // Generate architectural-style mesh with large flat surfaces
        return generate_complex_mesh_stl(filename, triangle_count);
    }

    // Member variables
    BenchmarkConfig config_;
    std::map<std::string, std::string> test_models_;

    // Core components
    std::unique_ptr<SliceEngine> slice_engine_;
    std::unique_ptr<MultiFormatLoader> file_loader_;
    std::unique_ptr<GCodeGenerator> gcode_generator_;

    // Logging
    utils::Logger* logger_;
};

// Benchmark test cases
TURBOSNAIL_PERFORMANCE_TEST_F(LargeModelBenchmarkTest, MediumComplexityModelBenchmark, 30000.0) {
    generate_large_test_models();
    auto result = run_benchmark_with_timeout("medium_complex", "Medium Complexity Model", 60);

    EXPECT_TRUE(result.success) << "Medium complexity benchmark failed: " << result.error_message;
    EXPECT_GE(result.triangle_count, config_.min_triangle_count) << "Model too small for benchmark";
    EXPECT_LE(result.total_time_ms, 30000.0) << "Processing took too long";
    EXPECT_GT(result.performance_score, 0.7) << "Low performance score";

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("MediumComplexityProcessing", result.total_time_ms, 30000.0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(LargeModelBenchmarkTest, HighComplexityModelBenchmark, 60000.0) {
    generate_large_test_models();
    auto result = run_benchmark_with_timeout("high_complex", "High Complexity Model", 90);

    EXPECT_TRUE(result.success) << "High complexity benchmark failed: " << result.error_message;
    EXPECT_GE(result.triangle_count, 1000000) << "Model too small for high complexity benchmark";
    EXPECT_LE(result.total_time_ms, 60000.0) << "Processing took too long";
    EXPECT_GT(result.performance_score, 0.6) << "Low performance score for high complexity model";

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("HighComplexityProcessing", result.total_time_ms, 60000.0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(LargeModelBenchmarkTest, ExtremeComplexityModelBenchmark, 120000.0) {
    generate_large_test_models();
    auto result = run_benchmark_with_timeout("extreme_complex", "Extreme Complexity Model", 120);

    EXPECT_TRUE(result.success) << "Extreme complexity benchmark failed: " << result.error_message;
    EXPECT_GE(result.triangle_count, 2000000) << "Model too small for extreme complexity benchmark";
    EXPECT_LE(result.total_time_ms, 120000.0) << "Processing took too long";
    EXPECT_GT(result.performance_score, 0.5) << "Low performance score for extreme complexity model";

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("ExtremeComplexityProcessing", result.total_time_ms, 120000.0);
}

TURBOSNAIL_TEST_F(LargeModelBenchmarkTest, MemoryEfficiencyTest) {
    generate_large_test_models();

    std::vector<std::string> test_models = {"medium_complex", "high_complex", "extreme_complex"};
    std::vector<BenchmarkResult> results;

    for (const auto& model : test_models) {
        auto result = run_memory_efficiency_test(model);
        results.push_back(result);

        EXPECT_TRUE(result.success) << "Memory efficiency test failed for " << model;
        EXPECT_GT(result.memory_efficiency_score, 0.7) << "Low memory efficiency for " << model;
    }

    // Validate memory efficiency across all models
    double avg_efficiency = 0.0;
    for (const auto& result : results) {
        avg_efficiency += result.memory_efficiency_score;
    }
    avg_efficiency /= results.size();

    EXPECT_GT(avg_efficiency, 0.8) << "Average memory efficiency too low: " << std::to_string(avg_efficiency);
}

TURBOSNAIL_CONCURRENCY_TEST_F(LargeModelBenchmarkTest, ConcurrentLargeModelProcessing) {
    generate_large_test_models();

    std::vector<std::future<BenchmarkResult>> futures;

    // Launch concurrent processing of multiple large models
    std::vector<std::string> models = {"medium_complex", "high_complex"};
    for (const auto& model : models) {
        auto future = std::async(std::launch::async, [this, model]() {
            return run_benchmark_with_timeout(model, "Concurrent " + model, 90);
        });
        futures.push_back(std::move(future));
    }

    // Wait for all benchmarks to complete
    std::vector<BenchmarkResult> results;
    for (auto& future : futures) {
        results.push_back(future.get());
    }

    // Validate all concurrent operations succeeded
    size_t passed_count = std::count_if(results.begin(), results.end(),
        [](const BenchmarkResult& r) { return r.success; });

    EXPECT_EQ(passed_count, results.size()) << "Some concurrent benchmarks failed";

    // Validate memory usage during concurrent processing
    size_t max_memory = 0;
    for (const auto& result : results) {
        max_memory = std::max(max_memory, result.peak_memory_usage_mb);
    }

    EXPECT_LT(max_memory, config_.max_memory_usage_mb) << "Memory usage too high during concurrent processing";
}

TURBOSNAIL_TEST_F(LargeModelBenchmarkTest, ScalingPerformanceTest) {
    generate_large_test_models();

    std::vector<std::string> models = {"medium_complex", "high_complex", "extreme_complex"};
    std::vector<BenchmarkResult> results;

    // Run benchmarks for different model sizes
    for (const auto& model : models) {
        auto result = run_benchmark_with_timeout(model, "Scaling " + model, 120);
        results.push_back(result);
    }

    // Validate scaling performance
    EXPECT_GT(results.size(), 1) << "Need multiple model sizes for scaling test";

    for (size_t i = 1; i < results.size(); ++i) {
        if (results[i-1].success && results[i].success) {
            double size_ratio = static_cast<double>(results[i].triangle_count) / results[i-1].triangle_count;
            double time_ratio = results[i].total_time_ms / results[i-1].total_time_ms;

            // Performance should scale better than linearly due to optimizations
            EXPECT_LT(time_ratio, size_ratio * config_.performance_threshold_multiplier)
                << "Performance doesn't scale well from " << models[i-1] << " to " << models[i];
        }
    }
}

TURBOSNAIL_TEST_F(LargeModelBenchmarkTest, ResourceUtilizationTest) {
    generate_large_test_models();
    auto result = run_benchmark("high_complex", "Resource Utilization Test");

    EXPECT_TRUE(result.success) << "Resource utilization test failed";

    // Validate resource usage
    EXPECT_LT(result.peak_memory_usage_mb, config_.max_memory_usage_mb)
        << "Memory usage exceeds limit: " << std::to_string(result.peak_memory_usage_mb) << "MB";

    EXPECT_LT(result.cpu_usage_percent, 95.0) << "CPU usage too high: " << std::to_string(result.cpu_usage_percent) << "%";

    if (config_.enable_gpu_acceleration) {
        EXPECT_GT(result.gpu_usage_percent, 10.0) << "GPU usage too low for GPU-enabled test: " << std::to_string(result.gpu_usage_percent) << "%";
    }

    // Validate processing efficiency
    EXPECT_GT(result.triangles_per_second, 50000.0) << "Processing speed too low: " << std::to_string(result.triangles_per_second) << " triangles/second";
}

TURBOSNAIL_TEST_F(LargeModelBenchmarkTest, ProgressiveLoadingTest) {
    generate_large_test_models();

    // Test progressive loading of very large models
    std::string model_file = test_models_["extreme_complex"];

    auto start_time = std::chrono::high_resolution_clock::now();

    // Load model in chunks (simulated progressive loading)
    io::LoadingParameters load_params;
    load_params.enable_progressive_loading = true;
    load_params.chunk_size = 100000;  // Load 100K triangles at a time

    auto mesh_result = file_loader_->load_model(model_file, load_params);
    auto end_time = std::chrono::high_resolution_clock::now();

    EXPECT_TRUE(mesh_result.is_valid()) << "Progressive loading failed";

    double load_time = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    // Progressive loading should be efficient
    EXPECT_LT(load_time, 10000.0) << "Progressive loading took too long: " << std::to_string(load_time) << "ms";
}

} // namespace testing
} // namespace turbo_snail