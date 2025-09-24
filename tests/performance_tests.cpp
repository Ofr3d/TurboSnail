/**
 * @file performance_tests.cpp
 * @brief Performance Validation Tests for Core Slicing Algorithms
 *
 * Comprehensive performance testing to validate the requirements:
 * - Process 50K triangles in <10 seconds
 * - Use <50MB memory
 * - No memory leaks
 */

#include "core_slicing_tests.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <memory>
#include <thread>
#include <atomic>

// Performance tracking utilities
namespace {
    class PerformanceTimer {
    private:
        std::chrono::high_resolution_clock::time_point start_time_;
        std::string name_;

    public:
        explicit PerformanceTimer(const std::string& name) : name_(name) {
            start_time_ = std::chrono::high_resolution_clock::now();
        }

        ~PerformanceTimer() {
            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time_);
            std::cout << "  ⏱️  " << name_ << ": " << duration.count() << " ms" << std::endl;
        }

        double elapsed_seconds() const {
            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time_);
            return duration.count() / 1000.0;
        }
    };

    class MemoryTracker {
    private:
        size_t initial_memory_;
        std::string name_;

    public:
        explicit MemoryTracker(const std::string& name) : name_(name) {
            initial_memory_ = get_current_memory_usage();
        }

        ~MemoryTracker() {
            size_t final_memory = get_current_memory_usage();
            size_t memory_used = final_memory - initial_memory_;
            std::cout << "  💾 " << name_ << ": " << memory_used << " MB" << std::endl;
        }

        size_t get_memory_used() const {
            size_t final_memory = get_current_memory_usage();
            return final_memory - initial_memory_;
        }

    private:
        static size_t get_current_memory_usage() {
            // Simplified memory usage estimation
            // In a real implementation, this would use platform-specific APIs
            PROCESS_MEMORY_COUNTERS pmc;
            if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
                return pmc.WorkingSetSize / (1024 * 1024); // Convert to MB
            }
            return 0;
        }
    };
}

// Performance test fixtures
class PerformanceTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test meshes of various sizes
        test_meshes_["small"] = create_test_cube(10.0, 100);    // 100 triangles
        test_meshes_["medium"] = create_test_cube(20.0, 1000);  // 1K triangles
        test_meshes_["large"] = create_test_cube(50.0, 50000);  // 50K triangles
        test_meshes_["xlarge"] = create_test_cube(100.0, 100000); // 100K triangles
    }

    void TearDown() override {
        test_meshes_.clear();
    }

    std::unordered_map<std::string, turbo_snail::geometry::Mesh> test_meshes_;
};

// Performance tests for mesh-plane intersection
TEST_F(PerformanceTest, MeshPlaneIntersection_Performance) {
    std::cout << "\n=== Mesh-Plane Intersection Performance Test ===" << std::endl;

    turbo_snail::geometry::MeshPlaneIntersector intersector;
    turbo_snail::geometry::IntersectionParameters params;
    params.tolerance = 1e-6;

    for (const auto& [size_name, mesh] : test_meshes_) {
        std::cout << "\nTesting " << size_name << " mesh (" << mesh.triangles.size() << " triangles):" << std::endl;

        PerformanceTimer timer("Mesh-Plane Intersection");
        MemoryTracker memory("Memory Usage");

        // Test intersection at multiple heights
        std::vector<double> z_heights;
        for (double z = 0.1; z <= 10.0; z += 0.2) {
            z_heights.push_back(z);
        }

        std::vector<turbo_snail::geometry::SliceIntersectionResult> results;
        for (double z : z_heights) {
            auto result = intersector.intersect_mesh(mesh, z, params);
            results.push_back(result);
            EXPECT_TRUE(result.success);
        }

        double elapsed_time = timer.elapsed_seconds();
        size_t memory_used = memory.get_memory_used();

        // Performance assertions
        if (mesh.triangles.size() >= 50000) {
            EXPECT_LT(elapsed_time, 10.0) << "50K triangles should process in <10 seconds";
            EXPECT_LT(memory_used, 50) << "Memory usage should be <50MB for 50K triangles";
        }

        std::cout << "  📊 Processed " << mesh.triangles.size() << " triangles in "
                  << elapsed_time << "s using " << memory_used << "MB" << std::endl;
    }
}

// Performance tests for layer generation
TEST_F(PerformanceTest, LayerGeneration_Performance) {
    std::cout << "\n=== Layer Generation Performance Test ===" << std::endl;

    turbo_snail::geometry::LayerGenerator generator;

    for (const auto& [size_name, mesh] : test_meshes_) {
        std::cout << "\nTesting " << size_name << " mesh (" << mesh.triangles.size() << " triangles):" << std::endl;

        // First generate intersections
        turbo_snail::geometry::MeshPlaneIntersector intersector;
        turbo_snail::geometry::IntersectionParameters intersection_params;
        intersection_params.tolerance = 1e-6;

        std::vector<double> z_heights;
        std::vector<turbo_snail::geometry::SliceIntersectionResult> intersections;

        for (double z = 0.1; z <= 10.0; z += 0.2) {
            z_heights.push_back(z);
            auto intersection = intersector.intersect_mesh(mesh, z, intersection_params);
            intersections.push_back(intersection);
        }

        // Test layer generation performance
        turbo_snail::geometry::LayerGenerationParameters params;
        params.layer_height = 0.2;
        params.quality = turbo_snail::geometry::LayerQuality::STANDARD;

        PerformanceTimer timer("Layer Generation");
        MemoryTracker memory("Memory Usage");

        auto result = generator.generate_layers(intersections, z_heights, params);

        double elapsed_time = timer.elapsed_seconds();
        size_t memory_used = memory.get_memory_used();

        EXPECT_TRUE(result.success);
        EXPECT_EQ(result.layers.size(), z_heights.size());

        // Performance assertions
        if (mesh.triangles.size() >= 50000) {
            EXPECT_LT(elapsed_time, 5.0) << "Layer generation for 50K triangles should be fast";
            EXPECT_LT(memory_used, 30) << "Layer generation memory usage should be reasonable";
        }

        std::cout << "  📊 Generated " << result.layers.size() << " layers in "
                  << elapsed_time << "s using " << memory_used << "MB" << std::endl;
    }
}

// Performance tests for toolpath planning
TEST_F(PerformanceTest, ToolpathPlanning_Performance) {
    std::cout << "\n=== Toolpath Planning Performance Test ===" << std::endl;

    turbo_snail::geometry::ToolpathPlanner planner;

    for (const auto& [size_name, mesh] : test_meshes_) {
        std::cout << "\nTesting " << size_name << " mesh (" << mesh.triangles.size() << " triangles):" << std::endl;

        // Generate test layers
        auto layers = create_test_layers(mesh, 50); // Create 50 test layers

        // Test toolpath planning performance
        turbo_snail::geometry::ToolpathParameters params;
        params.layer_height = 0.2;
        params.extrusion_width = 0.4;
        params.nozzle_diameter = 0.4;
        params.perimeters = 2;
        params.infill_density = 0.2;
        params.infill_pattern = turbo_snail::geometry::InfillPattern::GRID;

        PerformanceTimer timer("Toolpath Planning");
        MemoryTracker memory("Memory Usage");

        auto result = planner.plan_toolpaths(layers, params);

        double elapsed_time = timer.elapsed_seconds();
        size_t memory_used = memory.get_memory_used();

        EXPECT_TRUE(result.success);
        EXPECT_EQ(result.toolpaths.size(), layers.size());

        // Performance assertions
        if (mesh.triangles.size() >= 50000) {
            EXPECT_LT(elapsed_time, 8.0) << "Toolpath planning for 50K triangles should be efficient";
            EXPECT_LT(memory_used, 40) << "Toolpath planning memory usage should be controlled";
        }

        std::cout << "  📊 Planned toolpaths for " << result.toolpaths.size() << " layers in "
                  << elapsed_time << "s using " << memory_used << "MB" << std::endl;
    }
}

// Performance tests for G-code generation
TEST_F(PerformanceTest, GCodeGeneration_Performance) {
    std::cout << "\n=== G-code Generation Performance Test ===" << std::endl;

    turbo_snail::geometry::GCodeGenerator generator;
    turbo_snail::geometry::PrinterProfile printer = create_test_printer_profile();
    turbo_snail::geometry::MaterialProfile material = create_test_material_profile();
    turbo_snail::geometry::PrintSettings settings = create_test_print_settings();

    for (const auto& [size_name, mesh] : test_meshes_) {
        std::cout << "\nTesting " << size_name << " mesh (" << mesh.triangles.size() << " triangles):" << std::endl;

        // Generate test toolpaths
        auto toolpaths = create_test_toolpaths(mesh, 50); // Create 50 test layers

        PerformanceTimer timer("G-code Generation");
        MemoryTracker memory("Memory Usage");

        auto result = generator.generate_gcode(toolpaths, printer, material, settings);

        double elapsed_time = timer.elapsed_seconds();
        size_t memory_used = memory.get_memory_used();

        EXPECT_TRUE(result.success);
        EXPECT_FALSE(result.gcode.empty());

        // Performance assertions
        if (mesh.triangles.size() >= 50000) {
            EXPECT_LT(elapsed_time, 3.0) << "G-code generation should be very fast";
            EXPECT_LT(memory_used, 20) << "G-code generation memory usage should be minimal";
        }

        std::cout << "  📊 Generated " << result.gcode.length() << " characters of G-code in "
                  << elapsed_time << "s using " << memory_used << "MB" << std::endl;
    }
}

// End-to-end pipeline performance test
TEST_F(PerformanceTest, EndToEndPipeline_Performance) {
    std::cout << "\n=== End-to-End Pipeline Performance Test ===" << std::endl;

    turbo_snail::geometry::SlicingPipeline pipeline;

    for (const auto& [size_name, mesh] : test_meshes_) {
        std::cout << "\nTesting " << size_name << " mesh (" << mesh.triangles.size() << " triangles):" << std::endl;

        turbo_snail::geometry::SlicingConfig config;
        config.layer_height = 0.2;
        config.quality_preset = turbo_snail::geometry::SlicingConfig::QualityPreset::STANDARD;
        config.parallel_processing = true;
        config.use_spatial_acceleration = true;
        config.show_progress = false; // Disable for clean performance measurement

        PerformanceTimer timer("End-to-End Pipeline");
        MemoryTracker memory("Memory Usage");

        auto result = pipeline.slice_mesh(mesh, config);

        double elapsed_time = timer.elapsed_seconds();
        size_t memory_used = memory.get_memory_used();

        EXPECT_TRUE(result.success);
        EXPECT_GT(result.total_layers, 0);
        EXPECT_GT(result.total_print_time, 0);
        EXPECT_GT(result.total_filament_used, 0);

        // Critical performance assertions for 50K triangles
        if (mesh.triangles.size() >= 50000) {
            EXPECT_LT(elapsed_time, 10.0) << "End-to-end pipeline for 50K triangles should complete in <10 seconds";
            EXPECT_LT(memory_used, 50) << "End-to-end pipeline should use <50MB memory";
            EXPECT_TRUE(result.is_valid) << "Output should be valid";
            EXPECT_TRUE(result.errors.empty()) << "No errors should occur";
        }

        std::cout << "  📊 Complete pipeline: " << result.total_layers << " layers, "
                  << result.total_print_time << "s print time, " << result.total_filament_used << "mm filament" << std::endl;
        std::cout << "  ⏱️  Processing time: " << elapsed_time << "s, Memory: " << memory_used << "MB" << std::endl;
        std::cout << "  🔍 Triangles processed: " << result.triangles_processed << std::endl;
    }
}

// Memory leak detection test
TEST_F(PerformanceTest, MemoryLeakDetection) {
    std::cout << "\n=== Memory Leak Detection Test ===" << std::endl;

    // Get baseline memory
    size_t baseline_memory = get_current_memory_usage();

    // Run multiple slicing operations
    for (int i = 0; i < 10; ++i) {
        turbo_snail::geometry::SlicingPipeline pipeline;
        turbo_snail::geometry::SlicingConfig config;
        config.layer_height = 0.2;
        config.quality_preset = turbo_snail::geometry::SlicingConfig::QualityPreset::STANDARD;

        auto mesh = test_meshes_["large"]; // 50K triangles
        auto result = pipeline.slice_mesh(mesh, config);

        EXPECT_TRUE(result.success);

        // Force memory cleanup
        pipeline.~SlicingPipeline();
        new (&pipeline) turbo_snail::geometry::SlicingPipeline();
    }

    // Check memory after cleanup
    size_t final_memory = get_current_memory_usage();
    size_t memory_increase = final_memory - baseline_memory;

    std::cout << "  💾 Baseline memory: " << baseline_memory << " MB" << std::endl;
    std::cout << "  💾 Final memory: " << final_memory << " MB" << std::endl;
    std::cout << "  💾 Memory increase: " << memory_increase << " MB" << std::endl;

    // Allow some overhead but should be minimal
    EXPECT_LT(memory_increase, 5) << "Memory leak detected - increase should be minimal";
}

// Stress test with extreme parameters
TEST_F(PerformanceTest, StressTest) {
    std::cout << "\n=== Stress Test with Extreme Parameters ===" << std::endl;

    turbo_snail::geometry::SlicingPipeline pipeline;

    // Create a very complex mesh
    auto complex_mesh = create_test_cube(200.0, 200000); // 200K triangles

    turbo_snail::geometry::SlicingConfig config;
    config.layer_height = 0.05; // Very thin layers
    config.quality_preset = turbo_snail::geometry::SlicingConfig::QualityPreset::HIGH_QUALITY;
    config.perimeters = 5;
    config.infill_density = 0.4;
    config.generate_support = true;
    config.detect_thin_walls = true;
    config.optimize_toolpaths = true;

    std::cout << "  🏋️  Stress testing with " << complex_mesh.triangles.size() << " triangles" << std::endl;

    PerformanceTimer timer("Stress Test");
    MemoryTracker memory("Memory Usage");

    auto result = pipeline.slice_mesh(complex_mesh, config);

    double elapsed_time = timer.elapsed_seconds();
    size_t memory_used = memory.get_memory_used();

    std::cout << "  📊 Stress test completed in " << elapsed_time << "s using " << memory_used << "MB" << std::endl;
    std::cout << "  📈 Generated " << result.total_layers << " layers" << std::endl;

    // Should still complete without crashing
    EXPECT_TRUE(result.success || !result.errors.empty()) << "Should complete successfully or with clear errors";
}

// Benchmark test comparing different configurations
TEST_F(PerformanceTest, ConfigurationBenchmark) {
    std::cout << "\n=== Configuration Benchmark Test ===" << std::endl;

    auto mesh = test_meshes_["large"]; // 50K triangles

    std::vector<std::pair<std::string, turbo_snail::geometry::SlicingConfig>> configs = {
        {"Draft", create_draft_config()},
        {"Standard", create_standard_config()},
        {"Quality", create_quality_config()},
        {"High Quality", create_high_quality_config()}
    };

    for (const auto& [name, config] : configs) {
        std::cout << "\n  🎯 Testing " << name << " configuration:" << std::endl;

        turbo_snail::geometry::SlicingPipeline pipeline;

        PerformanceTimer timer(name + " Configuration");
        MemoryTracker memory(name + " Memory");

        auto result = pipeline.slice_mesh(mesh, config);

        double elapsed_time = timer.elapsed_seconds();
        size_t memory_used = memory.get_memory_used();

        std::cout << "    ⏱️  Time: " << elapsed_time << "s" << std::endl;
        std::cout << "    💾 Memory: " << memory_used << "MB" << std::endl;
        std::cout << "    📊 Layers: " << result.total_layers << std::endl;
        std::cout << "    🕐 Print time: " << result.total_print_time << "s" << std::endl;

        EXPECT_TRUE(result.success);
    }
}

// Helper function to create configurations
turbo_snail::geometry::SlicingConfig create_draft_config() {
    turbo_snail::geometry::SlicingConfig config;
    config.layer_height = 0.3;
    config.quality_preset = turbo_snail::geometry::SlicingConfig::QualityPreset::DRAFT;
    config.perimeters = 1;
    config.infill_density = 0.1;
    config.optimize_toolpaths = false;
    return config;
}

turbo_snail::geometry::SlicingConfig create_standard_config() {
    turbo_snail::geometry::SlicingConfig config;
    config.layer_height = 0.2;
    config.quality_preset = turbo_snail::geometry::SlicingConfig::QualityPreset::STANDARD;
    config.perimeters = 2;
    config.infill_density = 0.2;
    config.optimize_toolpaths = true;
    return config;
}

turbo_snail::geometry::SlicingConfig create_quality_config() {
    turbo_snail::geometry::SlicingConfig config;
    config.layer_height = 0.15;
    config.quality_preset = turbo_snail::geometry::SlicingConfig::QualityPreset::QUALITY;
    config.perimeters = 3;
    config.infill_density = 0.3;
    config.optimize_toolpaths = true;
    config.detect_thin_walls = true;
    return config;
}

turbo_snail::geometry::SlicingConfig create_high_quality_config() {
    turbo_snail::geometry::SlicingConfig config;
    config.layer_height = 0.1;
    config.quality_preset = turbo_snail::geometry::SlicingConfig::QualityPreset::HIGH_QUALITY;
    config.perimeters = 4;
    config.infill_density = 0.4;
    config.optimize_toolpaths = true;
    config.detect_thin_walls = true;
    config.generate_support = true;
    return config;
}