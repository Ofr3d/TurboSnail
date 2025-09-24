/**
 * @file mesh_plane_intersection.hpp
 * @brief Real Mesh-Plane Intersection Algorithm
 * 
 * Implementation of precise mesh-plane intersection for layer slicing.
 * Replaces placeholder algorithms with actual geometric intersection calculations.
 * 
 * Key Features:
 * - Triangle-plane intersection using parametric line equations
 * - Robust handling of edge cases (coplanar triangles, grazing intersections)
 * - Contour extraction and polygon assembly from intersection segments
 * - Topological sorting for proper polygon ordering
 * - Optimization for large meshes with spatial acceleration
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "spatial_layer_index.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Result of triangle-plane intersection
 */
struct TrianglePlaneIntersection {
    bool intersects = false;
    LineSegment2D intersection_segment;
    int triangle_id = -1;
    
    // Intersection details
    enum IntersectionType {
        NO_INTERSECTION,
        SEGMENT,           // Normal case - line segment
        POINT,            // Tangent intersection at single point
        COPLANAR          // Triangle lies in plane
    };
    
    IntersectionType type = NO_INTERSECTION;
    Point2D intersection_point;  // For POINT type
    Polygon coplanar_polygon;    // For COPLANAR type
};

/**
 * @brief Parameters for mesh-plane intersection
 */
struct IntersectionParameters {
    double tolerance = 1e-9;          // Geometric tolerance for comparisons
    double z_height = 0.0;            // Z-height of cutting plane
    bool include_coplanar = true;     // Include coplanar triangles in result
    bool merge_collinear = true;      // Merge collinear segments
    double collinear_tolerance = 1e-6; // Tolerance for collinear detection
    
    // Performance options
    bool use_spatial_acceleration = true;  // Use spatial partitioning
    int spatial_grid_size = 64;           // Grid resolution for acceleration
    bool parallel_processing = true;       // Multi-threaded processing
    int max_threads = 8;
    
    // Quality options
    bool validate_intersections = true;    // Verify intersection results
    bool fix_intersection_gaps = true;     // Repair small gaps between segments
    double gap_fill_tolerance = 0.01;     // Maximum gap to fill (mm)
};

/**
 * @brief Complete slice layer result
 */
struct SliceIntersectionResult {
    std::vector<TrianglePlaneIntersection> triangle_intersections;
    std::vector<LineSegment2D> intersection_segments;
    Polygons extracted_contours;
    
    // Statistics
    int triangles_processed = 0;
    int intersections_found = 0;
    int coplanar_triangles = 0;
    int contours_extracted = 0;
    
    // Quality metrics
    double total_contour_length = 0.0;
    double average_segment_length = 0.0;
    int gap_repairs_made = 0;
    
    // Performance metrics
    double intersection_time = 0.0;
    double contour_extraction_time = 0.0;
    double total_processing_time = 0.0;
};

/**
 * @brief Real Mesh-Plane Intersection Engine
 * 
 * Performs precise geometric intersection between 3D mesh and cutting plane.
 * Handles all edge cases robustly and provides optimized performance for
 * large meshes through spatial acceleration structures.
 */
class MeshPlaneIntersector {
public:
    /**
     * @brief Constructor
     */
    MeshPlaneIntersector();
    
    /**
     * @brief Destructor
     */
    ~MeshPlaneIntersector();
    
    /**
     * @brief Intersect mesh with horizontal plane at given Z height
     * @param mesh Input mesh to slice
     * @param z_height Z coordinate of cutting plane
     * @param params Intersection parameters
     * @return Complete intersection result with contours
     */
    SliceIntersectionResult intersect_mesh(const Mesh& mesh, 
                                          double z_height,
                                          const IntersectionParameters& params = IntersectionParameters{});
    
    /**
     * @brief Intersect mesh with arbitrary plane
     * @param mesh Input mesh to slice
     * @param plane_point Point on the plane
     * @param plane_normal Normal vector of the plane
     * @param params Intersection parameters
     * @return Complete intersection result with contours
     */
    SliceIntersectionResult intersect_mesh_with_plane(const Mesh& mesh,
                                                      const Point3D& plane_point,
                                                      const Point3D& plane_normal,
                                                      const IntersectionParameters& params = IntersectionParameters{});
    
    /**
     * @brief Set progress callback for long operations
     * @param callback Function called with progress (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

    /**
     * @brief Build spatial acceleration structure (PUBLIC for optimization)
     * @param mesh Input mesh to build index for
     * @param params Parameters for spatial indexing
     */
    void build_spatial_index(const Mesh& mesh, const IntersectionParameters& params);

private:
    // Core intersection algorithms
    TrianglePlaneIntersection intersect_triangle_with_plane(const Triangle& triangle,
                                                           int triangle_id,
                                                           const Point3D& plane_point,
                                                           const Point3D& plane_normal,
                                                           const IntersectionParameters& params);
    
    TrianglePlaneIntersection intersect_triangle_with_z_plane(const Triangle& triangle,
                                                             int triangle_id,
                                                             double z_height,
                                                             const IntersectionParameters& params);
    
    // Geometric primitives
    bool point_on_plane_side(const Point3D& point, const Point3D& plane_point, 
                            const Point3D& plane_normal, double tolerance);
    double point_plane_distance(const Point3D& point, const Point3D& plane_point,
                               const Point3D& plane_normal);
    Point3D intersect_line_with_plane(const Point3D& line_start, const Point3D& line_end,
                                     const Point3D& plane_point, const Point3D& plane_normal);
    
    // Edge case handling
    bool is_triangle_coplanar(const Triangle& triangle, const Point3D& plane_point,
                             const Point3D& plane_normal, double tolerance);
    Point2D project_point_to_plane(const Point3D& point, const Point3D& plane_point,
                                  const Point3D& plane_normal);
    Polygon project_triangle_to_plane(const Triangle& triangle, const Point3D& plane_point,
                                     const Point3D& plane_normal);
    
    // Contour extraction
    Polygons extract_contours_from_segments(const std::vector<LineSegment2D>& segments,
                                           const IntersectionParameters& params);
    std::vector<std::vector<int>> build_segment_graph(const std::vector<LineSegment2D>& segments,
                                                     double tolerance);
    Polygon trace_contour_from_graph(const std::vector<std::vector<int>>& graph,
                                    const std::vector<LineSegment2D>& segments,
                                    int start_segment,
                                    std::vector<bool>& used_segments);
    
    // Segment processing
    void merge_collinear_segments(std::vector<LineSegment2D>& segments, double tolerance);
    void fix_segment_gaps(std::vector<LineSegment2D>& segments, double tolerance);
    bool segments_are_collinear(const LineSegment2D& seg1, const LineSegment2D& seg2, double tolerance);
    LineSegment2D merge_segments(const LineSegment2D& seg1, const LineSegment2D& seg2);
    
    // Enhanced spatial acceleration with layer indexing
    std::vector<int> get_triangles_near_plane(double z_height, double tolerance);
    void clear_spatial_index();

    // NEW: Spatial layer indexing for O(1) queries
    std::unique_ptr<SpatialLayerIndex> layer_index_;
    std::unique_ptr<EarlyRejectionFilter> early_rejection_filter_;

    // Legacy spatial grid (kept for compatibility)
    struct SpatialCell {
        std::vector<int> triangle_indices;
        double min_z, max_z;
    };

    std::vector<std::vector<std::vector<SpatialCell>>> spatial_grid_;
    int grid_width_ = 0, grid_height_ = 0, grid_depth_ = 0;
    double cell_size_ = 1.0;
    Point3D grid_origin_;
    bool spatial_index_built_ = false;
    
    // Validation and quality control
    bool validate_intersection_result(const TrianglePlaneIntersection& result,
                                     const Triangle& triangle,
                                     const IntersectionParameters& params);
    void validate_contours(Polygons& contours);
    void remove_degenerate_contours(Polygons& contours, double min_area = 1e-6);
    
    // Progress tracking
    std::function<void(double)> progress_callback_;
    void update_progress(double progress);
    
    // Performance optimization
    struct IntersectionCache {
        std::unordered_map<int, TrianglePlaneIntersection> triangle_cache;
        double cached_z_height = -std::numeric_limits<double>::max();
        bool cache_valid = false;
    };
    
    IntersectionCache cache_;
    void clear_cache();
    
    // Thread management for parallel processing
    void process_triangles_parallel(const Mesh& mesh,
                                   const Point3D& plane_point,
                                   const Point3D& plane_normal,
                                   const IntersectionParameters& params,
                                   std::vector<TrianglePlaneIntersection>& results);
};

/**
 * @brief High-level convenience functions
 */

/**
 * @brief Simple mesh slicing at Z height
 * @param mesh Mesh to slice
 * @param z_height Z coordinate of slice
 * @return Vector of contour polygons
 */
Polygons slice_mesh_at_z(const Mesh& mesh, double z_height);

/**
 * @brief Batch slice mesh at multiple Z heights
 * @param mesh Mesh to slice
 * @param z_heights Vector of Z coordinates to slice at
 * @return Vector of polygon vectors (one per slice)
 */
std::vector<Polygons> slice_mesh_at_heights(const Mesh& mesh, 
                                           const std::vector<double>& z_heights);

/**
 * @brief Get mesh cross-section area at Z height
 * @param mesh Mesh to analyze
 * @param z_height Z coordinate of slice
 * @return Total cross-sectional area
 */
double get_cross_section_area(const Mesh& mesh, double z_height);

/**
 * @brief Find optimal slicing direction for mesh
 * @param mesh Mesh to analyze
 * @return Optimal plane normal vector
 */
Point3D find_optimal_slice_direction(const Mesh& mesh);

} // namespace geometry
} // namespace turbo_snail