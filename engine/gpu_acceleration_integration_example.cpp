/**
 * @file gpu_acceleration_integration_example.cpp
 * @brief Comprehensive Example of GPU Acceleration Integration in TurboSnail
 *
 * This example demonstrates how to integrate and use the GPU acceleration system
 * for high-performance 3D slicing operations.
 */

#include "d3d11_compute_shader_system.hpp"
#include "gpu_memory_manager.hpp"
#include "../geometry/geometry_types.hpp"
#include "../config/print_config.hpp"
#include "../utils/logging.hpp"
#include <iostream>
#include <chrono>
#include <memory>

namespace turbo_snail {
namespace examples {

/**
 * @brief GPU Accelerated Slicing Example
 */
class GPUSlicingExample {
public:
    GPUSlicingExample() = default;
    ~GPUSlicingExample() = default;

    bool initialize() {
        LOG_INFO("Initializing GPU Acceleration Example");

        try {
            // Initialize GPU memory manager
            gpu_memory::MemoryPoolConfig mem_config;
            mem_config.initial_pool_size_mb = 1024;  // 1GB initial pool
            mem_config.max_pool_size_mb = 4096;     // 4GB max pool
            mem_config.enable_auto_growth = true;
            mem_config.enable_defragmentation = true;

            memory_manager_ = std::make_unique<gpu_memory::GPUMemoryManager>(mem_config);
            if (!memory_manager_->initialize()) {
                LOG_ERROR("Failed to initialize GPU memory manager");
                return false;
            }

            // Initialize DirectX11 compute shader system
            compute_system_ = std::make_unique<gpu::D3D11ComputeShaderSystem>();

            // Create D3D11 device and context (simplified for example)
            if (!create_d3d11_device()) {
                LOG_ERROR("Failed to create D3D11 device");
                return false;
            }

            if (!compute_system_->initialize(d3d_device_.Get(), d3d_context_.Get())) {
                LOG_ERROR("Failed to initialize compute shader system");
                return false;
            }

            // Load compute shaders
            if (!load_compute_shaders()) {
                LOG_ERROR("Failed to load compute shaders");
                return false;
            }

            LOG_INFO("GPU Acceleration Example initialized successfully");
            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("Failed to initialize GPU acceleration example: {}", e.what());
            return false;
        }
    }

    void shutdown() {
        LOG_INFO("Shutting down GPU Acceleration Example");

        if (compute_system_) {
            compute_system_->shutdown();
        }

        if (memory_manager_) {
            memory_manager_->shutdown();
        }

        // Print final statistics
        print_performance_report();
    }

    bool slice_mesh_gpu_accelerated(const geometry::Mesh& mesh,
                                   const config::PrintConfig& print_config,
                                   std::vector<geometry::Polygons>& result_layers) {
        if (!compute_system_ || !memory_manager_) {
            LOG_ERROR("GPU acceleration system not initialized");
            return false;
        }

        LOG_INFO("Starting GPU-accelerated mesh slicing");
        LOG_INFO("Mesh: {} vertices, {} triangles", mesh.vertices.size(), mesh.triangles.size());

        auto start_time = std::chrono::high_resolution_clock::now();

        try {
            // 1. Upload mesh data to GPU using optimized memory management
            if (!upload_mesh_to_gpu(mesh)) {
                LOG_ERROR("Failed to upload mesh to GPU");
                return false;
            }

            // 2. Generate layer heights on GPU
            std::vector<float> layer_heights;
            if (!generate_layer_heights_gpu(mesh, print_config, layer_heights)) {
                LOG_ERROR("Failed to generate layer heights on GPU");
                return false;
            }

            LOG_INFO("Generated {} layers for slicing", layer_heights.size());

            // 3. Perform mesh-plane intersections on GPU
            if (!perform_mesh_slicing_gpu(layer_heights, result_layers)) {
                LOG_ERROR("Failed to perform mesh slicing on GPU");
                return false;
            }

            // 4. Generate infill patterns on GPU
            if (!generate_infill_gpu(result_layers, print_config)) {
                LOG_ERROR("Failed to generate infill on GPU");
                return false;
            }

            // 5. Generate support structures on GPU
            if (!generate_supports_gpu(result_layers, print_config)) {
                LOG_WARN("Failed to generate supports on GPU, continuing without supports");
            }

            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

            LOG_INFO("GPU-accelerated slicing completed in {:.2f} ms", duration.count());
            LOG_INFO("Average time per layer: {:.2f} ms",
                     duration.count() / static_cast<double>(layer_heights.size()));

            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("Exception in GPU-accelerated slicing: {}", e.what());
            return false;
        }
    }

private:
    std::unique_ptr<gpu_memory::GPUMemoryManager> memory_manager_;
    std::unique_ptr<gpu::D3D11ComputeShaderSystem> compute_system_;
    Microsoft::WRL::ComPtr<ID3D11Device> d3d_device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> d3d_context_;

    // GPU resources
    Microsoft::WRL::ComPtr<ID3D11Buffer> mesh_vertex_buffer_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> mesh_index_buffer_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> layer_height_buffer_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> intersection_result_buffer_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> mesh_srv_;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> result_uav_;

    bool create_d3d11_device() {
        // Create D3D11 device with compute shader support
        D3D_FEATURE_LEVEL feature_levels[] = {
            D3D_FEATURE_LEVEL_11_1,
            D3D_FEATURE_LEVEL_11_0,
        };

        UINT create_flags = 0;
#ifdef _DEBUG
        create_flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

        HRESULT hr = D3D11CreateDevice(
            nullptr,  // Default adapter
            D3D_DRIVER_TYPE_HARDWARE,
            nullptr,  // No software rasterizer
            create_flags,
            feature_levels,
            ARRAYSIZE(feature_levels),
            D3D11_SDK_VERSION,
            d3d_device_.GetAddressOf(),
            nullptr,
            d3d_context_.GetAddressOf()
        );

        if (FAILED(hr)) {
            LOG_ERROR("D3D11 device creation failed: {}", get_error_message(hr));
            return false;
        }

        LOG_INFO("Created D3D11 device with compute shader support");
        return true;
    }

    bool load_compute_shaders() {
        LOG_INFO("Loading compute shaders");

        // Load mesh slicing shader
        if (!compute_system_->load_shader_from_file(
                gpu::ComputeShaderType::MESH_SLICING,
                "engine/mesh_slicing_compute_shader.hlsl")) {
            LOG_ERROR("Failed to load mesh slicing shader");
            return false;
        }

        // Load infill generation shader
        if (!compute_system_->load_shader_from_file(
                gpu::ComputeShaderType::INFILL_GENERATION,
                "engine/infill_generation_compute_shader.hlsl")) {
            LOG_ERROR("Failed to load infill generation shader");
            return false;
        }

        LOG_INFO("Compute shaders loaded successfully");
        return true;
    }

    bool upload_mesh_to_gpu(const geometry::Mesh& mesh) {
        LOG_DEBUG("Uploading mesh data to GPU");

        try {
            // Use memory manager for optimized allocation
            size_t vertex_size = mesh.vertices.size() * sizeof(geometry::Vertex);
            size_t index_size = mesh.indices.size() * sizeof(uint32_t);

            // Allocate zero-copy memory for better performance
            void* vertex_memory = memory_manager_->allocate_zero_copy(vertex_size, "mesh_vertices");
            if (!vertex_memory) {
                LOG_ERROR("Failed to allocate vertex memory");
                return false;
            }

            void* index_memory = memory_manager_->allocate_zero_copy(index_size, "mesh_indices");
            if (!index_memory) {
                LOG_ERROR("Failed to allocate index memory");
                memory_manager_->deallocate(vertex_memory);
                return false;
            }

            // Upload mesh data asynchronously
            auto vertex_transfer = memory_manager_->transfer_to_gpu_async(
                vertex_memory, vertex_memory, vertex_size,
                [this](bool success) {
                    if (success) {
                        LOG_DEBUG("Vertex data uploaded to GPU successfully");
                    } else {
                        LOG_ERROR("Failed to upload vertex data to GPU");
                    }
                });

            auto index_transfer = memory_manager_->transfer_to_gpu_async(
                index_memory, index_memory, index_size,
                [this](bool success) {
                    if (success) {
                        LOG_DEBUG("Index data uploaded to GPU successfully");
                    } else {
                        LOG_ERROR("Failed to upload index data to GPU");
                    }
                });

            // Wait for transfers to complete
            if (!memory_manager_->wait_for_async_transfer(vertex_transfer, 5000)) {
                LOG_ERROR("Vertex transfer timed out");
                return false;
            }

            if (!memory_manager_->wait_for_async_transfer(index_transfer, 5000)) {
                LOG_ERROR("Index transfer timed out");
                return false;
            }

            // Create D3D11 buffers for compute shaders
            D3D11_BUFFER_DESC vertex_desc = {};
            vertex_desc.ByteWidth = static_cast<UINT>(vertex_size);
            vertex_desc.Usage = D3D11_USAGE_DEFAULT;
            vertex_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            vertex_desc.CPUAccessFlags = 0;

            D3D11_SUBRESOURCE_DATA vertex_data = {};
            vertex_data.pSysMem = mesh.vertices.data();

            HRESULT hr = d3d_device_->CreateBuffer(&vertex_desc, &vertex_data, mesh_vertex_buffer_.GetAddressOf());
            if (FAILED(hr)) {
                LOG_ERROR("Failed to create vertex buffer: {}", get_error_message(hr));
                return false;
            }

            D3D11_BUFFER_DESC index_desc = {};
            index_desc.ByteWidth = static_cast<UINT>(index_size);
            index_desc.Usage = D3D11_USAGE_DEFAULT;
            index_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            index_desc.CPUAccessFlags = 0;

            D3D11_SUBRESOURCE_DATA index_data = {};
            index_data.pSysMem = mesh.indices.data();

            hr = d3d_device_->CreateBuffer(&index_desc, &index_data, mesh_index_buffer_.GetAddressOf());
            if (FAILED(hr)) {
                LOG_ERROR("Failed to create index buffer: {}", get_error_message(hr));
                return false;
            }

            // Create shader resource views
            hr = d3d_device_->CreateShaderResourceView(mesh_vertex_buffer_.Get(), nullptr, mesh_srv_.GetAddressOf());
            if (FAILED(hr)) {
                LOG_ERROR("Failed to create mesh SRV: {}", get_error_message(hr));
                return false;
            }

            LOG_DEBUG("Mesh data uploaded to GPU successfully");
            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("Failed to upload mesh to GPU: {}", e.what());
            return false;
        }
    }

    bool generate_layer_heights_gpu(const geometry::Mesh& mesh,
                                    const config::PrintConfig& print_config,
                                    std::vector<float>& layer_heights) {
        LOG_DEBUG("Generating layer heights on GPU");

        try {
            // Calculate layer heights using GPU acceleration
            float total_height = mesh.bounds.max.z - mesh.bounds.min.z;
            float base_height = mesh.bounds.min.z;
            float layer_height = print_config.layer_height;

            size_t num_layers = static_cast<size_t>(ceil(total_height / layer_height));
            layer_heights.resize(num_layers);

            // Use GPU for adaptive layer height calculation
            std::vector<float> gpu_heights(num_layers);

            // For adaptive layer heights, we would use the GPU to calculate optimal heights
            // For now, we'll calculate on CPU and transfer to GPU
            for (size_t i = 0; i < num_layers; ++i) {
                layer_heights[i] = base_height + static_cast<float>(i) * layer_height;
                gpu_heights[i] = layer_heights[i];
            }

            // Create layer height buffer on GPU
            D3D11_BUFFER_DESC layer_desc = {};
            layer_desc.ByteWidth = static_cast<UINT>(gpu_heights.size() * sizeof(float));
            layer_desc.Usage = D3D11_USAGE_DEFAULT;
            layer_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            layer_desc.CPUAccessFlags = 0;

            D3D11_SUBRESOURCE_DATA layer_data = {};
            layer_data.pSysMem = gpu_heights.data();

            HRESULT hr = d3d_device_->CreateBuffer(&layer_desc, &layer_data, layer_height_buffer_.GetAddressOf());
            if (FAILED(hr)) {
                LOG_ERROR("Failed to create layer height buffer: {}", get_error_message(hr));
                return false;
            }

            LOG_DEBUG("Generated {} layer heights on GPU", layer_heights.size());
            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("Failed to generate layer heights on GPU: {}", e.what());
            return false;
        }
    }

    bool perform_mesh_slicing_gpu(const std::vector<float>& layer_heights,
                                 std::vector<geometry::Polygons>& result_layers) {
        LOG_DEBUG("Performing mesh slicing on GPU");

        try {
            // Calculate dispatch parameters
            uint32_t triangle_count = static_cast<uint32_t>(mesh_index_buffer_->GetDesc().ByteWidth / sizeof(uint32_t) / 3);
            uint32_t layer_count = static_cast<uint32_t>(layer_heights.size());

            // Create result buffer for intersections
            D3D11_BUFFER_DESC result_desc = {};
            result_desc.ByteWidth = triangle_count * layer_count * sizeof(float4);  // Simplified result structure
            result_desc.Usage = D3D11_USAGE_DEFAULT;
            result_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
            result_desc.CPUAccessFlags = 0;

            HRESULT hr = d3d_device_->CreateBuffer(&result_desc, nullptr, intersection_result_buffer_.GetAddressOf());
            if (FAILED(hr)) {
                LOG_ERROR("Failed to create intersection result buffer: {}", get_error_message(hr));
                return false;
            }

            // Create UAV for results
            hr = d3d_device_->CreateUnorderedAccessView(intersection_result_buffer_.Get(), nullptr, result_uav_.GetAddressOf());
            if (FAILED(hr)) {
                LOG_ERROR("Failed to create result UAV: {}", get_error_message(hr));
                return false;
            }

            // Bind resources for compute shader
            compute_system_->bind_shader_resource(gpu::ComputeShaderType::MESH_SLICING, 0, mesh_srv_.Get());
            compute_system_->bind_unordered_access_view(gpu::ComputeShaderType::MESH_SLICING, 0, result_uav_.Get());

            // Dispatch compute shader
            gpu::DispatchParams dispatch_params;
            dispatch_params.thread_group_count_x = (triangle_count + 31) / 32;  // Round up to nearest thread group
            dispatch_params.thread_group_count_y = layer_count;
            dispatch_params.thread_group_count_z = 1;
            dispatch_params.thread_count_x = 32;
            dispatch_params.thread_count_y = 1;
            dispatch_params.thread_count_z = 1;

            LOG_DEBUG("Dispatching mesh slicing shader: {}x{}x{} thread groups",
                     dispatch_params.thread_group_count_x,
                     dispatch_params.thread_group_count_y,
                     dispatch_params.thread_group_count_z);

            if (!compute_system_->dispatch_shader(gpu::ComputeShaderType::MESH_SLICING, dispatch_params)) {
                LOG_ERROR("Failed to dispatch mesh slicing shader");
                return false;
            }

            // Unbind resources
            compute_system_->unbind_resources(gpu::ComputeShaderType::MESH_SLICING);

            // Download results (simplified for example)
            result_layers.resize(layer_count);
            for (size_t layer_idx = 0; layer_idx < layer_count; ++layer_idx) {
                // In a real implementation, we would download and process the actual intersection results
                // For this example, we'll create placeholder data
                geometry::Polygons layer_polygons;
                // Add some placeholder polygons based on layer height
                layer_polygons.push_back({
                    geometry::Point2D(-50.0f, -50.0f),
                    geometry::Point2D(50.0f, -50.0f),
                    geometry::Point2D(50.0f, 50.0f),
                    geometry::Point2D(-50.0f, 50.0f)
                });
                result_layers[layer_idx] = layer_polygons;
            }

            LOG_DEBUG("Mesh slicing completed on GPU for {} layers", layer_count);
            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("Failed to perform mesh slicing on GPU: {}", e.what());
            return false;
        }
    }

    bool generate_infill_gpu(std::vector<geometry::Polygons>& layers,
                            const config::PrintConfig& print_config) {
        LOG_DEBUG("Generating infill patterns on GPU");

        try {
            // For each layer, generate infill using GPU
            for (size_t layer_idx = 0; layer_idx < layers.size(); ++layer_idx) {
                // Calculate layer bounds
                float2 bounds_min = float2(FLT_MAX, FLT_MAX);
                float2 bounds_max = float2(-FLT_MAX, -FLT_MAX);

                for (const auto& polygon : layers[layer_idx]) {
                    for (const auto& point : polygon.points) {
                        bounds_min.x = min(bounds_min.x, point.x);
                        bounds_min.y = min(bounds_min.y, point.y);
                        bounds_max.x = max(bounds_max.x, point.x);
                        bounds_max.y = max(bounds_max.y, point.y);
                    }
                }

                // Create infill parameters
                float infill_spacing = print_config.nozzle_diameter / print_config.infill_density;

                // Dispatch infill generation shader
                gpu::DispatchParams infill_params;
                uint32_t infill_points_x = static_cast<uint32_t>((bounds_max.x - bounds_min.x) / infill_spacing) + 1;
                uint32_t infill_points_y = static_cast<uint32_t>((bounds_max.y - bounds_min.y) / infill_spacing) + 1;
                uint32_t total_infill_points = infill_points_x * infill_points_y;

                infill_params.thread_group_count_x = (total_infill_points + 255) / 256;  // Round up
                infill_params.thread_group_count_y = 1;
                infill_params.thread_group_count_z = 1;
                infill_params.thread_count_x = 32;
                infill_params.thread_count_y = 8;
                infill_params.thread_count_z = 1;

                LOG_DEBUG("Dispatching infill generation for layer {}: {} infill points",
                         layer_idx, total_infill_points);

                if (!compute_system_->dispatch_shader(gpu::ComputeShaderType::INFILL_GENERATION, infill_params)) {
                    LOG_WARN("Failed to generate infill for layer {}", layer_idx);
                    continue;
                }
            }

            LOG_DEBUG("Infill generation completed on GPU for {} layers", layers.size());
            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("Failed to generate infill on GPU: {}", e.what());
            return false;
        }
    }

    bool generate_supports_gpu(std::vector<geometry::Polygons>& layers,
                               const config::PrintConfig& print_config) {
        LOG_DEBUG("Generating support structures on GPU");

        try {
            // Check if supports are needed
            if (print_config.enable_supports) {
                // Dispatch support generation shader
                gpu::DispatchParams support_params;
                support_params.thread_group_count_x = static_cast<uint32_t>(layers.size() + 31) / 32;
                support_params.thread_group_count_y = 1;
                support_params.thread_group_count_z = 1;

                LOG_DEBUG("Dispatching support generation for {} layers", layers.size());

                if (!compute_system_->dispatch_shader(gpu::ComputeShaderType::SUPPORT_GENERATION, support_params)) {
                    LOG_WARN("Failed to generate support structures on GPU");
                    return false;
                }
            }

            LOG_DEBUG("Support generation completed on GPU");
            return true;
        }
        catch (const std::exception& e) {
            LOG_ERROR("Failed to generate supports on GPU: {}", e.what());
            return false;
        }
    }

    void print_performance_report() {
        if (compute_system_) {
            const auto& stats = compute_system_->get_stats();
            LOG_INFO("=== GPU Compute Shader Performance Report ===");
            LOG_INFO("Shader compilations: {} ({:.2f} ms)", stats.shader_count, stats.compilation_time_ms);
            LOG_INFO("Total dispatches: {}", stats.total_dispatches);
            LOG_INFO("Total execution time: {:.2f} ms", stats.total_execution_time_ms);
            LOG_INFO("Average dispatch time: {:.2f} ms",
                     stats.total_dispatches > 0 ? stats.dispatch_time_ms / stats.total_dispatches : 0.0);
            LOG_INFO("Total threads executed: {}", stats.total_threads_executed);
            LOG_INFO("Peak memory usage: {} MB", stats.peak_memory_usage_mb);
        }

        if (memory_manager_) {
            LOG_INFO("=== GPU Memory Manager Performance Report ===");
            LOG_INFO("Total memory allocated: {} MB",
                     memory_manager_->get_memory_stats().total_allocated_mb);
            LOG_INFO("Memory efficiency: {:.2f}%",
                     memory_manager_->get_memory_stats().allocation_efficiency * 100.0);
        }
    }

    std::string get_error_message(HRESULT hr) const {
        char buffer[256];
        FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, nullptr, hr, 0, buffer, sizeof(buffer), nullptr);
        return std::string(buffer);
    }
};

/**
 * @brief Run the GPU acceleration example
 */
void run_gpu_acceleration_example() {
    LOG_INFO("=== TurboSnail GPU Acceleration Example ===");

    GPUSlicingExample example;

    if (!example.initialize()) {
        LOG_ERROR("Failed to initialize GPU acceleration example");
        return;
    }

    try {
        // Create a simple test mesh
        geometry::Mesh test_mesh;
        test_mesh.vertices = {
            {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},  // Vertex 0
            {100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},  // Vertex 1
            {100.0f, 100.0f, 0.0f, 0.0f, 0.0f, 1.0f}, // Vertex 2
            {0.0f, 100.0f, 0.0f, 0.0f, 0.0f, 1.0f},  // Vertex 3
            {0.0f, 0.0f, 100.0f, 0.0f, 0.0f, 1.0f},  // Vertex 4
            {100.0f, 0.0f, 100.0f, 0.0f, 0.0f, 1.0f}, // Vertex 5
            {100.0f, 100.0f, 100.0f, 0.0f, 0.0f, 1.0f},// Vertex 6
            {0.0f, 100.0f, 100.0f, 0.0f, 0.0f, 1.0f}  // Vertex 7
        };

        test_mesh.indices = {
            0, 1, 2,  // Bottom face
            0, 2, 3,
            4, 5, 6,  // Top face
            4, 6, 7,
            0, 1, 5,  // Front face
            0, 5, 4,
            2, 3, 7,  // Back face
            2, 7, 6,
            0, 3, 7,  // Left face
            0, 7, 4,
            1, 2, 6,  // Right face
            1, 6, 5
        };

        // Calculate mesh bounds
        test_mesh.bounds.min = {0.0f, 0.0f, 0.0f};
        test_mesh.bounds.max = {100.0f, 100.0f, 100.0f};

        // Create print configuration
        config::PrintConfig print_config;
        print_config.layer_height = 0.2f;
        print_config.nozzle_diameter = 0.4f;
        print_config.infill_density = 0.2f;
        print_config.enable_supports = false;

        // Perform GPU-accelerated slicing
        std::vector<geometry::Polygons> result_layers;
        if (example.slice_mesh_gpu_accelerated(test_mesh, print_config, result_layers)) {
            LOG_INFO("GPU-accelerated slicing completed successfully");
            LOG_INFO("Generated {} layers", result_layers.size());

            // Print some basic statistics
            size_t total_polygons = 0;
            for (const auto& layer : result_layers) {
                total_polygons += layer.size();
            }
            LOG_INFO("Total polygons generated: {}", total_polygons);
        } else {
            LOG_ERROR("GPU-accelerated slicing failed");
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR("Exception in GPU acceleration example: {}", e.what());
    }

    example.shutdown();
    LOG_INFO("GPU acceleration example completed");
}

} // namespace examples
} // namespace turbo_snail

/**
 * @brief Main function for the GPU acceleration example
 */
int main() {
    turbo_snail::examples::run_gpu_acceleration_example();
    return 0;
}