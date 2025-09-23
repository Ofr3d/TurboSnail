/**
 * @file gpu_advanced_slicing_kernels.cl
 * @brief Advanced GPU slicing algorithms for TurboSnail
 *
 * High-performance parallel slicing algorithms including:
 * - Multi-layer parallel intersection
 * - Adaptive slicing
 * - Perimeter and infill generation
 * - Support structure optimization
 */

// Enhanced slicing parameters
typedef struct {
    float layer_height;           // Base layer height
    float adaptive_variation;     // Adaptive height variation
    float nozzle_diameter;       // Nozzle diameter for line width
    float perimeter_spacing;      // Spacing between perimeter lines
    float infill_density;         // Infill density (0.0 to 1.0)
    float infill_angle;           // Infill pattern angle
    float support_threshold;      // Overhang angle for support generation
    float tolerance;              // Geometric tolerance
    int perimeter_count;          // Number of perimeter shells
    int enable_adaptive;          // Enable adaptive layer height
    int enable_supports;          // Enable support generation
    int enable_infill;            // Enable infill generation
} SlicingParams;

// Layer information structure
typedef struct {
    float z_height;               // Z height of layer
    float adaptive_height;        // Adaptive layer height
    float thickness;              // Actual layer thickness
    int layer_index;             // Layer index
    int is_adaptive;             // Is adaptive layer
} LayerInfo;

// Perimeter generation result
typedef struct {
    float2 outer_start;           // Outer perimeter start point
    float2 outer_end;             // Outer perimeter end point
    float2 inner_start;           // Inner perimeter start point
    float2 inner_end;             // Inner perimeter end point
    float line_width;             // Line width for this segment
    int is_outer;                 // Is outer perimeter
    int is_valid;                 // Valid perimeter flag
} PerimeterSegment;

// Infill pattern point
typedef struct {
    float2 position;              // Infill point position
    float angle;                  // Infill line angle
    float spacing;                // Spacing between lines
    int pattern_type;             // Pattern type (0=rectilinear, 1=grid, 2=triangular)
    int is_connected;             // Is connected to perimeter
} InfillPoint;

/**
 * @brief Advanced multi-layer intersection kernel with adaptive slicing
 * @param triangles Input triangle buffer
 * @param layers Layer information buffer
 * @param intersection_results Output intersection results
 * @param params Slicing parameters
 * @param triangle_count Number of triangles
 * @param layer_count Number of layers
 */
__kernel void advanced_multi_layer_intersection(
    __global const ProcessedTriangle* triangles,
    __global const LayerInfo* layers,
    __global IntersectionResult* intersection_results,
    const SlicingParams params,
    const int triangle_count,
    const int layer_count
) {
    int triangle_id = get_global_id(0);
    int layer_id = get_global_id(1);

    if (triangle_id >= triangle_count || layer_id >= layer_count) {
        return;
    }

    int result_index = layer_id * triangle_count + triangle_id;
    ProcessedTriangle tri = triangles[triangle_id];
    LayerInfo layer = layers[layer_id];
    float layer_z = layer.z_height;

    intersection_results[result_index].triangle_id = -1; // Initialize as invalid

    // Skip if triangle is degenerate
    if (tri.is_degenerate) {
        return;
    }

    // Calculate triangle bounds
    float min_z = fmin(fmin(tri.v0.z, tri.v1.z), tri.v2.z);
    float max_z = fmax(fmax(tri.v0.z, tri.v1.z), tri.v2.z);

    // Early exit if triangle doesn't intersect layer
    if (layer_z < min_z - params.tolerance || layer_z > max_z + params.tolerance) {
        return;
    }

    // Enhanced intersection calculation with adaptive precision
    int intersection_count = 0;
    float2 intersection_points[3];
    float intersection_params[3];

    // Edge 0-1
    float z0 = tri.v0.z, z1 = tri.v1.z;
    if ((z0 <= layer_z && layer_z <= z1) || (z1 <= layer_z && layer_z <= z0)) {
        float denom = z1 - z0;
        if (fabs(denom) > 1e-6f) {
            float t = (layer_z - z0) / denom;
            t = clamp(t, 0.0f, 1.0f);
            float x = tri.v0.x + t * (tri.v1.x - tri.v0.x);
            float y = tri.v0.y + t * (tri.v1.y - tri.v0.y);
            intersection_points[intersection_count] = (float2)(x, y);
            intersection_params[intersection_count] = t;
            intersection_count++;
        }
    }

    // Edge 1-2
    z0 = z1;
    z1 = tri.v2.z;
    if ((z0 <= layer_z && layer_z <= z1) || (z1 <= layer_z && layer_z <= z0)) {
        float denom = z1 - z0;
        if (fabs(denom) > 1e-6f && intersection_count < 2) {
            float t = (layer_z - z0) / denom;
            t = clamp(t, 0.0f, 1.0f);
            float x = tri.v1.x + t * (tri.v2.x - tri.v1.x);
            float y = tri.v1.y + t * (tri.v2.y - tri.v1.y);
            intersection_points[intersection_count] = (float2)(x, y);
            intersection_params[intersection_count] = t;
            intersection_count++;
        }
    }

    // Edge 2-0
    z0 = z1;
    z1 = tri.v0.z;
    if ((z0 <= layer_z && layer_z <= z1) || (z1 <= layer_z && layer_z <= z0)) {
        float denom = z1 - z0;
        if (fabs(denom) > 1e-6f && intersection_count < 2) {
            float t = (layer_z - z0) / denom;
            t = clamp(t, 0.0f, 1.0f);
            float x = tri.v2.x + t * (tri.v0.x - tri.v2.x);
            float y = tri.v2.y + t * (tri.v0.y - tri.v2.y);
            intersection_points[intersection_count] = (float2)(x, y);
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
    }
}

/**
 * @brief Adaptive layer height calculation kernel
 * @param triangles Input triangle buffer
 * @param layers Layer information buffer (output)
 * @param mesh_bounding_box Mesh bounding box
 * @param params Slicing parameters
 * @param triangle_count Number of triangles
 * @param max_layers Maximum number of layers
 */
__kernel void calculate_adaptive_layers(
    __global const ProcessedTriangle* triangles,
    __global LayerInfo* layers,
    const float3 mesh_bounding_box_min,
    const float3 mesh_bounding_box_max,
    const SlicingParams params,
    const int triangle_count,
    const int max_layers
) {
    int layer_idx = get_global_id(0);

    if (layer_idx >= max_layers) {
        return;
    }

    float base_height = mesh_bounding_box_min.z;
    float total_height = mesh_bounding_box_max.z - mesh_bounding_box_min.z;

    // Calculate base Z height
    float z_height = base_height + (float)layer_idx * params.layer_height;

    // Adaptive height variation based on triangle complexity
    float complexity_factor = 1.0f;
    if (params.enable_adaptive) {
        // Count triangles near this layer
        int nearby_triangles = 0;
        float search_radius = params.adaptive_variation * 2.0f;

        for (int i = 0; i < triangle_count; i++) {
            ProcessedTriangle tri = triangles[i];
            float tri_center_z = (tri.v0.z + tri.v1.z + tri.v2.z) / 3.0f;

            if (fabs(tri_center_z - z_height) <= search_radius) {
                nearby_triangles++;
            }
        }

        // Adjust layer height based on complexity
        float complexity = (float)nearby_triangles / (float)triangle_count;
        complexity_factor = 1.0f + complexity * params.adaptive_variation;
    }

    float adaptive_height = params.layer_height * complexity_factor;

    // Ensure we don't exceed mesh bounds
    if (z_height > mesh_bounding_box_max.z) {
        layers[layer_idx].layer_index = -1; // Mark as invalid
        return;
    }

    layers[layer_idx].z_height = z_height;
    layers[layer_idx].adaptive_height = adaptive_height;
    layers[layer_idx].thickness = adaptive_height;
    layers[layer_idx].layer_index = layer_idx;
    layers[layer_idx].is_adaptive = params.enable_adaptive;
}

/**
 * @brief Perimeter generation kernel
 * @param intersections Input intersection segments
 * @param perimeters Output perimeter segments
 * @param layers Layer information buffer
 * @param params Slicing parameters
 * @param segment_count Number of intersection segments
 * @param layer_count Number of layers
 */
__kernel void generate_perimeters(
    __global const IntersectionResult* intersections,
    __global PerimeterSegment* perimeters,
    __global const LayerInfo* layers,
    const SlicingParams params,
    const int segment_count,
    const int layer_count
) {
    int layer_id = get_global_id(0);
    int segment_id = get_global_id(1);

    if (layer_id >= layer_count || segment_id >= segment_count) {
        return;
    }

    int intersection_index = layer_id * segment_count + segment_id;
    IntersectionResult intersection = intersections[intersection_index];

    if (intersection.triangle_id < 0) {
        return; // Invalid intersection
    }

    LayerInfo layer = layers[layer_id];
    float perimeter_width = params.nozzle_diameter * 1.1f; // 10% overlap for strength

    // Generate outer perimeter
    int perimeter_idx = layer_id * params.perimeter_count * segment_count + segment_id;

    for (int perim = 0; perim < params.perimeter_count; perim++) {
        int current_idx = perimeter_idx + perim * segment_count;

        float offset = (float)perim * perimeter_width;
        float2 normal = normalize(intersection.end_point - intersection.start_point);
        float2 perpendicular = (float2)(-normal.y, normal.x);

        // Calculate offset positions for perimeter
        float2 outer_start = intersection.start_point + perpendicular * offset;
        float2 outer_end = intersection.end_point + perpendicular * offset;
        float2 inner_start = intersection.start_point - perpendicular * (offset + perimeter_width);
        float2 inner_end = intersection.end_point - perpendicular * (offset + perimeter_width);

        perimeters[current_idx].outer_start = outer_start;
        perimeters[current_idx].outer_end = outer_end;
        perimeters[current_idx].inner_start = inner_start;
        perimeters[current_idx].inner_end = inner_end;
        perimeters[current_idx].line_width = perimeter_width;
        perimeters[current_idx].is_outer = (perim == 0);
        perimeters[current_idx].is_valid = 1;
    }
}

/**
 * @brief Infill generation kernel (rectilinear pattern)
 * @param perimeters Input perimeter segments
 * @param infill_points Output infill points
 * @param layer_bounds Layer bounding box
 * @param params Slicing parameters
 * @param perimeter_count Number of perimeter segments
 * @param max_infill_points Maximum number of infill points
 */
__kernel void generate_infill_rectilinear(
    __global const PerimeterSegment* perimeters,
    __global InfillPoint* infill_points,
    const float4 layer_bounds,  // (min_x, min_y, max_x, max_y)
    const SlicingParams params,
    const int perimeter_count,
    const int max_infill_points
) {
    int infill_id = get_global_id(0);

    if (infill_id >= max_infill_points) {
        return;
    }

    float min_x = layer_bounds.x;
    float min_y = layer_bounds.y;
    float max_x = layer_bounds.z;
    float max_y = layer_bounds.w;

    float layer_width = max_x - min_x;
    float layer_height = max_y - min_y;

    // Calculate infill spacing based on density
    float spacing = params.nozzle_diameter / params.infill_density;
    if (spacing < params.nozzle_diameter * 0.5f) {
        spacing = params.nozzle_diameter * 0.5f; // Minimum spacing
    }

    // Generate rectilinear infill pattern
    int lines_x = (int)(layer_width / spacing) + 1;
    int lines_y = (int)(layer_height / spacing) + 1;

    int x_idx = infill_id % lines_x;
    int y_idx = infill_id / lines_x;

    if (y_idx >= lines_y) {
        infill_points[infill_id].is_connected = 0; // Mark as invalid
        return;
    }

    float2 position;
    if (y_idx % 2 == 0) {
        // Horizontal lines
        position.x = min_x + (float)x_idx * spacing;
        position.y = min_y + (float)y_idx * spacing;
    } else {
        // Diagonal lines for better strength
        position.x = min_x + (float)(lines_x - 1 - x_idx) * spacing;
        position.y = min_y + (float)y_idx * spacing;
    }

    // Check if point is inside perimeters (simplified check)
    bool is_inside = (position.x >= min_x && position.x <= max_x &&
                      position.y >= min_y && position.y <= max_y);

    infill_points[infill_id].position = position;
    infill_points[infill_id].angle = params.infill_angle;
    infill_points[infill_id].spacing = spacing;
    infill_points[infill_id].pattern_type = 0; // Rectilinear
    infill_points[infill_id].is_connected = is_inside ? 1 : 0;
}

/**
 * @brief Support structure optimization kernel
 * @param support_points Input support points
 * @param optimized_supports Output optimized support points
 * @param triangles Triangle buffer for collision detection
 * @param bvh_nodes BVH nodes for spatial acceleration
 * @param params Slicing parameters
 * @param support_count Number of support points
 * @param triangle_count Number of triangles
 */
__kernel void optimize_support_structures(
    __global const SupportPoint* support_points,
    __global SupportPoint* optimized_supports,
    __global const ProcessedTriangle* triangles,
    __global const BVHNode* bvh_nodes,
    const SlicingParams params,
    const int support_count,
    const int triangle_count
) {
    int support_id = get_global_id(0);

    if (support_id >= support_count) {
        return;
    }

    SupportPoint support = support_points[support_id];

    if (!support.is_valid) {
        optimized_supports[support_id].is_valid = 0;
        return;
    }

    // Check for support collisions and optimize placement
    float3 ray_origin = support.position;
    float3 ray_direction = support.direction;

    // Ray casting to find optimal support height
    float max_distance = support.required_height * 1.5f; // Look ahead for model collision

    // Simplified collision detection (would use BVH in full implementation)
    bool needs_optimization = false;
    for (int i = 0; i < triangle_count; i++) {
        ProcessedTriangle tri = triangles[i];

        // Skip if triangle is far away (simple optimization)
        float tri_center_z = (tri.v0.z + tri.v1.z + tri.v2.z) / 3.0f;
        if (fabs(tri_center_z - ray_origin.z) > max_distance) {
            continue;
        }

        // Triangle intersection test (simplified)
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

                    if (t > 1e-6f && t < max_distance) {
                        needs_optimization = true;
                        break;
                    }
                }
            }
        }
    }

    // Optimize support parameters
    if (needs_optimization) {
        support.shaft_radius *= 0.8f; // Reduce radius for collision avoidance
        support.contact_radius *= 0.9f;
        support.priority = (int)((float)support.priority * 1.2f); // Increase priority
    }

    // Ensure minimum support dimensions
    support.shaft_radius = fmax(support.shaft_radius, 0.05f);
    support.contact_radius = fmax(support.contact_radius, 0.1f);

    optimized_supports[support_id] = support;
}

/**
 * @brief Layer statistics calculation kernel
 * @param intersections Intersection results
 * @param perimeters Perimeter segments
 * @param infill_points Infill points
 * @param support_points Support points
 * @param layer_statistics Output statistics buffer
 * @param params Slicing parameters
 * @param segment_count Number of segments
 * @param perimeter_count Number of perimeter segments
 * @param infill_count Number of infill points
 * @param support_count Number of support points
 * @param layer_count Number of layers
 */
__kernel void calculate_layer_statistics(
    __global const IntersectionResult* intersections,
    __global const PerimeterSegment* perimeters,
    __global const InfillPoint* infill_points,
    __global const SupportPoint* support_points,
    __global float4* layer_statistics,  // (perimeter_length, infill_area, support_count, print_time)
    const SlicingParams params,
    const int segment_count,
    const int perimeter_count,
    const int infill_count,
    const int support_count,
    const int layer_count
) {
    int layer_id = get_global_id(0);

    if (layer_id >= layer_count) {
        return;
    }

    float total_perimeter_length = 0.0f;
    int valid_infill_points = 0;
    int valid_supports = 0;

    // Calculate perimeter length
    for (int i = 0; i < perimeter_count; i++) {
        int perimeter_idx = layer_id * perimeter_count + i;
        if (perimeter_idx < perimeter_count * layer_count && perimeters[perimeter_idx].is_valid) {
            PerimeterSegment seg = perimeters[perimeter_idx];
            float length = length(seg.outer_end - seg.outer_start);
            total_perimeter_length += length;
        }
    }

    // Count valid infill points
    for (int i = 0; i < infill_count; i++) {
        int infill_idx = layer_id * infill_count + i;
        if (infill_idx < infill_count * layer_count && infill_points[infill_idx].is_connected) {
            valid_infill_points++;
        }
    }

    // Count valid supports
    for (int i = 0; i < support_count; i++) {
        int support_idx = layer_id * support_count + i;
        if (support_idx < support_count * layer_count && support_points[support_idx].is_valid) {
            valid_supports++;
        }
    }

    // Estimate print time (simplified calculation)
    float print_time = total_perimeter_length / 50.0f; // 50 mm/s base speed
    print_time += (float)valid_infill_points * 0.1f;    // Add time for infill
    print_time += (float)valid_supports * 2.0f;         // Add time for supports

    layer_statistics[layer_id] = (float4)(
        total_perimeter_length,
        (float)valid_infill_points,
        (float)valid_supports,
        print_time
    );
}