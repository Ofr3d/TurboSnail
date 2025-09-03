/**
 * @file advanced_mesh_analyzer.hpp
 * @brief Advanced mesh analysis and validation
 */

#pragma once

#include "geometry_types.hpp"
#include <vector>
#include <unordered_map>
#include <memory>
#include <string>
#include <limits>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Results of mesh analysis
 */
struct MeshAnalysisResult {
    // Topology
    bool is_manifold = false;
    bool is_watertight = false;
    bool has_self_intersections = false;
    
    // Statistics  
    size_t vertex_count = 0;
    size_t triangle_count = 0;
    size_t edge_count = 0;
    size_t boundary_edges = 0;
    size_t non_manifold_edges = 0;
    
    // Quality metrics
    double volume = 0.0;
    double surface_area = 0.0;
    double min_wall_thickness = 0.0;
    double avg_triangle_quality = 0.0;
    double min_triangle_quality = 1.0;
    
    // Bounding box
    BoundingBox bbox;
    
    // Issues found
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
    std::vector<Point3D> problematic_points;
    
    // Performance
    double analysis_time = 0.0;
};

/**
 * @brief Edge representation for analysis
 */
struct MeshEdge {
    size_t v1, v2;  // Vertex indices
    std::vector<size_t> adjacent_triangles;
    
    MeshEdge(size_t vertex1, size_t vertex2) : v1(vertex1), v2(vertex2) {}
    
    bool operator<(const MeshEdge& other) const {
        if (v1 != other.v1) return v1 < other.v1;
        return v2 < other.v2;
    }
};

/**
 * @brief Advanced mesh analyzer
 */
class AdvancedMeshAnalyzer {
public:
    /**
     * @brief Analyze mesh comprehensively
     * @param mesh Input mesh to analyze
     * @return Detailed analysis results
     */
    static MeshAnalysisResult analyze_mesh(const Mesh& mesh);
    
    /**
     * @brief Check if mesh is manifold
     * @param mesh Input mesh
     * @return True if manifold (each edge shared by at most 2 triangles)
     */
    static bool is_manifold(const Mesh& mesh);
    
    /**
     * @brief Check if mesh is watertight (no boundary edges)
     * @param mesh Input mesh
     * @return True if watertight
     */
    static bool is_watertight(const Mesh& mesh);
    
    /**
     * @brief Calculate mesh volume using divergence theorem
     * @param mesh Input mesh
     * @return Volume (positive if correctly oriented)
     */
    static double calculate_volume(const Mesh& mesh);
    
    /**
     * @brief Calculate minimum wall thickness using ray casting
     * @param mesh Input mesh
     * @param sample_points Number of sample points for analysis
     * @return Minimum thickness found
     */
    static double calculate_min_wall_thickness(const Mesh& mesh, size_t sample_points = 1000);
    
    /**
     * @brief Detect self-intersections in mesh
     * @param mesh Input mesh
     * @return True if self-intersections found
     */
    static bool has_self_intersections(const Mesh& mesh);
    
    /**
     * @brief Calculate triangle quality metrics
     * @param triangle Input triangle
     * @return Quality score [0,1] where 1 is perfect equilateral
     */
    static double calculate_triangle_quality(const Triangle& triangle);
    
    /**
     * @brief Find problematic triangles (degenerate, inverted, etc.)
     * @param mesh Input mesh
     * @return Indices of problematic triangles
     */
    static std::vector<size_t> find_problematic_triangles(const Mesh& mesh);
    
    /**
     * @brief Build edge adjacency information
     * @param mesh Input mesh
     * @return Edge adjacency map
     */
    static std::unordered_map<uint64_t, MeshEdge> build_edge_adjacency(const Mesh& mesh);
    
private:
    static constexpr double EPSILON = 1e-10;
    static constexpr double MIN_TRIANGLE_AREA = 1e-12;
    
    static uint64_t edge_key(size_t v1, size_t v2);
    static Point3D calculate_triangle_normal(const Triangle& tri);
    static double triangle_area(const Triangle& tri);
    static bool triangles_intersect(const Triangle& tri1, const Triangle& tri2);
    static double point_to_triangle_distance(const Point3D& point, const Triangle& triangle);
};

} // namespace geometry
} // namespace turbo_snail