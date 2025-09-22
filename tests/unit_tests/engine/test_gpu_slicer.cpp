/**
 * @file test_gpu_slicer.cpp
 * @brief Unit tests for GPU slicer
 */

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "mesh_generator.hpp"
#include "gcode_validator.hpp"
#include "engine/gpu_slicer.hpp"

using namespace turbo_snail::testing;

class GPUSlicerTest : public ::testing::Test {
protected:
    void SetUp() override {
        temp_dir_ = std::make_unique<TemporaryDirectory>("gpu_slicer_test");
        slicer_ = std::make_unique<engine::GPUSlicer>();

        // Create test meshes
        cube_stl_ = generate_cube_stl(temp_dir_->get_path("test_cube.stl"), 10.0);
        sphere_stl_ = generate_sphere_stl(temp_dir_->get_path("test_sphere.stl"), 5.0);
    }

    void TearDown() override {
        slicer_.reset();
        temp_dir_.reset();
    }

    std::unique_ptr<TemporaryDirectory> temp_dir_;
    std::unique_ptr<engine::GPUSlicer> slicer_;
    std::string cube_stl_;
    std::string sphere_stl_;
};

// Test GPU Slicer initialization
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_Initialization) {
    EXPECT_TRUE(slicer_->is_initialized());
    EXPECT_EQ(slicer_->get_status(), engine::SlicerStatus::READY);
    EXPECT_TRUE(slicer_->get_capabilities().is_valid());
}

// Test GPU capabilities detection
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_Capabilities) {
    auto caps = slicer_->get_capabilities();

    // Test basic capabilities
    EXPECT_GT(caps.max_workgroup_size, 0);
    EXPECT_GT(caps.max_memory_size, 0);
    EXPECT_GT(caps.compute_units, 0);

    // Test feature support
    EXPECT_TRUE(caps.supports_float64 || caps.supports_float32);
    EXPECT_TRUE(caps.supports_atomic_operations);

    // Test OpenCL availability
    if (caps.opencl_available) {
        EXPECT_GT(caps.opencl_version.length(), 0);
        EXPECT_GT(caps.device_name.length(), 0);
        EXPECT_GT(caps.vendor_name.length(), 0);
    }

    // Test CUDA availability
    if (caps.cuda_available) {
        EXPECT_GT(caps.cuda_version.length(), 0);
    }
}

// Test Slicing parameters
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_SlicingParameters) {
    auto params = slicer_->get_default_parameters();

    // Test default parameters
    EXPECT_GT(params.layer_height, 0.0);
    EXPECT_GT(params.first_layer_height, 0.0);
    EXPECT_GT(params.nozzle_diameter, 0.0);
    EXPECT_GT(params.filament_diameter, 0.0);
    EXPECT_GT(params.extrusion_width, 0.0);
    EXPECT_GT(params.print_speed, 0.0);

    // Test parameter validation
    EXPECT_TRUE(params.is_valid());

    // Test invalid parameters
    engine::SlicingParameters invalid;
    invalid.layer_height = 0.0;
    EXPECT_FALSE(invalid.is_valid());

    // Test parameter modification
    params.layer_height = 0.2;
    params.print_speed = 50.0;
    EXPECT_NEAR(params.layer_height, 0.2, 1e-6);
    EXPECT_NEAR(params.print_speed, 50.0, 1e-6);
}

// Test Mesh preparation for GPU
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_MeshPreparation) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test mesh preparation
    auto prepared_mesh = slicer_->prepare_mesh(mesh_result.mesh);
    EXPECT_TRUE(prepared_mesh.is_valid());
    EXPECT_GT(prepared_mesh.vertex_buffer.size(), 0);
    EXPECT_GT(prepared_mesh.index_buffer.size(), 0);
    EXPECT_GT(prepared_mesh.triangle_count, 0);
}

// Test GPU memory management
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_MemoryManagement) {
    // Test memory allocation
    size_t test_size = 1024 * 1024; // 1MB
    auto buffer = slicer_->allocate_buffer(test_size);
    EXPECT_TRUE(buffer.is_valid());
    EXPECT_GE(buffer.size, test_size);

    // Test memory upload
    std::vector<float> test_data(test_size / sizeof(float));
    std::fill(test_data.begin(), test_data.end(), 1.0f);

    bool upload_result = slicer_->upload_data(buffer, test_data.data(), test_data.size() * sizeof(float));
    EXPECT_TRUE(upload_result);

    // Test memory download
    std::vector<float> downloaded_data(test_data.size());
    bool download_result = slicer_->download_data(buffer, downloaded_data.data(), downloaded_data.size() * sizeof(float));
    EXPECT_TRUE(download_result);

    // Test data integrity
    EXPECT_EQ(test_data.size(), downloaded_data.size());
    for (size_t i = 0; i < test_data.size(); ++i) {
        EXPECT_NEAR(test_data[i], downloaded_data[i], 1e-6);
    }

    // Test memory deallocation
    bool dealloc_result = slicer_->free_buffer(buffer);
    EXPECT_TRUE(dealloc_result);
}

// Test GPU kernel compilation
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_KernelCompilation) {
    // Test kernel loading
    std::string kernel_source = slicer_->get_default_kernel_source();
    EXPECT_GT(kernel_source.length(), 0);

    // Test kernel compilation
    auto kernel = slicer_->compile_kernel("triangle_intersector", kernel_source);
    EXPECT_TRUE(kernel.is_valid());
    EXPECT_GT(kernel.workgroup_size, 0);
    EXPECT_GT(kernel.private_memory_size, 0);
    EXPECT_GT(kernel.local_memory_size, 0);

    // Test kernel execution setup
    engine::KernelExecution exec_params;
    exec_params.global_work_size = {1024, 1024};
    exec_params.local_work_size = {32, 32};
    EXPECT_TRUE(exec_params.is_valid());
}

// Test Basic GPU slicing
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_BasicSlicing) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Prepare slicing parameters
    auto slice_params = slicer_->get_default_parameters();
    slice_params.layer_height = 0.2;

    // Perform slicing
    auto slice_result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
    EXPECT_TRUE(slice_result.is_valid());
    EXPECT_GT(slice_result.layers.size(), 0);
    EXPECT_GT(slice_result.total_layers, 0);
    EXPECT_NEAR(slice_result.min_z, 0.0, 1e-6);
    EXPECT_GT(slice_result.max_z, 0.0);

    // Test layer properties
    if (!slice_result.layers.empty()) {
        const auto& first_layer = slice_result.layers[0];
        EXPECT_GT(first_layer.polygons.size(), 0);
        EXPECT_NEAR(first_layer.z_height, slice_params.first_layer_height, 1e-6);
        EXPECT_GT(first_layer.thickness, 0.0);
    }
}

// Test Multi-threaded GPU slicing
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_MultiThreadedSlicing) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto cube_result = loader->load_model(cube_stl_, load_params);
    auto sphere_result = loader->load_model(sphere_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(cube_result.is_valid());
    TURBOSNAIL_ASSERT_SUCCESS(sphere_result.is_valid());

    // Prepare slicing parameters
    auto slice_params = slicer_->get_default_parameters();
    slice_params.layer_height = 0.2;

    // Start multiple slicing operations
    auto cube_future = slicer_->slice_mesh_async(cube_result.mesh, slice_params);
    auto sphere_future = slicer_->slice_mesh_async(sphere_result.mesh, slice_params);

    // Wait for completion
    auto cube_slice_result = cube_future.get();
    auto sphere_slice_result = sphere_future.get();

    EXPECT_TRUE(cube_slice_result.is_valid());
    EXPECT_TRUE(sphere_slice_result.is_valid());
    EXPECT_GT(cube_slice_result.layers.size(), 0);
    EXPECT_GT(sphere_slice_result.layers.size(), 0);
}

// Test GPU performance monitoring
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_PerformanceMonitoring) {
    auto perf = slicer_->get_performance_metrics();

    // Test initial metrics
    EXPECT_GE(perf.memory_usage_mb, 0.0);
    EXPECT_GE(perf.gpu_utilization_percent, 0.0);
    EXPECT_GE(perf.temperature_celsius, 0.0);
    EXPECT_GE(perf.power_usage_watts, 0.0);

    // Perform some GPU operations
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    auto slice_params = slicer_->get_default_parameters();
    slicer_->slice_mesh(mesh_result.mesh, slice_params);

    // Check updated metrics
    auto updated_perf = slicer_->get_performance_metrics();
    EXPECT_GE(updated_perf.memory_usage_mb, perf.memory_usage_mb);
    EXPECT_GE(updated_perf.compute_time_ms, 0.0);
    EXPECT_GE(updated_perf.memory_transfer_time_ms, 0.0);
}

// Test GPU error handling
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_ErrorHandling) {
    // Test slicing with invalid mesh
    io::Mesh invalid_mesh;
    auto slice_params = slicer_->get_default_parameters();
    auto invalid_result = slicer_->slice_mesh(invalid_mesh, slice_params);
    EXPECT_FALSE(invalid_result.is_valid());
    EXPECT_FALSE(invalid_result.errors.empty());

    // Test slicing with invalid parameters
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    engine::SlicingParameters invalid_params;
    invalid_params.layer_height = 0.0;
    auto invalid_params_result = slicer_->slice_mesh(mesh_result.mesh, invalid_params);
    EXPECT_FALSE(invalid_params_result.is_valid());
    EXPECT_FALSE(invalid_params_result.errors.empty());

    // Test kernel compilation with invalid source
    auto invalid_kernel = slicer_->compile_kernel("invalid_kernel", "invalid_source");
    EXPECT_FALSE(invalid_kernel.is_valid());
}

// Test GPU fallback to CPU
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_CPUBypass) {
    // Force CPU fallback
    slicer_->set_cpu_fallback_mode(true);

    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    auto slice_params = slicer_->get_default_parameters();
    auto result = slicer_->slice_mesh(mesh_result.mesh, slice_params);

    // Should still work, but using CPU implementation
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);
}

// Test GPU memory optimization
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_MemoryOptimization) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Test memory usage before optimization
    auto initial_memory = slicer_->get_memory_usage();
    EXPECT_GT(initial_memory.allocated_mb, 0.0);

    // Perform memory optimization
    bool optimized = slicer_->optimize_memory();
    EXPECT_TRUE(optimized);

    // Test memory usage after optimization
    auto optimized_memory = slicer_->get_memory_usage();
    EXPECT_LE(optimized_memory.allocated_mb, initial_memory.allocated_mb);
    EXPECT_GE(optimized_memory.available_mb, 0.0);
}

// Test GPU caching
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_Caching) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    auto slice_params = slicer_->get_default_parameters();

    // First slicing (should not use cache)
    PerformanceTimer timer1;
    auto result1 = slicer_->slice_mesh(mesh_result.mesh, slice_params);
    double time1 = timer1.elapsed_ms();

    // Second slicing (should use cache)
    PerformanceTimer timer2;
    auto result2 = slicer_->slice_mesh(mesh_result.mesh, slice_params);
    double time2 = timer2.elapsed_ms();

    EXPECT_TRUE(result1.is_valid());
    EXPECT_TRUE(result2.is_valid());

    // Second operation should be faster due to caching
    EXPECT_LT(time2, time1);

    // Results should be identical
    EXPECT_EQ(result1.layers.size(), result2.layers.size());
    EXPECT_NEAR(result1.min_z, result2.min_z, 1e-6);
    EXPECT_NEAR(result1.max_z, result2.max_z, 1e-6);

    // Clear cache
    slicer_->clear_cache();
    EXPECT_EQ(slicer_->get_cache_size(), 0);
}

// Test GPU slicing with advanced features
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_AdvancedFeatures) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Configure advanced slicing parameters
    auto slice_params = slicer_->get_default_parameters();
    slice_params.enable_adaptive_layer_height = true;
    slice_params.variable_layer_height = true;
    slice_params.enable_support_detection = true;
    slice_params.detect_overhangs = true;
    slice_params.enable_brim_generation = true;

    auto result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);

    // Check for advanced features in results
    bool has_variable_height = false;
    bool has_support = false;
    bool has_brim = false;

    for (const auto& layer : result.layers) {
        if (layer.has_support) has_support = true;
        if (layer.has_brim) has_brim = true;
        if (layer.is_variable_height) has_variable_height = true;
    }

    // Results may vary based on mesh geometry
    if (slice_params.enable_support_detection) {
        // May or may not have support depending on geometry
    }
}

// Test GPU slicing quality
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_SlicingQuality) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    // Use high-quality settings
    auto slice_params = slicer_->get_default_parameters();
    slice_params.layer_height = 0.1;
    slice_params.precision_level = engine::PrecisionLevel::HIGH;
    slice_params.enable_quality_optimization = true;

    auto result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
    EXPECT_TRUE(result.is_valid());

    // Test quality metrics
    auto quality = slicer_->assess_slicing_quality(result);
    EXPECT_GE(quality.overall_score, 0.0);
    EXPECT_LE(quality.overall_score, 1.0);
    EXPECT_GT(quality.layer_consistency, 0.0);
    EXPECT_GT(quality.geometry_accuracy, 0.0);
    EXPECT_GT(quality.manifold_quality, 0.0);
}

// Test Performance benchmarks
TURBOSNAIL_PERFORMANCE_TEST_F(GPUSlicerTest, GPUSlicingPerformance, 200.0) {
    auto loader = std::make_unique<io::MultiFormatLoader>();
    io::LoadingParameters load_params;
    auto mesh_result = loader->load_model(cube_stl_, load_params);

    TURBOSNAIL_ASSERT_SUCCESS(mesh_result.is_valid());

    auto slice_params = slicer_->get_default_parameters();

    PerformanceTimer timer;
    auto result = slicer_->slice_mesh(mesh_result.mesh, slice_params);
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("GPUSlicingPerformance", elapsed, 200.0);
    EXPECT_TRUE(result.is_valid());
    EXPECT_GT(result.layers.size(), 0);
}

TURBOSNAIL_PERFORMANCE_TEST_F(GPUSlicerTest, GPUMemoryTransferPerformance, 50.0) {
    size_t test_size = 10 * 1024 * 1024; // 10MB
    std::vector<float> test_data(test_size / sizeof(float));
    std::fill(test_data.begin(), test_data.end(), 1.0f);

    auto buffer = slicer_->allocate_buffer(test_size);
    EXPECT_TRUE(buffer.is_valid());

    PerformanceTimer timer;
    bool upload_result = slicer_->upload_data(buffer, test_data.data(), test_data.size() * sizeof(float));
    double elapsed = timer.elapsed_ms();

    TURBOSNAIL_ASSERT_PERFORMANCE_LE("GPUMemoryTransferPerformance", elapsed, 50.0);
    EXPECT_TRUE(upload_result);

    slicer_->free_buffer(buffer);
}

// Test Concurrency
TURBOSNAIL_CONCURRENCY_TEST_F(GPUSlicerTest, ConcurrentGPUSlicing) {
    std::vector<std::future<engine::SlicingResult>> futures;

    auto slice_params = slicer_->get_default_parameters();

    // Launch multiple concurrent slicing operations
    for (int i = 0; i < 4; ++i) {
        std::string test_file = temp_dir_->get_path("concurrent_test_" + std::to_string(i) + ".stl");
        generate_cube_stl(test_file, 10.0 + i);

        auto loader = std::make_unique<io::MultiFormatLoader>();
        io::LoadingParameters load_params;
        auto mesh_result = loader->load_model(test_file, load_params);

        if (mesh_result.is_valid()) {
            futures.push_back(slicer_->slice_mesh_async(mesh_result.mesh, slice_params));
        }
    }

    // Wait for all operations to complete
    bool all_success = true;
    for (auto& future : futures) {
        auto result = future.get();
        if (!result.is_valid()) {
            all_success = false;
        }
    }

    EXPECT_TRUE(all_success) << "Some concurrent GPU slicing operations failed";
}

// Test GPU resource cleanup
TURBOSNAIL_TEST_F(GPUSlicerTest, GPUSlicer_ResourceCleanup) {
    // Allocate several GPU resources
    std::vector<engine::GPUBuffer> buffers;
    for (int i = 0; i < 10; ++i) {
        size_t size = 1024 * 1024; // 1MB each
        auto buffer = slicer_->allocate_buffer(size);
        if (buffer.is_valid()) {
            buffers.push_back(buffer);
        }
    }

    EXPECT_GT(buffers.size(), 0);

    // Check memory usage
    auto initial_memory = slicer_->get_memory_usage();
    EXPECT_GT(initial_memory.allocated_mb, 0.0);

    // Free all resources
    for (auto& buffer : buffers) {
        slicer_->free_buffer(buffer);
    }

    // Check that memory was freed
    auto final_memory = slicer_->get_memory_usage();
    EXPECT_LT(final_memory.allocated_mb, initial_memory.allocated_mb);
}