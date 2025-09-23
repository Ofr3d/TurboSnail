/**
 * @file infill_generation_compute_shader.hlsl
 * @brief DirectX11 Compute Shader for Infill Pattern Generation
 *
 * This compute shader generates various infill patterns including rectilinear,
 * grid, triangular, honeycomb, and gyroid patterns for 3D printing.
 */

// Input structures
struct InfillParams {
    float2 bounds_min;
    float2 bounds_max;
    float spacing;
    float angle;
    float density;
    float line_width;
    uint pattern_type;     // 0=rectilinear, 1=grid, 2=triangular, 3=honeycomb, 4=gyroid
    uint layer_index;
    uint is_solid_infill;
    uint reserved;
};

struct InfillPoint {
    float2 position;
    float2 direction;
    float spacing;
    uint pattern_type;
    uint is_connected;
    uint priority;
    uint reserved;
};

struct PerimeterSegment {
    float2 start;
    float2 end;
    float2 normal;
    float width;
    uint is_outer;
    uint is_valid;
    uint reserved2;
};

// Constant buffers
cbuffer InfillConstants : register(b0) {
    float4x4 transform_matrix;    // World-to-layer transform
    float4 infill_color;          // RGBA color for infill
    uint max_infill_points;
    uint max_perimeter_segments;
    uint enable_overhang_detection;
    uint reserved1;
};

// Input resources
StructuredBuffer<InfillParams> infill_params : register(t0);
StructuredBuffer<PerimeterSegment> perimeter_segments : register(t1);

// Output resources
RWStructuredBuffer<InfillPoint> infill_points : register(u0);
RWStructuredBuffer<uint> infill_point_counts : register(u1);

// Group shared memory
groupshared float2 group_infill_points[256];
groupshared uint group_point_count;

/**
 * @brief Infill generation compute shader
 * @param group_id Thread group ID
 * @param group_thread_id Thread within group ID
 * @param dispatch_thread_id Global thread ID
 */
[numthreads(32, 8, 1)]
void main(uint3 group_id : SV_GroupID,
         uint3 group_thread_id : SV_GroupThreadID,
         uint3 dispatch_thread_id : SV_DispatchThreadID) {

    uint infill_id = dispatch_thread_id.x;
    uint layer_id = dispatch_thread_id.y;

    // Early exit if out of bounds
    if (infill_id >= max_infill_points || layer_id >= 1) {
        return;
    }

    // Load infill parameters
    InfillParams params = infill_params[0]; // Assuming single set of parameters

    // Calculate bounds
    float2 bounds_size = params.bounds_max - params.bounds_min;
    float2 center = (params.bounds_min + params.bounds_max) * 0.5f;

    // Generate infill points based on pattern type
    InfillPoint point = (InfillPoint)0;
    point.pattern_type = params.pattern_type;
    point.spacing = params.spacing;

    // Calculate number of lines in each direction
    uint lines_x = (uint)(bounds_size.x / params.spacing) + 1;
    uint lines_y = (uint)(bounds_size.y / params.spacing) + 1;

    uint x_idx = infill_id % lines_x;
    uint y_idx = infill_id / lines_x;

    if (y_idx >= lines_y) {
        point.is_connected = 0;
        infill_points[infill_id] = point;
        return;
    }

    // Generate infill based on pattern type
    switch (params.pattern_type) {
        case 0: // Rectilinear
            point.position = float2(
                params.bounds_min.x + x_idx * params.spacing,
                params.bounds_min.y + y_idx * params.spacing
            );
            point.direction = float2(cos(params.angle), sin(params.angle));
            break;

        case 1: // Grid
            if (y_idx % 2 == 0) {
                // Horizontal lines
                point.position = float2(
                    params.bounds_min.x + x_idx * params.spacing,
                    params.bounds_min.y + y_idx * params.spacing
                );
                point.direction = float2(1, 0);
            } else {
                // Vertical lines
                point.position = float2(
                    params.bounds_min.x + y_idx * params.spacing,
                    params.bounds_min.y + x_idx * params.spacing
                );
                point.direction = float2(0, 1);
            }
            break;

        case 2: // Triangular
            float offset = (y_idx % 2) * params.spacing * 0.5f;
            point.position = float2(
                params.bounds_min.x + x_idx * params.spacing + offset,
                params.bounds_min.y + y_idx * params.spacing * 0.866f  // sqrt(3)/2
            );
            float angle = params.angle + (y_idx % 2) * 60.0f * 3.14159f / 180.0f;
            point.direction = float2(cos(angle), sin(angle));
            break;

        case 3: // Honeycomb
            float hex_radius = params.spacing * 0.577f;  // 1/sqrt(3)
            float hex_offset_x = (y_idx % 2) * hex_radius * 1.5f;
            float hex_offset_y = y_idx * hex_radius * sqrt(3.0f);

            point.position = float2(
                center.x + (x_idx - lines_x * 0.5f) * hex_radius * 3.0f + hex_offset_x,
                center.y + (y_idx - lines_y * 0.5f) * hex_radius * 2.0f + hex_offset_y
            );
            point.direction = float2(cos(params.angle), sin(params.angle));
            break;

        case 4: // Gyroid
            float gyroid_scale = params.spacing * 0.1f;
            float u = (x_idx - lines_x * 0.5f) * gyroid_scale;
            float v = (y_idx - lines_y * 0.5f) * gyroid_scale;

            // Gyroid surface approximation
            float gyroid_value = sin(u) * cos(v) + cos(u) * sin(v) + sin(v) * cos(u);
            if (abs(gyroid_value) < 0.3f) {
                point.position = float2(
                    params.bounds_min.x + x_idx * params.spacing,
                    params.bounds_min.y + y_idx * params.spacing
                );
                point.direction = float2(cos(params.angle + gyroid_value), sin(params.angle + gyroid_value));
            } else {
                point.is_connected = 0;
                infill_points[infill_id] = point;
                return;
            }
            break;

        default:
            point.is_connected = 0;
            infill_points[infill_id] = point;
            return;
    }

    // Check if point is inside perimeters (simplified check)
    bool is_inside = point.position.x >= params.bounds_min.x &&
                     point.position.x <= params.bounds_max.x &&
                     point.position.y >= params.bounds_min.y &&
                     point.position.y <= params.bounds_max.y;

    // Enhanced boundary check against perimeter segments
    if (is_inside && enable_overhang_detection) {
        uint perimeter_hits = 0;
        for (uint i = 0; i < max_perimeter_segments && i < 32; i++) {
            PerimeterSegment seg = perimeter_segments[i];
            if (!seg.is_valid) continue;

            // Simple point-in-polygon test using ray casting
            if (point.position.y > min(seg.start.y, seg.end.y) &&
                point.position.y <= max(seg.start.y, seg.end.y) &&
                point.position.x <= max(seg.start.x, seg.end.x)) {

                if (seg.start.y != seg.end.y) {
                    float x_intersect = seg.start.x + (point.position.y - seg.start.y) /
                                       (seg.end.y - seg.start.y) * (seg.end.x - seg.start.x);
                    if (point.position.x <= x_intersect) {
                        perimeter_hits++;
                    }
                }
            }
        }

        // Point is inside if odd number of intersections
        is_inside = (perimeter_hits % 2) == 1;
    }

    point.is_connected = is_inside ? 1 : 0;
    point.priority = is_inside ? 1 : 0;

    // Store the infill point
    infill_points[infill_id] = point;

    // Update point count
    if (group_thread_id.x == 0 && group_thread_id.y == 0) {
        group_point_count = 0;
    }
    GroupMemoryBarrierWithGroupSync();

    if (is_inside) {
        InterlockedAdd(group_point_count, 1);
    }
    GroupMemoryBarrierWithGroupSync();

    if (group_thread_id.x == 0 && group_thread_id.y == 0) {
        InterlockedAdd(infill_point_counts[0], group_point_count);
    }
}

/**
 * @brief Helper function to check if a point is inside a polygon
 * @param point Point to test
 * @param vertices Polygon vertices
 * @param vertex_count Number of vertices
 * @return True if point is inside polygon
 */
bool is_point_in_polygon(float2 point, float2 vertices[32], uint vertex_count) {
    bool inside = false;
    for (uint i = 0, j = vertex_count - 1; i < vertex_count; j = i++) {
        if (((vertices[i].y > point.y) != (vertices[j].y > point.y)) &&
            (point.x < (vertices[j].x - vertices[i].x) * (point.y - vertices[i].y) /
             (vertices[j].y - vertices[i].y) + vertices[i].x)) {
            inside = !inside;
        }
    }
    return inside;
}

/**
 * @brief Helper function to generate gyroid infill pattern
 * @param u U coordinate
 * @param v V coordinate
 * @param scale Pattern scale
 * @return Gyroid surface value
 */
float gyroid_function(float u, float v, float scale) {
    u *= scale;
    v *= scale;
    return sin(u) * cos(v) + cos(u) * sin(v) + sin(v) * cos(u);
}

/**
 * @brief Helper function to generate honeycomb pattern
 * @param x X coordinate
 * @param y Y coordinate
 * @param size Hexagon size
 * @return Distance to nearest hexagon edge
 */
float honeycomb_distance(float2 point, float size) {
    float2 hex_center = round(point / size) * size;
    float2 local_point = point - hex_center;

    // Simple hexagon distance approximation
    float angle = atan2(local_point.y, local_point.x);
    float radius = length(local_point);

    float hex_radius = size * 0.577f;  // 1/sqrt(3)
    return abs(radius - hex_radius);
}