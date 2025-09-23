/**
 * @file mesh_slicing_compute_shader.hlsl
 * @brief DirectX11 Compute Shader for Mesh Slicing Operations
 *
 * This compute shader provides high-performance mesh-plane intersection
 * and slicing operations for 3D printing applications.
 */

// Input structures
struct Triangle {
    float3 v0;
    float3 v1;
    float3 v2;
    float3 normal;
    uint triangle_id;
};

struct LayerInfo {
    float z_height;
    float layer_height;
    uint layer_index;
    uint is_adaptive;
};

struct IntersectionResult {
    float2 start_point;
    float2 end_point;
    uint triangle_id;
    float parameter;
    uint is_entry;
    uint is_valid;
};

// Constant buffers
cbuffer SlicingParams : register(b0) {
    float4 mesh_bounds_min;    // xyz = bounds, w = reserved
    float4 mesh_bounds_max;    // xyz = bounds, w = reserved
    float2 tolerance_scale;    // x = tolerance, y = scale factor
    uint triangle_count;
    uint layer_count;
    uint enable_conservative;
    uint reserved1;
};

// Input resources
StructuredBuffer<Triangle> triangles : register(t0);
StructuredBuffer<LayerInfo> layers : register(t1);

// Output resources
RWStructuredBuffer<IntersectionResult> intersection_results : register(u0);
RWStructuredBuffer<uint> intersection_counts : register(u1);

// Group shared memory
groupshared float3 group_triangles[256];
groupshared uint group_intersection_count;

/**
 * @brief Mesh slicing compute shader
 * @param group_id Thread group ID
 * @param group_thread_id Thread within group ID
 * @param dispatch_thread_id Global thread ID
 */
[numthreads(32, 8, 1)]
void main(uint3 group_id : SV_GroupID,
         uint3 group_thread_id : SV_GroupThreadID,
         uint3 dispatch_thread_id : SV_DispatchThreadID) {

    uint triangle_id = dispatch_thread_id.x;
    uint layer_id = dispatch_thread_id.y;

    // Early exit if out of bounds
    if (triangle_id >= triangle_count || layer_id >= layer_count) {
        return;
    }

    // Calculate result index
    uint result_index = layer_id * triangle_count + triangle_id;

    // Initialize result
    intersection_results[result_index].is_valid = 0;

    // Load triangle data
    Triangle tri = triangles[triangle_id];
    LayerInfo layer = layers[layer_id];

    float layer_z = layer.z_height;

    // Calculate triangle bounds
    float min_z = min(min(tri.v0.z, tri.v1.z), tri.v2.z);
    float max_z = max(max(tri.v0.z, tri.v1.z), tri.v2.z);

    // Early exit if triangle doesn't intersect layer
    float tolerance = tolerance_scale.x;
    if (layer_z < min_z - tolerance || layer_z > max_z + tolerance) {
        return;
    }

    // Enhanced intersection calculation with high precision
    float2 intersection_points[2];
    float intersection_params[2];
    uint intersection_count = 0;

    // Edge 0-1
    float z0 = tri.v0.z, z1 = tri.v1.z;
    if ((z0 <= layer_z && layer_z <= z1) || (z1 <= layer_z && layer_z <= z0)) {
        float denom = z1 - z0;
        if (abs(denom) > 1e-6f) {
            float t = (layer_z - z0) / denom;
            t = saturate(t);
            float x = tri.v0.x + t * (tri.v1.x - tri.v0.x);
            float y = tri.v0.y + t * (tri.v1.y - tri.v0.y);
            intersection_points[intersection_count] = float2(x, y);
            intersection_params[intersection_count] = t;
            intersection_count++;
        }
    }

    // Edge 1-2
    z0 = z1;
    z1 = tri.v2.z;
    if ((z0 <= layer_z && layer_z <= z1) || (z1 <= layer_z && layer_z <= z0)) {
        float denom = z1 - z0;
        if (abs(denom) > 1e-6f && intersection_count < 2) {
            float t = (layer_z - z0) / denom;
            t = saturate(t);
            float x = tri.v1.x + t * (tri.v2.x - tri.v1.x);
            float y = tri.v1.y + t * (tri.v2.y - tri.v1.y);
            intersection_points[intersection_count] = float2(x, y);
            intersection_params[intersection_count] = t;
            intersection_count++;
        }
    }

    // Edge 2-0
    z0 = z1;
    z1 = tri.v0.z;
    if ((z0 <= layer_z && layer_z <= z1) || (z1 <= layer_z && layer_z <= z0)) {
        float denom = z1 - z0;
        if (abs(denom) > 1e-6f && intersection_count < 2) {
            float t = (layer_z - z0) / denom;
            t = saturate(t);
            float x = tri.v2.x + t * (tri.v0.x - tri.v2.x);
            float y = tri.v2.y + t * (tri.v0.y - tri.v2.y);
            intersection_points[intersection_count] = float2(x, y);
            intersection_params[intersection_count] = t;
            intersection_count++;
        }
    }

    // Store results if we have valid intersections
    if (intersection_count >= 2) {
        // Sort intersection points by parameter for consistency
        if (intersection_params[0] > intersection_params[1] && intersection_count == 2) {
            float2 temp = intersection_points[0];
            intersection_points[0] = intersection_points[1];
            intersection_points[1] = temp;
        }

        intersection_results[result_index].start_point = intersection_points[0];
        intersection_results[result_index].end_point = intersection_points[1];
        intersection_results[result_index].triangle_id = tri.triangle_id;
        intersection_results[result_index].parameter = (intersection_params[0] + intersection_params[1]) * 0.5f;
        intersection_results[result_index].is_entry = 1;
        intersection_results[result_index].is_valid = 1;

        // Increment intersection count for this layer
        if (group_thread_id.x == 0 && group_thread_id.y == 0) {
            group_intersection_count = 0;
        }
        GroupMemoryBarrierWithGroupSync();

        InterlockedAdd(group_intersection_count, 1);
        GroupMemoryBarrierWithGroupSync();

        if (group_thread_id.x == 0 && group_thread_id.y == 0) {
            InterlockedAdd(intersection_counts[layer_id], group_intersection_count);
        }
    }
}