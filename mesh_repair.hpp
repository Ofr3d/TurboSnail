/**
 * @file mesh_repair.hpp
 * @brief Industrial-grade mesh repair algorithms for TurboSnail 3D slicer
 *
 * This module provides comprehensive mesh validation, repair, and optimization
 * algorithms specifically designed for 3D printing applications.
 */

#ifndef TURBOSNAIL_MESH_REPAIR_HPP
#define TURBOSNAIL_MESH_REPAIR_HPP

#include <vector>
#include <string>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <array>

// Forward declarations
struct Triangle;
struct Model3D;

/**
 * @brief Mesh validation results
 */
struct MeshValidationResult {
    bool is_valid;
    bool is_watertight;
    bool has_non_manifold_edges;
    bool has_holes;
    bool has_self_intersections;
    bool has_degenerate_triangles;
    bool has_inconsistent_normals;

    int non_manifold_edge_count;
    int hole_count;
    int self_intersection_count;
    int degenerate_triangle_count;
    int inconsistent_normal_count;
    int triangle_count;
    int vertex_count;
    int edge_count;

    float mesh_quality_score;  // 0.0 to 1.0
    std::vector<std::string> issues;
    std::vector<std::string> warnings;

    MeshValidationResult() :
        is_valid(false), is_watertight(false), has_non_manifold_edges(false),
        has_holes(false), has_self_intersections(false), has_degenerate_triangles(false),
        has_inconsistent_normals(false), non_manifold_edge_count(0), hole_count(0),
        self_intersection_count(0), degenerate_triangle_count(0), inconsistent_normal_count(0),
        triangle_count(0), vertex_count(0), edge_count(0), mesh_quality_score(0.0f) {}
};

/**
 * @brief Mesh repair statistics
 */
struct MeshRepairStats {
    int holes_filled;
    int non_manifold_edges_fixed;
    int self_intersections_resolved;
    int degenerate_triangles_removed;
    int vertices_merged;
    int triangles_added;
    int triangles_removed;
    float repair_time_ms;

    MeshRepairStats() : holes_filled(0), non_manifold_edges_fixed(0),
        self_intersections_resolved(0), degenerate_triangles_removed(0),
        vertices_merged(0), triangles_added(0), triangles_removed(0),
        repair_time_ms(0.0f) {}
};

/**
 * @brief Mesh quality assessment
 */
struct MeshQualityAssessment {
    float printability_score;      // 0.0 to 1.0
    float structural_integrity;    // 0.0 to 1.0
    float surface_quality;        // 0.0 to 1.0
    float overhang_risk;          // 0.0 to 1.0 (higher = more risk)
    float wall_thickness_score;   // 0.0 to 1.0
    float support_complexity;    // 0.0 to 1.0 (higher = more complex)

    std::vector<std::string> recommendations;
    std::vector<std::string> critical_issues;

    bool is_printable;
    bool needs_supports;
    bool has_thin_walls;
    bool has_overhangs;

    MeshQualityAssessment() : printability_score(0.0f), structural_integrity(0.0f),
        surface_quality(0.0f), overhang_risk(0.0f), wall_thickness_score(0.0f),
        support_complexity(0.0f), is_printable(false), needs_supports(false),
        has_thin_walls(false), has_overhangs(false) {}
};

/**
 * @brief Edge representation for mesh topology
 */
struct Edge {
    int v1, v2;
    int triangle_count;
    std::vector<int> triangle_indices;

    Edge(int a, int b) : v1(std::min(a, b)), v2(std::max(a, b)), triangle_count(0) {}

    bool operator==(const Edge& other) const {
        return v1 == other.v1 && v2 == other.v2;
    }
};

namespace std {
    template<>
    struct hash<Edge> {
        size_t operator()(const Edge& e) const {
            return static_cast<size_t>(e.v1) * 73856093 ^ static_cast<size_t>(e.v2) * 19349663;
        }
    };
}

/**
 * @brief Mesh repair algorithms class
 */
class MeshRepair {
public:
    MeshRepair();
    ~MeshRepair();

    // Main validation and repair functions
    MeshValidationResult ValidateMesh(const Model3D& model);
    MeshRepairStats RepairMesh(Model3D& model, const MeshValidationResult& validation);
    MeshQualityAssessment AssessMeshQuality(const Model3D& model);

    // Individual repair operations
    bool RemoveDegenerateTriangles(Model3D& model);
    bool FixNonManifoldEdges(Model3D& model);
    bool FillHoles(Model3D& model);
    bool ResolveSelfIntersections(Model3D& model);
    bool FixInconsistentNormals(Model3D& model);
    bool RemoveDuplicateVertices(Model3D& model);

    // Mesh preparation tools
    bool OptimizeMeshOrientation(Model3D& model);
    bool FlattenBottomSurface(Model3D& model);
    bool AnalyzeOverhangs(const Model3D& model, float max_angle = 45.0f);
    bool AnalyzeWallThickness(const Model3D& model, float min_thickness = 0.4f);

    // Advanced mesh operations
    bool SmoothMesh(Model3D& model, int iterations = 1);
    bool DecimateMesh(Model3D& model, float target_reduction = 0.1f);
    bool SubdivideMesh(Model3D& model, int iterations = 1);

    // Utility functions
    std::vector<std::array<int, 3>> FindConnectedComponents(const Model3D& model);
    std::vector<Edge> BuildEdgeTopology(const Model3D& model);
    std::vector<std::vector<int>> FindBoundaryLoops(const Model3D& model);

private:
    // Internal helper functions
    bool IsTriangleDegenerate(const Triangle& tri, float epsilon = 1e-6f);
    float CalculateTriangleArea(const Triangle& tri);
    void CalculateTriangleNormal(const Triangle& tri, float normal[3]);
    bool AreTrianglesIntersecting(const Triangle& tri1, const Triangle& tri2);
    bool IsEdgeManifold(const Edge& edge);
    bool IsVertexManifold(int vertex_index, const std::vector<Edge>& edges);

    // Mesh analysis functions
    std::vector<std::vector<int>> BuildVertexAdjacency(const Model3D& model);
    std::vector<float> CalculateVertexNormals(const Model3D& model);
    std::vector<float> CalculateCurvature(const Model3D& model);

    // Repair algorithm implementations
    bool TriangulateHole(Model3D& model, const std::vector<int>& boundary_vertices);
    bool SplitSelfIntersectingTriangle(Model3D& model, int triangle_index);
    bool MergeCoincidentVertices(Model3D& model, float epsilon = 1e-6f);

    // Quality assessment helpers
    float CalculateMeshVolume(const Model3D& model);
    float CalculateSurfaceArea(const Model3D& model);
    float CalculateBoundingBoxQuality(const Model3D& model);
    float CalculateAspectRatio(const Triangle& tri);

    // Configuration
    float repair_tolerance;
    float hole_filling_angle_threshold;
    float self_intersection_tolerance;
    float normal_consistency_threshold;
    float vertex_merge_threshold;

    // Statistics
    int total_repaired_models;
    int total_validation_checks;
};

/**
 * @brief Global mesh repair instance
 */
extern MeshRepair g_mesh_repair;

/**
 * @brief Convenience functions for quick mesh repair
 */
bool QuickMeshRepair(Model3D& model);
MeshValidationResult ValidateMeshForPrinting(const Model3D& model);
bool PrepareMeshForSlicing(Model3D& model);

#endif // TURBOSNAIL_MESH_REPAIR_HPP