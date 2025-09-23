/**
 * @file d3d11_compute_shader_system.hpp
 * @brief DirectX11 Compute Shader Integration System for TurboSnail
 *
 * This module provides high-performance DirectX11 compute shader integration
 * for Windows systems, including shader compilation, resource management,
 * and dispatch operations.
 */

#pragma once

#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include <chrono>
#include <mutex>

namespace turbo_snail {
namespace gpu {

/**
 * @brief Compute shader types for different operations
 */
enum class ComputeShaderType {
    MESH_SLICING,           // Mesh-plane intersection for slicing
    LAYER_GENERATION,      // Parallel layer generation
    INFILL_GENERATION,     // Infill pattern generation
    PERIMETER_GENERATION,  // Perimeter path generation
    SUPPORT_GENERATION,    // Support structure generation
    BOOLEAN_OPERATIONS,    // Boolean operations on meshes
    MESH_OPTIMIZATION,     // Mesh optimization and repair
    SPATIAL_ACCELERATION,  // BVH and spatial acceleration
    PATH_OPTIMIZATION,     // Toolpath optimization
    COLLISION_DETECTION    // Collision detection algorithms
};

/**
 * @brief Shader resource view types
 */
enum class ShaderResourceType {
    STRUCTURED_BUFFER,      // Structured buffer for typed data
    RAW_BUFFER,            // Raw buffer for byte data
    TEXTURE_1D,           // 1D texture
    TEXTURE_2D,           // 2D texture
    TEXTURE_3D,           // 3D texture
    CONSTANT_BUFFER       // Constant buffer for shader parameters
};

/**
 * @brief Unordered access view types
 */
enum class UnorderedAccessType {
    STRUCTURED_BUFFER,      // UAV for structured buffer
    RAW_BUFFER,            // UAV for raw buffer
    TEXTURE_1D,           // UAV for 1D texture
    TEXTURE_2D,           // UAV for 2D texture
    TEXTURE_3D,           // UAV for 3D texture
    APPEND_BUFFER,        // Append/consume buffer
    COUNTER_BUFFER        // Buffer with atomic counters
};

/**
 * @brief Compute shader dispatch parameters
 */
struct DispatchParams {
    uint32_t thread_group_count_x = 1;
    uint32_t thread_group_count_y = 1;
    uint32_t thread_group_count_z = 1;
    uint32_t thread_count_x = 32;    // Threads per group X
    uint32_t thread_count_y = 1;     // Threads per group Y
    uint32_t thread_count_z = 1;     // Threads per group Z

    DispatchParams() = default;
    DispatchParams(uint32_t groups_x, uint32_t groups_y, uint32_t groups_z,
                   uint32_t threads_x = 32, uint32_t threads_y = 1, uint32_t threads_z = 1)
        : thread_group_count_x(groups_x), thread_group_count_y(groups_y), thread_group_count_z(groups_z),
          thread_count_x(threads_x), thread_count_y(threads_y), thread_count_z(threads_z) {}
};

/**
 * @brief Compute shader performance statistics
 */
struct ComputeShaderStats {
    double compilation_time_ms = 0.0;
    double dispatch_time_ms = 0.0;
    double resource_setup_time_ms = 0.0;
    double total_execution_time_ms = 0.0;
    uint64_t total_dispatches = 0;
    uint64_t total_threads_executed = 0;
    uint32_t shader_count = 0;
    uint32_t resource_count = 0;
    uint32_t peak_memory_usage_mb = 0;
    float average_occupancy = 0.0f;

    ComputeShaderStats() = default;
};

/**
 * @brief Compute shader resource information
 */
struct ShaderResource {
    std::string name;
    ID3D11Resource* resource = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    ID3D11UnorderedAccessView* uav = nullptr;
    ShaderResourceType type = ShaderResourceType::STRUCTURED_BUFFER;
    size_t size_bytes = 0;
    uint32_t element_count = 0;
    uint32_t stride = 0;
    bool is_uav = false;
    bool is_bound = false;

    ShaderResource() = default;
};

/**
 * @brief Compute shader information
 */
struct ComputeShaderInfo {
    std::string name;
    ID3D11ComputeShader* shader = nullptr;
    ComputeShaderType type = ComputeShaderType::MESH_SLICING;
    std::string shader_source;
    std::vector<uint8_t> shader_bytecode;
    uint32_t thread_group_size_x = 32;
    uint32_t thread_group_size_y = 1;
    uint32_t thread_group_size_z = 1;
    bool is_loaded = false;
    std::chrono::steady_clock::time_point last_used;

    ComputeShaderInfo() = default;
};

/**
 * @brief DirectX11 Compute Shader System
 */
class D3D11ComputeShaderSystem {
public:
    D3D11ComputeShaderSystem();
    ~D3D11ComputeShaderSystem();

    // Initialization and configuration
    bool initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void shutdown();
    bool is_initialized() const;

    // Shader management
    bool load_shader_from_file(ComputeShaderType type, const std::string& file_path);
    bool load_shader_from_source(ComputeShaderType type, const std::string& source, const std::string& entry_point = "main");
    bool load_precompiled_shader(ComputeShaderType type, const std::vector<uint8_t>& bytecode);
    bool unload_shader(ComputeShaderType type);
    bool reload_shader(ComputeShaderType type);

    // Shader dispatch
    bool dispatch_shader(ComputeShaderType type, const DispatchParams& params);
    bool dispatch_shader_async(ComputeShaderType type, const DispatchParams& params,
                               std::function<void(bool success)> callback = nullptr);

    // Resource management
    ID3D11Buffer* create_structured_buffer(size_t element_count, size_t stride,
                                           const void* initial_data = nullptr, const std::string& name = "");
    ID3D11Buffer* create_raw_buffer(size_t size, const void* initial_data = nullptr,
                                  const std::string& name = "");
    ID3D11Texture1D* create_texture_1d(uint32_t width, DXGI_FORMAT format,
                                      const void* initial_data = nullptr, const std::string& name = "");
    ID3D11Texture2D* create_texture_2d(uint32_t width, uint32_t height, DXGI_FORMAT format,
                                      const void* initial_data = nullptr, const std::string& name = "");
    ID3D11Texture3D* create_texture_3d(uint32_t width, uint32_t height, uint32_t depth,
                                      DXGI_FORMAT format, const void* initial_data = nullptr,
                                      const std::string& name = "");

    bool create_shader_resource_view(ID3D11Resource* resource, ShaderResourceType type,
                                   ID3D11ShaderResourceView** srv, const std::string& name = "");
    bool create_unordered_access_view(ID3D11Resource* resource, UnorderedAccessType type,
                                    ID3D11UnorderedAccessView** uav, const std::string& name = "");

    bool release_resource(ID3D11Resource* resource);
    bool release_resource_view(ID3D11View* view);

    // Resource binding
    bool bind_shader_resource(ComputeShaderType type, uint32_t slot, ID3D11ShaderResourceView* srv);
    bool bind_unordered_access_view(ComputeShaderType type, uint32_t slot, ID3D11UnorderedAccessView* uav);
    bool bind_constant_buffer(ComputeShaderType type, uint32_t slot, ID3D11Buffer* buffer);
    bool unbind_resources(ComputeShaderType type);

    // Data operations
    bool update_buffer_data(ID3D11Buffer* buffer, const void* data, size_t size);
    bool read_buffer_data(ID3D11Buffer* buffer, void* data, size_t size);
    bool copy_resource(ID3D11Resource* dst, ID3D11Resource* src);
    bool map_resource(ID3D11Resource* resource, void** mapped_data);
    bool unmap_resource(ID3D11Resource* resource);

    // Performance monitoring
    const ComputeShaderStats& get_stats() const;
    void reset_stats();
    void enable_profiling(bool enable);
    void begin_frame();
    void end_frame();

    // Configuration
    void set_shader_directory(const std::string& directory);
    void set_optimization_level(int level);  // 0=debug, 1=release, 2=full optimization
    void enable_shader_cache(bool enable);
    void set_maximum_concurrent_dispatches(uint32_t max_dispatches);

    // Debug and validation
    bool validate_shader(ComputeShaderType type) const;
    std::vector<std::string> get_shader_warnings(ComputeShaderType type) const;
    bool check_resource_leaks() const;
    std::string generate_debug_report() const;

    // Advanced features
    bool enable_gpu_debugging(bool enable);
    bool set_gpu_priority(bool high_priority);
    bool create_shared_resource(ID3D11Resource* resource, HANDLE* shared_handle);
    bool open_shared_resource(HANDLE shared_handle, ID3D11Resource** resource);

    // Multi-GPU support
    bool set_device(ID3D11Device* device, ID3D11DeviceContext* context);
    ID3D11Device* get_device() const;
    ID3D11DeviceContext* get_context() const;

    // Shader hot-reloading
    bool enable_hot_reloading(bool enable);
    bool check_shader_updates();
    void reload_modified_shaders();

    // Memory management
    bool optimize_resource_layout();
    bool defragment_memory();
    size_t get_memory_usage() const;
    size_t get_available_memory() const;

private:
    // Device interfaces
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;

    // Shader management
    std::unordered_map<ComputeShaderType, ComputeShaderInfo> shaders_;
    std::unordered_map<std::string, ComputeShaderType> shader_name_map_;
    mutable std::mutex shader_mutex_;

    // Resource management
    std::unordered_map<ID3D11Resource*, ShaderResource> resources_;
    mutable std::mutex resource_mutex_;

    // Performance monitoring
    ComputeShaderStats stats_;
    bool profiling_enabled_ = false;
    std::chrono::high_resolution_clock::time_point frame_start_time_;
    std::chrono::high_resolution_clock::time_point dispatch_start_time_;

    // Configuration
    std::string shader_directory_;
    int optimization_level_ = 1;
    bool shader_cache_enabled_ = true;
    bool hot_reloading_enabled_ = false;
    uint32_t max_concurrent_dispatches_ = 4;

    // Debug and validation
    bool gpu_debugging_enabled_ = false;
    std::vector<std::string> debug_messages_;

    // Async dispatch management
    struct AsyncDispatch {
        ComputeShaderType type;
        DispatchParams params;
        std::function<void(bool success)> callback;
        std::chrono::steady_clock::time_point submit_time;
        bool is_complete = false;
        bool is_failed = false;
        std::string error_message;
    };

    std::vector<std::unique_ptr<AsyncDispatch>> async_dispatches_;
    std::mutex async_mutex_;
    std::condition_variable async_cv_;
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> shutdown_requested_{false};

    // Internal methods
    bool compile_shader_from_source(const std::string& source, const std::string& entry_point,
                                  std::vector<uint8_t>& bytecode);
    bool create_shader_from_bytecode(const std::vector<uint8_t>& bytecode, ID3D11ComputeShader** shader);
    bool setup_shader_resources(ComputeShaderType type);
    bool cleanup_shader_resources(ComputeShaderType type);

    bool create_buffer_internal(D3D11_BUFFER_DESC& desc, const void* initial_data,
                              ID3D11Buffer** buffer, const std::string& name);

    bool validate_dispatch_params(const DispatchParams& params) const;
    uint32_t calculate_optimal_thread_groups(uint32_t element_count, uint32_t thread_group_size) const;

    void update_dispatch_stats(const DispatchParams& params, double execution_time);
    void cleanup_resources();
    void cleanup_shaders();

    // Worker thread for async operations
    void worker_thread_function();
    void process_async_dispatches();

    // Debug and validation helpers
    bool check_device_error(const std::string& operation) const;
    void log_debug_message(const std::string& message);
    bool validate_resource_binding(ComputeShaderType type) const;

    // Shader cache
    struct CacheEntry {
        std::vector<uint8_t> bytecode;
        std::chrono::steady_clock::time_point last_access;
        uint32_t access_count = 0;
    };

    std::unordered_map<std::string, CacheEntry> shader_cache_;
    mutable std::mutex cache_mutex_;

    bool load_from_cache(const std::string& cache_key, std::vector<uint8_t>& bytecode);
    void save_to_cache(const std::string& cache_key, const std::vector<uint8_t>& bytecode);
    void cleanup_cache();

    // Utility functions
    std::string get_shader_cache_key(const std::string& source, const std::string& entry_point) const;
    DXGI_FORMAT get_best_format_for_data(size_t stride) const;
    bool is_format_supported(DXGI_FORMAT format) const;
    std::string get_error_message(HRESULT hr) const;
};

/**
 * @brief Convenience functions for common compute operations
 */
namespace compute_utils {

/**
 * @brief Create a structured buffer optimized for compute shaders
 */
ID3D11Buffer* create_compute_structured_buffer(D3D11ComputeShaderSystem& system,
                                              size_t element_count, size_t stride,
                                              const void* initial_data = nullptr,
                                              const std::string& name = "");

/**
 * @brief Dispatch a compute shader with automatic thread group calculation
 */
bool dispatch_with_auto_groups(D3D11ComputeShaderSystem& system,
                              ComputeShaderType type,
                              uint32_t element_count,
                              uint32_t thread_group_size = 32);

/**
 * @brief Create a compute shader from a predefined source template
 */
bool create_mesh_slicing_shader(D3D11ComputeShaderSystem& system);
bool create_infill_generation_shader(D3D11ComputeShaderSystem& system);
bool create_perimeter_generation_shader(D3D11ComputeShaderSystem& system);
bool create_support_generation_shader(D3D11ComputeShaderSystem& system);

/**
 * @brief Performance benchmarking for compute shaders
 */
double benchmark_shader_dispatch(D3D11ComputeShaderSystem& system,
                               ComputeShaderType type,
                               const DispatchParams& params,
                               uint32_t iterations = 100);

/**
 * @brief Optimize compute shader parameters for current hardware
 */
DispatchParams optimize_dispatch_parameters(const D3D11ComputeShaderSystem& system,
                                          uint32_t element_count,
                                          uint32_t thread_group_size = 32);

} // namespace compute_utils

} // namespace gpu
} // namespace turbo_snail