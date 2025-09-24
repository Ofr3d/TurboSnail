/**
 * @file gpu_acceleration.hpp
 * @brief High-performance GPU acceleration system for TurboSnail
 *
 * This module provides GPU-accelerated mesh processing, slicing, and rendering
 * using modern compute shaders and optimized memory management.
 */

#pragma once

#include <memory>
#include <vector>
#include <string>
#include <functional>
#include <chrono>
#include <d3d11.h>
#include <DirectXMath.h>

namespace turbo_snail {
namespace gpu {

/**
 * @brief GPU compute shader types
 */
enum class ComputeShaderType {
    MESH_PROCESSING,
    SLICING,
    INFILL_GENERATION,
    PERIMETER_GENERATION,
    COLLISION_DETECTION,
    PATH_OPTIMIZATION
};

/**
 * @brief GPU memory management strategies
 */
enum class MemoryStrategy {
    STATIC,      // For rarely changed data (models, textures)
    DYNAMIC,     // For frequently changed data (GUI, temporary)
    STAGING,     // For CPU-GPU transfers
    COMPUTE      // For compute shader operations
};

/**
 * @brief GPU buffer configuration
 */
struct GPUBufferConfig {
    size_t size;
    MemoryStrategy strategy;
    UINT bind_flags;
    UINT cpu_access_flags;
    bool structured;
    size_t structure_stride;

    GPUBufferConfig(size_t s = 0, MemoryStrategy strat = MemoryStrategy::STATIC)
        : size(s), strategy(strat), bind_flags(0), cpu_access_flags(0),
          structured(false), structure_stride(0) {}
};

/**
 * @brief GPU acceleration statistics
 */
struct GPUStats {
    size_t total_memory_used;
    size_t buffer_count;
    size_t shader_count;
    float compute_time_ms;
    float memory_transfer_time_ms;
    float rendering_time_ms;
    int frames_per_second;
    int compute_operations_per_second;

    GPUStats() : total_memory_used(0), buffer_count(0), shader_count(0),
                 compute_time_ms(0), memory_transfer_time_ms(0), rendering_time_ms(0),
                 frames_per_second(0), compute_operations_per_second(0) {}
};

/**
 * @brief GPU mesh data structure for optimized processing
 */
struct GPUMesh {
    struct Vertex {
        DirectX::XMFLOAT3 position;
        DirectX::XMFLOAT3 normal;
        DirectX::XMFLOAT2 texcoord;
        DirectX::XMFLOAT3 color;
    };

    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    DirectX::XMFLOAT3 bounds_min;
    DirectX::XMFLOAT3 bounds_max;
    float volume;

    GPUMesh() : volume(0.0f) {
        bounds_min = DirectX::XMFLOAT3(FLT_MAX, FLT_MAX, FLT_MAX);
        bounds_max = DirectX::XMFLOAT3(-FLT_MAX, -FLT_MAX, -FLT_MAX);
    }
};

/**
 * @brief GPU slicing parameters
 */
struct GPUSlicingParams {
    float layer_height;
    float nozzle_diameter;
    float bed_width;
    float bed_depth;
    float bed_height;
    int max_layers;
    float slicing_tolerance;

    GPUSlicingParams() : layer_height(0.2f), nozzle_diameter(0.4f),
                        bed_width(220.0f), bed_depth(220.0f), bed_height(250.0f),
                        max_layers(1000), slicing_tolerance(0.001f) {}
};

/**
 * @brief High-performance GPU acceleration manager
 */
class GPUAccelerationManager {
public:
    GPUAccelerationManager();
    ~GPUAccelerationManager();

    // Initialization and configuration
    bool initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void shutdown();

    // Memory management
    ID3D11Buffer* create_buffer(const GPUBufferConfig& config, const void* initial_data = nullptr);
    void release_buffer(ID3D11Buffer* buffer);
    void* map_buffer(ID3D11Buffer* buffer);
    void unmap_buffer(ID3D11Buffer* buffer);

    // Compute shader management
    bool load_compute_shader(ComputeShaderType type, const std::string& shader_path);
    bool dispatch_compute_shader(ComputeShaderType type, UINT thread_x, UINT thread_y, UINT thread_z);

    // Mesh processing
    bool upload_mesh_to_gpu(const GPUMesh& mesh, ID3D11Buffer** vertex_buffer, ID3D11Buffer** index_buffer);
    bool process_mesh_on_gpu(ID3D11Buffer* vertex_buffer, ID3D11Buffer* index_buffer, size_t vertex_count, size_t index_count);

    // GPU-accelerated slicing
    bool slice_mesh_on_gpu(const GPUMesh& mesh, const GPUSlicingParams& params,
                           std::vector<std::vector<DirectX::XMFLOAT2>>& layers);

    // Performance monitoring
    const GPUStats& get_stats() const { return stats_; }
    void reset_stats();
    void begin_frame();
    void end_frame();

    // Configuration
    void set_memory_budget(size_t budget_mb);
    void enable_profiling(bool enable);
    void set_gpu_priority(bool high_priority);

    // Advanced features
    bool enable_async_compute(bool enable);
    bool enable_concurrent_execution(bool enable);
    bool enable_memory_pooling(bool enable);

private:
    // D3D11 interfaces
    ID3D11Device* device_;
    ID3D11DeviceContext* context_;

    // Compute shaders
    std::unordered_map<ComputeShaderType, ID3D11ComputeShader*> compute_shaders_;

    // Memory management
    std::vector<ID3D11Buffer*> managed_buffers_;
    size_t memory_budget_;
    size_t memory_used_;
    bool memory_pooling_enabled_;

    // Performance monitoring
    GPUStats stats_;
    std::chrono::high_resolution_clock::time_point frame_start_time_;
    bool profiling_enabled_;

    // Async compute
    bool async_compute_enabled_;
    bool concurrent_execution_enabled_;

    // Internal helper functions
    bool create_compute_shader_from_file(ComputeShaderType type, const std::string& file_path);
    bool create_compute_shader_from_source(ComputeShaderType type, const char* source, size_t size);
    bool compile_hlsl_shader(const char* source, const char* target, ID3D10Blob** blob);

    // GPU resource management
    void cleanup_resources();
    void optimize_memory_usage();
    void defragment_memory();

    // Compute shader utilities
    bool validate_compute_dispatch(UINT thread_x, UINT thread_y, UINT thread_z);
    UINT calculate_dispatch_size(UINT element_count, UINT group_size);

    // GPU mesh processing
    bool calculate_mesh_bounds_gpu(ID3D11Buffer* vertex_buffer, size_t vertex_count,
                                   DirectX::XMFLOAT3& min_bounds, DirectX::XMFLOAT3& max_bounds);

    // GPU slicing algorithms
    bool create_slicing_resources();
    bool destroy_slicing_resources();

    // Threading and synchronization
    std::mutex gpu_mutex_;
    std::condition_variable gpu_cv_;
    std::vector<std::thread> worker_threads_;
    bool shutdown_requested_;

    void worker_thread_function();
    void process_compute_queue();

    // Compute queue for async operations
    struct ComputeTask {
        ComputeShaderType type;
        UINT thread_x, thread_y, thread_z;
        std::function<void()> callback;
        std::chrono::steady_clock::time_point submit_time;
    };

    std::queue<ComputeTask> compute_queue_;
    std::mutex queue_mutex_;
};

/**
 * @brief Mesh optimizer for GPU-accelerated mesh processing
 */
class GPUMeshOptimizer {
public:
    GPUMeshOptimizer(GPUAccelerationManager& gpu_manager);
    ~GPUMeshOptimizer();

    // Mesh optimization operations
    bool optimize_mesh(GPUMesh& mesh);
    bool remove_duplicate_vertices(GPUMesh& mesh, float tolerance = 1e-6f);
    bool remove_degenerate_triangles(GPUMesh& mesh);
    bool fix_normals(GPUMesh& mesh);
    bool simplify_mesh(GPUMesh& mesh, float target_reduction = 0.1f);
    bool smooth_mesh(GPUMesh& mesh, int iterations = 1);

    // Mesh analysis
    bool analyze_mesh_quality(const GPUMesh& mesh, float& quality_score);
    bool find_mesh_issues(const GPUMesh& mesh, std::vector<std::string>& issues);

private:
    GPUAccelerationManager& gpu_manager_;

    // Optimization parameters
    float vertex_merge_threshold_;
    float normal_threshold_;
    float area_threshold_;

    // GPU resources
    ID3D11Buffer* optimization_params_buffer_;
    ID3D11Buffer* result_buffer_;

    bool create_optimization_resources();
    void destroy_optimization_resources();
};

/**
 * @brief GPU-accelerated slicing engine
 */
class GPUSlicingEngine {
public:
    GPUSlicingEngine(GPUAccelerationManager& gpu_manager);
    ~GPUSlicingEngine();

    // Main slicing operations
    bool slice_mesh(const GPUMesh& mesh, const GPUSlicingParams& params,
                   std::vector<std::vector<DirectX::XMFLOAT2>>& layer_contours);

    // Layer generation
    bool generate_layers(const GPUMesh& mesh, const GPUSlicingParams& params,
                        std::vector<float>& layer_heights);

    // Contour extraction
    bool extract_contours(const GPUMesh& mesh, float z_height,
                         std::vector<DirectX::XMFLOAT2>& contours);

    // Infill generation
    bool generate_infill(const std::vector<std::vector<DirectX::XMFLOAT2>>& contours,
                        float density, std::vector<std::vector<DirectX::XMFLOAT2>>& infill);

    // Perimeter generation
    bool generate_perimeters(const std::vector<std::vector<DirectX::XMFLOAT2>>& contours,
                           int count, float spacing,
                           std::vector<std::vector<DirectX::XMFLOAT2>>& perimeters);

private:
    GPUAccelerationManager& gpu_manager_;

    // Slicing parameters
    GPUSlicingParams current_params_;

    // GPU resources
    ID3D11Buffer* mesh_data_buffer_;
    ID3D11Buffer* slicing_params_buffer_;
    ID3D11Buffer* layer_data_buffer_;
    ID3D11Buffer* contour_buffer_;

    // Shader resources
    ID3D11ShaderResourceView* mesh_srv_;
    ID3D11UnorderedAccessView* contour_uav_;
    ID3D11UnorderedAccessView* layer_uav_;

    bool create_slicing_resources();
    void destroy_slicing_resources();

    // Slicing algorithms
    bool create_slicing_structures();
    bool setup_slicing_parameters(const GPUSlicingParams& params);
    bool execute_slicing_pass();
    bool extract_results(std::vector<std::vector<DirectX::XMFLOAT2>>& layer_contours);
};

/**
 * @brief High-performance rendering system
 */
class GPURenderer {
public:
    GPURenderer(GPUAccelerationManager& gpu_manager);
    ~GPURenderer();

    // Rendering setup
    bool initialize_rendering();
    void shutdown_rendering();

    // Mesh rendering
    bool render_mesh(const GPUMesh& mesh, const DirectX::XMMATRIX& world_matrix,
                    const DirectX::XMMATRIX& view_matrix, const DirectX::XMMATRIX& projection_matrix);

    // Scene rendering
    bool render_scene(const DirectX::XMMATRIX& view_matrix, const DirectX::XMMATRIX& projection_matrix);

    // Specialized rendering
    bool render_layer_preview(const std::vector<std::vector<DirectX::XMFLOAT2>>& layers,
                             int current_layer, float layer_height);
    bool render_slicing_preview(const GPUMesh& mesh, const std::vector<float>& layer_heights,
                               int highlight_layer = -1);

    // Rendering configuration
    void set_rendering_quality(int quality_level);
    void enable_wireframe(bool enable);
    void enable_shadows(bool enable);
    void set_lighting_mode(int mode);

private:
    GPUAccelerationManager& gpu_manager_;

    // Rendering resources
    ID3D11VertexShader* vertex_shader_;
    ID3D11PixelShader* pixel_shader_;
    ID3D11InputLayout* input_layout_;
    ID3D11Buffer* constant_buffer_;
    ID3D11RasterizerState* rasterizer_state_;
    ID3D11DepthStencilState* depth_stencil_state_;
    ID3D11BlendState* blend_state_;

    // Rendering state
    int rendering_quality_;
    bool wireframe_enabled_;
    bool shadows_enabled_;
    int lighting_mode_;

    bool create_rendering_resources();
    void destroy_rendering_resources();

    // Rendering techniques
    bool setup_rendering_pipeline();
    bool update_rendering_parameters(const DirectX::XMMATRIX& world_matrix,
                                   const DirectX::XMMATRIX& view_matrix,
                                   const DirectX::XMMATRIX& projection_matrix);
    bool execute_render_pass();
};

/**
 * @brief Global GPU acceleration instance
 */
extern GPUAccelerationManager g_gpu_acceleration;

/**
 * @brief Convenience functions for GPU operations
 */
bool initialize_gpu_acceleration(ID3D11Device* device, ID3D11DeviceContext* context);
void shutdown_gpu_acceleration();
bool is_gpu_acceleration_available();
const GPUStats& get_gpu_performance_stats();

/**
 * @brief GPU memory management helpers
 */
template<typename T>
ID3D11Buffer* create_structured_buffer(const std::vector<T>& data, GPUAccelerationManager& gpu_manager) {
    GPUBufferConfig config;
    config.size = data.size() * sizeof(T);
    config.strategy = MemoryStrategy::STATIC;
    config.bind_flags = D3D11_BIND_SHADER_RESOURCE;
    config.structured = true;
    config.structure_stride = sizeof(T);

    return gpu_manager.create_buffer(config, data.data());
}

template<typename T>
bool update_structured_buffer(ID3D11Buffer* buffer, const std::vector<T>& data, GPUAccelerationManager& gpu_manager) {
    void* mapped_data = gpu_manager.map_buffer(buffer);
    if (!mapped_data) return false;

    memcpy(mapped_data, data.data(), data.size() * sizeof(T));
    gpu_manager.unmap_buffer(buffer);
    return true;
}

} // namespace gpu
} // namespace turbo_snail