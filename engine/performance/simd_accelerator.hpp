/**
 * @file simd_accelerator.hpp
 * @brief SIMD-optimized intersection tests and geometric operations
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include <vector>
#include <memory>
#include <immintrin.h>  // For AVX/FMA intrinsics
#include <array>

namespace turbo_snail {
namespace performance {

/**
 * @brief SIMD data types for vector operations
 */
#if defined(__AVX2__) || defined(__AVX__)
    using Float8 = __m256;          // 8 floats in AVX
    using Float4 = __m128;          // 4 floats in SSE
    constexpr bool HAS_AVX2 = true;
#else
    // Fallback implementations for systems without AVX
    struct Float8 {
        float data[8];
        Float8() = default;
        Float8(float v) { for(int i=0; i<8; ++i) data[i] = v; }
    };
    struct Float4 {
        float data[4];
        Float4() = default;
        Float4(float v) { for(int i=0; i<4; ++i) data[i] = v; }
    };
    constexpr bool HAS_AVX2 = false;
#endif

/**
 * @brief SIMD-optimized ray data structure
 */
struct SIMDRay8 {
    Float8 origin_x, origin_y, origin_z;
    Float8 dir_x, dir_y, dir_z;
    Float8 inv_dir_x, inv_dir_y, inv_dir_z;
    int8_t signs[3][8];  // Ray direction signs for each of 8 rays
};

/**
 * @brief SIMD-optimized triangle data structure
 */
struct SIMDTriangle8 {
    Float8 v0_x, v0_y, v0_z;
    Float8 v1_x, v1_y, v1_z;
    Float8 v2_x, v2_y, v2_z;
    Float8 edge1_x, edge1_y, edge1_z;
    Float8 edge2_x, edge2_y, edge2_z;
};

/**
 * @brief SIMD-optimized AABB data structure
 */
struct SIMDAABB8 {
    Float8 min_x, min_y, min_z;
    Float8 max_x, max_y, max_z;
};

/**
 * @brief SIMD intersection results
 */
struct SIMDIntersectionResult8 {
    Float8 distances;
    int hit_mask;  // Bitmask indicating which rays hit
    Float8 contact_x, contact_y, contact_z;
    Float8 normal_x, normal_y, normal_z;
    int triangle_indices[8];  // Triangle indices for hits
};

/**
 * @brief SIMD accelerator parameters
 */
struct SIMDParams {
    bool use_avx2 = true;           // Use AVX2 if available
    bool use_fma = true;           // Use FMA instructions
    size_t packet_size = 8;         // Rays processed per SIMD packet
    bool early_termination = true;  // Early exit for ray traversal
    bool coherent_rays = true;     // Optimize for coherent ray packets
    size_t max_simd_depth = 32;    // Maximum depth for SIMD traversal
};

/**
 * @brief SIMD-optimized geometric operations
 */
class SIMDAccelerator {
public:
    /**
     * @brief Constructor
     */
    explicit SIMDAccelerator(const SIMDParams& params = SIMDParams{});

    /**
     * @brief Check if AVX2 is supported
     */
    static bool is_avx2_supported();

    /**
     * @brief Check if FMA is supported
     */
    static bool is_fma_supported();

    /**
     * @brief SIMD ray-AABB intersection test (8 rays at once)
     */
    int intersect_ray_aabb_8(const SIMDRay8& rays, const SIMDAABB8& aabb,
                             SIMDIntersectionResult8& result) const;

    /**
     * @brief SIMD ray-triangle intersection test (8 rays at once)
     */
    int intersect_ray_triangle_8(const SIMDRay8& rays, const SIMDTriangle8& triangles,
                                SIMDIntersectionResult8& result) const;

    /**
     * @brief SIMD point-triangle distance calculation (8 points at once)
     */
    void point_triangle_distance_8(const Float8& px, const Float8& py, const Float8& pz,
                                   const SIMDTriangle8& triangles,
                                   Float8& distances) const;

    /**
     * @brief SIMD AABB-AABB overlap test (8 AABB pairs at once)
     */
    int aabb_overlap_8(const SIMDAABB8& aabb1, const SIMDAABB8& aabb2) const;

    /**
     * @brief SIMD frustum culling (8 objects at once)
     */
    int frustum_cull_8(const float* frustum_planes, const SIMDAABB8& aabbs) const;

    /**
     * @brief Load rays into SIMD format
     */
    SIMDRay8 load_rays_8(const std::array<geometry::Point3D, 8>& origins,
                         const std::array<geometry::Point3D, 8>& directions) const;

    /**
     * @brief Load triangles into SIMD format
     */
    SIMDTriangle8 load_triangles_8(const std::array<geometry::Triangle, 8>& triangles) const;

    /**
     * @brief Load AABBs into SIMD format
     */
    SIMDAABB8 load_aabbs_8(const std::array<geometry::BoundingBox, 8>& aabbs) const;

    /**
     * @brief Extract results from SIMD format
     */
    std::array<RayIntersection, 8> extract_results_8(const SIMDIntersectionResult8& simd_result) const;

    /**
     * @brief Get performance statistics
     */
    struct Stats {
        size_t simd_operations = 0;
        size_t scalar_fallbacks = 0;
        double simd_speedup = 0.0;
        size_t avx2_operations = 0;
        size_t sse_operations = 0;
        double efficiency = 0.0;  // SIMD lane utilization
    };

    Stats get_statistics() const;

private:
    SIMDParams params_;
    mutable Stats stats_;

    /**
     * @brief AVX2 ray-AABB intersection implementation
     */
    int intersect_ray_aabb_avx2(const SIMDRay8& rays, const SIMDAABB8& aabb,
                               SIMDIntersectionResult8& result) const;

    /**
     * @brief SSE ray-AABB intersection implementation (fallback)
     */
    int intersect_ray_aabb_sse(const SIMDRay8& rays, const SIMDAABB8& aabb,
                              SIMDIntersectionResult8& result) const;

    /**
     * @brief AVX2 ray-triangle intersection implementation
     */
    int intersect_ray_triangle_avx2(const SIMDRay8& rays, const SIMDTriangle8& triangles,
                                   SIMDIntersectionResult8& result) const;

    /**
     * @brief SSE ray-triangle intersection implementation (fallback)
     */
    int intersect_ray_triangle_sse(const SIMDRay8& rays, const SIMDTriangle8& triangles,
                                  SIMDIntersectionResult8& result) const;

    /**
     * @brief Helper functions for SIMD operations
     */
    Float8 broadcast_float(float value) const;
    Float8 load_aligned(const float* data) const;
    void store_aligned(Float8 value, float* data) const;
    Float8 blend(Float8 a, Float8 b, int mask) const;
    int move_mask(Float8 value) const;
};

/**
 * @brief SIMD-optimized BVH traversal
 */
class SIMDBVHAccelerator {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param simd_params SIMD parameters
     */
    explicit SIMDBVHAccelerator(const geometry::Mesh& mesh,
                               const SIMDParams& simd_params = SIMDParams{});

    /**
     * @brief Trace 8 rays simultaneously
     */
    std::array<RayIntersection, 8> trace_rays_8(
        const std::array<geometry::Point3D, 8>& origins,
        const std::array<geometry::Point3D, 8>& directions,
        double max_distance = std::numeric_limits<double>::max()
    ) const;

    /**
     * @brief SIMD ray casting for coherent ray packets
     */
    std::vector<RayIntersection> trace_coherent_rays(
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays
    ) const;

    /**
     * @brief Get SIMD BVH statistics
     */
    struct Stats {
        size_t total_rays_traced = 0;
        size_t simd_rays_traced = 0;
        double avg_speedup = 0.0;
        double traversal_efficiency = 0.0;
        size_t simd_nodes_visited = 0;
        size_t scalar_nodes_visited = 0;
    };

    Stats get_statistics() const;

private:
    std::unique_ptr<BVHAccelerator> bvh_;
    SIMDAccelerator simd_accel_;
    mutable Stats stats_;

    /**
     * @brief SIMD BVH traversal implementation
     */
    void traverse_bvh_simd_8(const SIMDRay8& rays, double max_distance,
                             SIMDIntersectionResult8& result) const;
};

/**
 * @brief SIMD-optimized spatial hash grid
 */
class SIMDSpatialHash {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param simd_params SIMD parameters
     */
    explicit SIMDSpatialHash(const geometry::Mesh& mesh,
                            const SIMDParams& simd_params = SIMDParams{});

    /**
     * @brief Find nearest neighbors for 8 points simultaneously
     */
    std::array<std::pair<double, size_t>, 8> find_nearest_triangles_8(
        const std::array<geometry::Point3D, 8>& points,
        double max_distance = std::numeric_limits<double>::max()
    ) const;

    /**
     * @brief Radius search for 8 points simultaneously
     */
    std::array<std::vector<size_t>, 8> radius_search_8(
        const std::array<geometry::Point3D, 8>& points,
        double radius
    ) const;

private:
    std::unique_ptr<SpatialHashGrid> hash_grid_;
    SIMDAccelerator simd_accel_;
};

/**
 * @brief SIMD-optimized KD-tree operations
 */
class SIMDKDTree {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param simd_params SIMD parameters
     */
    explicit SIMDKDTree(const geometry::Mesh& mesh,
                       const SIMDParams& simd_params = SIMDParams{});

    /**
     * @brief K-nearest neighbors search for 8 points simultaneously
     */
    std::array<std::vector<NearestNeighborResult>, 8> knn_search_8(
        const std::array<geometry::Point3D, 8>& points,
        size_t k = 10
    ) const;

private:
    std::unique_ptr<KDTreeAccelerator> kdtree_;
    SIMDAccelerator simd_accel_;
};

/**
 * @brief SIMD utility functions
 */
namespace SIMDUtils {
    /**
     * @brief Convert 3D point to SIMD format
     */
    Float8 point_to_simd(const geometry::Point3D& point, int lane = 0);

    /**
     * @brief Extract point from SIMD format
     */
    geometry::Point3D simd_to_point(const Float8& simd_val, int lane = 0);

    /**
     * @brief Broadcast scalar to all SIMD lanes
     */
    Float8 broadcast_scalar(float scalar);

    /**
     * @brief Load contiguous data into SIMD register
     */
    Float8 load_contiguous(const float* data);

    /**
     * @brief Store SIMD register to contiguous memory
     */
    void store_contiguous(const Float8& value, float* data);

    /**
     * @brief Horizontal min/max operations
     */
    float horizontal_min(const Float8& value);
    float horizontal_max(const Float8& value);

    /**
     * @lane-wise operations
     */
    Float8 add(const Float8& a, const Float8& b);
    Float8 sub(const Float8& a, const Float8& b);
    Float8 mul(const Float8& a, const Float8& b);
    Float8 div(const Float8& a, const Float8& b);
    Float8 sqrt(const Float8& value);
    Float8 abs(const Float8& value);
    Float8 min(const Float8& a, const Float8& b);
    Float8 max(const Float8& a, const Float8& b);
    Float8 cmp_lt(const Float8& a, const Float8& b);
    Float8 cmp_le(const Float8& a, const Float8& b);
    Float8 cmp_gt(const Float8& a, const Float8& b);
    Float8 cmp_ge(const Float8& a, const Float8& b);
    Float8 cmp_eq(const Float8& a, const Float8& b);
    Float8 and_(const Float8& a, const Float8& b);
    Float8 or_(const Float8& a, const Float8& b);
    Float8 xor_(const Float8& a, const Float8& b);
    Float8 not_(const Float8& a);

    /**
     * @brief Dot product (3D)
     */
    Float8 dot3(const Float8& ax, const Float8& ay, const Float8& az,
                const Float8& bx, const Float8& by, const Float8& bz);

    /**
     * @brief Cross product (3D)
     */
    void cross3(const Float8& ax, const Float8& ay, const Float8& az,
                const Float8& bx, const Float8& by, const Float8& bz,
                Float8& rx, Float8& ry, Float8& rz);

    /**
     * @brief Normalize 3D vector
     */
    void normalize3(Float8& x, Float8& y, Float8& z);
}

} // namespace performance
} // namespace turbo_snail