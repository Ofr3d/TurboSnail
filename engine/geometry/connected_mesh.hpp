/**
 * @file connected_mesh.hpp
 * @brief Enhanced mesh data structures with connectivity information
 *
 * This module provides half-edge based mesh structures for advanced
 * geometric operations requiring topology information.
 */

#pragma once

#include "geometry_types.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <optional>
#include <cassert>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Half-edge data structure for mesh connectivity
 */
struct HalfEdge {
    size_t vertex_index;      // Index of origin vertex
    size_t face_index;        // Index of adjacent face
    size_t next_edge;         // Next edge in face
    size_t opposite_edge;     // Opposite half-edge (invalid if boundary)
    bool is_boundary;        // Is this edge on mesh boundary

    HalfEdge() : vertex_index(0), face_index(0), next_edge(0), opposite_edge(0), is_boundary(false) {}
    HalfEdge(size_t v, size_t f, size_t next, size_t opp, bool boundary)
        : vertex_index(v), face_index(f), next_edge(next), opposite_edge(opp), is_boundary(boundary) {}
};

/**
 * @brief Enhanced vertex with connectivity information
 */
struct ConnectedVertex {
    Point3D position;
    Vector3D normal;
    std::vector<size_t> outgoing_edges;  // Indices of outgoing half-edges
    size_t index;                         // Vertex index in mesh

    ConnectedVertex() : index(0) {}
    ConnectedVertex(const Point3D& pos, size_t idx) : position(pos), index(idx) {}
};

/**
 * @brief Enhanced face with connectivity information
 */
struct ConnectedFace {
    std::vector<size_t> edges;       // Half-edges bounding this face
    Vector3D normal;                  // Face normal
    double area;                      // Face area
    Point3D centroid;                 // Face centroid
    size_t index;                     // Face index in mesh

    ConnectedFace() : area(0.0), index(0) {}
};

/**
 * @brief Connected mesh using half-edge data structure
 *
 * This provides full topology information for advanced mesh operations
 * including edge traversal, adjacency queries, and manifold checks.
 */
class ConnectedMesh {
public:
    /**
     * @brief Build result with diagnostics
     */
    struct BuildResult {
        bool success = false;
        std::string error_message;
        size_t vertices_processed = 0;
        size_t faces_processed = 0;
        size_t edges_created = 0;
        double build_time_ms = 0.0;
        bool is_manifold = false;
        bool is_watertight = false;
        size_t boundary_edges = 0;
        size_t non_manifold_edges = 0;
    };

    /**
     * @brief Constructor
     */
    ConnectedMesh() = default;

    /**
     * @brief Build connected mesh from triangle mesh
     * @param mesh Input triangle mesh
     * @return Build result with diagnostics
     */
    BuildResult build_from_mesh(const Mesh& mesh);

    /**
     * @brief Clear all mesh data
     */
    void clear();

    /**
     * @brief Check if mesh is built and valid
     */
    bool is_valid() const { return !vertices_.empty() && !faces_.empty(); }

    /**
     * @brief Get number of vertices
     */
    size_t vertex_count() const { return vertices_.size(); }

    /**
     * @brief Get number of faces
     */
    size_t face_count() const { return faces_.size(); }

    /**
     * @brief Get number of half-edges
     */
    size_t edge_count() const { return half_edges_.size(); }

    /**
     * @brief Get vertex by index
     */
    const ConnectedVertex& vertex(size_t index) const {
        assert(index < vertices_.size());
        return vertices_[index];
    }

    /**
     * @brief Get face by index
     */
    const ConnectedFace& face(size_t index) const {
        assert(index < faces_.size());
        return faces_[index];
    }

    /**
     * @brief Get half-edge by index
     */
    const HalfEdge& half_edge(size_t index) const {
        assert(index < half_edges_.size());
        return half_edges_[index];
    }

    /**
     * @brief Find faces adjacent to a vertex
     * @param vertex_index Vertex index
     * @return Vector of adjacent face indices
     */
    std::vector<size_t> get_adjacent_faces(size_t vertex_index) const;

    /**
     * @brief Find vertices adjacent to a vertex (1-ring neighborhood)
     * @param vertex_index Vertex index
     * @return Vector of adjacent vertex indices
     */
    std::vector<size_t> get_adjacent_vertices(size_t vertex_index) const;

    /**
     * @brief Find edges adjacent to a vertex
     * @param vertex_index Vertex index
     * @return Vector of adjacent half-edge indices
     */
    std::vector<size_t> get_adjacent_edges(size_t vertex_index) const;

    /**
     * @brief Get vertices of a face in order
     * @param face_index Face index
     * @return Vector of vertex indices in counter-clockwise order
     */
    std::vector<size_t> get_face_vertices(size_t face_index) const;

    /**
     * @brief Get opposite edge across a vertex
     * @param edge_index Half-edge index
     * @return Opposite edge index (invalid if no opposite)
     */
    std::optional<size_t> get_opposite_edge(size_t edge_index) const;

    /**
     * @brief Check if edge is on mesh boundary
     * @param edge_index Half-edge index
     * @return True if edge is on boundary
     */
    bool is_boundary_edge(size_t edge_index) const;

    /**
     * @brief Check if vertex is on mesh boundary
     * @param vertex_index Vertex index
     * @return True if vertex is on boundary
     */
    bool is_boundary_vertex(size_t vertex_index) const;

    /**
     * @brief Find boundary edges
     * @return Vector of boundary edge indices
     */
    std::vector<size_t> find_boundary_edges() const;

    /**
     * @brief Find boundary vertices
     * @return Vector of boundary vertex indices
     */
    std::vector<size_t> find_boundary_vertices() const;

    /**
     * @brief Check if mesh is manifold (each edge has at most 2 adjacent faces)
     */
    bool is_manifold() const;

    /**
     * @brief Check if mesh is watertight (closed, no boundary edges)
     */
    bool is_watertight() const;

    /**
     * @brief Find non-manifold edges (edges with more than 2 adjacent faces)
     * @return Vector of non-manifold edge indices
     */
    std::vector<size_t> find_non_manifold_edges() const;

    /**
     * @brief Find non-manifold vertices (vertices with complex topology)
     * @return Vector of non-manifold vertex indices
     */
    std::vector<size_t> find_non_manifold_vertices() const;

    /**
     * @brief Calculate vertex normal using adjacency information
     * @param vertex_index Vertex index
     * @return Vertex normal
     */
    Vector3D calculate_vertex_normal(size_t vertex_index) const;

    /**
     * @brief Calculate all vertex normals
     */
    void calculate_all_vertex_normals();

    /**
     * @brief Convert back to basic mesh format
     * @return Basic triangle mesh
     */
    Mesh to_mesh() const;

    /**
     * @brief Get mesh bounding box
     * @return Mesh bounding box
     */
    BoundingBox get_bounding_box() const;

private:
    std::vector<ConnectedVertex> vertices_;
    std::vector<ConnectedFace> faces_;
    std::vector<HalfEdge> half_edges_;

    // Edge mapping for connectivity building
    std::unordered_map<uint64_t, size_t> edge_to_half_edge_;

    // Private helper methods
    uint64_t create_edge_key(size_t v1, size_t v2) const;
    void build_connectivity(const Mesh& mesh, BuildResult& result);
    void validate_connectivity(BuildResult& result);
    void calculate_face_properties();
    void initialize_from_mesh(const Mesh& mesh);
};

/**
 * @brief Mesh topology analyzer
 */
class MeshTopologyAnalyzer {
public:
    /**
     * @brief Analysis results
     */
    struct AnalysisResult {
        bool is_manifold = false;
        bool is_watertight = false;
        bool is_orientable = true;
        bool has_boundary = false;

        size_t vertex_count = 0;
        size_t face_count = 0;
        size_t edge_count = 0;
        size_t boundary_edges = 0;
        size_t non_manifold_edges = 0;
        size_t non_manifold_vertices = 0;
        size_t connected_components = 1;
        size_t genus = 0;  // Topological genus (holes)

        double euler_characteristic = 0.0;

        std::vector<std::string> issues;
        std::vector<size_t> problematic_vertices;
        std::vector<size_t> problematic_edges;
    };

    /**
     * @brief Analyze mesh topology
     * @param mesh The mesh to analyze
     * @return Analysis results
     */
    static AnalysisResult analyze_topology(const Mesh& mesh);

    /**
     * @brief Analyze connected mesh topology
     * @param connected_mesh The connected mesh to analyze
     * @return Analysis results
     */
    static AnalysisResult analyze_connected_topology(const ConnectedMesh& connected_mesh);

private:
    static void calculate_euler_characteristic(AnalysisResult& result);
    static void calculate_genus(AnalysisResult& result);
    static void identify_issues(const ConnectedMesh& connected_mesh, AnalysisResult& result);
};

/**
 * @brief Mesh topology repair utilities
 */
class MeshTopologyRepair {
public:
    /**
     * @brief Repair results
     */
    struct RepairResult {
        bool success = false;
        std::string error_message;
        size_t edges_removed = 0;
        size_t vertices_merged = 0;
        size_t faces_removed = 0;
        size_t holes_filled = 0;
        double repair_time_ms = 0.0;
    };

    /**
     * @brief Remove duplicate vertices
     * @param mesh Mesh to repair
     * @param tolerance Vertex merging tolerance
     * @return Repair result
     */
    static RepairResult remove_duplicate_vertices(ConnectedMesh& mesh, double tolerance = 1e-6);

    /**
     * @brief Remove duplicate faces
     * @param mesh Mesh to repair
     * @return Repair result
     */
    static RepairResult remove_duplicate_faces(ConnectedMesh& mesh);

    /**
     * @brief Fix non-manifold edges by removing problematic faces
     * @param mesh Mesh to repair
     * @param aggressive Use aggressive removal strategy
     * @return Repair result
     */
    static RepairResult fix_non_manifold_edges(ConnectedMesh& mesh, bool aggressive = false);

    /**
     * @brief Remove isolated vertices (not connected to any face)
     * @param mesh Mesh to repair
     * @return Repair result
     */
    static RepairResult remove_isolated_vertices(ConnectedMesh& mesh);

    /**
     * @brief Remove degenerate faces (zero area)
     * @param mesh Mesh to repair
     * @param min_area Minimum face area threshold
     * @return Repair result
     */
    static RepairResult remove_degenerate_faces(ConnectedMesh& mesh, double min_area = 1e-10);

    /**
     * @brief Flip face normals to ensure consistent orientation
     * @param mesh Mesh to repair
     * @return Repair result
     */
    static RepairResult fix_face_orientation(ConnectedMesh& mesh);
};

} // namespace geometry
} // namespace turbo_snail