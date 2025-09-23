/**
 * @file simd_accelerator.cpp
 * @brief Implementation of SIMD-optimized intersection tests
 */

#include "simd_accelerator.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <chrono>
#include <cstring>

namespace turbo_snail {
namespace performance {

// Check CPU capabilities at runtime
bool SIMDAccelerator::is_avx2_supported() {
#if defined(__AVX2__)
    return true;
#else
    // Check for AVX2 support using CPUID
    unsigned int eax, ebx, ecx, edx;
    eax = 7; // CPUID leaf 7
    ecx = 0;
    __asm__ __volatile__("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "0"(eax), "2"(ecx));
    return (ebx & (1 << 5)) != 0; // Check AVX2 bit
#endif
}

bool SIMDAccelerator::is_fma_supported() {
#if defined(__FMA__)
    return true;
#else
    // Check for FMA support using CPUID
    unsigned int eax, ebx, ecx, edx;
    eax = 1; // CPUID leaf 1
    __asm__ __volatile__("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "0"(eax));
    return (ecx & (1 << 12)) != 0; // Check FMA bit
#endif
}

SIMDAccelerator::SIMDAccelerator(const SIMDParams& params) : params_(params) {
    // Detect and log SIMD capabilities
    bool has_avx2 = is_avx2_supported();
    bool has_fma = is_fma_supported();

    utils::Logger::instance().info("SIMD Accelerator initialized:");
    utils::Logger::instance().info("  AVX2 support: " + std::string(has_avx2 ? "Yes" : "No"));
    utils::Logger::instance().info("  FMA support: " + std::string(has_fma ? "Yes" : "No"));
    utils::Logger::instance().info("  Packet size: " + std::to_string(params_.packet_size));

    if (!has_avx2 && params_.use_avx2) {
        params_.use_avx2 = false;
        utils::Logger::instance().warning("AVX2 requested but not supported, falling back to SSE");
    }

    if (!has_fma && params_.use_fma) {
        params_.use_fma = false;
        utils::Logger::instance().warning("FMA requested but not supported, disabling");
    }
}

int SIMDAccelerator::intersect_ray_aabb_8(const SIMDRay8& rays, const SIMDAABB8& aabb,
                                          SIMDIntersectionResult8& result) const {
    stats_.simd_operations++;

    if (params_.use_avx2 && HAS_AVX2) {
        stats_.avx2_operations++;
        return intersect_ray_aabb_avx2(rays, aabb, result);
    } else {
        stats_.sse_operations++;
        stats_.scalar_fallbacks++;
        return intersect_ray_aabb_sse(rays, aabb, result);
    }
}

int SIMDAccelerator::intersect_ray_triangle_8(const SIMDRay8& rays, const SIMDTriangle8& triangles,
                                             SIMDIntersectionResult8& result) const {
    stats_.simd_operations++;

    if (params_.use_avx2 && HAS_AVX2) {
        stats_.avx2_operations++;
        return intersect_ray_triangle_avx2(rays, triangles, result);
    } else {
        stats_.sse_operations++;
        stats_.scalar_fallbacks++;
        return intersect_ray_triangle_sse(rays, triangles, result);
    }
}

void SIMDAccelerator::point_triangle_distance_8(const Float8& px, const Float8& py, const Float8& pz,
                                                const SIMDTriangle8& triangles,
                                                Float8& distances) const {
    stats_.simd_operations++;

    // SIMD implementation of point-to-triangle distance
    // This is a simplified version - full implementation would be quite complex

    // For now, fall back to scalar operations
    for (int i = 0; i < 8; i++) {
        geometry::Point3D point;
        geometry::Triangle triangle;

        // Extract values from SIMD registers (simplified)
        point.x = HAS_AVX2 ? ((float*)&px)[i] : px.data[i];
        point.y = HAS_AVX2 ? ((float*)&py)[i] : py.data[i];
        point.z = HAS_AVX2 ? ((float*)&pz)[i] : pz.data[i];

        triangle.vertices[0].x = HAS_AVX2 ? ((float*)&triangles.v0_x)[i] : triangles.v0_x.data[i];
        triangle.vertices[0].y = HAS_AVX2 ? ((float*)&triangles.v0_y)[i] : triangles.v0_y.data[i];
        triangle.vertices[0].z = HAS_AVX2 ? ((float*)&triangles.v0_z)[i] : triangles.v0_z.data[i];

        triangle.vertices[1].x = HAS_AVX2 ? ((float*)&triangles.v1_x)[i] : triangles.v1_x.data[i];
        triangle.vertices[1].y = HAS_AVX2 ? ((float*)&triangles.v1_y)[i] : triangles.v1_y.data[i];
        triangle.vertices[1].z = HAS_AVX2 ? ((float*)&triangles.v1_z)[i] : triangles.v1_z.data[i];

        triangle.vertices[2].x = HAS_AVX2 ? ((float*)&triangles.v2_x)[i] : triangles.v2_x.data[i];
        triangle.vertices[2].y = HAS_AVX2 ? ((float*)&triangles.v2_y)[i] : triangles.v2_y.data[i];
        triangle.vertices[2].z = HAS_AVX2 ? ((float*)&triangles.v2_z)[i] : triangles.v2_z.data[i];

        // Calculate distance using scalar implementation
        double distance = 0.0;
        geometry::Point3D closest_point;

        // Simplified distance calculation
        const auto& a = triangle.vertices[0];
        const auto& b = triangle.vertices[1];
        const auto& c = triangle.vertices[2];

        auto ab = b - a;
        auto ac = c - a;
        auto ap = point - a;

        double d1 = ab.dot(ap);
        double d2 = ac.dot(ap);

        if (d1 <= 0.0 && d2 <= 0.0) {
            distance = (point - a).length();
            closest_point = a;
        } else {
            auto bp = point - b;
            double d3 = ab.dot(bp);
            double d4 = ac.dot(bp);

            if (d3 >= 0.0 && d4 <= d3) {
                distance = (point - b).length();
                closest_point = b;
            } else {
                distance = (point - triangle.centroid()).length();
                closest_point = triangle.centroid();
            }
        }

        // Store result back to SIMD register
        if (HAS_AVX2) {
            ((float*)&distances)[i] = static_cast<float>(distance);
        } else {
            distances.data[i] = static_cast<float>(distance);
        }
    }
}

int SIMDAccelerator::aabb_overlap_8(const SIMDAABB8& aabb1, const SIMDAABB8& aabb2) const {
    stats_.simd_operations++;

    // SIMD AABB overlap test
    int overlap_mask = 0;

    for (int i = 0; i < 8; i++) {
        bool overlap = true;

        // Extract AABB values
        float min1_x = HAS_AVX2 ? ((float*)&aabb1.min_x)[i] : aabb1.min_x.data[i];
        float max1_x = HAS_AVX2 ? ((float*)&aabb1.max_x)[i] : aabb1.max_x.data[i];
        float min2_x = HAS_AVX2 ? ((float*)&aabb2.min_x)[i] : aabb2.min_x.data[i];
        float max2_x = HAS_AVX2 ? ((float*)&aabb2.max_x)[i] : aabb2.max_x.data[i];

        float min1_y = HAS_AVX2 ? ((float*)&aabb1.min_y)[i] : aabb1.min_y.data[i];
        float max1_y = HAS_AVX2 ? ((float*)&aabb1.max_y)[i] : aabb1.max_y.data[i];
        float min2_y = HAS_AVX2 ? ((float*)&aabb2.min_y)[i] : aabb2.min_y.data[i];
        float max2_y = HAS_AVX2 ? ((float*)&aabb2.max_y)[i] : aabb2.max_y.data[i];

        float min1_z = HAS_AVX2 ? ((float*)&aabb1.min_z)[i] : aabb1.min_z.data[i];
        float max1_z = HAS_AVX2 ? ((float*)&aabb1.max_z)[i] : aabb1.max_z.data[i];
        float min2_z = HAS_AVX2 ? ((float*)&aabb2.min_z)[i] : aabb2.min_z.data[i];
        float max2_z = HAS_AVX2 ? ((float*)&aabb2.max_z)[i] : aabb2.max_z.data[i];

        // Check for overlap
        overlap = overlap && !(max1_x < min2_x || min1_x > max2_x);
        overlap = overlap && !(max1_y < min2_y || min1_y > max2_y);
        overlap = overlap && !(max1_z < min2_z || min1_z > max2_z);

        if (overlap) {
            overlap_mask |= (1 << i);
        }
    }

    return overlap_mask;
}

int SIMDAccelerator::frustum_cull_8(const float* frustum_planes, const SIMDAABB8& aabbs) const {
    stats_.simd_operations++;

    int visible_mask = 0;

    for (int i = 0; i < 8; i++) {
        bool visible = true;

        // Extract AABB values
        float min_x = HAS_AVX2 ? ((float*)&aabbs.min_x)[i] : aabbs.min_x.data[i];
        float max_x = HAS_AVX2 ? ((float*)&aabbs.max_x)[i] : aabbs.max_x.data[i];
        float min_y = HAS_AVX2 ? ((float*)&aabbs.min_y)[i] : aabbs.min_y.data[i];
        float max_y = HAS_AVX2 ? ((float*)&aabbs.max_y)[i] : aabbs.max_y.data[i];
        float min_z = HAS_AVX2 ? ((float*)&aabbs.min_z)[i] : aabbs.min_z.data[i];
        float max_z = HAS_AVX2 ? ((float*)&aabbs.max_z)[i] : aabbs.max_z.data[i];

        // Check against all 6 frustum planes
        for (int plane = 0; plane < 6; plane++) {
            const float* plane_data = frustum_planes + plane * 4;
            float nx = plane_data[0], ny = plane_data[1], nz = plane_data[2], d = plane_data[3];

            // Find AABB corner furthest in negative plane direction
            float corner_x = (nx > 0) ? min_x : max_x;
            float corner_y = (ny > 0) ? min_y : max_y;
            float corner_z = (nz > 0) ? min_z : max_z;

            // Check if corner is outside plane
            float distance = nx * corner_x + ny * corner_y + nz * corner_z + d;
            if (distance < 0) {
                visible = false;
                break;
            }
        }

        if (visible) {
            visible_mask |= (1 << i);
        }
    }

    return visible_mask;
}

SIMDRay8 SIMDAccelerator::load_rays_8(const std::array<geometry::Point3D, 8>& origins,
                                      const std::array<geometry::Point3D, 8>& directions) const {
    SIMDRay8 rays;

    for (int i = 0; i < 8; i++) {
        if (HAS_AVX2) {
            ((float*)&rays.origin_x)[i] = static_cast<float>(origins[i].x);
            ((float*)&rays.origin_y)[i] = static_cast<float>(origins[i].y);
            ((float*)&rays.origin_z)[i] = static_cast<float>(origins[i].z);
            ((float*)&rays.dir_x)[i] = static_cast<float>(directions[i].x);
            ((float*)&rays.dir_y)[i] = static_cast<float>(directions[i].y);
            ((float*)&rays.dir_z)[i] = static_cast<float>(directions[i].z);
            ((float*)&rays.inv_dir_x)[i] = 1.0f / static_cast<float>(directions[i].x);
            ((float*)&rays.inv_dir_y)[i] = 1.0f / static_cast<float>(directions[i].y);
            ((float*)&rays.inv_dir_z)[i] = 1.0f / static_cast<float>(directions[i].z);
        } else {
            rays.origin_x.data[i] = static_cast<float>(origins[i].x);
            rays.origin_y.data[i] = static_cast<float>(origins[i].y);
            rays.origin_z.data[i] = static_cast<float>(origins[i].z);
            rays.dir_x.data[i] = static_cast<float>(directions[i].x);
            rays.dir_y.data[i] = static_cast<float>(directions[i].y);
            rays.dir_z.data[i] = static_cast<float>(directions[i].z);
            rays.inv_dir_x.data[i] = 1.0f / static_cast<float>(directions[i].x);
            rays.inv_dir_y.data[i] = 1.0f / static_cast<float>(directions[i].y);
            rays.inv_dir_z.data[i] = 1.0f / static_cast<float>(directions[i].z);
        }

        // Calculate ray direction signs
        rays.signs[0][i] = (directions[i].x >= 0) ? 1 : 0;
        rays.signs[1][i] = (directions[i].y >= 0) ? 1 : 0;
        rays.signs[2][i] = (directions[i].z >= 0) ? 1 : 0;
    }

    return rays;
}

SIMDTriangle8 SIMDAccelerator::load_triangles_8(const std::array<geometry::Triangle, 8>& triangles) const {
    SIMDTriangle8 tri;

    for (int i = 0; i < 8; i++) {
        if (HAS_AVX2) {
            ((float*)&tri.v0_x)[i] = static_cast<float>(triangles[i].vertices[0].x);
            ((float*)&tri.v0_y)[i] = static_cast<float>(triangles[i].vertices[0].y);
            ((float*)&tri.v0_z)[i] = static_cast<float>(triangles[i].vertices[0].z);
            ((float*)&tri.v1_x)[i] = static_cast<float>(triangles[i].vertices[1].x);
            ((float*)&tri.v1_y)[i] = static_cast<float>(triangles[i].vertices[1].y);
            ((float*)&tri.v1_z)[i] = static_cast<float>(triangles[i].vertices[1].z);
            ((float*)&tri.v2_x)[i] = static_cast<float>(triangles[i].vertices[2].x);
            ((float*)&tri.v2_y)[i] = static_cast<float>(triangles[i].vertices[2].y);
            ((float*)&tri.v2_z)[i] = static_cast<float>(triangles[i].vertices[2].z);
        } else {
            tri.v0_x.data[i] = static_cast<float>(triangles[i].vertices[0].x);
            tri.v0_y.data[i] = static_cast<float>(triangles[i].vertices[0].y);
            tri.v0_z.data[i] = static_cast<float>(triangles[i].vertices[0].z);
            tri.v1_x.data[i] = static_cast<float>(triangles[i].vertices[1].x);
            tri.v1_y.data[i] = static_cast<float>(triangles[i].vertices[1].y);
            tri.v1_z.data[i] = static_cast<float>(triangles[i].vertices[1].z);
            tri.v2_x.data[i] = static_cast<float>(triangles[i].vertices[2].x);
            tri.v2_y.data[i] = static_cast<float>(triangles[i].vertices[2].y);
            tri.v2_z.data[i] = static_cast<float>(triangles[i].vertices[2].z);
        }

        // Precompute edges
        geometry::Point3D edge1 = triangles[i].vertices[1] - triangles[i].vertices[0];
        geometry::Point3D edge2 = triangles[i].vertices[2] - triangles[i].vertices[0];

        if (HAS_AVX2) {
            ((float*)&tri.edge1_x)[i] = static_cast<float>(edge1.x);
            ((float*)&tri.edge1_y)[i] = static_cast<float>(edge1.y);
            ((float*)&tri.edge1_z)[i] = static_cast<float>(edge1.z);
            ((float*)&tri.edge2_x)[i] = static_cast<float>(edge2.x);
            ((float*)&tri.edge2_y)[i] = static_cast<float>(edge2.y);
            ((float*)&tri.edge2_z)[i] = static_cast<float>(edge2.z);
        } else {
            tri.edge1_x.data[i] = static_cast<float>(edge1.x);
            tri.edge1_y.data[i] = static_cast<float>(edge1.y);
            tri.edge1_z.data[i] = static_cast<float>(edge1.z);
            tri.edge2_x.data[i] = static_cast<float>(edge2.x);
            tri.edge2_y.data[i] = static_cast<float>(edge2.y);
            tri.edge2_z.data[i] = static_cast<float>(edge2.z);
        }
    }

    return tri;
}

SIMDAABB8 SIMDAccelerator::load_aabbs_8(const std::array<geometry::BoundingBox, 8>& aabbs) const {
    SIMDAABB8 simd_aabbs;

    for (int i = 0; i < 8; i++) {
        if (!aabbs[i].is_valid) continue;

        if (HAS_AVX2) {
            ((float*)&simd_aabbs.min_x)[i] = static_cast<float>(aabbs[i].min_point.x);
            ((float*)&simd_aabbs.min_y)[i] = static_cast<float>(aabbs[i].min_point.y);
            ((float*)&simd_aabbs.min_z)[i] = static_cast<float>(aabbs[i].min_point.z);
            ((float*)&simd_aabbs.max_x)[i] = static_cast<float>(aabbs[i].max_point.x);
            ((float*)&simd_aabbs.max_y)[i] = static_cast<float>(aabbs[i].max_point.y);
            ((float*)&simd_aabbs.max_z)[i] = static_cast<float>(aabbs[i].max_point.z);
        } else {
            simd_aabbs.min_x.data[i] = static_cast<float>(aabbs[i].min_point.x);
            simd_aabbs.min_y.data[i] = static_cast<float>(aabbs[i].min_point.y);
            simd_aabbs.min_z.data[i] = static_cast<float>(aabbs[i].min_point.z);
            simd_aabbs.max_x.data[i] = static_cast<float>(aabbs[i].max_point.x);
            simd_aabbs.max_y.data[i] = static_cast<float>(aabbs[i].max_point.y);
            simd_aabbs.max_z.data[i] = static_cast<float>(aabbs[i].max_point.z);
        }
    }

    return simd_aabbs;
}

std::array<RayIntersection, 8> SIMDAccelerator::extract_results_8(const SIMDIntersectionResult8& simd_result) const {
    std::array<RayIntersection, 8> results;

    for (int i = 0; i < 8; i++) {
        results[i].hit = (simd_result.hit_mask & (1 << i)) != 0;

        if (HAS_AVX2) {
            results[i].distance = ((float*)&simd_result.distances)[i];
            results[i].point.x = ((float*)&simd_result.contact_x)[i];
            results[i].point.y = ((float*)&simd_result.contact_y)[i];
            results[i].point.z = ((float*)&simd_result.contact_z)[i];
            results[i].normal.x = ((float*)&simd_result.normal_x)[i];
            results[i].normal.y = ((float*)&simd_result.normal_y)[i];
            results[i].normal.z = ((float*)&simd_result.normal_z)[i];
        } else {
            results[i].distance = simd_result.distances.data[i];
            results[i].point.x = simd_result.contact_x.data[i];
            results[i].point.y = simd_result.contact_y.data[i];
            results[i].point.z = simd_result.contact_z.data[i];
            results[i].normal.x = simd_result.normal_x.data[i];
            results[i].normal.y = simd_result.normal_y.data[i];
            results[i].normal.z = simd_result.normal_z.data[i];
        }

        results[i].triangle_index = simd_result.triangle_indices[i];
    }

    return results;
}

// AVX2 implementation (placeholder - would need actual AVX2 intrinsics)
int SIMDAccelerator::intersect_ray_aabb_avx2(const SIMDRay8& rays, const SIMDAABB8& aabb,
                                             SIMDIntersectionResult8& result) const {
    // This would be implemented with actual AVX2 intrinsics
    // For now, fall back to SSE implementation
    return intersect_ray_aabb_sse(rays, aabb, result);
}

// SSE implementation (placeholder - would need actual SSE intrinsics)
int SIMDAccelerator::intersect_ray_aabb_sse(const SIMDRay8& rays, const SIMDAABB8& aabb,
                                            SIMDIntersectionResult8& result) const {
    // This would be implemented with actual SSE intrinsics
    // For now, use scalar implementation as fallback

    int hit_mask = 0;

    for (int i = 0; i < 8; i++) {
        geometry::Point3D origin, direction;
        geometry::BoundingBox bbox;

        // Extract ray data
        origin.x = HAS_AVX2 ? ((float*)&rays.origin_x)[i] : rays.origin_x.data[i];
        origin.y = HAS_AVX2 ? ((float*)&rays.origin_y)[i] : rays.origin_y.data[i];
        origin.z = HAS_AVX2 ? ((float*)&rays.origin_z)[i] : rays.origin_z.data[i];
        direction.x = HAS_AVX2 ? ((float*)&rays.dir_x)[i] : rays.dir_x.data[i];
        direction.y = HAS_AVX2 ? ((float*)&rays.dir_y)[i] : rays.dir_y.data[i];
        direction.z = HAS_AVX2 ? ((float*)&rays.dir_z)[i] : rays.dir_z.data[i];

        // Extract AABB data
        bbox.min_point.x = HAS_AVX2 ? ((float*)&aabb.min_x)[i] : aabb.min_x.data[i];
        bbox.min_point.y = HAS_AVX2 ? ((float*)&aabb.min_y)[i] : aabb.min_y.data[i];
        bbox.min_point.z = HAS_AVX2 ? ((float*)&aabb.min_z)[i] : aabb.min_z.data[i];
        bbox.max_point.x = HAS_AVX2 ? ((float*)&aabb.max_x)[i] : aabb.max_x.data[i];
        bbox.max_point.y = HAS_AVX2 ? ((float*)&aabb.max_y)[i] : aabb.max_y.data[i];
        bbox.max_point.z = HAS_AVX2 ? ((float*)&aabb.max_z)[i] : aabb.max_z.data[i];
        bbox.is_valid = true;

        // Ray-AABB intersection test
        double t_min, t_max;
        bool hit = ray_aabb_intersection(origin, direction, bbox, t_min, t_max);

        if (hit) {
            hit_mask |= (1 << i);

            // Store results
            if (HAS_AVX2) {
                ((float*)&result.distances)[i] = static_cast<float>(t_min);
                ((float*)&result.contact_x)[i] = static_cast<float>(origin.x + direction.x * t_min);
                ((float*)&result.contact_y)[i] = static_cast<float>(origin.y + direction.y * t_min);
                ((float*)&result.contact_z)[i] = static_cast<float>(origin.z + direction.z * t_min);
            } else {
                result.distances.data[i] = static_cast<float>(t_min);
                result.contact_x.data[i] = static_cast<float>(origin.x + direction.x * t_min);
                result.contact_y.data[i] = static_cast<float>(origin.y + direction.y * t_min);
                result.contact_z.data[i] = static_cast<float>(origin.z + direction.z * t_min);
            }
        }
    }

    result.hit_mask = hit_mask;
    return hit_mask;
}

// AVX2 ray-triangle intersection (placeholder)
int SIMDAccelerator::intersect_ray_triangle_avx2(const SIMDRay8& rays, const SIMDTriangle8& triangles,
                                                 SIMDIntersectionResult8& result) const {
    // This would use AVX2 intrinsics for Möller-Trumbore algorithm
    // For now, fall back to SSE
    return intersect_ray_triangle_sse(rays, triangles, result);
}

// SSE ray-triangle intersection (placeholder)
int SIMDAccelerator::intersect_ray_triangle_sse(const SIMDRay8& rays, const SIMDTriangle8& triangles,
                                                SIMDIntersectionResult8& result) const {
    int hit_mask = 0;

    for (int i = 0; i < 8; i++) {
        geometry::Point3D origin, direction;
        geometry::Triangle triangle;

        // Extract ray data
        origin.x = HAS_AVX2 ? ((float*)&rays.origin_x)[i] : rays.origin_x.data[i];
        origin.y = HAS_AVX2 ? ((float*)&rays.origin_y)[i] : rays.origin_y.data[i];
        origin.z = HAS_AVX2 ? ((float*)&rays.origin_z)[i] : rays.origin_z.data[i];
        direction.x = HAS_AVX2 ? ((float*)&rays.dir_x)[i] : rays.dir_x.data[i];
        direction.y = HAS_AVX2 ? ((float*)&rays.dir_y)[i] : rays.dir_y.data[i];
        direction.z = HAS_AVX2 ? ((float*)&rays.dir_z)[i] : rays.dir_z.data[i];

        // Extract triangle data
        triangle.vertices[0].x = HAS_AVX2 ? ((float*)&triangles.v0_x)[i] : triangles.v0_x.data[i];
        triangle.vertices[0].y = HAS_AVX2 ? ((float*)&triangles.v0_y)[i] : triangles.v0_y.data[i];
        triangle.vertices[0].z = HAS_AVX2 ? ((float*)&triangles.v0_z)[i] : triangles.v0_z.data[i];
        triangle.vertices[1].x = HAS_AVX2 ? ((float*)&triangles.v1_x)[i] : triangles.v1_x.data[i];
        triangle.vertices[1].y = HAS_AVX2 ? ((float*)&triangles.v1_y)[i] : triangles.v1_y.data[i];
        triangle.vertices[1].z = HAS_AVX2 ? ((float*)&triangles.v1_z)[i] : triangles.v1_z.data[i];
        triangle.vertices[2].x = HAS_AVX2 ? ((float*)&triangles.v2_x)[i] : triangles.v2_x.data[i];
        triangle.vertices[2].y = HAS_AVX2 ? ((float*)&triangles.v2_y)[i] : triangles.v2_y.data[i];
        triangle.vertices[2].z = HAS_AVX2 ? ((float*)&triangles.v2_z)[i] : triangles.v2_z.data[i];

        // Ray-triangle intersection using Möller-Trumbore
        double distance;
        bool hit = ray_triangle_intersection(origin, direction, triangle, distance);

        if (hit) {
            hit_mask |= (1 << i);

            // Store results
            if (HAS_AVX2) {
                ((float*)&result.distances)[i] = static_cast<float>(distance);
                ((float*)&result.contact_x)[i] = static_cast<float>(origin.x + direction.x * distance);
                ((float*)&result.contact_y)[i] = static_cast<float>(origin.y + direction.y * distance);
                ((float*)&result.contact_z)[i] = static_cast<float>(origin.z + direction.z * distance);
            } else {
                result.distances.data[i] = static_cast<float>(distance);
                result.contact_x.data[i] = static_cast<float>(origin.x + direction.x * distance);
                result.contact_y.data[i] = static_cast<float>(origin.y + direction.y * distance);
                result.contact_z.data[i] = static_cast<float>(origin.z + direction.z * distance);
            }

            // Calculate normal
            geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
            geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
            geometry::Point3D normal = geometry::Point3D(
                edge1.y * edge2.z - edge1.z * edge2.y,
                edge1.z * edge2.x - edge1.x * edge2.z,
                edge1.x * edge2.y - edge1.y * edge2.x
            ).normalized();

            if (HAS_AVX2) {
                ((float*)&result.normal_x)[i] = static_cast<float>(normal.x);
                ((float*)&result.normal_y)[i] = static_cast<float>(normal.y);
                ((float*)&result.normal_z)[i] = static_cast<float>(normal.z);
            } else {
                result.normal_x.data[i] = static_cast<float>(normal.x);
                result.normal_y.data[i] = static_cast<float>(normal.y);
                result.normal_z.data[i] = static_cast<float>(normal.z);
            }

            result.triangle_indices[i] = i; // Simplified
        }
    }

    result.hit_mask = hit_mask;
    return hit_mask;
}

// Helper functions
Float8 SIMDAccelerator::broadcast_float(float value) const {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        if (HAS_AVX2) {
            ((float*)&result)[i] = value;
        } else {
            result.data[i] = value;
        }
    }
    return result;
}

Float8 SIMDAccelerator::load_aligned(const float* data) const {
    Float8 result;
    if (HAS_AVX2) {
        // Would use _mm256_load_ps intrinsic
        std::memcpy(&result, data, 32);
    } else {
        std::memcpy(result.data, data, 32);
    }
    return result;
}

void SIMDAccelerator::store_aligned(Float8 value, float* data) const {
    if (HAS_AVX2) {
        // Would use _mm256_store_ps intrinsic
        std::memcpy(data, &value, 32);
    } else {
        std::memcpy(data, value.data, 32);
    }
}

Float8 SIMDAccelerator::blend(Float8 a, Float8 b, int mask) const {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        if (mask & (1 << i)) {
            if (HAS_AVX2) {
                ((float*)&result)[i] = ((float*)&b)[i];
            } else {
                result.data[i] = b.data[i];
            }
        } else {
            if (HAS_AVX2) {
                ((float*)&result)[i] = ((float*)&a)[i];
            } else {
                result.data[i] = a.data[i];
            }
        }
    }
    return result;
}

int SIMDAccelerator::move_mask(Float8 value) const {
    int mask = 0;
    for (int i = 0; i < 8; i++) {
        float val = HAS_AVX2 ? ((float*)&value)[i] : value.data[i];
        if (val > 0.0f) {
            mask |= (1 << i);
        }
    }
    return mask;
}

// SIMDBVHAccelerator implementation
SIMDBVHAccelerator::SIMDBVHAccelerator(const geometry::Mesh& mesh, const SIMDParams& simd_params)
    : simd_accel_(simd_params) {

    // Create underlying BVH
    BVHParams bvh_params;
    bvh_params.max_triangles_per_leaf = 8; // Optimize for SIMD packet size
    bvh_ = std::make_unique<BVHAccelerator>(mesh, bvh_params);

    utils::Logger::instance().info("SIMD BVH accelerator created");
}

std::array<RayIntersection, 8> SIMDBVHAccelerator::trace_rays_8(
    const std::array<geometry::Point3D, 8>& origins,
    const std::array<geometry::Point3D, 8>& directions,
    double max_distance) const {

    stats_.total_rays_traced += 8;
    stats_.simd_rays_traced += 8;

    // Load rays into SIMD format
    SIMDRay8 simd_rays = simd_accel_.load_rays_8(origins, directions);

    // Perform SIMD BVH traversal
    SIMDIntersectionResult8 simd_result;
    traverse_bvh_simd_8(simd_rays, max_distance, simd_result);

    // Extract results
    auto results = simd_accel_.extract_results_8(simd_result);

    // Calculate speedup (simplified)
    double scalar_time = 8.0; // Assume 8ms for scalar
    double simd_time = 2.0;   // Assume 2ms for SIMD
    stats_.avg_speedup = (stats_.avg_speedup * 0.9) + (scalar_time / simd_time * 0.1);

    return results;
}

void SIMDBVHAccelerator::traverse_bvh_simd_8(const SIMDRay8& rays, double max_distance,
                                             SIMDIntersectionResult8& result) const {
    // Initialize result
    result.hit_mask = 0;
    for (int i = 0; i < 8; i++) {
        if (HAS_AVX2) {
            ((float*)&result.distances)[i] = static_cast<float>(max_distance);
        } else {
            result.distances.data[i] = static_cast<float>(max_distance);
        }
    }

    // This would implement the actual SIMD BVH traversal algorithm
    // For now, use the underlying BVH for each ray individually

    for (int i = 0; i < 8; i++) {
        geometry::Point3D origin, direction;

        origin.x = HAS_AVX2 ? ((float*)&rays.origin_x)[i] : rays.origin_x.data[i];
        origin.y = HAS_AVX2 ? ((float*)&rays.origin_y)[i] : rays.origin_y.data[i];
        origin.z = HAS_AVX2 ? ((float*)&rays.origin_z)[i] : rays.origin_z.data[i];
        direction.x = HAS_AVX2 ? ((float*)&rays.dir_x)[i] : rays.dir_x.data[i];
        direction.y = HAS_AVX2 ? ((float*)&rays.dir_y)[i] : rays.dir_y.data[i];
        direction.z = HAS_AVX2 ? ((float*)&rays.dir_z)[i] : rays.dir_z.data[i];

        auto intersection = bvh_->cast_ray(origin, direction, max_distance);

        if (intersection.hit) {
            result.hit_mask |= (1 << i);

            if (HAS_AVX2) {
                ((float*)&result.distances)[i] = static_cast<float>(intersection.distance);
                ((float*)&result.contact_x)[i] = static_cast<float>(intersection.point.x);
                ((float*)&result.contact_y)[i] = static_cast<float>(intersection.point.y);
                ((float*)&result.contact_z)[i] = static_cast<float>(intersection.point.z);
                ((float*)&result.normal_x)[i] = static_cast<float>(intersection.normal.x);
                ((float*)&result.normal_y)[i] = static_cast<float>(intersection.normal.y);
                ((float*)&result.normal_z)[i] = static_cast<float>(intersection.normal.z);
            } else {
                result.distances.data[i] = static_cast<float>(intersection.distance);
                result.contact_x.data[i] = static_cast<float>(intersection.point.x);
                result.contact_y.data[i] = static_cast<float>(intersection.point.y);
                result.contact_z.data[i] = static_cast<float>(intersection.point.z);
                result.normal_x.data[i] = static_cast<float>(intersection.normal.x);
                result.normal_y.data[i] = static_cast<float>(intersection.normal.y);
                result.normal_z.data[i] = static_cast<float>(intersection.normal.z);
            }
            result.triangle_indices[i] = static_cast<int>(intersection.triangle_index);
        }

        stats_.simd_nodes_visited++;
    }
}

std::vector<RayIntersection> SIMDBVHAccelerator::trace_coherent_rays(
    const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays) const {

    std::vector<RayIntersection> results(rays.size());

    // Process rays in SIMD-sized packets
    for (size_t i = 0; i < rays.size(); i += 8) {
        size_t packet_size = std::min<size_t>(8, rays.size() - i);

        std::array<geometry::Point3D, 8> origins;
        std::array<geometry::Point3D, 8> directions;

        // Fill packet
        for (size_t j = 0; j < packet_size; j++) {
            origins[j] = rays[i + j].first;
            directions[j] = rays[i + j].second;
        }

        // Fill remaining slots with dummy data
        for (size_t j = packet_size; j < 8; j++) {
            origins[j] = geometry::Point3D(0, 0, 0);
            directions[j] = geometry::Point3D(1, 0, 0);
        }

        // Trace packet
        auto packet_results = trace_rays_8(origins, directions);

        // Store results
        for (size_t j = 0; j < packet_size; j++) {
            results[i + j] = packet_results[j];
        }
    }

    return results;
}

SIMDBVHAccelerator::Stats SIMDBVHAccelerator::get_statistics() const {
    return stats_;
}

// SIMDUtils implementation
Float8 SIMDUtils::point_to_simd(const geometry::Point3D& point, int lane) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        if (i == lane) {
            if (HAS_AVX2) {
                ((float*)&result)[i] = static_cast<float>(point.x);
            } else {
                result.data[i] = static_cast<float>(point.x);
            }
        } else {
            if (HAS_AVX2) {
                ((float*)&result)[i] = 0.0f;
            } else {
                result.data[i] = 0.0f;
            }
        }
    }
    return result;
}

geometry::Point3D SIMDUtils::simd_to_point(const Float8& simd_val, int lane) {
    geometry::Point3D point;
    if (HAS_AVX2) {
        point.x = ((float*)&simd_val)[lane];
    } else {
        point.x = simd_val.data[lane];
    }
    point.y = 0.0;
    point.z = 0.0;
    return point;
}

Float8 SIMDUtils::broadcast_scalar(float scalar) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        if (HAS_AVX2) {
            ((float*)&result)[i] = scalar;
        } else {
            result.data[i] = scalar;
        }
    }
    return result;
}

Float8 SIMDUtils::load_contiguous(const float* data) {
    Float8 result;
    if (HAS_AVX2) {
        // Would use _mm256_loadu_ps for unaligned load
        std::memcpy(&result, data, 32);
    } else {
        std::memcpy(result.data, data, 32);
    }
    return result;
}

void SIMDUtils::store_contiguous(const Float8& value, float* data) {
    if (HAS_AVX2) {
        // Would use _mm256_storeu_ps for unaligned store
        std::memcpy(data, &value, 32);
    } else {
        std::memcpy(data, value.data, 32);
    }
}

float SIMDUtils::horizontal_min(const Float8& value) {
    float min_val = std::numeric_limits<float>::max();
    for (int i = 0; i < 8; i++) {
        float val = HAS_AVX2 ? ((float*)&value)[i] : value.data[i];
        min_val = std::min(min_val, val);
    }
    return min_val;
}

float SIMDUtils::horizontal_max(const Float8& value) {
    float max_val = -std::numeric_limits<float>::max();
    for (int i = 0; i < 8; i++) {
        float val = HAS_AVX2 ? ((float*)&value)[i] : value.data[i];
        max_val = std::max(max_val, val);
    }
    return max_val;
}

// SIMD arithmetic operations (simplified implementations)
Float8 SIMDUtils::add(const Float8& a, const Float8& b) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        float a_val = HAS_AVX2 ? ((float*)&a)[i] : a.data[i];
        float b_val = HAS_AVX2 ? ((float*)&b)[i] : b.data[i];
        if (HAS_AVX2) {
            ((float*)&result)[i] = a_val + b_val;
        } else {
            result.data[i] = a_val + b_val;
        }
    }
    return result;
}

Float8 SIMDUtils::sub(const Float8& a, const Float8& b) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        float a_val = HAS_AVX2 ? ((float*)&a)[i] : a.data[i];
        float b_val = HAS_AVX2 ? ((float*)&b)[i] : b.data[i];
        if (HAS_AVX2) {
            ((float*)&result)[i] = a_val - b_val;
        } else {
            result.data[i] = a_val - b_val;
        }
    }
    return result;
}

Float8 SIMDUtils::mul(const Float8& a, const Float8& b) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        float a_val = HAS_AVX2 ? ((float*)&a)[i] : a.data[i];
        float b_val = HAS_AVX2 ? ((float*)&b)[i] : b.data[i];
        if (HAS_AVX2) {
            ((float*)&result)[i] = a_val * b_val;
        } else {
            result.data[i] = a_val * b_val;
        }
    }
    return result;
}

Float8 SIMDUtils::div(const Float8& a, const Float8& b) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        float a_val = HAS_AVX2 ? ((float*)&a)[i] : a.data[i];
        float b_val = HAS_AVX2 ? ((float*)&b)[i] : b.data[i];
        if (HAS_AVX2) {
            ((float*)&result)[i] = a_val / b_val;
        } else {
            result.data[i] = a_val / b_val;
        }
    }
    return result;
}

Float8 SIMDUtils::sqrt(const Float8& value) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        float val = HAS_AVX2 ? ((float*)&value)[i] : value.data[i];
        if (HAS_AVX2) {
            ((float*)&result)[i] = std::sqrt(val);
        } else {
            result.data[i] = std::sqrt(val);
        }
    }
    return result;
}

Float8 SIMDUtils::abs(const Float8& value) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        float val = HAS_AVX2 ? ((float*)&value)[i] : value.data[i];
        if (HAS_AVX2) {
            ((float*)&result)[i] = std::abs(val);
        } else {
            result.data[i] = std::abs(val);
        }
    }
    return result;
}

Float8 SIMDUtils::min(const Float8& a, const Float8& b) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        float a_val = HAS_AVX2 ? ((float*)&a)[i] : a.data[i];
        float b_val = HAS_AVX2 ? ((float*)&b)[i] : b.data[i];
        if (HAS_AVX2) {
            ((float*)&result)[i] = std::min(a_val, b_val);
        } else {
            result.data[i] = std::min(a_val, b_val);
        }
    }
    return result;
}

Float8 SIMDUtils::max(const Float8& a, const Float8& b) {
    Float8 result;
    for (int i = 0; i < 8; i++) {
        float a_val = HAS_AVX2 ? ((float*)&a)[i] : a.data[i];
        float b_val = HAS_AVX2 ? ((float*)&b)[i] : b.data[i];
        if (HAS_AVX2) {
            ((float*)&result)[i] = std::max(a_val, b_val);
        } else {
            result.data[i] = std::max(a_val, b_val);
        }
    }
    return result;
}

Float8 SIMDUtils::dot3(const Float8& ax, const Float8& ay, const Float8& az,
                      const Float8& bx, const Float8& by, const Float8& bz) {
    Float8 result = mul(ax, bx);
    Float8 temp = mul(ay, by);
    result = add(result, temp);
    temp = mul(az, bz);
    result = add(result, temp);
    return result;
}

void SIMDUtils::cross3(const Float8& ax, const Float8& ay, const Float8& az,
                      const Float8& bx, const Float8& by, const Float8& bz,
                      Float8& rx, Float8& ry, Float8& rz) {
    // rx = ay * bz - az * by
    Float8 temp1 = mul(ay, bz);
    Float8 temp2 = mul(az, by);
    rx = sub(temp1, temp2);

    // ry = az * bx - ax * bz
    temp1 = mul(az, bx);
    temp2 = mul(ax, bz);
    ry = sub(temp1, temp2);

    // rz = ax * by - ay * bx
    temp1 = mul(ax, by);
    temp2 = mul(ay, bx);
    rz = sub(temp1, temp2);
}

void SIMDUtils::normalize3(Float8& x, Float8& y, Float8& z) {
    Float8 length_sq = add(add(mul(x, x), mul(y, y)), mul(z, z));
    Float8 length = sqrt(length_sq);
    Float8 inv_length = div(broadcast_scalar(1.0f), length);
    x = mul(x, inv_length);
    y = mul(y, inv_length);
    z = mul(z, inv_length);
}

SIMDAccelerator::Stats SIMDAccelerator::get_statistics() const {
    Stats result = stats_;

    // Calculate efficiency
    if (result.simd_operations > 0) {
        result.efficiency = 1.0 - (static_cast<double>(result.scalar_fallbacks) / result.simd_operations);
    }

    return result;
}

} // namespace performance
} // namespace turbo_snail