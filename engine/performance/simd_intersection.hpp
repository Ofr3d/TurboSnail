/**
 * @file simd_intersection.hpp
 * @brief SIMD-optimized mesh-plane intersection algorithms
 *
 * Implements high-performance triangle-plane intersection using AVX2
 * and modern CPU vector instructions for 8x speedup potential.
 */

#ifndef TURBOSNAIL_SIMD_INTERSECTION_HPP
#define TURBOSNAIL_SIMD_INTERSECTION_HPP

#include <immintrin.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include "../geometry/geometry_types.hpp"

namespace turbo_snail {
namespace performance {

/**
 * @brief SIMD-aligned triangle data structure
 */
struct alignas(32) SIMDTriangle {
    std::array<float, 24> data; // 8 triangles * 3 vertices * 1 value (Z-coordinates)

    SIMDTriangle() = default;

    void set_z_coordinates(int triangle_idx, float z1, float z2, float z3) {
        if (triangle_idx < 8) {
            data[triangle_idx * 3 + 0] = z1;
            data[triangle_idx * 3 + 1] = z2;
            data[triangle_idx * 3 + 2] = z3;
        }
    }

    float get_z(int triangle_idx, int vertex_idx) const {
        return data[triangle_idx * 3 + vertex_idx];
    }
};

/**
 * @brief SIMD-optimized triangle-plane intersection
 */
class SIMDPlaneIntersector {
public:
    SIMDPlaneIntersector() = default;

    /**
     * @brief Process 8 triangles simultaneously using AVX2
     */
    void intersect_8_triangles_avx2(
        const SIMDTriangle& triangles,
        float plane_z,
        std::array<bool, 8>& intersects,
        std::array<float, 8>& intersection_params
    ) const;

    /**
     * @brief Batch process triangles using SIMD for maximum throughput
     */
    std::vector<int> find_intersecting_triangles(
        const std::vector<geometry::Triangle>& triangles,
        float plane_z,
        float tolerance = 1e-6f
    ) const;

    /**
     * @brief Check if AVX2 is available
     */
    static bool is_avx2_supported();

    /**
     * @brief Get performance statistics
     */
    struct PerformanceStats {
        size_t triangles_processed = 0;
        size_t simd_batches = 0;
        double processing_time_ms = 0.0;
        float speedup_factor = 1.0f;
    };

    const PerformanceStats& get_stats() const { return stats_; }

private:
    mutable PerformanceStats stats_;

    /**
     * @brief Process triangles in batches of 8
     */
    void process_triangle_batch(
        const std::vector<geometry::Triangle>& triangles,
        size_t start_idx,
        size_t batch_size,
        float plane_z,
        std::vector<int>& results,
        float tolerance
    ) const;

    /**
     * @brief Fallback implementation for non-AVX2 systems
     */
    void intersect_triangles_scalar(
        const std::vector<geometry::Triangle>& triangles,
        float plane_z,
        std::vector<int>& results,
        float tolerance
    ) const;
};

/**
 * @brief SIMD-optimized spatial grid culling
 */
class SIMDSpatialCuller {
public:
    SIMDSpatialCuller(const geometry::Mesh& mesh, float cell_size = 10.0f);

    /**
     * @brief Find triangles near Z-plane using SIMD-optimized grid traversal
     */
    std::vector<int> get_triangles_near_z_plane(float z, float tolerance = 1.0f) const;

    /**
     * @brief Build optimized grid structure
     */
    void build_grid(const geometry::Mesh& mesh);

private:
    struct GridCell {
        std::vector<int> triangle_indices;
        float min_z = FLT_MAX;
        float max_z = -FLT_MAX;
    };

    std::vector<GridCell> grid_;
    float cell_size_;
    float grid_min_z_;
    float grid_max_z_;
    int grid_resolution_z_;

    int get_z_index(float z) const {
        return static_cast<int>((z - grid_min_z_) / cell_size_);
    }
};

} // namespace performance
} // namespace turbo_snail

#endif // TURBOSNAIL_SIMD_INTERSECTION_HPP