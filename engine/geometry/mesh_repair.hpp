/**
 * @file mesh_repair.hpp
 * @brief Mesh repair and validation algorithms
 *
 * This module provides comprehensive mesh repair capabilities including
 * validation, hole filling, manifold repair, and optimization.
 */

#pragma once

#include "geometry_types.hpp"
#include "connected_mesh.hpp"
#include <vector>
#include <memory>
#include <functional>
#include <optional>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Mesh validation result with detailed analysis
 */
struct MeshValidationResult {
    bool is_valid = false;
    bool is_watertight = false;
    bool is_manifold = false;
    bool has_self_intersections = false;
    bool has_degenerate_triangles = false;
    bool has_non_manifold_edges = false;
    bool has_holes = false;
    bool has_inconsistent_normals = false;
    bool has_duplicate_faces = false;
    bool has_isolated_vertices = false;

    // Statistics
    size_t triangle_count = 0;
    size_t vertex_count = 0;
    size_t edge_count = 0;
    size_t boundary_edge_count = 0;
    size_t non_manifold_edge_count = 0;
    size_t degenerate_triangle_count = 0;
    size_t self_intersection_count = 0;
    size_t hole_count = 0;
    size_t isolated_vertex_count = 0;

    // Quality metrics
    float mesh_quality_score = 0.0f;  // 0.0 = poor, 1.0 = excellent
    float volume = 0.0f;
    float surface_area = 0.0f;
    float average_triangle_area = 0.0f;
    float minimum_triangle_area = 0.0f;
    float maximum_triangle_area = 0.0f;

    std::vector<std::string> issues;
    std::vector<std::string> warnings;
    std::vector<size_t> problematic_triangles;
    std::vector<size_t> problematic_vertices;
    std::vector<size_t> problematic_edges;

    MeshValidationResult() = default;
};

/**
 * @brief Mesh repair operation result
 */
struct MeshRepairResult {
    bool success = false;
    std::string error_message;
    double repair_time_ms = 0.0f;

    // Repair statistics
    size_t holes_filled = 0;
    size_t degenerate_triangles_removed = 0;
    size_t vertices_merged = 0;
    size_t non_manifold_edges_fixed = 0;
    size_t self_intersections_resolved = 0;
    size_t duplicate_faces_removed = 0;
    size_t isolated_vertices_removed = 0;
    size_t normals_fixed = 0;
    size_t triangles_added = 0;
    size_t triangles_removed = 0;

    // Quality improvement
    float quality_improvement = 0.0f;
    float initial_quality = 0.0f;
    float final_quality = 0.0f;

    MeshRepairResult() = default;
};

/**
 * @brief Mesh repair options
 */
struct MeshRepairOptions {
    bool fill_holes = true;
    bool remove_degenerate_triangles = true;
    bool remove_duplicate_faces = true;
    bool remove_isolated_vertices = true;
    bool fix_non_manifold_edges = true;
    bool fix_inconsistent_normals = true;
    bool resolve_self_intersections = false;  // Computationally expensive
    bool merge_nearby_vertices = true;
    bool preserve_features = true;
    bool aggressive_repair = false;

    // Repair parameters
    double hole_filling_max_size = 10.0;      // Maximum hole size to fill (mm)
    double vertex_merge_tolerance = 0.001;     // Vertex merging tolerance (mm)
    double minimum_triangle_area = 1e-10;     // Minimum valid triangle area
    double maximum_triangle_area = 1000.0;    // Maximum valid triangle area
    int self_intersection_iterations = 3;      // Self-intersection resolution iterations

    MeshRepairOptions() = default;
};

/**
 * @brief Advanced mesh repair and validation system
 */
class MeshRepair {
public:
    /**
     * @brief Constructor
     */
    MeshRepair() = default;

    /**
     * @brief Validate mesh integrity and quality
     * @param mesh The mesh to validate
     * @param use_connected_mesh Use connected mesh for detailed analysis
     * @return Validation result
     */
    MeshValidationResult validate_mesh(const Mesh& mesh, bool use_connected_mesh = true);

    /**
     * @brief Repair mesh using specified options
     * @param mesh The mesh to repair (modified in-place)
     * @param options Repair options
     * @param progress_callback Optional progress callback
     * @return Repair result
     */
    MeshRepairResult repair_mesh(Mesh& mesh, const MeshRepairOptions& options = MeshRepairOptions{},
                                std::function<void(float)> progress_callback = nullptr);

    /**
     * @brief Quick mesh validation (performance optimized)
     * @param mesh The mesh to validate
     * @return Basic validation result
     */
    bool quick_validate(const Mesh& mesh);

    /**
     * @brief Make mesh watertight (fill all holes)
     * @param mesh The mesh to repair (modified in-place)
     * @param max_hole_size Maximum hole size to fill
     * @return Number of holes filled
     */
    size_t make_watertight(Mesh& mesh, double max_hole_size = 10.0);

    /**
     * @brief Remove degenerate triangles
     * @param mesh The mesh to repair (modified in-place)
     * @param min_area Minimum triangle area threshold
     * @return Number of triangles removed
     */
    size_t remove_degenerate_triangles(Mesh& mesh, double min_area = 1e-10);

    /**
     * @brief Merge nearby vertices
     * @param mesh The mesh to repair (modified in-place)
     * @param tolerance Merging tolerance
     * @return Number of vertices merged
     */
    size_t merge_nearby_vertices(Mesh& mesh, double tolerance = 0.001);

    /**
     * @brief Fix inconsistent face normals
     * @param mesh The mesh to repair (modified in-place)
     * @return Number of normals fixed
     */
    size_t fix_normals(Mesh& mesh);

    /**
     * @brief Remove isolated vertices
     * @param mesh The mesh to repair (modified in-place)
     * @return Number of vertices removed
     */
    size_t remove_isolated_vertices(Mesh& mesh);

    /**
     * @brief Remove duplicate faces
     * @param mesh The mesh to repair (modified in-place)
     * @return Number of faces removed
     */
    size_t remove_duplicate_faces(Mesh& mesh);

    /**
     * @brief Detect and fix self-intersections
     * @param mesh The mesh to repair (modified in-place)
     * @param iterations Number of resolution iterations
     * @return Number of intersections resolved
     */
    size_t fix_self_intersections(Mesh& mesh, int iterations = 3);

    /**
     * @brief Calculate mesh quality score
     * @param mesh The mesh to analyze
     * @return Quality score (0.0 = poor, 1.0 = excellent)
     */
    float calculate_quality_score(const Mesh& mesh);

    /**
     * @brief Generate repair report
     * @param validation_result Validation result
     * @param repair_result Repair result
     * @return Formatted report string
     */
    std::string generate_report(const MeshValidationResult& validation_result,
                               const MeshRepairResult& repair_result);

    /**
     * @brief Get recommended repair options based on validation
     * @param validation_result Validation result
     * @return Recommended repair options
     */
    static MeshRepairOptions get_recommended_options(const MeshValidationResult& validation_result);

private:
    // Internal validation methods
    void validate_topology(const Mesh& mesh, MeshValidationResult& result);
    void validate_geometry(const Mesh& mesh, MeshValidationResult& result);
    void validate_quality(const Mesh& mesh, MeshValidationResult& result);
    void detect_problems(const ConnectedMesh& connected_mesh, MeshValidationResult& result);

    // Internal repair methods
    void repair_topology(Mesh& mesh, const MeshRepairOptions& options, MeshRepairResult& result);
    void repair_geometry(Mesh& mesh, const MeshRepairOptions& options, MeshRepairResult& result);
    void repair_quality(Mesh& mesh, const MeshRepairOptions& options, MeshRepairResult& result);

    // Specific repair algorithms
    std::vector<std::vector<size_t>> find_holes(const ConnectedMesh& connected_mesh) const;
    bool fill_hole(Mesh& mesh, const std::vector<size_t>& hole_boundary, double max_hole_size);
    std::vector<std::pair<size_t, size_t>> find_self_intersections(const Mesh& mesh) const;
    bool resolve_intersection(Mesh& mesh, const std::pair<size_t, size_t>& intersecting_faces);

    // Utility methods
    bool is_triangle_degenerate(const Triangle& triangle, double min_area = 1e-10) const;
    bool are_triangles_duplicate(const Triangle& t1, const Triangle& t2, double tolerance = 1e-10) const;
    bool is_vertex_isolated(const Mesh& mesh, size_t vertex_index) const;
    double calculate_triangle_quality(const Triangle& triangle) const;

    // Progress reporting
    void report_progress(float progress, std::function<void(float)>& callback) const;
};

/**
 * @brief Specialized mesh repair operations
 */
class MeshOptimizer {
public:
    /**
     * @brief Optimization options
     */
    struct Options {
        bool simplify_mesh = false;
        bool smooth_mesh = false;
        bool remesh_uniform = false;
        bool preserve_boundaries = true;
        bool preserve_features = true;

        // Simplification parameters
        size_t target_triangle_count = 10000;
        double maximum_error = 0.1;  // mm

        // Smoothing parameters
        int smoothing_iterations = 3;
        double smoothing_factor = 0.5;

        // Remeshing parameters
        double target_edge_length = 1.0;  // mm
        double feature_angle = 30.0;     // degrees

        Options() = default;
    };

    /**
     * @brief Optimize mesh according to options
     * @param mesh The mesh to optimize (modified in-place)
     * @param options Optimization options
     * @param progress_callback Optional progress callback
     * @return Optimization success
     */
    bool optimize_mesh(Mesh& mesh, const Options& options = Options{},
                       std::function<void(float)> progress_callback = nullptr);

private:
    void simplify_mesh(Mesh& mesh, size_t target_count, double max_error);
    void smooth_mesh(Mesh& mesh, int iterations, double factor);
    void remesh_uniform(Mesh& mesh, double edge_length);
};

} // namespace geometry
} // namespace turbo_snail