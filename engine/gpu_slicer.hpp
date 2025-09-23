/**
 * @file gpu_slicer.hpp
 * @brief GPU-Accelerated Slicing Engine
 * 
 * High-performance GPU slicing using compute shaders for massive parallelization.
 * Targets 10-50x speedup over CPU slicing for large models.
 */

#pragma once

#include "../engine/geometry/geometry_types.hpp"
#include "../threading/thread_safe_wrapper.hpp"
#include "../threading/enhanced_error_handling.hpp"
#include <vector>
#include <memory>
#include <chrono>
#include <functional>
#include <map>
#include <set>
#include <mutex>
#include <atomic>

namespace turbo_snail {
namespace gpu {

/**
 * @brief GPU slicing configuration
 */
struct GPUSlicingConfig {
    // Performance settings
    bool enable_gpu_acceleration = true;
    int preferred_device_id = 0;           // GPU device to use
    size_t max_triangles_per_batch = 1000000;  // Batch processing size
    size_t workgroup_size = 64;            // Compute shader workgroup size
    
    // Memory management
    size_t vram_budget_mb = 2048;          // VRAM allocation limit
    bool stream_large_models = true;       // Stream processing for >VRAM models
    bool cache_acceleration_structures = true;
    
    // Quality vs Performance
    float precision_level = 1.0f;          // 1.0 = full precision, 0.5 = half precision
    bool use_conservative_rasterization = true;  // Prevent missed intersections
    int max_layers_per_kernel = 100;       // Parallel layer processing limit
};

/**
 * @brief GPU slicing statistics
 */
struct GPUSlicingStats {
    // Performance metrics
    double gpu_initialization_time = 0.0;  // seconds
    double triangle_upload_time = 0.0;     // seconds
    double kernel_execution_time = 0.0;    // seconds  
    double result_download_time = 0.0;     // seconds
    double total_gpu_time = 0.0;           // seconds
    
    // Resource usage
    size_t vram_used_mb = 0;
    size_t triangles_processed = 0;
    size_t layers_computed = 0;
    int batches_processed = 0;
    
    // Speedup analysis
    double cpu_equivalent_time = 0.0;      // Estimated CPU time for same work
    double speedup_factor = 1.0;           // GPU time vs CPU time ratio
    
    // Quality metrics
    int intersection_tests_performed = 0;
    int edge_cases_handled = 0;
    int precision_warnings = 0;
};

/**
 * @brief GPU-Accelerated Triangle-Layer Intersection Result
 */
struct GPUIntersectionResult {
    geometry::Point2D start_point;
    geometry::Point2D end_point;
    int triangle_id;
    float intersection_parameter;  // Parameter along triangle edge [0,1]
    bool is_entry;                // True if entering triangle, false if exiting
};

/**
 * @brief GPU slicing result for a single layer
 */
struct GPULayerResult {
    double layer_z;
    std::vector<GPUIntersectionResult> intersections;
    std::vector<std::vector<geometry::Point2D>> polygons;     // Closed contours
    std::vector<geometry::LineSegment2D> segments; // Line segments for toolpath
    
    // Performance data
    double processing_time = 0.0;
    int triangles_intersected = 0;
    bool used_fallback_cpu = false;
};

/**
 * @brief Main GPU Slicing Engine
 */
class GPUSlicer {
public:
    /**
     * @brief Constructor with configuration
     */
    explicit GPUSlicer(const GPUSlicingConfig& config = GPUSlicingConfig{});
    
    /**
     * @brief Destructor - cleanup GPU resources
     */
    ~GPUSlicer();
    
    /**
     * @brief Initialize GPU resources and validate hardware
     * @return True if GPU acceleration is available and initialized
     */
    bool initialize();
    
    /**
     * @brief Check if GPU acceleration is available
     * @return True if GPU slicing can be used
     */
    bool is_gpu_available() const { return gpu_initialized_; }
    
    /**
     * @brief Get GPU device information
     */
    std::string get_gpu_info() const;
    
    /**
     * @brief Slice mesh using GPU acceleration
     * @param mesh Input mesh to slice
     * @param layer_heights Z-heights for each layer
     * @return GPU slicing results for each layer
     */
    std::vector<GPULayerResult> slice_mesh_gpu(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );
    
    /**
     * @brief Hybrid slicing - GPU for heavy lifting, CPU for complex cases
     * @param mesh Input mesh
     * @param layer_heights Z-heights for each layer
     * @param cpu_fallback_threshold Triangle count threshold for CPU fallback
     * @return Mixed GPU/CPU slicing results
     */
    std::vector<GPULayerResult> slice_mesh_hybrid(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights,
        size_t cpu_fallback_threshold = 50000
    );
    
    /**
     * @brief Get detailed performance statistics
     */
    const GPUSlicingStats& get_stats() const { return stats_; }
    
    /**
     * @brief Update configuration (requires re-initialization)
     */
    void set_config(const GPUSlicingConfig& config);

    // Thread-safe operations
    template<typename F>
    auto execute_gpu_operation(const std::string& operation_name, F&& operation)
        -> decltype(operation());

    void wait_for_gpu_available();
    bool is_gpu_available() const;
    void acquire_gpu_lock();
    void release_gpu_lock();
    
private:
    // GPU resource management
    bool initialize_opencl();
    bool initialize_compute_shaders();
    void cleanup_gpu_resources();
    
    // Memory management
    bool upload_mesh_to_gpu(const geometry::Mesh& mesh);
    bool upload_layer_heights(const std::vector<double>& heights);
    std::vector<GPULayerResult> download_results();
    
    // Kernel execution
    bool execute_intersection_kernel(size_t num_triangles, size_t num_layers);
    bool execute_polygon_formation_kernel();
    bool execute_segment_generation_kernel();
    
    // Batching for large models
    std::vector<GPULayerResult> process_in_batches(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );
    
    // Fallback mechanisms
    GPULayerResult slice_layer_cpu_fallback(
        const geometry::Mesh& mesh,
        double layer_z,
        int layer_index
    );
    
    // OpenCL processing methods
    bool load_opencl_kernels();
    std::vector<GPULayerResult> process_with_opencl(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );
    std::vector<GPULayerResult> process_with_cpu_simulation(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights
    );
    
    // GPU processing simulation helpers
    void simulate_gpu_layer_processing(
        const geometry::Mesh& mesh,
        double layer_z,
        GPULayerResult& result
    );
    
    std::vector<GPUIntersectionResult> calculate_triangle_intersections(
        const geometry::Triangle& triangle,
        double layer_z
    );
    
    std::vector<geometry::LineSegment2D> convert_intersections_to_segments(
        const std::vector<GPUIntersectionResult>& intersections
    );
    
    void refine_layer_with_cpu(const geometry::Mesh& mesh, GPULayerResult& result);
    double estimate_speedup_factor(size_t triangle_count, size_t layer_count);
    
    // Validation and error handling
    bool validate_gpu_results(const std::vector<GPULayerResult>& results);
    void handle_gpu_error(const std::string& operation, int error_code);
    
    // Configuration and state
    threading::ThreadSafeWrapper<GPUSlicingConfig> config_;
    threading::ThreadSafeWrapper<GPUSlicingStats> stats_;
    std::atomic<bool> gpu_initialized_{false};

    // Thread safety
    mutable std::mutex gpu_mutex_;
    std::condition_variable gpu_condition_;
    std::atomic<bool> gpu_busy_{false};
    threading::ThreadSafeFlag operation_in_progress_;

    // Error handling
    threading::ThreadSafeCircuitBreaker gpu_circuit_breaker_;
    
    // GPU resources (RAII-managed with null initializers)
    std::unique_ptr<void, void(*)(void*)> opencl_context_{nullptr, [](void*){}};       // OpenCL context
    std::unique_ptr<void, void(*)(void*)> opencl_device_{nullptr, [](void*){}};        // OpenCL device
    std::unique_ptr<void, void(*)(void*)> opencl_queue_{nullptr, [](void*){}};         // Command queue
    std::unique_ptr<void, void(*)(void*)> intersection_kernel_{nullptr, [](void*){}};   // Triangle-plane intersection kernel
    std::unique_ptr<void, void(*)(void*)> polygon_kernel_{nullptr, [](void*){}};       // Polygon formation kernel
    std::unique_ptr<void, void(*)(void*)> segment_kernel_{nullptr, [](void*){}};       // Segment generation kernel
    
    // GPU memory buffers (RAII-managed with null initializers)
    std::unique_ptr<void, void(*)(void*)> triangle_buffer_{nullptr, [](void*){}};      // Triangle data on GPU
    std::unique_ptr<void, void(*)(void*)> layer_buffer_{nullptr, [](void*){}};         // Layer height data on GPU  
    std::unique_ptr<void, void(*)(void*)> result_buffer_{nullptr, [](void*){}};        // Intersection results on GPU
    std::unique_ptr<void, void(*)(void*)> polygon_buffer_{nullptr, [](void*){}};       // Polygon data on GPU
    
    // Performance monitoring
    std::chrono::high_resolution_clock::time_point last_operation_start_;
    void start_timing();
    double end_timing();
    
    // Segment to polygon conversion
    std::vector<std::vector<geometry::Point2D>> convert_segments_to_polygons(
        const std::vector<geometry::LineSegment2D>& segments
    );
    
    geometry::Point2D find_or_insert_point(
        std::map<geometry::Point2D, std::vector<geometry::Point2D>>& adjacency,
        const geometry::Point2D& point,
        double tolerance
    );
    
    std::vector<geometry::Point2D> trace_polygon(
        const std::map<geometry::Point2D, std::vector<geometry::Point2D>>& adjacency,
        const geometry::Point2D& start_point,
        std::set<geometry::Point2D>& processed_points,
        double tolerance
    );
    
    // Triangle-plane intersection computation
    std::vector<geometry::Point2D> compute_triangle_plane_intersection(
        const geometry::Triangle& triangle,
        double plane_z
    );
    
    // CPU fallback - removed to avoid linking issues
};

/**
 * @brief GPU Slicing Utility Functions
 */
namespace gpu_utils {

/**
 * @brief Check system GPU capabilities
 * @return Vector of available GPU devices with capabilities
 */
std::vector<std::string> enumerate_gpu_devices();

/**
 * @brief Estimate GPU memory requirements for a mesh
 * @param mesh Input mesh
 * @param num_layers Number of layers to process
 * @return Estimated VRAM usage in MB
 */
size_t estimate_vram_usage(const geometry::Mesh& mesh, size_t num_layers);

/**
 * @brief Benchmark GPU vs CPU performance on current system
 * @param test_triangle_count Number of triangles for benchmark
 * @param test_layer_count Number of layers for benchmark
 * @return Estimated speedup factor (GPU time / CPU time)
 */
double benchmark_gpu_speedup(size_t test_triangle_count = 10000, size_t test_layer_count = 100);

/**
 * @brief Create optimal GPU configuration for current hardware
 * @return Recommended GPU slicing configuration
 */
GPUSlicingConfig create_optimal_config();

} // namespace gpu_utils

} // namespace gpu
} // namespace turbo_snail