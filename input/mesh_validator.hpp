/**
 * @file mesh_validator.hpp
 * @brief Industrial-strength mesh validation and repair system
 *
 * Features:
 * - Comprehensive mesh validation for 3D printing
 * - Degenerate triangle detection and removal
 * - Triangle normal calculation and fixing
 * - Mesh watertightness checking
 * - Manifold edge detection
 * - Vertex welding and cleanup
 * - Mesh statistics and analysis
 * - Automatic repair algorithms
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <unordered_set>

#include "../input/types.hpp"
#include "../input/mesh.hpp"
#include "../utils/logging.hpp"

namespace turbo_snail {
namespace io {

/**
 * @brief Mesh validation and repair statistics
 */
struct MeshValidationStats {
    size_t total_triangles = 0;
    size_t valid_triangles = 0;
    size_t degenerate_triangles = 0;
    size_t removed_degenerate = 0;
    size_t flipped_normals = 0;
    size_t fixed_normals = 0;
    size_t duplicate_vertices = 0;
    size_t welded_vertices = 0;
    size_t non_manifold_edges = 0;
    size_t boundary_edges = 0;
    size_t isolated_vertices = 0;

    double validation_time = 0.0;
    double repair_time = 0.0;

    std::vector<std::string> warnings;
    std::vector<std::string> errors;
    std::vector<std::string> repair_actions;

    // Mesh quality metrics
    double min_triangle_area = 0.0;
    double max_triangle_area = 0.0;
    double avg_triangle_area = 0.0;
    double min_edge_length = 0.0;
    double max_edge_length = 0.0;
    double avg_edge_length = 0.0;

    // Volume calculations
    double mesh_volume = 0.0;
    double mesh_surface_area = 0.0;

    bool is_valid() const { return errors.empty() && valid_triangles > 0; }
    bool is_manifold() const { return non_manifold_edges == 0; }
    bool is_watertight() const { return boundary_edges == 0; }
};

/**
 * @brief Mesh validation parameters
 */
struct MeshValidationParameters {
    // Validation levels
    enum class ValidationLevel {
        BASIC,      // Basic triangle validation
        GEOMETRY,   // Geometric validation (areas, lengths)
        TOPOLOGY,   // Topological validation (manifold, watertight)
        COMPREHENSIVE // All validation with detailed analysis
    };
    ValidationLevel validation_level = ValidationLevel::GEOMETRY;

    // Repair options
    bool remove_degenerate_triangles = true;
    bool fix_triangle_normals = true;
    bool weld_duplicate_vertices = true;
    bool remove_isolated_vertices = false; // Not typically needed for 3D printing
    bool make_manifold = false; // Complex repair - may change mesh topology

    // Quality thresholds
    double min_triangle_area_threshold = 1e-9;
    double max_edge_length_ratio = 100.0; // Max edge length vs min edge length
    double vertex_weld_threshold = 1e-6;
    double normal_threshold = 1e-6;

    // Progress reporting
    bool enable_progress_reporting = true;
    size_t progress_update_interval = 10000;

    // Performance
    bool enable_parallel_processing = true;
    size_t max_memory_usage_mb = 1024; // 1GB default
};

/**
 * @brief Mesh edge information for topological analysis
 */
struct EdgeInfo {
    size_t vertex1_idx;
    size_t vertex2_idx;
    std::vector<size_t> triangle_indices; // Triangles sharing this edge

    bool is_boundary() const { return triangle_indices.size() == 1; }
    bool is_manifold() const { return triangle_indices.size() == 2; }
    bool is_non_manifold() const { return triangle_indices.size() > 2; }

    bool operator==(const EdgeInfo& other) const {
        return (vertex1_idx == other.vertex1_idx && vertex2_idx == other.vertex2_idx) ||
               (vertex1_idx == other.vertex2_idx && vertex2_idx == other.vertex1_idx);
    }
};

/**
 * @brief Hash function for EdgeInfo
 */
struct EdgeInfoHash {
    size_t operator()(const EdgeInfo& edge) const {
        size_t h1 = std::hash<size_t>{}(std::min(edge.vertex1_idx, edge.vertex2_idx));
        size_t h2 = std::hash<size_t>{}(std::max(edge.vertex1_idx, edge.vertex2_idx));
        return h1 ^ (h2 << 1);
    }
};

/**
 * @brief Industrial-strength mesh validator and repair system
 */
class MeshValidator {
public:
    MeshValidator();
    ~MeshValidator();

    /**
     * @brief Validate mesh without modification
     * @param mesh Mesh to validate
     * @param params Validation parameters
     * @return Validation statistics
     */
    MeshValidationStats validate_mesh(const Mesh& mesh,
                                    const MeshValidationParameters& params = {});

    /**
     * @brief Validate and repair mesh
     * @param mesh Mesh to validate and repair (will be modified)
     * @param params Validation and repair parameters
     * @return Validation statistics
     */
    MeshValidationStats validate_and_repair_mesh(Mesh& mesh,
                                                const MeshValidationParameters& params = {});

    /**
     * @brief Check if mesh is suitable for 3D printing
     * @param mesh Mesh to check
     * @return True if mesh is printable, false with error details
     */
    std::pair<bool, std::vector<std::string>> is_printable(const Mesh& mesh);

    /**
     * @brief Calculate mesh quality metrics
     * @param mesh Mesh to analyze
     * @return Quality metrics structure
     */
    MeshValidationStats calculate_quality_metrics(const Mesh& mesh);

    /**
     * @brief Find and report mesh issues
     * @param mesh Mesh to analyze
     * @return Detailed report of all issues found
     */
    std::string generate_detailed_report(const Mesh& mesh);

    /**
     * @brief Set progress callback for long operations
     * @param callback Function to call with progress updates (0.0 to 1.0)
     */
    void set_progress_callback(std::function<void(double)> callback);

    /**
     * @brief Get detailed diagnostics for last validation
     * @return Reference to validation statistics
     */
    const MeshValidationStats& get_last_stats() const { return last_stats_; }

private:
    // Validation methods
    bool validate_triangle_geometry(const Triangle& tri, MeshValidationStats& stats) const;
    bool validate_triangle_topology(const Triangle& tri, size_t tri_index,
                                  const std::vector<EdgeInfo>& edge_map, MeshValidationStats& stats) const;
    bool validate_vertex_indices(const Triangle& tri, size_t max_vertex_count, MeshValidationStats& stats) const;

    // Repair methods
    void remove_degenerate_triangles(Mesh& mesh, MeshValidationStats& stats, const MeshValidationParameters& params);
    void fix_triangle_normals(Mesh& mesh, MeshValidationStats& stats, const MeshValidationParameters& params);
    void weld_duplicate_vertices(Mesh& mesh, MeshValidationStats& stats, const MeshValidationParameters& params);
    void remove_isolated_vertices(Mesh& mesh, MeshValidationStats& stats);

    // Topological analysis
    std::unordered_map<size_t, std::vector<size_t>> build_vertex_triangle_map(const Mesh& mesh) const;
    std::unordered_map<EdgeInfo, std::vector<size_t>, EdgeInfoHash> build_edge_map(const Mesh& mesh) const;
    void analyze_topology(const Mesh& mesh, MeshValidationStats& stats) const;

    // Geometric analysis
    void analyze_geometry(const Mesh& mesh, MeshValidationStats& stats) const;
    double calculate_triangle_area(const Triangle& tri) const;
    double calculate_edge_length(const Point3D& p1, const Point3D& p2) const;
    Point3D calculate_triangle_normal(const Triangle& tri) const;
    double calculate_mesh_volume(const Mesh& mesh) const;
    double calculate_mesh_surface_area(const Mesh& mesh) const;

    // Utility methods
    void update_progress(double progress, const std::string& stage = "");
    void add_error(MeshValidationStats& stats, const std::string& error) const;
    void add_warning(MeshValidationStats& stats, const std::string& warning) const;
    void add_repair_action(MeshValidationStats& stats, const std::string& action) const;
    bool is_degenerate_triangle(const Triangle& tri, double threshold) const;
    bool is_normal_flipped(const Triangle& tri) const;
    void flip_normal(Triangle& tri) const;
    std::vector<Point3D> extract_unique_vertices(const Mesh& mesh) const;

    // Member variables
    MeshValidationStats last_stats_;
    std::function<void(double)> progress_callback_;
    std::chrono::high_resolution_clock::time_point validation_start_time_;

    // Constants
    static constexpr double DEFAULT_MIN_TRIANGLE_AREA = 1e-9;
    static constexpr double DEFAULT_VERTEX_WELD_THRESHOLD = 1e-6;
    static constexpr double DEFAULT_NORMAL_THRESHOLD = 1e-6;
};

/**
 * @brief Mesh repair utilities
 */
namespace mesh_repair {
    /**
     * @brief Remove degenerate triangles from mesh
     * @param mesh Mesh to clean
     * @param threshold Area threshold for degeneracy
     * @return Number of triangles removed
     */
    size_t remove_degenerate_triangles(Mesh& mesh, double threshold = 1e-9);

    /**
     * @brief Fix flipped triangle normals
     * @param mesh Mesh to fix
     * @return Number of normals fixed
     */
    size_t fix_triangle_normals(Mesh& mesh);

    /**
     * @brief Weld duplicate vertices within threshold
     * @param mesh Mesh to weld
     * @param threshold Distance threshold for welding
     * @return Number of vertices welded
     */
    size_t weld_vertices(Mesh& mesh, double threshold = 1e-6);

    /**
     * @brief Make mesh watertight (complex operation)
     * @param mesh Mesh to repair
     * @return True if successful, false if mesh couldn't be made watertight
     */
    bool make_watertight(Mesh& mesh);

    /**
     * @brief Fill holes in mesh (create boundary triangles)
     * @param mesh Mesh to repair
     * @return Number of holes filled
     */
    size_t fill_holes(Mesh& mesh);

    /**
     * @brief Remove isolated vertices (not part of any triangle)
     * @param mesh Mesh to clean
     * @return Number of vertices removed
     */
    size_t remove_isolated_vertices(Mesh& mesh);

    /**
     * @brief Simplify mesh while preserving topology
     * @param mesh Mesh to simplify
     * @param target_reduction Target reduction factor (0.0 to 1.0)
     * @return Number of triangles removed
     */
    size_t simplify_mesh(Mesh& mesh, double target_reduction = 0.1);
}

/**
 * @brief Mesh analysis utilities
 */
namespace mesh_analysis {
    /**
     * @brief Calculate mesh volume using signed tetrahedron method
     * @param mesh Mesh to analyze
     * @return Volume in cubic units
     */
    double calculate_volume(const Mesh& mesh);

    /**
     * @brief Calculate mesh surface area
     * @param mesh Mesh to analyze
     * @return Surface area in square units
     */
    double calculate_surface_area(const Mesh& mesh);

    /**
     * @brief Find mesh bounding box
     * @param mesh Mesh to analyze
     * @return Bounding box
     */
    BoundingBox calculate_bounding_box(const Mesh& mesh);

    /**
     * @brief Calculate mesh center of mass
     * @param mesh Mesh to analyze
     * @return Center of mass point
     */
    Point3D calculate_center_of_mass(const Mesh& mesh);

    /**
     * @brief Count mesh components (connected triangle groups)
     * @param mesh Mesh to analyze
     * @return Number of separate components
     */
    size_t count_components(const Mesh& mesh);

    /**
     * @brief Find thin walls that might cause printing issues
     * @param mesh Mesh to analyze
     * @param threshold Thickness threshold in mm
     * @return List of thin wall regions (as triangle indices)
     */
    std::vector<size_t> find_thin_walls(const Mesh& mesh, double threshold = 1.0);

    /**
     * @brief Find overhangs that might need support
     * @param mesh Mesh to analyze
     * @param angle_threshold Maximum overhang angle in degrees
     * @return List of overhang triangles (as triangle indices)
     */
    std::vector<size_t> find_overhangs(const Mesh& mesh, double angle_threshold = 45.0);

    /**
     * @brief Generate detailed mesh statistics report
     * @param mesh Mesh to analyze
     * @return Formatted report string
     */
    std::string generate_statistics_report(const Mesh& mesh);
}

/**
 * @brief Mesh quality assessment
 */
namespace mesh_quality {
    /**
     * @brief Assess overall mesh quality for 3D printing
     * @param mesh Mesh to assess
     * @return Quality score (0.0 to 1.0, where 1.0 is perfect)
     */
    double assess_print_quality(const Mesh& mesh);

    /**
     * @brief Check if mesh manifold (each edge shared by exactly 2 triangles)
     * @param mesh Mesh to check
     * @return True if mesh is manifold
     */
    bool is_manifold(const Mesh& mesh);

    /**
     * @brief Check if mesh watertight (no boundary edges)
     * @param mesh Mesh to check
     * @return True if mesh is watertight
     */
    bool is_watertight(const Mesh& mesh);

    /**
     * @brief Check if mesh has consistent normals
     * @param mesh Mesh to check
     * @return True if normals are consistent
     */
    bool has_consistent_normals(const Mesh& mesh);

    /**
     * @brief Calculate mesh complexity score
     * @param mesh Mesh to analyze
     * @return Complexity score (higher = more complex)
     */
    double calculate_complexity_score(const Mesh& mesh);

    /**
     * @brief Estimate print time based on mesh geometry
     * @param mesh Mesh to analyze
     * @param layer_height Layer height in mm
     * @param print_speed Print speed in mm/s
     * @return Estimated print time in seconds
     */
    double estimate_print_time(const Mesh& mesh, double layer_height = 0.2, double print_speed = 50.0);

    /**
     * @brief Estimate material usage based on mesh geometry
     * @param mesh Mesh to analyze
     * @param layer_height Layer height in mm
     * @param extrusion_width Extrusion width in mm
     * @return Estimated material usage in mm³
     */
    double estimate_material_usage(const Mesh& mesh, double layer_height = 0.2, double extrusion_width = 0.4);
}

} // namespace io
} // namespace turbo_snail