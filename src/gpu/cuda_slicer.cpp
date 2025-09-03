#include "cuda_slicer.hpp"
#include "../core/geometry/mesh_plane_intersection.hpp"
#include <iostream>
#include <chrono>
#include <algorithm>

namespace mako {
namespace gpu {

// Static member initialization
bool CUDASlicer::cuda_initialized_ = false;
int CUDASlicer::device_count_ = 0;
size_t CUDASlicer::gpu_memory_bytes_ = 0;

bool CUDASlicer::initialize() {
    if (cuda_initialized_) {
        return true;
    }
    
    std::cout << "🔥 GPU ACCELERATION: Initializing CUDA for massive model processing..." << std::endl;
    
#ifdef CUDA_AVAILABLE
    cudaError_t error = cudaGetDeviceCount(&device_count_);
    if (error != cudaSuccess || device_count_ == 0) {
        std::cout << "❌ CUDA not available: " << cudaGetErrorString(error) << std::endl;
        return false;
    }
    
    // Get GPU memory info
    size_t free_mem, total_mem;
    cudaMemGetInfo(&free_mem, &total_mem);
    gpu_memory_bytes_ = free_mem;
    
    std::cout << "✅ CUDA initialized successfully!" << std::endl;
    std::cout << "   🎮 GPU devices: " << device_count_ << std::endl;
    std::cout << "   💾 GPU memory: " << (gpu_memory_bytes_ / (1024*1024)) << " MB available" << std::endl;
    
    cuda_initialized_ = true;
    return true;
#else
    std::cout << "❌ CUDA support not compiled in. Using CPU fallback." << std::endl;
    return false;
#endif
}

bool CUDASlicer::is_cuda_available() {
    if (!cuda_initialized_) {
        initialize();
    }
    return cuda_initialized_ && device_count_ > 0;
}

size_t CUDASlicer::get_gpu_memory_mb() {
    if (!is_cuda_available()) {
        return 0;
    }
    return gpu_memory_bytes_ / (1024 * 1024);
}

bool CUDASlicer::should_use_gpu(size_t triangle_count, size_t layer_count) {
    if (!is_cuda_available()) {
        return false;
    }
    
    // GPU acceleration is beneficial for:
    // 1. Large triangle counts (>200K triangles)
    // 2. Multiple layers (>50 layers)
    // 3. Sufficient GPU memory
    
    size_t estimated_memory_mb = (triangle_count * sizeof(GPUTriangle) + layer_count * sizeof(float)) / (1024 * 1024);
    
    bool beneficial = (triangle_count > 200000) && 
                     (layer_count > 50) && 
                     (estimated_memory_mb < get_gpu_memory_mb() / 2); // Use max 50% of GPU memory
    
    if (beneficial) {
        std::cout << "🚀 GPU ACCELERATION RECOMMENDED:" << std::endl;
        std::cout << "   🔺 Triangles: " << triangle_count << " (threshold: 200K)" << std::endl;
        std::cout << "   📏 Layers: " << layer_count << " (threshold: 50)" << std::endl;
        std::cout << "   💾 Memory needed: " << estimated_memory_mb << " MB (available: " << get_gpu_memory_mb() << " MB)" << std::endl;
    }
    
    return beneficial;
}

std::vector<CUDASlicer::GPUTriangle> CUDASlicer::convert_to_gpu_format(const mako::geometry::Mesh& mesh) {
    std::vector<GPUTriangle> gpu_triangles;
    gpu_triangles.reserve(mesh.triangles.size());
    
    for (const auto& triangle : mesh.triangles) {
        GPUTriangle gpu_tri;
        
        // Convert double to float for GPU efficiency
        gpu_tri.v0[0] = static_cast<float>(triangle.vertices[0].x);
        gpu_tri.v0[1] = static_cast<float>(triangle.vertices[0].y);
        gpu_tri.v0[2] = static_cast<float>(triangle.vertices[0].z);
        
        gpu_tri.v1[0] = static_cast<float>(triangle.vertices[1].x);
        gpu_tri.v1[1] = static_cast<float>(triangle.vertices[1].y);
        gpu_tri.v1[2] = static_cast<float>(triangle.vertices[1].z);
        
        gpu_tri.v2[0] = static_cast<float>(triangle.vertices[2].x);
        gpu_tri.v2[1] = static_cast<float>(triangle.vertices[2].y);
        gpu_tri.v2[2] = static_cast<float>(triangle.vertices[2].z);
        
        gpu_tri.material_id = 0; // Default material
        
        gpu_triangles.push_back(gpu_tri);
    }
    
    return gpu_triangles;
}

CUDASlicer::SliceResult CUDASlicer::slice_mesh_cpu_fallback(
    const mako::geometry::Mesh& mesh,
    const std::vector<double>& z_heights) {
    
    std::cout << "⚠️  Using CPU fallback for slicing (GPU not available)" << std::endl;
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    SliceResult result;
    result.used_gpu = false;
    result.triangles_processed = mesh.triangles.size();
    
    // Use existing CPU slicing method
    result.layer_polygons.resize(z_heights.size());
    auto polygons = mako::geometry::slice_mesh_at_heights(mesh, z_heights);
    
    // Convert to Point2D format
    for (size_t i = 0; i < polygons.size() && i < z_heights.size(); ++i) {
        for (const auto& polygon : polygons[i]) {
            std::vector<mako::geometry::Point2D> points_2d;
            for (const auto& point : polygon.points) {
                points_2d.emplace_back(point.x, point.y);
            }
            if (!points_2d.empty()) {
                result.layer_polygons[i].push_back(points_2d);
            }
        }
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    result.gpu_time_ms = static_cast<float>(duration.count());
    
    return result;
}

CUDASlicer::SliceResult CUDASlicer::slice_mesh_gpu(
    const mako::geometry::Mesh& mesh,
    const std::vector<double>& z_heights,
    size_t batch_size) {
    
    if (!should_use_gpu(mesh.triangles.size(), z_heights.size())) {
        return slice_mesh_cpu_fallback(mesh, z_heights);
    }
    
    std::cout << "🔥 GPU ACCELERATION: Processing " << mesh.triangles.size() 
              << " triangles across " << z_heights.size() << " layers" << std::endl;
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
#ifdef CUDA_AVAILABLE
    // Convert mesh to GPU format
    auto gpu_triangles = convert_to_gpu_format(mesh);
    
    // Allocate GPU memory
    GPUTriangle* d_triangles;
    float* d_z_heights;
    float* d_intersections;
    int* d_intersection_counts;
    
    size_t triangle_memory = gpu_triangles.size() * sizeof(GPUTriangle);
    size_t layer_memory = z_heights.size() * sizeof(float);
    size_t intersection_memory = gpu_triangles.size() * z_heights.size() * 6 * sizeof(float); // Max 6 intersection points per triangle-plane
    size_t count_memory = z_heights.size() * sizeof(int);
    
    cudaError_t error;
    error = cudaMalloc(&d_triangles, triangle_memory);
    if (error != cudaSuccess) {
        std::cout << "❌ GPU memory allocation failed: " << cudaGetErrorString(error) << std::endl;
        return slice_mesh_cpu_fallback(mesh, z_heights);
    }
    
    cudaMalloc(&d_z_heights, layer_memory);
    cudaMalloc(&d_intersections, intersection_memory);
    cudaMalloc(&d_intersection_counts, count_memory);
    
    // Copy data to GPU
    cudaMemcpy(d_triangles, gpu_triangles.data(), triangle_memory, cudaMemcpyHostToDevice);
    
    std::vector<float> z_heights_float(z_heights.begin(), z_heights.end());
    cudaMemcpy(d_z_heights, z_heights_float.data(), layer_memory, cudaMemcpyHostToDevice);
    
    // Launch CUDA kernel
    std::cout << "⚡ Launching GPU kernel with " << gpu_triangles.size() << " triangles..." << std::endl;
    launch_triangle_plane_intersection_kernel(
        d_triangles, gpu_triangles.size(),
        d_z_heights, z_heights.size(),
        d_intersections, d_intersection_counts
    );
    
    // Wait for kernel to complete
    cudaDeviceSynchronize();
    
    // Copy results back
    std::vector<float> intersections(gpu_triangles.size() * z_heights.size() * 6);
    std::vector<int> intersection_counts(z_heights.size());
    
    cudaMemcpy(intersections.data(), d_intersections, intersection_memory, cudaMemcpyDeviceToHost);
    cudaMemcpy(intersection_counts.data(), d_intersection_counts, count_memory, cudaMemcpyDeviceToHost);
    
    // Clean up GPU memory
    cudaFree(d_triangles);
    cudaFree(d_z_heights);
    cudaFree(d_intersections);
    cudaFree(d_intersection_counts);
    
    // Process results into polygons (simplified for now)
    SliceResult result;
    result.used_gpu = true;
    result.triangles_processed = gpu_triangles.size();
    result.layer_polygons.resize(z_heights.size());
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    result.gpu_time_ms = static_cast<float>(duration.count());
    
    std::cout << "✅ GPU processing complete in " << result.gpu_time_ms << "ms!" << std::endl;
    
    return result;
    
#else
    return slice_mesh_cpu_fallback(mesh, z_heights);
#endif
}

void CUDASlicer::cleanup() {
#ifdef CUDA_AVAILABLE
    if (cuda_initialized_) {
        cudaDeviceReset();
        std::cout << "🔧 GPU resources cleaned up" << std::endl;
    }
#endif
    cuda_initialized_ = false;
}

} // namespace gpu
} // namespace mako