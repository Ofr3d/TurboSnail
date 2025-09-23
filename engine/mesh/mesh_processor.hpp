/**
 * @file mesh_processor.hpp
 * @brief Mesh processing and manipulation utilities for TurboSnail
 *
 * This module provides comprehensive mesh processing capabilities including
 * mesh validation, repair, optimization, and transformation operations.
 */

#ifndef MESH_PROCESSOR_HPP
#define MESH_PROCESSOR_HPP

#include "../geometry/geometry_types.hpp"
#include "../threading/parallel_processing.hpp"
#include <vector>
#include <memory>
#include <functional>

namespace turbo_snail {
namespace mesh {

/**
 * @brief Mesh validation results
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

    size_t triangle_count = 0;
    size_t vertex_count = 0;
    size_t edge_count = 0;

    float mesh_quality_score = 0.0f;
    std::vector<std::string> issues;
    std::vector<std::string> warnings;

    // Statistics
    size_t degenerate_triangle_count = 0;
    size_t non_manifold_edge_count = 0;
    size_t hole_count = 0;
    size_t self_intersection_count = 0;
    size_t inconsistent_normal_count = 0;

    MeshValidationResult() = default;
};

/**
 * @brief Mesh repair statistics
 */
struct MeshRepairStats {
    bool success = false;
    double repair_time_ms = 0.0f;

    size_t holes_filled = 0;
    size_t degenerate_triangles_removed = 0;
    size_t vertices_merged = 0;
    size_t non_manifold_edges_fixed = 0;
    size_t self_intersections_resolved = 0;
    size_t triangles_added = 0;
    size_t triangles_removed = 0;
    size_t normals_fixed = 0;

    MeshRepairStats() = default;
};

/**
 * @brief Mesh quality assessment
 */
struct MeshQualityAssessment {
    bool is_printable = false;
    float structural_integrity = 0.0f;
    float surface_quality = 0.0f;
    float wall_thickness_score = 0.0f;
    float overhang_risk = 0.0f;
    float printability_score = 0.0f;

    bool has_thin_walls = false;
    bool has_overhangs = false;
    bool needs_supports = false;
    bool has_small_features = false;
    bool has_high_curvature = false;

    std::vector<std::string> recommendations;
    std::vector<std::string> critical_issues;

    MeshQualityAssessment() = default;
};

/**
 * @brief Mesh transformation options
 */
struct MeshTransformOptions {
    bool center_mesh = false;
    bool scale_to_bounds = false;
    float target_size = 100.0f; // mm
    bool flip_normals = false;
    bool unify_vertices = false;
    bool remove_duplicates = false;
    float merge_tolerance = 0.001f; // mm

    MeshTransformOptions() = default;
};

/**
 * @brief Mesh optimization options
 */
struct MeshOptimizationOptions {
    bool simplify_mesh = false;
    float target_triangle_count = 10000;
    bool preserve_boundaries = true;
    bool preserve_features = true;
    float feature_angle = 30.0f; // degrees

    bool smooth_mesh = false;
    int smoothing_iterations = 3;
    float smoothing_factor = 0.5f;

    bool remesh = false;
    float target_edge_length = 1.0f; // mm

    MeshOptimizationOptions() = default;
};

/**
 * @brief Comprehensive mesh processor
 */
class MeshProcessor {
public:
    MeshProcessor() = default;
    ~MeshProcessor() = default;

    // Main processing methods
    MeshValidationResult validate_mesh(const geometry::Mesh& mesh) const;
    MeshRepairStats repair_mesh(geometry::Mesh& mesh, const MeshValidationResult& validation) const;
    MeshQualityAssessment assess_quality(const geometry::Mesh& mesh) const;

    // Mesh transformation methods
    void transform_mesh(geometry::Mesh& mesh, const MeshTransformOptions& options) const;
    void center_mesh(geometry::Mesh& mesh) const;
    void scale_mesh(geometry::Mesh& mesh, float scale_factor) const;
    void scale_mesh_to_bounds(geometry::Mesh& mesh, float target_size) const;
    void flip_normals(geometry::Mesh& mesh) const;

    // Mesh optimization methods
    void optimize_mesh(geometry::Mesh& mesh, const MeshOptimizationOptions& options) const;
    void simplify_mesh(geometry::Mesh& mesh, size_t target_triangle_count) const;
    void smooth_mesh(geometry::Mesh& mesh, int iterations, float factor) const;
    void remesh_uniform(geometry::Mesh& mesh, float target_edge_length) const;

    // Mesh cleanup methods
    void remove_degenerate_triangles(geometry::Mesh& mesh) const;
    void remove_duplicate_vertices(geometry::Mesh& mesh, float tolerance = 0.001f) const;
    void remove_duplicate_triangles(geometry::Mesh& mesh) const;
    void fix_inconsistent_normals(geometry::Mesh& mesh) const;

    // Mesh analysis methods
    geometry::Mesh::BoundingBox calculate_bounds(const geometry::Mesh& mesh) const;
    float calculate_volume(const geometry::Mesh& mesh) const;
    float calculate_surface_area(const geometry::Mesh& mesh) const;
    std::vector<float> calculate_triangle_areas(const geometry::Mesh& mesh) const;
    std::vector<float> calculate_edge_lengths(const geometry::Mesh& mesh) const;

    // Advanced mesh operations
    bool make_watertight(geometry::Mesh& mesh) const;
    bool resolve_self_intersections(geometry::Mesh& mesh) const;
    bool fill_holes(geometry::Mesh& mesh, float max_hole_size = 10.0f) const;
    bool fix_non_manifold_edges(geometry::Mesh& mesh) const;

    // Parallel processing versions
    MeshValidationResult validate_mesh_parallel(const geometry::Mesh& mesh, size_t num_threads = 0) const;
    void optimize_mesh_parallel(geometry::Mesh& mesh, const MeshOptimizationOptions& options, size_t num_threads = 0) const;

    // Utility methods
    void print_validation_report(const MeshValidationResult& result) const;
    void print_repair_report(const MeshRepairStats& stats) const;
    void print_quality_report(const MeshQualityAssessment& assessment) const;

    // Factory methods for common operations
    static MeshTransformOptions create_center_transform_options();
    static MeshTransformOptions create_print_bed_transform_options(float bed_size = 200.0f);
    static MeshOptimizationOptions create_quality_optimization_options();
    static MeshOptimizationOptions create_performance_optimization_options();

private:
    // Internal helper methods
    bool is_triangle_degenerate(const geometry::Triangle& tri, float tolerance = 1e-6f) const;
    bool are_vertices_equal(const geometry::Point3D& v1, const geometry::Point3D& v2, float tolerance = 1e-6f) const;
    bool are_triangles_equal(const geometry::Triangle& t1, const geometry::Triangle& t2, float tolerance = 1e-6f) const;

    float calculate_triangle_area(const geometry::Triangle& tri) const;
    float calculate_edge_length(const geometry::Point3D& v1, const geometry::Point3D& v2) const;
    geometry::Point3D calculate_triangle_normal(const geometry::Triangle& tri) const;

    // Parallel processing helpers
    void validate_chunk(const geometry::Mesh& mesh, size_t start_idx, size_t end_idx, MeshValidationResult& result) const;
    void process_chunk_parallel(const geometry::Mesh& mesh, size_t start_idx, size_t end_idx,
                               std::function<void(const geometry::Triangle&)> processor) const;

    // Advanced processing algorithms
    std::vector<size_t> find_boundary_edges(const geometry::Mesh& mesh) const;
    std::vector<std::vector<size_t>> find_holes(const geometry::Mesh& mesh) const;
    std::vector<size_t> find_manifold_violations(const geometry::Mesh& mesh) const;
    std::vector<std::pair<size_t, size_t>> find_self_intersections(const geometry::Mesh& mesh) const;

    // Mesh repair algorithms
    bool fill_hole(geometry::Mesh& mesh, const std::vector<size_t>& hole_boundary) const;
    bool fix_non_manifold_edge(geometry::Mesh& mesh, size_t edge_idx) const;
    bool resolve_intersection(geometry::Mesh& mesh, const std::pair<size_t, size_t>& intersecting_tris) const;

    // Quality assessment algorithms
    float calculate_wall_thickness_score(const geometry::Mesh& mesh) const;
    float calculate_overhang_risk(const geometry::Mesh& mesh) const;
    std::vector<std::string> generate_recommendations(const MeshQualityAssessment& assessment) const;
    std::vector<std::string> identify_critical_issues(const MeshQualityAssessment& assessment) const;
};

/**
 * @brief Specialized mesh processors
 */
class MeshRepairer {
public:
    explicit MeshRepairer(const MeshValidationResult& validation);
    MeshRepairStats repair(geometry::Mesh& mesh);

    void set_repair_options(bool aggressive = false, bool preserve_features = true);

private:
    MeshValidationResult validation_;
    bool aggressive_repair_ = false;
    bool preserve_features_ = true;
};

class MeshOptimizer {
public:
    explicit MeshOptimizer(const MeshOptimizationOptions& options);
    void optimize(geometry::Mesh& mesh);

    void set_progress_callback(std::function<void(float)> callback);

private:
    MeshOptimizationOptions options_;
    std::function<void(float)> progress_callback_;
};

// Utility functions
MeshValidationResult quick_validate(const geometry::Mesh& mesh);
bool is_mesh_printable(const geometry::Mesh& mesh, float min_thickness = 0.4f);
geometry::Mesh prepare_for_printing(const geometry::Mesh& mesh, float bed_size = 200.0f);

} // namespace mesh
} // namespace turbo_snail

#endif // MESH_PROCESSOR_HPP