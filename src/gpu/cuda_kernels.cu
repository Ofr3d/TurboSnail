#ifdef CUDA_AVAILABLE

#include "cuda_slicer.hpp"
#include <cuda_runtime.h>
#include <device_launch_parameters.h>
#include <stdio.h>

using namespace mako::gpu;

/**
 * @brief Fast GPU triangle-plane intersection
 * 
 * This device function performs triangle-plane intersection on GPU.
 * Each thread handles one triangle against one layer height.
 */
__device__ bool triangle_plane_intersection_gpu(
    const CUDASlicer::GPUTriangle& triangle,
    float plane_z,
    float* intersection_points,
    int* point_count) {
    
    *point_count = 0;
    
    // Get triangle vertices
    float v0[3] = {triangle.v0[0], triangle.v0[1], triangle.v0[2]};
    float v1[3] = {triangle.v1[0], triangle.v1[1], triangle.v1[2]};
    float v2[3] = {triangle.v2[0], triangle.v2[1], triangle.v2[2]};
    
    // Check if triangle intersects the Z plane
    float min_z = fminf(fminf(v0[2], v1[2]), v2[2]);
    float max_z = fmaxf(fmaxf(v0[2], v1[2]), v2[2]);
    
    if (plane_z < min_z || plane_z > max_z) {
        return false; // No intersection
    }
    
    // Check each edge for intersection with the plane
    float edges[3][6] = {
        {v0[0], v0[1], v0[2], v1[0], v1[1], v1[2]}, // Edge 0-1
        {v1[0], v1[1], v1[2], v2[0], v2[1], v2[2]}, // Edge 1-2
        {v2[0], v2[1], v2[2], v0[0], v0[1], v0[2]}  // Edge 2-0
    };
    
    int intersections_found = 0;
    
    for (int i = 0; i < 3; i++) {
        float z1 = edges[i][2];
        float z2 = edges[i][5];
        
        // Check if edge crosses the plane
        if ((z1 <= plane_z && z2 >= plane_z) || (z1 >= plane_z && z2 <= plane_z)) {
            if (fabsf(z2 - z1) > 1e-6f) { // Avoid division by zero
                // Linear interpolation to find intersection point
                float t = (plane_z - z1) / (z2 - z1);
                
                float x = edges[i][0] + t * (edges[i][3] - edges[i][0]);
                float y = edges[i][1] + t * (edges[i][4] - edges[i][1]);
                
                // Store intersection point (X, Y coordinates)
                intersection_points[intersections_found * 2] = x;
                intersection_points[intersections_found * 2 + 1] = y;
                intersections_found++;
                
                if (intersections_found >= 3) break; // Maximum 3 intersections per triangle
            }
        }
    }
    
    *point_count = intersections_found;
    return intersections_found >= 2; // Need at least 2 points for a line segment
}

/**
 * @brief CUDA kernel for parallel triangle-plane intersection
 * 
 * This kernel processes thousands of triangles in parallel across multiple layers.
 * Each thread block handles a batch of triangles for one layer height.
 */
__global__ void triangle_plane_intersection_kernel(
    const CUDASlicer::GPUTriangle* triangles,
    size_t triangle_count,
    const float* z_heights,
    size_t layer_count,
    float* intersections,
    int* intersection_counts) {
    
    int thread_id = blockIdx.x * blockDim.x + threadIdx.x;
    int layer_id = blockIdx.y;
    
    if (thread_id >= triangle_count || layer_id >= layer_count) {
        return;
    }
    
    // Each thread processes one triangle against one layer height
    const CUDASlicer::GPUTriangle& triangle = triangles[thread_id];
    float plane_z = z_heights[layer_id];
    
    // Calculate output indices
    int output_base = (layer_id * triangle_count + thread_id) * 6; // Max 3 points * 2 coordinates
    float* output_points = &intersections[output_base];
    
    int point_count = 0;
    bool has_intersection = triangle_plane_intersection_gpu(triangle, plane_z, output_points, &point_count);
    
    // Store the number of intersection points found
    if (thread_id == 0) {
        intersection_counts[layer_id] = 0; // Initialize
    }
    __syncthreads();
    
    if (has_intersection) {
        atomicAdd(&intersection_counts[layer_id], point_count);
    }
}

/**
 * @brief Launch wrapper for the CUDA kernel
 */
extern "C" void launch_triangle_plane_intersection_kernel(
    const CUDASlicer::GPUTriangle* triangles,
    size_t triangle_count,
    const float* z_heights,
    size_t layer_count,
    float* intersections,
    int* intersection_counts) {
    
    // Calculate grid and block dimensions
    int threads_per_block = 256;  // Optimize for GPU architecture
    int blocks_x = (triangle_count + threads_per_block - 1) / threads_per_block;
    int blocks_y = layer_count;
    
    dim3 grid_size(blocks_x, blocks_y);
    dim3 block_size(threads_per_block, 1);
    
    printf("🚀 Launching GPU kernel: %d blocks × %d threads = %d total threads\n", 
           blocks_x * blocks_y, threads_per_block, blocks_x * blocks_y * threads_per_block);
    
    // Launch the kernel
    triangle_plane_intersection_kernel<<<grid_size, block_size>>>(
        triangles, triangle_count,
        z_heights, layer_count,
        intersections, intersection_counts
    );
    
    // Check for kernel launch errors
    cudaError_t error = cudaGetLastError();
    if (error != cudaSuccess) {
        printf("❌ CUDA kernel launch error: %s\n", cudaGetErrorString(error));
    }
}

#endif // CUDA_AVAILABLE