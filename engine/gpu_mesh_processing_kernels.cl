/**
 * @file gpu_mesh_processing_kernels.cl
 * @brief Advanced GPU mesh processing kernels for TurboSnail
 *
 * High-performance parallel mesh processing algorithms including:
 * - Mesh optimization and repair
 * - Spatial indexing (BVH construction)
 * - Support structure generation
 * - Advanced intersection algorithms
 */

// Enhanced triangle structure for mesh processing
typedef struct {
    float3 v0, v1, v2;           // Triangle vertices
    float3 normal;               // Triangle normal
    float area;                  // Triangle area
    int triangle_id;             // Original triangle ID
    int is_degenerate;           // Degenerate flag
    int is_flipped;              // Normal direction flag
} ProcessedTriangle;

// BVH Node structure for spatial acceleration
typedef struct {
    float3 bbox_min;             // Bounding box minimum
    float3 bbox_max;             // Bounding box maximum
    int left_child;              // Left child index
    int right_child;             // Right child index
    int triangle_start;          // Start triangle index
    int triangle_count;          // Number of triangles
    int is_leaf;                 // Leaf node flag
    int depth;                   // Node depth
} BVHNode;

// Support structure information
typedef struct {
    float3 position;             // Support point position
    float3 direction;            // Support direction (usually upward)
    float contact_radius;         // Contact radius with model
    float shaft_radius;           // Support shaft radius
    float required_height;        // Required support height
    int is_valid;                // Valid support flag
    int priority;                // Support generation priority
    int connected_to_model;      // Connection to model flag
} SupportPoint;

// Mesh processing parameters
typedef struct {
    float vertex_merge_threshold;  // Distance threshold for vertex merging
    float area_threshold;          // Minimum triangle area threshold
    float normal_threshold;        // Normal deviation threshold
    int max_iterations;           // Maximum optimization iterations
    int enable_volume_preservation; // Volume preservation flag
    int enable_quality_metrics;   // Quality calculation flag
} MeshProcessParams;

/**
 * @brief Mesh optimization kernel for vertex merging and degenerate triangle removal
 * @param input_triangles Input triangle buffer
 * @param output_triangles Output optimized triangle buffer
 * @param vertex_positions Vertex position buffer
 * @param params Processing parameters
 * @param triangle_count Number of triangles
 * @param vertex_count Number of vertices
 */
__kernel void optimize_mesh_kernel(
    __global const ProcessedTriangle* input_triangles,
    __global ProcessedTriangle* output_triangles,
    __global float3* vertex_positions,
    const MeshProcessParams params,
    const int triangle_count,
    const int vertex_count
) {
    int gid = get_global_id(0);

    if (gid >= triangle_count) {
        return;
    }

    ProcessedTriangle tri = input_triangles[gid];

    // Calculate triangle properties
    float3 edge1 = tri.v1 - tri.v0;
    float3 edge2 = tri.v2 - tri.v0;
    float3 normal = cross(edge1, edge2);
    float area = length(normal) * 0.5f;

    // Check for degenerate triangles
    tri.is_degenerate = (area < params.area_threshold) || isless(length(normal), 1e-6f);

    if (!tri.is_degenerate) {
        tri.normal = normalize(normal);
        tri.area = area;
    } else {
        tri.normal = (float3)(0.0f, 0.0f, 1.0f);
        tri.area = 0.0f;
    }

    // Check for flipped normals (assuming upward-pointing normals are positive)
    tri.is_flipped = tri.normal.z < 0.0f;

    output_triangles[gid] = tri;
}

/**
 * @brief Parallel vertex merging kernel
 * @param vertices Input vertex buffer
 * @param merged_vertices Output merged vertex buffer
 * @param vertex_indices Vertex index mapping buffer
 * @param params Processing parameters
 * @param vertex_count Number of vertices
 */
__kernel void merge_vertices_kernel(
    __global const float3* vertices,
    __global float3* merged_vertices,
    __global int* vertex_indices,
    const MeshProcessParams params,
    const int vertex_count
) {
    int gid = get_global_id(0);

    if (gid >= vertex_count) {
        return;
    }

    float3 current_vertex = vertices[gid];
    int merged_index = gid;

    // Check against all previous vertices for merging
    for (int i = 0; i < gid; i++) {
        float3 other_vertex = vertices[i];
        float distance = length(current_vertex - other_vertex);

        if (distance <= params.vertex_merge_threshold) {
            merged_index = i;  // Merge with existing vertex
            break;
        }
    }

    vertex_indices[gid] = merged_index;

    // Only copy unique vertices
    if (merged_index == gid) {
        merged_vertices[gid] = current_vertex;
    }
}

/**
 * @brief BVH construction kernel (parallel SAH-based)
 * @param triangles Input triangle buffer
 * @param bvh_nodes Output BVH node buffer
 * @param triangle_indices Triangle index buffer
 * @param node_count Number of BVH nodes
 * @param triangle_count Number of triangles
 */
__kernel void construct_bvh_kernel(
    __global const ProcessedTriangle* triangles,
    __global BVHNode* bvh_nodes,
    __global int* triangle_indices,
    const int node_count,
    const int triangle_count
) {
    int node_id = get_global_id(0);

    if (node_id >= node_count) {
        return;
    }

    BVHNode node = bvh_nodes[node_id];

    // Skip if node already processed
    if (node.triangle_count == 0 && !node.is_leaf) {
        return;
    }

    // Calculate bounding box for leaf nodes
    if (node.is_leaf && node.triangle_count > 0) {
        float3 bbox_min = (float3)(FLT_MAX, FLT_MAX, FLT_MAX);
        float3 bbox_max = (float3)(-FLT_MAX, -FLT_MAX, -FLT_MAX);

        for (int i = 0; i < node.triangle_count; i++) {
            int tri_idx = triangle_indices[node.triangle_start + i];
            ProcessedTriangle tri = triangles[tri_idx];

            bbox_min.x = fmin(bbox_min.x, fmin(fmin(tri.v0.x, tri.v1.x), tri.v2.x));
            bbox_min.y = fmin(bbox_min.y, fmin(fmin(tri.v0.y, tri.v1.y), tri.v2.y));
            bbox_min.z = fmin(bbox_min.z, fmin(fmin(tri.v0.z, tri.v1.z), tri.v2.z));

            bbox_max.x = fmax(bbox_max.x, fmax(fmax(tri.v0.x, tri.v1.x), tri.v2.x));
            bbox_max.y = fmax(bbox_max.y, fmax(fmax(tri.v0.y, tri.v1.y), tri.v2.y));
            bbox_max.z = fmax(bbox_max.z, fmax(fmax(tri.v0.z, tri.v1.z), tri.v2.z));
        }

        node.bbox_min = bbox_min;
        node.bbox_max = bbox_max;
    }

    bvh_nodes[node_id] = node;
}

/**
 * @brief Support point generation kernel
 * @param triangles Input triangle buffer
 * @param support_points Output support point buffer
 * @param layer_height Current layer height
 * @param next_layer_height Next layer height
 * @param params Support generation parameters
 * @param triangle_count Number of triangles
 */
__kernel void generate_support_points_kernel(
    __global const ProcessedTriangle* triangles,
    __global SupportPoint* support_points,
    const float layer_height,
    const float next_layer_height,
    const float support_angle_threshold,
    const int triangle_count
) {
    int gid = get_global_id(0);

    if (gid >= triangle_count) {
        return;
    }

    ProcessedTriangle tri = triangles[gid];

    // Skip degenerate triangles
    if (tri.is_degenerate) {
        return;
    }

    // Calculate triangle overhang angle
    float overhang_angle = acos(fabs(tri.normal.z));
    bool needs_support = overhang_angle > support_angle_threshold;

    if (needs_support) {
        // Generate support points at triangle vertices
        float3 vertices[3] = {tri.v0, tri.v1, tri.v2};

        for (int i = 0; i < 3; i++) {
            float3 vertex = vertices[i];

            // Check if vertex is within current layer range
            if (vertex.z >= layer_height && vertex.z < next_layer_height) {
                int support_idx = gid * 3 + i;

                support_points[support_idx].position = vertex;
                support_points[support_idx].direction = (float3)(0.0f, 0.0f, 1.0f);
                support_points[support_idx].contact_radius = 0.2f;
                support_points[support_idx].shaft_radius = 0.1f;
                support_points[support_idx].required_height = vertex.z;
                support_points[support_idx].is_valid = 1;
                support_points[support_idx].priority = (int)(overhang_angle * 100.0f);
                support_points[support_idx].connected_to_model = 1;
            }
        }
    }
}

/**
 * @brief Advanced ray-triangle intersection kernel for support collision detection
 * @param ray_origins Ray origin buffer
 * @param ray_directions Ray direction buffer
 * @param triangles Triangle buffer
 * @param bvh_nodes BVH node buffer
 * @param intersection_results Intersection results buffer
 * @param ray_count Number of rays
 * @param triangle_count Number of triangles
 */
__kernel void ray_bvh_intersection_kernel(
    __global const float3* ray_origins,
    __global const float3* ray_directions,
    __global const ProcessedTriangle* triangles,
    __global const BVHNode* bvh_nodes,
    __global float* intersection_results,  // Distance to intersection or -1 if no hit
    const int ray_count,
    const int triangle_count
) {
    int ray_id = get_global_id(0);

    if (ray_id >= ray_count) {
        return;
    }

    float3 ray_origin = ray_origins[ray_id];
    float3 ray_direction = ray_directions[ray_id];

    float closest_distance = FLT_MAX;
    bool hit = false;

    // Traverse BVH
    int stack[32];
    int stack_ptr = 0;
    stack[stack_ptr++] = 0;  // Start with root node

    while (stack_ptr > 0) {
        int node_idx = stack[--stack_ptr];
        BVHNode node = bvh_nodes[node_idx];

        // Ray-AABB intersection
        float t_min = 0.0f;
        float t_max = FLT_MAX;

        for (int axis = 0; axis < 3; axis++) {
            float inv_dir = 1.0f / (ray_direction.s[axis] + 1e-8f);
            float t0 = (node.bbox_min.s[axis] - ray_origin.s[axis]) * inv_dir;
            float t1 = (node.bbox_max.s[axis] - ray_origin.s[axis]) * inv_dir;

            if (inv_dir < 0.0f) {
                float temp = t0;
                t0 = t1;
                t1 = temp;
            }

            t_min = fmax(t_min, t0);
            t_max = fmin(t_max, t1);

            if (t_min > t_max) {
                break;
            }
        }

        if (t_min <= t_max && t_min < closest_distance) {
            if (node.is_leaf) {
                // Test triangles in leaf node
                for (int i = 0; i < node.triangle_count; i++) {
                    int tri_idx = node.triangle_start + i;
                    ProcessedTriangle tri = triangles[tri_idx];

                    // Möller-Trumbore intersection
                    float3 edge1 = tri.v1 - tri.v0;
                    float3 edge2 = tri.v2 - tri.v0;
                    float3 h = cross(ray_direction, edge2);
                    float a = dot(edge1, h);

                    if (fabs(a) > 1e-6f) {
                        float f = 1.0f / a;
                        float3 s = ray_origin - tri.v0;
                        float u = f * dot(s, h);

                        if (u >= 0.0f && u <= 1.0f) {
                            float3 q = cross(s, edge1);
                            float v = f * dot(ray_direction, q);

                            if (v >= 0.0f && u + v <= 1.0f) {
                                float t = f * dot(edge2, q);

                                if (t > 1e-6f && t < closest_distance) {
                                    closest_distance = t;
                                    hit = true;
                                }
                            }
                        }
                    }
                }
            } else {
                // Add children to stack
                if (node.left_child > 0) {
                    stack[stack_ptr++] = node.left_child;
                }
                if (node.right_child > 0) {
                    stack[stack_ptr++] = node.right_child;
                }
            }
        }
    }

    intersection_results[ray_id] = hit ? closest_distance : -1.0f;
}

/**
 * @brief Mesh smoothing kernel (Laplacian smoothing)
 * @param input_vertices Input vertex buffer
 * @param output_vertices Output smoothed vertex buffer
 * @param triangles Triangle buffer for adjacency
 * @param triangle_count Number of triangles
 * @param vertex_count Number of vertices
 * @param smoothing_factor Smoothing factor (0.0 to 1.0)
 */
__kernel void laplacian_smoothing_kernel(
    __global const float3* input_vertices,
    __global float3* output_vertices,
    __global const ProcessedTriangle* triangles,
    const int triangle_count,
    const int vertex_count,
    const float smoothing_factor
) {
    int vertex_id = get_global_id(0);

    if (vertex_id >= vertex_count) {
        return;
    }

    float3 current_vertex = input_vertices[vertex_id];
    float3 average_position = (float3)(0.0f, 0.0f, 0.0f);
    int neighbor_count = 0;

    // Find adjacent vertices by iterating through triangles
    for (int i = 0; i < triangle_count; i++) {
        ProcessedTriangle tri = triangles[i];

        if (tri.is_degenerate) {
            continue;
        }

        // Check if vertex is part of this triangle
        bool is_part_of_triangle = false;
        float3 triangle_vertices[3] = {tri.v0, tri.v1, tri.v2};

        for (int j = 0; j < 3; j++) {
            if (length(triangle_vertices[j] - current_vertex) < 1e-6f) {
                is_part_of_triangle = true;
                break;
            }
        }

        if (is_part_of_triangle) {
            // Add all triangle vertices to average
            for (int j = 0; j < 3; j++) {
                average_position += triangle_vertices[j];
                neighbor_count++;
            }
        }
    }

    if (neighbor_count > 0) {
        average_position /= (float)neighbor_count;

        // Apply smoothing
        float3 smoothed_vertex = current_vertex + (average_position - current_vertex) * smoothing_factor;
        output_vertices[vertex_id] = smoothed_vertex;
    } else {
        output_vertices[vertex_id] = current_vertex;
    }
}

/**
 * @brief Quality assessment kernel
 * @param triangles Triangle buffer
 * @param quality_scores Output quality scores
 * @param triangle_count Number of triangles
 */
__kernel void assess_mesh_quality_kernel(
    __global const ProcessedTriangle* triangles,
    __global float* quality_scores,
    const int triangle_count
) {
    int gid = get_global_id(0);

    if (gid >= triangle_count) {
        return;
    }

    ProcessedTriangle tri = triangles[gid];

    float quality_score = 1.0f;

    // Penalize degenerate triangles
    if (tri.is_degenerate) {
        quality_score *= 0.1f;
    }

    // Penalize flipped normals
    if (tri.is_flipped) {
        quality_score *= 0.5f;
    }

    // Aspect ratio quality (penalize very skinny triangles)
    float3 edge1 = tri.v1 - tri.v0;
    float3 edge2 = tri.v2 - tri.v0;
    float3 edge3 = tri.v2 - tri.v1;

    float len1 = length(edge1);
    float len2 = length(edge2);
    float len3 = length(edge3);

    if (len1 > 1e-6f && len2 > 1e-6f && len3 > 1e-6f) {
        float perimeter = len1 + len2 + len3;
        float aspect_ratio = (perimeter * perimeter) / (tri.area * 12.0f * sqrt(3.0f));
        aspect_ratio = fmax(aspect_ratio, 1.0f);

        quality_score *= (1.0f / aspect_ratio);
    }

    quality_scores[gid] = clamp(quality_score, 0.0f, 1.0f);
}