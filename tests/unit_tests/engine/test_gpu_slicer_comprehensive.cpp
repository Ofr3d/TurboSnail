/**
 * @file test_gpu_slicer_comprehensive.cpp
 * @brief Comprehensive unit tests for GPU acceleration system
 *
 * Test suite covering GPU initialization, memory management, compute operations,
 * error handling, and performance validation.
 */

#include <gtest/gtest.h>
#include <memory>
#include <chrono>
#include <thread>
#include <vector>
#include <algorithm>

// Include GPU components
#include "../../../engine/gpu_slicer.hpp"
#include "../../../engine/gpu_memory_manager.hpp"
#include "../../../engine/gpu_capability_detector.hpp"
#include "../../../engine/gpu_performance_monitoring.hpp"

using namespace turbo_snail;
using namespace turbo_snail::engine;

namespace {
    // Test fixture for GPU Slicer tests
    class GPUSlicerComprehensiveTest : public ::testing::Test {
    protected:
        void SetUp() override {
            // Create GPU slicer instance
            gpu_slicer_ = std::make_unique<GPUSlicer>();

            // Initialize test data
            setup_test_mesh_data();
            setup_test_parameters();
        }

        void TearDown() override {
            // Cleanup
            if (gpu_slicer_) {
                gpu_slicer_->shutdown();
            }
            cleanup_test_data();
        }

        void setup_test_mesh_data() {
            // Create test cube mesh
            test_cube_.vertices = {
                {0.0f, 0.0f, 0.0f}, {10.0f, 0.0f, 0.0f}, {10.0f, 10.0f, 0.0f}, {0.0f, 10.0f, 0.0f},
                {0.0f, 0.0f, 10.0f}, {10.0f, 0.0f, 10.0f}, {10.0f, 10.0f, 10.0f}, {0.0f, 10.0f, 10.0f}
            };

            test_cube_.triangles = {
                {0, 1, 2}, {0, 2, 3}, // Bottom face
                {4, 7, 6}, {4, 6, 5}, // Top face
                {0, 4, 5}, {0, 5, 1}, // Front face
                {2, 6, 7}, {2, 7, 3}, // Back face
                {0, 3, 7}, {0, 7, 4}, // Left face
                {1, 5, 6}, {1, 6, 2}  // Right face
            };

            // Create large test mesh
            create_large_test_mesh();
        }

        void setup_test_parameters() {
            params_.layer_height = 0.2f;
            params_.first_layer_height = 0.3f;
            params_.nozzle_diameter = 0.4f;
            params_.line_width = 0.45f;
            params_.perimeters = 2;
            params_.solid_layers = 3;
            params_.fill_density = 0.2f;
            params_.print_temperature = 200.0f;
            params_.bed_temperature = 60.0f;
            params_.print_speed = 50.0f;
            params_.travel_speed = 150.0f;
        }

        void create_large_test_mesh() {
            const size_t vertex_count = 100000;
            const size_t triangle_count = vertex_count / 3;

            large_mesh_.vertices.reserve(vertex_count);
            large_mesh_.triangles.reserve(triangle_count);

            // Generate random vertices within a unit sphere
            for (size_t i = 0; i < vertex_count; ++i) {
                float theta = 2.0f * 3.14159f * i / vertex_count;
                float phi = 3.14159f * i / vertex_count;
                float r = 0.5f + 0.5f * (i % 100) / 100.0f;

                large_mesh_.vertices.push_back({
                    r * std::sin(phi) * std::cos(theta),
                    r * std::sin(phi) * std::sin(theta),
                    r * std::cos(phi)
                });
            }

            // Generate triangles
            for (size_t i = 0; i < triangle_count; ++i) {
                size_t base = i * 3;
                if (base + 2 < vertex_count) {
                    large_mesh_.triangles.push_back({base, base + 1, base + 2});
                }
            }
        }

        void cleanup_test_data() {
            test_cube_.vertices.clear();
            test_cube_.triangles.clear();
            large_mesh_.vertices.clear();
            large_mesh_.triangles.clear();
        }

        // Test data
        std::unique_ptr<GPUSlicer> gpu_slicer_;
        Mesh test_cube_;
        Mesh large_mesh_;
        SlicingParameters params_;
    };

    // Test GPU initialization and capabilities
    TEST_F(GPUSlicerComprehensiveTest, GPU_Initialization) {
        std::cout << "Testing GPU initialization...\n";

        // Test GPU capability detection
        GPUCapabilityDetector detector;
        bool gpu_available = detector.is_gpu_available();
        bool compute_supported = detector.is_compute_supported();

        std::cout << "GPU Available: " << (gpu_available ? "YES" : "NO") << "\n";
        std::cout << "Compute Supported: " << (compute_supported ? "YES" : "NO") << "\n";

        if (gpu_available && compute_supported) {
            // Initialize GPU slicer
            EXPECT_TRUE(gpu_slicer_->initialize());
            EXPECT_TRUE(gpu_slicer_->is_initialized());

            // Get GPU info
            auto gpu_info = gpu_slicer_->get_gpu_info();
            EXPECT_FALSE(gpu_info.device_name.empty());
            EXPECT_GT(gpu_info.memory_size_mb, 0);
            EXPECT_GT(gpu_info.compute_units, 0);

            std::cout << "GPU Device: " << gpu_info.device_name << "\n";
            std::cout << "Memory: " << gpu_info.memory_size_mb << " MB\n";
            std::cout << "Compute Units: " << gpu_info.compute_units << "\n";
        } else {
            std::cout << "GPU not available, skipping GPU tests\n";
            GTEST_SKIP() << "GPU not available for testing";
        }
    }

    // Test GPU memory management
    TEST_F(GPUSlicerComprehensiveTest, GPU_MemoryManagement) {
        if (!gpu_slicer_->initialize()) {
            GTEST_SKIP() << "GPU not available";
        }

        std::cout << "Testing GPU memory management...\n";

        GPUMemoryManager& memory_manager = gpu_slicer_->get_memory_manager();

        // Test memory allocation
        size_t initial_memory = memory_manager.get_allocated_memory();

        // Allocate buffers for test cube
        auto vertex_buffer = memory_manager.allocate_buffer<float>(test_cube_.vertices.size() * 3);
        auto triangle_buffer = memory_manager.allocate_buffer<uint32_t>(test_cube_.triangles.size() * 3);

        EXPECT_NE(vertex_buffer.data, nullptr);
        EXPECT_NE(triangle_buffer.data, nullptr);

        // Copy data to GPU
        EXPECT_TRUE(memory_manager.upload_data(vertex_buffer, test_cube_.vertices.data()));
        EXPECT_TRUE(memory_manager.upload_data(triangle_buffer, test_cube_.triangles.data()));

        // Verify memory usage increased
        size_t current_memory = memory_manager.get_allocated_memory();
        EXPECT_GT(current_memory, initial_memory);

        std::cout << "Memory allocated: " << (current_memory - initial_memory) << " bytes\n";

        // Test memory deallocation
        memory_manager.free_buffer(vertex_buffer);
        memory_manager.free_buffer(triangle_buffer);

        size_t final_memory = memory_manager.get_allocated_memory();
        EXPECT_LE(final_memory, current_memory);

        std::cout << "Memory management tests completed\n";
    }

    // Test GPU mesh processing
    TEST_F(GPUSlicerComprehensiveTest, GPU_MeshProcessing) {
        if (!gpu_slicer_->initialize()) {
            GTEST_SKIP() << "GPU not available";
        }

        std::cout << "Testing GPU mesh processing...\n";

        auto start_time = std::chrono::high_resolution_clock::now();

        // Process test cube
        auto result = gpu_slicer->process_mesh_gpu(test_cube_, params_);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto processing_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        EXPECT_TRUE(result.success);
        EXPECT_GT(result.layers.size(), 0);
        EXPECT_GT(result.processing_time_ms, 0);

        std::cout << "Test cube processed in " << processing_time.count() << " ms\n";
        std::cout << "Generated " << result.layers.size() << " layers\n";

        // Verify layer properties
        for (const auto& layer : result.layers) {
            EXPECT_GT(layer.height, 0);
            EXPECT_GE(layer.thickness, 0);
        }
    }

    // Test GPU performance with large mesh
    TEST_F(GPUSlicerComprehensiveTest, GPU_LargeMeshPerformance) {
        if (!gpu_slicer_->initialize()) {
            GTEST_SKIP() << "GPU not available";
        }

        std::cout << "Testing GPU performance with large mesh...\n";
        std::cout << "Large mesh vertices: " << large_mesh_.vertices.size() << "\n";
        std::cout << "Large mesh triangles: " << large_mesh_.triangles.size() << "\n";

        auto start_time = std::chrono::high_resolution_clock::now();

        // Process large mesh
        auto result = gpu_slicer_->process_mesh_gpu(large_mesh_, params_);

        auto end_time = std::chrono::high_resolution_clock::now();
        auto processing_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        EXPECT_TRUE(result.success);
        EXPECT_GT(result.layers.size(), 0);

        double vertices_per_second = large_mesh_.vertices.size() * 1000.0 / processing_time.count();
        double triangles_per_second = large_mesh_.triangles.size() * 1000.0 / processing_time.count();

        std::cout << "Large mesh processed in " << processing_time.count() << " ms\n";
        std::cout << "Vertices per second: " << std::fixed << std::setprecision(0) << vertices_per_second << "\n";
        std::cout << "Triangles per second: " << std::fixed << std::setprecision(0) << triangles_per_second << "\n";

        // Performance assertions (adjust based on hardware)
        EXPECT_GT(vertices_per_second, 100000); // At least 100K vertices/second
        EXPECT_GT(triangles_per_second, 50000);  // At least 50K triangles/second
    }

    // Test GPU error handling
    TEST_F(GPUSlicerComprehensiveTest, GPU_ErrorHandling) {
        if (!gpu_slicer_->initialize()) {
            GTEST_SKIP() << "GPU not available";
        }

        std::cout << "Testing GPU error handling...\n";

        // Test with invalid mesh (empty)
        Mesh empty_mesh;
        auto empty_result = gpu_slicer_->process_mesh_gpu(empty_mesh, params_);
        EXPECT_FALSE(empty_result.success);
        EXPECT_FALSE(empty_result.error_message.empty());

        // Test with invalid parameters
        SlicingParameters invalid_params = params_;
        invalid_params.layer_height = -0.1f; // Invalid layer height
        auto invalid_result = gpu_slicer_->process_mesh_gpu(test_cube_, invalid_params);
        EXPECT_FALSE(invalid_result.success);
        EXPECT_FALSE(invalid_result.error_message.empty());

        // Test memory allocation failure simulation
        GPUMemoryManager& memory_manager = gpu_slicer_->get_memory_manager();
        size_t huge_size = 1024 * 1024 * 1024; // 1GB
        auto huge_buffer = memory_manager.allocate_buffer<float>(huge_size);

        // This might fail depending on available memory
        if (huge_buffer.data == nullptr) {
            std::cout << "Expected memory allocation failure handled correctly\n";
        }

        std::cout << "Error handling tests completed\n";
    }

    // Test GPU performance monitoring
    TEST_F(GPUSlicerComprehensiveTest, GPU_PerformanceMonitoring) {
        if (!gpu_slicer_->initialize()) {
            GTEST_SKIP() << "GPU not available";
        }

        std::cout << "Testing GPU performance monitoring...\n";

        GPUPerformanceMonitor& monitor = gpu_slicer_->get_performance_monitor();

        // Start monitoring
        monitor.start_monitoring();

        // Process mesh while monitoring
        auto result = gpu_slicer_->process_mesh_gpu(test_cube_, params_);

        // Stop monitoring
        monitor.stop_monitoring();

        // Get performance metrics
        auto metrics = monitor.get_performance_metrics();

        EXPECT_GT(metrics.gpu_usage_percent, 0);
        EXPECT_GT(metrics.memory_usage_mb, 0);
        EXPECT_GT(metrics.compute_time_ms, 0);
        EXPECT_GT(metrics.memory_transfer_time_ms, 0);

        std::cout << "GPU Usage: " << metrics.gpu_usage_percent << "%\n";
        std::cout << "Memory Usage: " << metrics.memory_usage_mb << " MB\n";
        std::cout << "Compute Time: " << metrics.compute_time_ms << " ms\n";
        std::cout << "Memory Transfer Time: " << metrics.memory_transfer_time_ms << " ms\n";

        // Validate performance metrics
        EXPECT_LE(metrics.gpu_usage_percent, 100);
        EXPECT_GT(metrics.memory_usage_mb, 0);
        EXPECT_GT(metrics.compute_time_ms, 0);
    }

    // Test GPU concurrency
    TEST_F(GPUSlicerComprehensiveTest, GPU_Concurrency) {
        if (!gpu_slicer_->initialize()) {
            GTEST_SKIP() << "GPU not available";
        }

        std::cout << "Testing GPU concurrency...\n";

        const int num_threads = 4;
        std::vector<std::future<bool>> futures;
        std::vector<bool> results(num_threads);

        auto process_mesh = [this]() {
            auto result = gpu_slicer_->process_mesh_gpu(test_cube_, params_);
            return result.success;
        };

        // Launch concurrent processing tasks
        for (int i = 0; i < num_threads; ++i) {
            futures.push_back(std::async(std::launch::async, process_mesh));
        }

        // Wait for all tasks to complete
        for (int i = 0; i < num_threads; ++i) {
            results[i] = futures[i].get();
        }

        // Verify all operations succeeded
        int success_count = std::count(results.begin(), results.end(), true);
        EXPECT_EQ(success_count, num_threads);

        std::cout << "Concurrent processing completed: " << success_count << "/" << num_threads << " successful\n";
    }

    // Test GPU memory optimization
    TEST_F(GPUSlicerComprehensiveTest, GPU_MemoryOptimization) {
        if (!gpu_slicer_->initialize()) {
            GTEST_SKIP() << "GPU not available";
        }

        std::cout << "Testing GPU memory optimization...\n";

        GPUMemoryManager& memory_manager = gpu_slicer_->get_memory_manager();

        // Get initial memory state
        auto initial_state = memory_manager.get_memory_state();

        // Process multiple meshes and observe memory behavior
        for (int i = 0; i < 10; ++i) {
            auto result = gpu_slicer_->process_mesh_gpu(test_cube_, params_);
            EXPECT_TRUE(result.success);
        }

        // Get final memory state
        auto final_state = memory_manager.get_memory_state();

        // Check for memory leaks
        EXPECT_LE(final_state.allocated_memory, initial_state.allocated_memory + 1024 * 1024); // Allow 1MB tolerance

        // Check for memory fragmentation
        double fragmentation_ratio = static_cast<double>(final_state.fragmented_memory) /
                                    std::max(final_state.allocated_memory, size_t(1));
        EXPECT_LT(fragmentation_ratio, 0.1); // Less than 10% fragmentation

        std::cout << "Memory optimization tests completed\n";
        std::cout << "Initial allocated: " << initial_state.allocated_memory << " bytes\n";
        std::cout << "Final allocated: " << final_state.allocated_memory << " bytes\n";
        std::cout << "Fragmentation ratio: " << std::fixed << std::setprecision(3) << fragmentation_ratio << "\n";
    }

    // Test GPU fallback mechanism
    TEST_F(GPUSlicerComprehensiveTest, GPU_FallbackMechanism) {
        std::cout << "Testing GPU fallback mechanism...\n";

        // Test fallback when GPU is not available
        GPUSlicer fallback_slicer;

        // Simulate GPU unavailability
        // (In real test, we might mock GPU availability)

        // Fallback should provide CPU-based processing
        auto result = fallback_slicer.process_mesh_cpu(test_cube_, params_);

        EXPECT_TRUE(result.success);
        EXPECT_GT(result.layers.size(), 0);

        std::cout << "CPU fallback processing completed\n";
        std::cout << "Generated " << result.layers.size() << " layers\n";
    }

    // Test GPU configuration validation
    TEST_F(GPUSlicerComprehensiveTest, GPU_ConfigurationValidation) {
        if (!gpu_slicer_->initialize()) {
            GTEST_SKIP() << "GPU not available";
        }

        std::cout << "Testing GPU configuration validation...\n";

        // Test configuration validation
        GPUConfig config = gpu_slicer_->get_current_config();

        // Validate default configuration
        EXPECT_GT(config.max_memory_usage_mb, 0);
        EXPECT_GT(config.thread_count, 0);
        EXPECT_GT(config.block_size, 0);

        // Test configuration modification
        GPUConfig modified_config = config;
        modified_config.max_memory_usage_mb = 512;
        modified_config.thread_count = 8;

        EXPECT_TRUE(gpu_slicer_->set_config(modified_config));

        auto retrieved_config = gpu_slicer_->get_current_config();
        EXPECT_EQ(retrieved_config.max_memory_usage_mb, 512);
        EXPECT_EQ(retrieved_config.thread_count, 8);

        std::cout << "Configuration validation completed\n";
    }

} // anonymous namespace