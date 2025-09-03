#pragma once

#include "geometry_types.hpp"
#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <array>
#include <limits>

namespace turbo_snail::geometry {

// Edge representation for manifold checking
struct Edge {
    size_t vertex_a, vertex_b;
    size_t triangle_count = 0;  // Should be exactly 2 for manifold edges
    
    Edge(size_t a, size_t b) {
        // Ensure consistent ordering
        if (a < b) {
            vertex_a = a;
            vertex_b = b;
        } else {
            vertex_a = b;
            vertex_b = a;
        }
    }
    
    bool operator==(const Edge& other) const {
        return vertex_a == other.vertex_a && vertex_b == other.vertex_b;
    }
};

// Hash function for Edge
struct EdgeHash {
    size_t operator()(const Edge& edge) const {
        return std::hash<size_t>()(edge.vertex_a) ^ 
               (std::hash<size_t>()(edge.vertex_b) << 1);
    }
};

// Mesh analysis results
struct MeshAnalysisResult {
    bool is_manifold = false;
    bool is_watertight = false;
    bool has_self_intersections = false;
    size_t non_manifold_edges = 0;
    size_t boundary_edges = 0;
    size_t duplicate_triangles = 0;
    double volume = 0.0;
    double surface_area = 0.0;
    Mesh::BoundingBox bounding_box;
};

// Mesh analyzer class
class MeshAnalyzer {
public:
    // Analyze mesh for various properties
    static MeshAnalysisResult analyze(const Mesh& mesh);
    
    // Check if mesh is manifold (each edge shared by exactly 2 triangles)
    static bool is_manifold(const Mesh& mesh);
    
    // Check if mesh is watertight (no boundary edges)
    static bool is_watertight(const Mesh& mesh);
    
    // Calculate mesh volume using divergence theorem
    static double calculate_volume(const Mesh& mesh);
    
    // Calculate surface area
    static double calculate_surface_area(const Mesh& mesh);
    
    // Find duplicate triangles
    static size_t find_duplicate_triangles(const Mesh& mesh);
    
    // Get edge information for manifold checking
    static std::unordered_map<Edge, size_t, EdgeHash> get_edge_map(const Mesh& mesh);
    
    // Basic mesh repair operations
    static bool remove_duplicate_vertices(Mesh& mesh, double tolerance = 1e-6);
    static bool remove_degenerate_triangles(Mesh& mesh, double min_area = 1e-10);
    
    // Wall thickness analysis
    struct ThicknessResult {
        double min_thickness = std::numeric_limits<double>::max();
        double max_thickness = 0.0;
        double average_thickness = 0.0;
        std::vector<Point3D> thin_areas;  // Points where thickness < threshold
    };
    
    // Analyze wall thickness (simplified version without CGAL)
    static ThicknessResult analyze_thickness(const Mesh& mesh, double min_threshold = 0.8);
    
    // Feature detection
    struct FeatureInfo {
        std::vector<std::pair<size_t, size_t>> sharp_edges;  // Triangle indices
        std::vector<size_t> flat_regions;  // Triangle indices in flat areas
        double max_overhang_angle = 0.0;
        std::vector<size_t> overhang_triangles;
    };
    
    // Detect geometric features
    static FeatureInfo detect_features(const Mesh& mesh, 
                                     double sharp_angle_threshold = 30.0,  // degrees
                                     double overhang_threshold = 45.0);    // degrees
    
private:
    // Helper functions
    static double triangle_area(const Triangle& triangle);
    static double signed_triangle_volume(const Triangle& triangle);
    static bool triangles_equal(const Triangle& a, const Triangle& b, double tolerance = 1e-9);
    static double angle_between_normals(const Point3D& normal1, const Point3D& normal2);
    
    // Self-intersection detection functions
    static bool detect_self_intersections(const Mesh& mesh);
    static bool triangles_are_adjacent(const Triangle& tri1, const Triangle& tri2, double epsilon);
    static bool triangles_intersect(const Triangle& tri1, const Triangle& tri2, double epsilon);
};