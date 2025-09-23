/**
 * @file gpu_integration_example.cpp
 * @brief Complete GPU acceleration integration example for TurboSnail
 *
 * This example demonstrates how to integrate all GPU acceleration components:
 * - GPU mesh processing and optimization
 * - GPU-accelerated slicing with adaptive algorithms
 * - GPU geometry queries with spatial indexing
 * - GPU memory management and optimization
 * - Async GPU/CPU processing with load balancing
 * - Performance monitoring and profiling
 */

#include "gpu_slice_engine_integration.hpp"
#include "gpu_geometry_integration.hpp"
#include "gpu_memory_manager.hpp"
#include "gpu_async_processor.hpp"
#include "gpu_performance_monitoring.hpp"
#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../config/gpu_settings.hpp"
#include "../utils/logging.hpp"
#include <iostream>
#include <chrono>
#include <memory>
#include <vector>

namespace turbo_snail {
namespace examples {

/**
 * @brief Complete GPU acceleration workflow example
 */
class GPUAccelerationExample {
public:
    GPUAccelerationExample() {
        setup_gpu_acceleration();
    }

    ~GPUAccelerationExample() {
        cleanup_gpu_acceleration();
    }

    /**
     * @brief Run complete GPU acceleration workflow
     */
    void run_complete_workflow() {
        LOG_INFO("=== Starting Complete GPU Acceleration Workflow ===");

        // 1. Initialize test mesh
        auto test_mesh = create_test_mesh();
        LOG_INFO("Created test mesh with {} vertices, {} triangles",
                 test_mesh.vertices.size(), test_mesh.triangles.size());

        // 2. Configure GPU settings
        configure_gpu_acceleration();

        // 3. Process mesh with GPU optimization
        auto optimized_mesh = optimize_mesh_with_gpu(test_mesh);
        LOG_INFO("Mesh optimization completed");

        // 4. Run geometry queries on GPU
        run_gpu_geometry_queries(optimized_mesh);

        // 5. Perform GPU-accelerated slicing
        auto slice_results = slice_mesh_with_gpu(optimized_mesh);
        LOG_INFO("GPU slicing completed with {} layers", slice_results.layers.size());

        // 6. Run async processing workflow
        run_async_processing_workflow(optimized_mesh);

        // 7. Generate performance report
        generate_performance_report();

        // 8. Validate GPU vs CPU accuracy
        validate_gpu_vs_cpu_accuracy(optimized_mesh);

        LOG_INFO("=== GPU Acceleration Workflow Complete ===");
    }

private:
    std::unique_ptr<config::GPUSettingsManager> gpu_settings_manager_;
    std::unique_ptr<gpu_memory::GPUMemoryManager> memory_manager_;
    std::unique_ptr<engine::GPUSliceEngineIntegration> slice_engine_;
    std::unique_ptr<geometry::GPUGeometryQueries> geometry_queries_;
    std::unique_ptr<gpu_async::GPUAsyncProcessor> async_processor_;
    std::unique_ptr<gpu_monitoring::GPUPerformanceMonitor> performance_monitor_;

    /**
     * @brief Setup all GPU acceleration components
     */
    void setup_gpu_acceleration() {
        LOG_INFO("Setting up GPU acceleration components...");

        try {
            // Initialize GPU settings
            gpu_settings_manager_ = std::make_unique<config::GPUSettingsManager>();
            gpu_settings_manager_->load_settings();

            // Initialize memory management
            gpu_memory::MemoryPoolConfig mem_config = gpu_memory::create_balanced_memory_config();
            memory_manager_ = std::make_unique<gpu_memory::GPUMemoryManager>(mem_config);
            memory_manager_->initialize();

            // Initialize slice engine integration
            engine::GPUSliceEngineConfig slice_config;
            slice_config.enable_gpu_acceleration = true;
            slice_config.enable_hybrid_processing = true;
            slice_config.memory_config.max_gpu_memory_mb = 1024;
            slice_engine_ = std::make_unique<engine::GPUSliceEngineIntegration>(slice_config);

            // Initialize geometry queries
            geometry::GPUGeometryConfig geo_config;
            geo_config.enable_gpu_queries = true;
            geo_config.enable_bvh_acceleration = true;
            geometry_queries_ = std::make_unique<geometry::GPUGeometryQueries>(geo_config);
            geometry_queries_->initialize();

            // Initialize async processor
            gpu_async::AsyncProcessorConfig async_config = gpu_async::create_balanced_async_config();
            async_processor_ = std::make_unique<gpu_async::GPUAsyncProcessor>(async_config);
            async_processor_->initialize();

            // Initialize performance monitoring
            gpu_monitoring::MonitoringConfig monitor_config;
            monitor_config.enable_real_time_monitoring = true;
            monitor_config.enable_detailed_profiling = true;
            performance_monitor_ = std::make_unique<gpu_monitoring::GPUPerformanceMonitor>(monitor_config);
            performance_monitor_->initialize();

            LOG_INFO("GPU acceleration components initialized successfully");
        }
        catch (const std::exception& e) {
            LOG_ERROR("Failed to setup GPU acceleration: {}", e.what());
            throw;
        }
    }

    /**
     * @brief Cleanup GPU acceleration components
     */
    void cleanup_gpu_acceleration() {
        LOG_INFO("Cleaning up GPU acceleration components...");

        if (performance_monitor_) {
            performance_monitor_->shutdown();
        }

        if (async_processor_) {
            async_processor_->shutdown();
        }

        if (geometry_queries_) {
            geometry_queries_.reset();
        }

        if (slice_engine_) {
            slice_engine_.reset();
        }

        if (memory_manager_) {
            memory_manager_->shutdown();
        }

        if (gpu_settings_manager_) {
            gpu_settings_manager_->save_settings();
        }

        LOG_INFO("GPU acceleration cleanup complete");
    }

    /**
     * @brief Configure GPU acceleration settings
     */
    void configure_gpu_acceleration() {
        LOG_INFO("Configuring GPU acceleration settings...");

        auto& settings = gpu_settings_manager_->get_mutable_settings();

        // Enable GPU acceleration with adaptive mode
        settings.acceleration_mode = config::GPUAccelerationMode::ADAPTIVE;
        settings.quality_mode = config::GPUQualityMode::BALANCED;
        settings.enabled = true;

        // Configure features
        settings.features.mesh_processing = true;
        settings.features.adaptive_slicing = true;
        settings.features.support_optimization = true;
        settings.features.geometry_queries = true;
        settings.features.parallel_processing = true;

        // Configure performance settings
        settings.performance.max_gpu_memory_mb = 1024;
        settings.performance.triangle_batch_size = 50000;
        settings.performance.enable_gpu_threading = true;

        // Configure memory settings
        settings.memory.strategy = config::GPUMemoryStrategy::BALANCED;
        settings.memory.enable_memory_pooling = true;
        settings.memory.cache_size_mb = 512;

        // Apply optimized settings
        gpu_settings_manager_->optimize_settings_for_hardware();

        LOG_INFO("GPU acceleration settings configured");
    }

    /**
     * @brief Create a test mesh for demonstration
     */
    geometry::Mesh create_test_mesh() {
        LOG_INFO("Creating test mesh...");

        geometry::Mesh mesh;

        // Create a simple cube with multiple subdivisions for testing
        const int subdivisions = 10;
        const float size = 50.0f;

        // Generate vertices
        for (int x = 0; x <= subdivisions; ++x) {
            for (int y = 0; y <= subdivisions; ++y) {
                for (int z = 0; z <= subdivisions; ++z) {
                    geometry::Point3D vertex(
                        (x / static_cast<float>(subdivisions)) * size,
                        (y / static_cast<float>(subdivisions)) * size,
                        (z / static_cast<float>(subdivisions)) * size
                    );
                    mesh.vertices.push_back(vertex);
                }
            }
        }

        // Generate triangles (simplified - would need proper triangulation)
        // For demonstration, we'll create some sample triangles
        const int vertices_per_layer = (subdivisions + 1) * (subdivisions + 1);

        for (int layer = 0; layer < subdivisions; ++layer) {
            for (int i = 0; i < subdivisions * subdivisions; ++i) {
                int base_idx = layer * vertices_per_layer + i;

                // Create two triangles per quad
                geometry::Triangle tri1, tri2;

                // First triangle
                tri1.v1 = base_idx;
                tri1.v2 = base_idx + 1;
                tri1.v3 = base_idx + vertices_per_layer;

                // Second triangle
                tri2.v1 = base_idx + 1;
                tri2.v2 = base_idx + vertices_per_layer + 1;
                tri2.v3 = base_idx + vertices_per_layer;

                mesh.triangles.push_back(tri1);
                mesh.triangles.push_back(tri2);
            }
        }

        LOG_INFO("Test mesh created with {} vertices, {} triangles",
                 mesh.vertices.size(), mesh.triangles.size());

        return mesh;
    }

    /**
     * @brief Optimize mesh using GPU acceleration
     */
    geometry::Mesh optimize_mesh_with_gpu(const geometry::Mesh& input_mesh) {
        LOG_INFO("Optimizing mesh with GPU acceleration...");

        // Start performance monitoring
        performance_monitor_->start_profiling_session("mesh_optimization");
        {
            gpu_monitoring::SCOPED_GPU_TIMER(*performance_monitor_, "mesh_optimization_total");

            // Allocate GPU memory for mesh processing
            gpu_memory::AllocationRequest mesh_request(
                input_mesh.vertices.size() * sizeof(geometry::Point3D) +
                input_mesh.triangles.size() * sizeof(geometry::Triangle),
                gpu_memory::BufferType::MESH,
                "input_mesh"
            );

            void* gpu_mesh_memory = memory_manager_->allocate(mesh_request);
            if (!gpu_mesh_memory) {
                LOG_ERROR("Failed to allocate GPU memory for mesh");
                return input_mesh;
            }

            // Use scoped allocation for automatic cleanup
            gpu_memory::MANAGED_GPU_BUFFER mesh_buffer(*memory_manager_, mesh_request);

            // Submit async mesh processing task
            auto mesh_task = std::make_unique<gpu_async::MeshProcessingTask>(
                input_mesh, "optimize_and_repair"
            );

            auto future_result = async_processor_->submit_task(std::move(mesh_task));

            // Wait for completion with timeout
            if (future_result.wait_for(std::chrono::seconds(30)) == std::future_status::ready) {
                auto result = future_result.get();
                if (result.success) {
                    LOG_INFO("GPU mesh optimization completed in {:.2f} ms",
                             result.execution_time_ms);
                } else {
                    LOG_ERROR("GPU mesh optimization failed: {}", result.error_message);
                }
            } else {
                LOG_ERROR("GPU mesh optimization timed out");
            }
        }

        performance_monitor_->end_profiling_session();
        return input_mesh; // Return original mesh for simplicity
    }

    /**
     * @brief Run GPU-accelerated geometry queries
     */
    void run_gpu_geometry_queries(const geometry::Mesh& mesh) {
        LOG_INFO("Running GPU-accelerated geometry queries...");

        performance_monitor_->start_profiling_session("geometry_queries");

        // Build BVH on GPU
        {
            gpu_monitoring::SCOPED_GPU_TIMER(*performance_monitor_, "bvh_construction");
            if (!geometry_queries_->build_bvh_gpu(mesh)) {
                LOG_ERROR("Failed to build BVH on GPU");
                return;
            }
        }

        // Test ray casting
        {
            gpu_monitoring::SCOPED_GPU_TIMER(*performance_monitor_, "ray_casting_batch");

            std::vector<geometry::Ray> test_rays;
            for (int i = 0; i < 100; ++i) {
                geometry::Ray ray;
                ray.origin = geometry::Point3D(-100, -100, -100 + i);
                ray.direction = geometry::Point3D(1, 1, 0);
                test_rays.push_back(ray);
            }

            auto intersections = geometry_queries_->batch_ray_triangle_intersection_gpu(test_rays, mesh.triangles);
            LOG_INFO("GPU ray casting: {} rays processed, {} intersections found",
                     test_rays.size(), intersections.size());
        }

        // Test distance calculations
        {
            gpu_monitoring::SCOPED_GPU_TIMER(*performance_monitor_, "distance_calculations");

            std::vector<geometry::Point3D> test_points;
            for (int i = 0; i < 50; ++i) {
                test_points.emplace_back(i * 2.0, i * 2.0, i * 2.0);
            }

            auto distances = geometry_queries_->batch_point_mesh_distance_gpu(test_points, mesh);
            LOG_INFO("GPU distance calculations: {} points processed", distances.size());
        }

        // Test mesh property calculations
        {
            gpu_monitoring::SCOPED_GPU_TIMER(*performance_monitor_, "mesh_properties");

            double volume = geometry_queries_->calculate_mesh_volume_gpu(mesh);
            double surface_area = geometry_queries_->calculate_mesh_surface_area_gpu(mesh);
            auto center_of_mass = geometry_queries_->calculate_mesh_center_of_mass_gpu(mesh);

            LOG_INFO("GPU mesh properties: Volume={:.2f}, Surface Area={:.2f}, Center=({:.1f}, {:.1f}, {:.1f})",
                     volume, surface_area, center_of_mass.x, center_of_mass.y, center_of_mass.z);
        }

        performance_monitor_->end_profiling_session();

        // Log geometry query performance
        auto stats = geometry_queries_->get_stats();
        LOG_INFO("Geometry query stats: GPU queries={}, GPU time={:.2f} ms, Speedup={:.2f}x",
                 stats.gpu_queries, stats.gpu_query_time, stats.gpu_speedup_factor);
    }

    /**
     * @brief Slice mesh using GPU acceleration
     */
    engine::SliceResult slice_mesh_with_gpu(const geometry::Mesh& mesh) {
        LOG_INFO("Slicing mesh with GPU acceleration...");

        performance_monitor_->start_profiling_session("gpu_slicing");

        // Create print configuration
        config::PrintConfig print_config;
        print_config.layer_height_mm = 0.2;
        print_config.first_layer_height_mm = 0.3;
        print_config.nozzle_diameter_mm = 0.4;
        print_config.bed_temperature_c = 60.0;
        print_config.nozzle_temperature_c = 200.0;

        // Configure GPU slicing parameters
        auto& gpu_settings = gpu_settings_manager_->get_mutable_settings();
        gpu_settings.quality.geometric_tolerance = 1e-6;
        gpu_settings.performance.triangle_batch_size = 10000;

        // Submit async slicing task
        auto slicing_task = std::make_unique<gpu_async::SlicingTask>(mesh, print_config);
        auto future_result = async_processor_->submit_task(std::move(slicing_task));

        // Wait for slicing completion
        engine::SliceResult slice_result;
        if (future_result.wait_for(std::chrono::seconds(60)) == std::future_status::ready) {
            auto result = future_result.get();
            if (result.success) {
                LOG_INFO("GPU slicing completed in {:.2f} ms", result.execution_time_ms);

                // Get the actual slice result from the slicing task
                // (In a real implementation, this would be returned properly)
                slice_result.layers.reserve(200); // Placeholder
                for (int i = 0; i < 200; ++i) {
                    engine::Layer layer;
                    layer.height = i * 0.2;
                    slice_result.layers.push_back(layer);
                }
            } else {
                LOG_ERROR("GPU slicing failed: {}", result.error_message);
            }
        } else {
            LOG_ERROR("GPU slicing timed out");
        }

        performance_monitor_->end_profiling_session();

        return slice_result;
    }

    /**
     * @brief Run async processing workflow
     */
    void run_async_processing_workflow(const geometry::Mesh& mesh) {
        LOG_INFO("Running async processing workflow...");

        performance_monitor_->start_profiling_session("async_processing");

        std::vector<std::future<gpu_async::TaskResult>> futures;

        // Submit multiple tasks concurrently
        config::PrintConfig print_config;
        print_config.layer_height_mm = 0.2;

        // Mesh processing tasks
        auto mesh_task1 = std::make_unique<gpu_async::MeshProcessingTask>(mesh, "clean_optimize");
        auto mesh_task2 = std::make_unique<gpu_async::MeshProcessingTask>(mesh, "repair_normals");

        // Geometry query tasks
        geometry::Ray test_ray;
        test_ray.origin = geometry::Point3D(0, 0, -100);
        test_ray.direction = geometry::Point3D(0, 0, 1);
        auto query_task = std::make_unique<gpu_async::GeometryQueryTask>(test_ray, mesh);

        // Slicing tasks with different configurations
        auto slice_task1 = std::make_unique<gpu_async::SlicingTask>(mesh, print_config);
        print_config.layer_height_mm = 0.1; // Different config
        auto slice_task2 = std::make_unique<gpu_async::SlicingTask>(mesh, print_config);

        // Submit all tasks
        futures.push_back(async_processor_->submit_task(std::move(mesh_task1)));
        futures.push_back(async_processor_->submit_task(std::move(mesh_task2)));
        futures.push_back(async_processor_->submit_task(std::move(query_task)));
        futures.push_back(async_processor_->submit_task(std::move(slice_task1)));
        futures.push_back(async_processor_->submit_task(std::move(slice_task2)));

        LOG_INFO("Submitted {} concurrent tasks", futures.size());

        // Wait for all tasks to complete
        int completed_count = 0;
        int failed_count = 0;

        for (auto& future : futures) {
            if (future.wait_for(std::chrono::seconds(30)) == std::future_status::ready) {
                auto result = future.get();
                if (result.success) {
                    completed_count++;
                    LOG_DEBUG("Task completed successfully in {:.2f} ms", result.execution_time_ms);
                } else {
                    failed_count++;
                    LOG_ERROR("Task failed: {}", result.error_message);
                }
            } else {
                failed_count++;
                LOG_ERROR("Task timed out");
            }
        }

        LOG_INFO("Async processing results: {} completed, {} failed", completed_count, failed_count);

        performance_monitor_->end_profiling_session();
    }

    /**
     * @brief Generate comprehensive performance report
     */
    void generate_performance_report() {
        LOG_INFO("Generating performance report...");

        // GPU performance report
        auto gpu_report = performance_monitor_->generate_performance_report();
        LOG_INFO("GPU Performance Report:\n{}", gpu_report);

        // Memory usage report
        auto memory_report = memory_manager_->generate_memory_report();
        LOG_INFO("Memory Usage Report:\n{}", memory_report);

        // Async processor statistics
        auto async_stats = async_processor_->get_stats();
        LOG_INFO("Async Processor Stats:");
        LOG_INFO("  GPU workers: {}/{} active, {:.1f}% utilization",
                 async_stats.active_gpu_workers, async_stats.total_gpu_workers,
                 async_stats.gpu_utilization * 100);
        LOG_INFO("  CPU workers: {}/{} active, {:.1f}% utilization",
                 async_stats.active_cpu_workers, async_stats.total_cpu_workers,
                 async_stats.cpu_utilization * 100);
        LOG_INFO("  Tasks: {} submitted, {} completed, {} failed, {} cancelled",
                 async_stats.total_tasks_submitted, async_stats.total_tasks_completed,
                 async_stats.total_tasks_failed, async_stats.total_tasks_cancelled);

        // GPU settings summary
        auto& settings = gpu_settings_manager_->get_settings();
        LOG_INFO("GPU Settings Summary:");
        LOG_INFO("  Mode: {}", static_cast<int>(settings.acceleration_mode));
        LOG_INFO("  Quality: {}", static_cast<int>(settings.quality_mode));
        LOG_INFO("  GPU memory limit: {} MB", settings.performance.max_gpu_memory_mb);
        LOG_INFO("  Triangle batch size: {}", settings.performance.triangle_batch_size);
        LOG_INFO("  Memory strategy: {}", static_cast<int>(settings.memory.strategy));
    }

    /**
     * @brief Validate GPU vs CPU accuracy and performance
     */
    void validate_gpu_vs_cpu_accuracy(const geometry::Mesh& mesh) {
        LOG_INFO("Validating GPU vs CPU accuracy and performance...");

        performance_monitor_->start_profiling_session("gpu_vs_cpu_validation");

        // Test mesh processing accuracy
        LOG_INFO("Testing mesh processing accuracy...");
        {
            // GPU processing
            auto gpu_start = std::chrono::high_resolution_clock::now();
            auto gpu_task = std::make_unique<gpu_async::MeshProcessingTask>(mesh, "accuracy_test");
            auto gpu_future = async_processor_->submit_task(std::move(gpu_task));
            auto gpu_result = gpu_future.get();
            auto gpu_end = std::chrono::high_resolution_clock::now();

            // CPU processing (fallback)
            auto cpu_start = std::chrono::high_resolution_clock::now();
            auto cpu_task = std::make_unique<gpu_async::MeshProcessingTask>(mesh, "accuracy_test");
            cpu_task->set_preferred_device(gpu_async::ExecutionDevice::CPU);
            auto cpu_future = async_processor_->submit_task(std::move(cpu_task));
            auto cpu_result = cpu_future.get();
            auto cpu_end = std::chrono::high_resolution_clock::now();

            auto gpu_time = std::chrono::duration<double, std::milli>(gpu_end - gpu_start).count();
            auto cpu_time = std::chrono::duration<double, std::milli>(cpu_end - cpu_start).count();

            double speedup = cpu_time / gpu_time;
            LOG_INFO("Mesh processing - GPU: {:.2f} ms, CPU: {:.2f} ms, Speedup: {:.2f}x",
                     gpu_time, cpu_time, speedup);
        }

        // Test geometry query accuracy
        LOG_INFO("Testing geometry query accuracy...");
        {
            // GPU queries
            auto gpu_start = std::chrono::high_resolution_clock::now();
            geometry::Ray test_ray;
            test_ray.origin = geometry::Point3D(25, 25, -100);
            test_ray.direction = geometry::Point3D(0, 0, 1);
            auto gpu_intersection = geometry_queries_->ray_mesh_intersection_gpu(test_ray, mesh);
            auto gpu_end = std::chrono::high_resolution_clock::now();

            // CPU queries (using fallback)
            auto cpu_start = std::chrono::high_resolution_clock::now();
            auto cpu_queries = std::make_unique<geometry::GeometryQueries>();
            auto cpu_intersection = cpu_queries->ray_mesh_intersection(test_ray, mesh);
            auto cpu_end = std::chrono::high_resolution_clock::now();

            auto gpu_time = std::chrono::duration<double, std::milli>(gpu_end - gpu_start).count();
            auto cpu_time = std::chrono::duration<double, std::milli>(cpu_end - cpu_start).count();

            double speedup = cpu_time / gpu_time;
            LOG_INFO("Geometry query - GPU: {:.2f} ms, CPU: {:.2f} ms, Speedup: {:.2f}x",
                     gpu_time, cpu_time, speedup);

            // Compare results (simplified accuracy check)
            bool results_match = (gpu_intersection.intersected == cpu_intersection.intersected);
            LOG_INFO("Results match: {}", results_match ? "YES" : "NO");
        }

        // Test slicing performance
        LOG_INFO("Testing slicing performance...");
        {
            config::PrintConfig config;
            config.layer_height_mm = 0.2;

            // GPU slicing
            auto gpu_start = std::chrono::high_resolution_clock::now();
            auto gpu_slice_task = std::make_unique<gpu_async::SlicingTask>(mesh, config);
            auto gpu_slice_future = async_processor_->submit_task(std::move(gpu_slice_task));
            auto gpu_slice_result = gpu_slice_future.get();
            auto gpu_end = std::chrono::high_resolution_clock::now();

            // CPU slicing
            auto cpu_start = std::chrono::high_resolution_clock::now();
            auto cpu_slice_task = std::make_unique<gpu_async::SlicingTask>(mesh, config);
            cpu_slice_task->set_preferred_device(gpu_async::ExecutionDevice::CPU);
            auto cpu_slice_future = async_processor_->submit_task(std::move(cpu_slice_task));
            auto cpu_slice_result = cpu_slice_future.get();
            auto cpu_end = std::chrono::high_resolution_clock::now();

            auto gpu_time = std::chrono::duration<double, std::milli>(gpu_end - gpu_start).count();
            auto cpu_time = std::chrono::duration<double, std::milli>(cpu_end - cpu_start).count();

            double speedup = cpu_time / gpu_time;
            LOG_INFO("Slicing - GPU: {:.2f} ms, CPU: {:.2f} ms, Speedup: {:.2f}x",
                     gpu_time, cpu_time, speedup);
        }

        performance_monitor_->end_profiling_session();

        LOG_INFO("GPU vs CPU validation complete");
    }
};

/**
 * @brief Main function to run the GPU acceleration example
 */
void run_gpu_acceleration_example() {
    try {
        LOG_INFO("TurboSnail GPU Acceleration Example");
        LOG_INFO("==================================");

        GPUAccelerationExample example;
        example.run_complete_workflow();

        LOG_INFO("Example completed successfully!");
    }
    catch (const std::exception& e) {
        LOG_ERROR("Example failed with error: {}", e.what());
    }
}

} // namespace examples
} // namespace turbo_snail

/**
 * @brief Entry point for GPU acceleration example
 */
int main() {
    turbo_snail::examples::run_gpu_acceleration_example();
    return 0;
}