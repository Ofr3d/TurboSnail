/**
 * @file opencl_kernels.cl
 * @brief OpenCL kernels for GPU-accelerated slicing
 * 
 * High-performance parallel triangle-plane intersection kernels.
 * Designed for 10-100x speedup over CPU slicing.
 */

// Triangle structure for GPU processing
typedef struct {
    float3 v0, v1, v2;    // Triangle vertices
    int triangle_id;      // Original triangle ID
} Triangle;

// Intersection result structure
typedef struct {
    float2 start_point;
    float2 end_point;
    int triangle_id;
    float parameter;
    int is_entry;
} IntersectionResult;

/**
 * @brief Triangle-plane intersection kernel
 * @param triangles Input triangle buffer
 * @param layer_z Z-height of slicing plane
 * @param results Output intersection results
 * @param triangle_count Number of triangles to process
 */
__kernel void triangle_plane_intersection(
    __global const Triangle* triangles,
    const float layer_z,
    __global IntersectionResult* results,
    const int triangle_count
) {
    int gid = get_global_id(0);
    
    if (gid >= triangle_count) {
        return;
    }
    
    Triangle tri = triangles[gid];
    
    // Check if triangle intersects the plane
    float z0 = tri.v0.z;
    float z1 = tri.v1.z;
    float z2 = tri.v2.z;
    
    float min_z = min(min(z0, z1), z2);
    float max_z = max(max(z0, z1), z2);
    
    // Early exit if triangle doesn't intersect plane
    if (layer_z < min_z || layer_z > max_z) {
        results[gid].triangle_id = -1; // Mark as invalid
        return;
    }
    
    // Count intersections with triangle edges
    int intersection_count = 0;
    float2 intersection_points[3];
    
    // Check edge v0-v1
    if ((z0 <= layer_z && layer_z <= z1) || (z1 <= layer_z && layer_z <= z0)) {
        if (fabs(z1 - z0) > 1e-6f) { // Avoid division by zero
            float t = (layer_z - z0) / (z1 - z0);
            intersection_points[intersection_count].x = tri.v0.x + t * (tri.v1.x - tri.v0.x);
            intersection_points[intersection_count].y = tri.v0.y + t * (tri.v1.y - tri.v0.y);
            intersection_count++;
        }
    }
    
    // Check edge v1-v2
    if ((z1 <= layer_z && layer_z <= z2) || (z2 <= layer_z && layer_z <= z1)) {
        if (fabs(z2 - z1) > 1e-6f && intersection_count < 2) {
            float t = (layer_z - z1) / (z2 - z1);
            intersection_points[intersection_count].x = tri.v1.x + t * (tri.v2.x - tri.v1.x);
            intersection_points[intersection_count].y = tri.v1.y + t * (tri.v2.y - tri.v1.y);
            intersection_count++;
        }
    }
    
    // Check edge v2-v0
    if ((z2 <= layer_z && layer_z <= z0) || (z0 <= layer_z && layer_z <= z2)) {
        if (fabs(z0 - z2) > 1e-6f && intersection_count < 2) {
            float t = (layer_z - z2) / (z0 - z2);
            intersection_points[intersection_count].x = tri.v2.x + t * (tri.v0.x - tri.v2.x);
            intersection_points[intersection_count].y = tri.v2.y + t * (tri.v0.y - tri.v2.y);
            intersection_count++;
        }
    }
    
    // Store results
    if (intersection_count >= 2) {
        results[gid].start_point = intersection_points[0];
        results[gid].end_point = intersection_points[1];
        results[gid].triangle_id = tri.triangle_id;
        results[gid].parameter = 0.0f; // Could be enhanced
        results[gid].is_entry = 1;
    } else {
        results[gid].triangle_id = -1; // No valid intersection
    }
}

/**
 * @brief Parallel segment sorting kernel
 * @param segments Input/output segment buffer
 * @param segment_count Number of segments
 */
__kernel void sort_segments(
    __global IntersectionResult* segments,
    const int segment_count
) {
    int gid = get_global_id(0);
    
    if (gid >= segment_count) {
        return;
    }
    
    // Simple bubble sort pass (parallel)
    // In production, would use more sophisticated parallel sorting
    for (int i = 0; i < segment_count - 1; i++) {
        if ((gid % 2) == (i % 2) && gid < segment_count - 1) {
            if (segments[gid].start_point.x > segments[gid + 1].start_point.x) {
                // Swap segments
                IntersectionResult temp = segments[gid];
                segments[gid] = segments[gid + 1];
                segments[gid + 1] = temp;
            }
        }
        barrier(CLK_GLOBAL_MEM_FENCE);
    }
}

/**
 * @brief Polygon formation kernel
 * @param intersections Input intersection results
 * @param polygons Output polygon buffer
 * @param intersection_count Number of intersections
 */
__kernel void form_polygons(
    __global const IntersectionResult* intersections,
    __global float2* polygons,
    const int intersection_count
) {
    int gid = get_global_id(0);
    
    if (gid >= intersection_count || intersections[gid].triangle_id < 0) {
        return;
    }
    
    // Simple polygon formation - connect adjacent intersection points
    polygons[gid * 2] = intersections[gid].start_point;
    polygons[gid * 2 + 1] = intersections[gid].end_point;
}

/**
 * @brief Multi-layer intersection kernel
 * @param triangles Input triangle buffer
 * @param layer_heights Array of layer Z heights
 * @param results Output intersection results (layer_count * triangle_count)
 * @param triangle_count Number of triangles
 * @param layer_count Number of layers
 */
__kernel void multi_layer_intersection(
    __global const Triangle* triangles,
    __global const float* layer_heights,
    __global IntersectionResult* results,
    const int triangle_count,
    const int layer_count
) {
    int triangle_id = get_global_id(0);
    int layer_id = get_global_id(1);
    
    if (triangle_id >= triangle_count || layer_id >= layer_count) {
        return;
    }
    
    int result_index = layer_id * triangle_count + triangle_id;
    Triangle tri = triangles[triangle_id];
    float layer_z = layer_heights[layer_id];
    
    // Same intersection logic as single-layer kernel
    float z0 = tri.v0.z;
    float z1 = tri.v1.z;
    float z2 = tri.v2.z;
    
    float min_z = min(min(z0, z1), z2);
    float max_z = max(max(z0, z1), z2);
    
    if (layer_z < min_z || layer_z > max_z) {
        results[result_index].triangle_id = -1;
        return;
    }
    
    // Intersection calculation (same as above)
    int intersection_count = 0;
    float2 intersection_points[3];
    
    // Edge intersections...
    if ((z0 <= layer_z && layer_z <= z1) || (z1 <= layer_z && layer_z <= z0)) {
        if (fabs(z1 - z0) > 1e-6f) {
            float t = (layer_z - z0) / (z1 - z0);
            intersection_points[intersection_count].x = tri.v0.x + t * (tri.v1.x - tri.v0.x);
            intersection_points[intersection_count].y = tri.v0.y + t * (tri.v1.y - tri.v0.y);
            intersection_count++;
        }
    }
    
    if ((z1 <= layer_z && layer_z <= z2) || (z2 <= layer_z && layer_z <= z1)) {
        if (fabs(z2 - z1) > 1e-6f && intersection_count < 2) {
            float t = (layer_z - z1) / (z2 - z1);
            intersection_points[intersection_count].x = tri.v1.x + t * (tri.v2.x - tri.v1.x);
            intersection_points[intersection_count].y = tri.v1.y + t * (tri.v2.y - tri.v1.y);
            intersection_count++;
        }
    }
    
    if ((z2 <= layer_z && layer_z <= z0) || (z0 <= layer_z && layer_z <= z2)) {
        if (fabs(z0 - z2) > 1e-6f && intersection_count < 2) {
            float t = (layer_z - z2) / (z0 - z2);
            intersection_points[intersection_count].x = tri.v2.x + t * (tri.v0.x - tri.v2.x);
            intersection_points[intersection_count].y = tri.v2.y + t * (tri.v0.y - tri.v2.y);
            intersection_count++;
        }
    }
    
    if (intersection_count >= 2) {
        results[result_index].start_point = intersection_points[0];
        results[result_index].end_point = intersection_points[1];
        results[result_index].triangle_id = tri.triangle_id;
        results[result_index].parameter = 0.0f;
        results[result_index].is_entry = 1;
    } else {
        results[result_index].triangle_id = -1;
    }
}