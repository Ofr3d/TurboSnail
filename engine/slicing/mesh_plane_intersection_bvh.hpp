/**
 * @file mesh_plane_intersection_bvh.hpp
 * @brief BVH-accelerated mesh-plane intersection algorithm
 *
 * Enhanced version of mesh-plane intersection using Bounding Volume Hierarchy
 * for O(log n) spatial queries instead of O(n) linear search.
 */

#pragma once

#include "mesh_plane_intersection.hpp"
#include "../../core/spatial/bvh.hpp"
#include "../../core/spatial/bvh_accessors.hpp"

namespace turbo_snail {
namespace geometry {

/**
 * @brief BVH-accelerated mesh-plane intersection engine
 *
 * Provides significant performance improvements for large meshes by using
 * spatial indexing to reduce the number of triangle-plane intersection tests.
 */
class BVHMeshPlaneIntersector : public MeshPlaneIntersector {
public:
    /**
     * @brief Constructor
     */
    BVHMeshPlaneIntersector();

    /**
     * @brief Destructor
     */
    ~BVHMeshPlaneIntersector();

    /**
     * @brief Build BVH spatial index for the mesh
     * @param mesh Input mesh to index
     * @param force_rebuild Force rebuild even if already built
     * @return true if successful, false otherwise
     */
    bool build_bvh_index(const Mesh& mesh, bool force_rebuild = false);

    /**
     * @brief Enhanced mesh intersection with BVH acceleration
     * @param mesh Input mesh to slice
     * @param z_height Z coordinate of cutting plane
     * @param params Intersection parameters
     * @return Complete intersection result with contours
     */
    SliceIntersectionResult intersect_mesh_bvh(const Mesh& mesh,
                                              double z_height,
                                              const IntersectionParameters& params = IntersectionParameters{});

    /**
     * @brief Enhanced mesh intersection with arbitrary plane using BVH
     * @param mesh Input mesh to slice
     * @param plane_point Point on the plane
     * @param plane_normal Normal vector of the plane
     * @param params Intersection parameters
     * @return Complete intersection result with contours
     */
    SliceIntersectionResult intersect_mesh_with_plane_bvh(const Mesh& mesh,
                                                           const Point3D& plane_point,
                                                           const Point3D& plane_normal,
                                                           const IntersectionParameters& params = IntersectionParameters{});

    /**
     * @brief Get BVH statistics
     * @return String with BVH performance statistics
     */
    std::string get_bvh_statistics() const;

    /**
     * @brief Check if BVH index is built and valid
     * @return true if built, false otherwise
     */
    bool is_bvh_built() const;

    /**
     * @brief Clear BVH index and free memory
     */
    void clear_bvh_index();

    /**
     * @brief Get performance comparison metrics
     * @return String comparing BVH vs linear search performance
     */
    std::string get_performance_comparison() const;

private:
    // BVH acceleration structures
    std::unique_ptr<MeshSpatialIndex> mesh_spatial_index_;
    std::unique_ptr<BVH<geometry::Triangle>> triangle_bvh_;
    std::unique_ptr<TriangleBVHAccessor> triangle_accessor_;

    // Performance tracking
    mutable struct PerformanceMetrics {
        size_t bvh_queries = 0;
        size_t linear_checks_avoided = 0;
        double bvh_build_time = 0.0;
        double bvh_query_time = 0.0;
        double linear_search_time_saved = 0.0;
        size_t triangles_tested_bvh = 0;
        size_t triangles_tested_linear = 0;
    } metrics_;

    // BVH-specific intersection methods
    std::vector<int> get_triangles_near_plane_bvh(double z_height, double tolerance) const;
    std::vector<int> get_triangles_intersecting_plane_bvh(const Point3D& plane_point,
                                                           const Point3D& plane_normal,
                                                           double tolerance) const;

    // Enhanced processing with BVH
    void process_triangles_bvh(const Mesh& mesh,
                              const Point3D& plane_point,
                              const Point3D& plane_normal,
                              const IntersectionParameters& params,
                              std::vector<TrianglePlaneIntersection>& results);

    // BVH query optimization
    AABB create_query_bounds(const Point3D& plane_point,
                            const Point3D& plane_normal,
                            double tolerance) const;

    AABB create_z_query_bounds(double z_height, double tolerance) const;

    // Statistics and debugging
    void update_performance_metrics(const std::vector<int>& candidate_triangles,
                                   size_t total_triangles,
                                   double query_time);

    std::string format_performance_metrics() const;

    // Cache management
    void invalidate_bvh_cache();
    bool is_cache_valid(const Mesh& mesh) const;

    // Last processed mesh for cache validation
    struct MeshHash {
        size_t triangle_count = 0;
        double bounds_hash = 0.0;
    } last_mesh_hash_;
};

/**
 * @brief High-level BVH-accelerated slicing functions
 */

/**
 * @brief Fast mesh slicing at Z height using BVH
 * @param mesh Mesh to slice
 * @param z_height Z coordinate of slice
 * @param use_bvh Whether to use BVH acceleration
 * @return Vector of contour polygons
 */
Polygons slice_mesh_at_z_bvh(const Mesh& mesh, double z_height, bool use_bvh = true);

/**
 * @brief Fast batch slicing using BVH with progressive optimization
 * @param mesh Mesh to slice
 * @param z_heights Vector of Z coordinates to slice at
 * @param use_bvh Whether to use BVH acceleration
 * @return Vector of polygon vectors (one per slice)
 */
std::vector<Polygons> slice_mesh_at_heights_bvh(const Mesh& mesh,
                                                const std::vector<double>& z_heights,
                                                bool use_bvh = true);

/**
 * @brief Optimized cross-section area calculation using BVH
 * @param mesh Mesh to analyze
 * @param z_height Z coordinate of slice
 * @param use_bvh Whether to use BVH acceleration
 * @return Total cross-sectional area
 */
double get_cross_section_area_bvh(const Mesh& mesh, double z_height, bool use_bvh = true);

/**
 * @brief BVH-accelerated optimal slicing direction analysis
 * @param mesh Mesh to analyze
 * @param sample_points Number of sample points to test
 * @return Optimal plane normal vector
 */
Point3D find_optimal_slice_direction_bvh(const Mesh& mesh, int sample_points = 100);

/**
 * @brief Performance benchmark for BVH vs linear intersection
 * @param mesh Test mesh
 * @param test_heights Vector of Z heights to test
 * @return Benchmark results as formatted string
 */
std::string benchmark_intersection_methods(const Mesh& mesh,
                                           const std::vector<double>& test_heights);

} // namespace geometry
} // namespace turbo_snail