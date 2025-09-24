/**
 * @file enhanced_triangle_intersection.hpp
 * @brief Enhanced triangle-triangle intersection algorithms with robust numerical handling
 *
 * This module provides production-quality triangle-triangle intersection algorithms
 * using the separating axis theorem with comprehensive edge cases and numerical stability.
 */

#pragma once

#include "geometry_types.hpp"
#include "geometry_queries.hpp"
#include <vector>
#include <array>
#include <optional>
#include <limits>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Triangle-triangle intersection result with detailed information
 */
struct TriangleTriangleIntersection {
    bool intersects = false;
    bool coplanar = false;
    bool edge_intersection = false;
    bool vertex_containment = false;

    // Intersection geometry
    std::vector<Point3D> intersection_points;
    std::vector<LineSegment3D> intersection_segments;

    // Contact information
    Point3D contact_point;
    Vector3D contact_normal;
    double penetration_depth = 0.0;

    // Performance metrics
    double computation_time_ms = 0.0;
    size_t separating_axes_tested = 0;

    TriangleTriangleIntersection() = default;
};

/**
 * @brief Edge-edge intersection result
 */
struct EdgeEdgeIntersection {
    bool intersects = false;
    Point3D intersection_point;
    double parameter_s = 0.0;  // Parameter on first edge [0,1]
    double parameter_t = 0.0;  // Parameter on second edge [0,1]
    Vector3D normal;

    EdgeEdgeIntersection() = default;
};

/**
 * @brief Enhanced triangle-triangle intersection using separating axis theorem
 */
class EnhancedTriangleIntersection {
public:
    /**
     * @brief Intersection method selection
     */
    enum class Method {
        SEPARATING_AXIS,      // Full separating axis theorem (most accurate)
        FAST_APPROXIMATION,   // Fast approximation (good for culling)
        HYBRID               // Adaptive method selection
    };

    /**
     * @brief Intersection parameters
     */
    struct Parameters {
        Method method = Method::HYBRID;
        double tolerance = 1e-10;
        bool compute_contact_info = true;
        bool compute_intersection_geometry = true;
        bool enable_coplanar_handling = true;
        bool enable_edge_tests = true;
        bool enable_vertex_tests = true;

        Parameters() = default;
    };

    /**
     * @brief Check if two triangles intersect
     * @param tri1 First triangle
     * @param tri2 Second triangle
     * @param params Intersection parameters
     * @return Detailed intersection result
     */
    static TriangleTriangleIntersection intersect_triangles(
        const Triangle& tri1,
        const Triangle& tri2,
        const Parameters& params = Parameters{});

    /**
     * @brief Fast intersection test (boolean only)
     * @param tri1 First triangle
     * @param tri2 Second triangle
     * @param tolerance Numerical tolerance
     * @return True if triangles intersect
     */
    static bool fast_intersection_test(
        const Triangle& tri1,
        const Triangle& tri2,
        double tolerance = 1e-10);

    /**
     * @brief Check if triangles are coplanar
     * @param tri1 First triangle
     * @param tri2 Second triangle
     * @param tolerance Coplanarity tolerance
     * @return True if triangles are coplanar
     */
    static bool are_triangles_coplanar(
        const Triangle& tri1,
        const Triangle& tri2,
        double tolerance = 1e-10);

    /**
     * @brief Compute intersection of two coplanar triangles
     * @param tri1 First triangle
     * @param tri2 Second triangle
     * @param tolerance Numerical tolerance
     * @return Intersection result
     */
    static TriangleTriangleIntersection intersect_coplanar_triangles(
        const Triangle& tri1,
        const Triangle& tri2,
        double tolerance = 1e-10);

    /**
     * @brief Find all edge-edge intersections between two triangles
     * @param tri1 First triangle
     * @param tri2 Second triangle
     * @param tolerance Numerical tolerance
     * @return List of edge-edge intersections
     */
    static std::vector<EdgeEdgeIntersection> find_edge_intersections(
        const Triangle& tri1,
        const Triangle& tri2,
        double tolerance = 1e-10);

    /**
     * @brief Check if a point is inside a triangle (robust version)
     * @param point Point to test
     * @param triangle Triangle
     * @param tolerance Numerical tolerance
     * @return True if point is inside triangle
     */
    static bool robust_point_in_triangle(
        const Point3D& point,
        const Triangle& triangle,
        double tolerance = 1e-10);

    /**
     * @brief Compute separating axis for edge-edge test
     * @param edge1_start First edge start
     * @param edge1_end First edge end
     * @param edge2_start Second edge start
     * @param edge2_end Second edge end
     * @return Separating axis (normalized)
     */
    static Vector3D compute_separating_axis(
        const Point3D& edge1_start,
        const Point3D& edge1_end,
        const Point3D& edge2_start,
        const Point3D& edge2_end);

    /**
     * @brief Project triangle onto axis and get interval
     * @param triangle Triangle to project
     * @param axis Projection axis (normalized)
     * @return [min, max] interval on axis
     */
    static std::pair<double, double> project_triangle_onto_axis(
        const Triangle& triangle,
        const Vector3D& axis);

    /**
     * @brief Check if two intervals overlap
     * @param interval1 First interval [min1, max1]
     * @param interval2 Second interval [min2, max2]
     * @param tolerance Numerical tolerance
     * @return True if intervals overlap
     */
    static bool intervals_overlap(
        const std::pair<double, double>& interval1,
        const std::pair<double, double>& interval2,
        double tolerance = 1e-10);

    /**
     * @brief Compute edge-edge intersection point
     * @param edge1_start First edge start
     * @param edge1_end First edge end
     * @param edge2_start Second edge start
     * @param edge2_end Second edge end
     * @param tolerance Numerical tolerance
     * @return Intersection result
     */
    static EdgeEdgeIntersection compute_edge_intersection(
        const Point3D& edge1_start,
        const Point3D& edge1_end,
        const Point3D& edge2_start,
        const Point3D& edge2_end,
        double tolerance = 1e-10);

private:
    // Separating axis theorem implementation
    static bool separating_axis_test(
        const Triangle& tri1,
        const Triangle& tri2,
        double tolerance);

    // Face plane tests
    static bool face_plane_separation_test(
        const Triangle& tri1,
        const Triangle& tri2,
        double tolerance);

    // Edge-edge tests
    static bool edge_edge_separation_test(
        const Triangle& tri1,
        const Triangle& tri2,
        double tolerance);

    // Vertex containment tests
    static bool vertex_containment_test(
        const Triangle& tri1,
        const Triangle& tri2,
        double tolerance);

    // Compute contact information
    static void compute_contact_info(
        const Triangle& tri1,
        const Triangle& tri2,
        TriangleTriangleIntersection& result,
        double tolerance);

    // Compute intersection geometry
    static void compute_intersection_geometry(
        const Triangle& tri1,
        const Triangle& tri2,
        TriangleTriangleIntersection& result,
        double tolerance);

    // Utility functions
    static bool is_point_on_edge(
        const Point3D& point,
        const Point3D& edge_start,
        const Point3D& edge_end,
        double tolerance);

    static bool are_edges_parallel(
        const Point3D& edge1_start,
        const Point3D& edge1_end,
        const Point3D& edge2_start,
        const Point3D& edge2_end,
        double tolerance);

    static Vector3D compute_edge_normal(
        const Point3D& edge_start,
        const Point3D& edge_end,
        const Vector3D& reference_normal);
};

/**
 * @brief Batch triangle intersection processor for performance optimization
 */
class BatchTriangleIntersection {
public:
    /**
     * @brief Batch intersection parameters
     */
    struct BatchParameters {
        size_t batch_size = 1000;
        bool use_parallel_processing = true;
        bool early_rejection = true;
        double early_rejection_tolerance = 1e-6;
        EnhancedTriangleIntersection::Method method = EnhancedTriangleIntersection::Method::HYBRID;

        BatchParameters() = default;
    };

    /**
     * @brief Batch intersection result
     */
    struct BatchResult {
        std::vector<TriangleTriangleIntersection> intersections;
        size_t total_pairs_tested = 0;
        size_t intersections_found = 0;
        double total_time_ms = 0.0;
        double average_time_per_pair_ms = 0.0;

        BatchResult() = default;
    };

    /**
     * @brief Process batch of triangle intersections
     * @param mesh1 First mesh
     * @param mesh2 Second mesh
     * @param params Batch parameters
     * @return Batch intersection result
     */
    static BatchResult process_batch_intersections(
        const Mesh& mesh1,
        const Mesh& mesh2,
        const BatchParameters& params = BatchParameters{});

    /**
     * @brief Find all intersecting triangle pairs
     * @param mesh1 First mesh
     * @param mesh2 Second mesh
     * @param params Batch parameters
     * @return List of intersecting triangle pairs [tri1_idx, tri2_idx]
     */
    static std::vector<std::pair<size_t, size_t>> find_intersecting_pairs(
        const Mesh& mesh1,
        const Mesh& mesh2,
        const BatchParameters& params = BatchParameters{});

private:
    // Spatial partitioning for batch processing
    static void spatial_partitioning_batch_process(
        const Mesh& mesh1,
        const Mesh& mesh2,
        BatchResult& result,
        const BatchParameters& params);

    // Parallel processing implementation
    static void parallel_batch_process(
        const Mesh& mesh1,
        const Mesh& mesh2,
        BatchResult& result,
        const BatchParameters& params);

    // Early rejection using bounding boxes
    static bool early_rejection_test(
        const Triangle& tri1,
        const Triangle& tri2,
        double tolerance);
};

} // namespace geometry
} // namespace turbo_snail