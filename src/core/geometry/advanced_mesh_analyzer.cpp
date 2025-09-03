/**
 * @file advanced_mesh_analyzer.cpp
 * @brief Implementation of advanced mesh analysis
 */

#include "advanced_mesh_analyzer.hpp"
#include "../../utils/logging.hpp"
#include <chrono>
#include <algorithm>
#include <cmath>
#include <set>

namespace turbo_snail {
namespace geometry {

MeshAnalysisResult AdvancedMeshAnalyzer::analyze_mesh(const Mesh& mesh) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    MeshAnalysisResult result;
    
    // Basic statistics
    result.vertex_count = mesh.vertices.size();
    result.triangle_count = mesh.triangles.size();
    result.bbox = mesh.get_bounding_box();
    
    if (mesh.triangles.empty()) {
        result.errors.push_back("Mesh has no triangles");
        return result;
    }
    
    // Build edge adjacency
    auto edge_map = build_edge_adjacency(mesh);
    result.edge_count = edge_map.size();
    
    // Count boundary and non-manifold edges
    for (const auto& [key, edge] : edge_map) {
        if (edge.adjacent_triangles.size() == 1) {
            result.boundary_edges++;
        } else if (edge.adjacent_triangles.size() > 2) {
            result.non_manifold_edges++;
        }
    }
    
    // Topology checks
    result.is_watertight = (result.boundary_edges == 0);
    result.is_manifold = (result.non_manifold_edges == 0);
    
    // Volume calculation
    result.volume = std::abs(calculate_volume(mesh));
    
    // Surface area calculation
    result.surface_area = 0.0;
    for (const auto& tri : mesh.triangles) {
        result.surface_area += triangle_area(tri);
    }
    
    // Triangle quality analysis
    double total_quality = 0.0;
    result.min_triangle_quality = 1.0;
    
    for (const auto& tri : mesh.triangles) {
        double quality = calculate_triangle_quality(tri);
        total_quality += quality;
        result.min_triangle_quality = std::min(result.min_triangle_quality, quality);
    }
    
    result.avg_triangle_quality = total_quality / mesh.triangles.size();
    
    // Find problematic triangles
    auto problematic = find_problematic_triangles(mesh);
    if (!problematic.empty()) {
        result.warnings.push_back("Found " + std::to_string(problematic.size()) + " problematic triangles");
        
        // Add some problematic points for visualization
        for (size_t i = 0; i < std::min(problematic.size(), size_t(10)); i++) {
            const auto& tri = mesh.triangles[problematic[i]];
            Point3D center = (tri.v1 + tri.v2 + tri.v3) / 3.0;
            result.problematic_points.push_back(center);
        }
    }
    
    // Self-intersection check (simplified)
    result.has_self_intersections = has_self_intersections(mesh);
    if (result.has_self_intersections) {
        result.errors.push_back("Mesh has self-intersections");
    }
    
    // Wall thickness analysis (simplified)
    if (mesh.triangles.size() < 10000) { // Only for smaller meshes
        result.min_wall_thickness = calculate_min_wall_thickness(mesh, 100);
    } else {
        result.warnings.push_back("Skipping wall thickness analysis for large mesh");
    }
    
    // Generate summary warnings/errors
    if (!result.is_manifold) {
        result.errors.push_back("Mesh is not manifold (" + 
                               std::to_string(result.non_manifold_edges) + " non-manifold edges)");
    }
    
    if (!result.is_watertight) {
        result.warnings.push_back("Mesh is not watertight (" + 
                                 std::to_string(result.boundary_edges) + " boundary edges)");
    }
    
    if (result.min_triangle_quality < 0.1) {
        result.warnings.push_back("Poor triangle quality detected (min: " + 
                                 std::to_string(result.min_triangle_quality) + ")");
    }
    
    // Performance timing
    auto end_time = std::chrono::high_resolution_clock::now();
    result.analysis_time = std::chrono::duration<double>(end_time - start_time).count();
    
    return result;
}

bool AdvancedMeshAnalyzer::is_manifold(const Mesh& mesh) {
    auto edge_map = build_edge_adjacency(mesh);
    
    for (const auto& [key, edge] : edge_map) {
        if (edge.adjacent_triangles.size() > 2) {
            return false;
        }
    }
    
    return true;
}

bool AdvancedMeshAnalyzer::is_watertight(const Mesh& mesh) {
    auto edge_map = build_edge_adjacency(mesh);
    
    for (const auto& [key, edge] : edge_map) {
        if (edge.adjacent_triangles.size() != 2) {
            return false;
        }
    }
    
    return true;
}

double AdvancedMeshAnalyzer::calculate_volume(const Mesh& mesh) {
    double volume = 0.0;
    
    for (const auto& tri : mesh.triangles) {
        // Volume contribution using divergence theorem
        // V = (1/6) * sum(p1 · (p2 × p3))
        Point3D cross = cross_product(tri.v2, tri.v3);
        volume += dot_product(tri.v1, cross);
    }
    
    return volume / 6.0;
}

double AdvancedMeshAnalyzer::calculate_min_wall_thickness(const Mesh& mesh, size_t sample_points) {
    if (mesh.triangles.empty()) return 0.0;
    
    double min_thickness = std::numeric_limits<double>::max();
    BoundingBox bbox = mesh.get_bounding_box();
    Point3D size = bbox.size();
    
    // Sample points throughout the mesh bounding box
    for (size_t i = 0; i < sample_points; i++) {
        // Generate random point in bounding box
        Point3D sample_pt(
            bbox.min_point.x + (rand() / double(RAND_MAX)) * size.x,
            bbox.min_point.y + (rand() / double(RAND_MAX)) * size.y,
            bbox.min_point.z + (rand() / double(RAND_MAX)) * size.z
        );
        
        // Find closest distance to any triangle
        double min_dist = std::numeric_limits<double>::max();
        for (const auto& tri : mesh.triangles) {
            double dist = point_to_triangle_distance(sample_pt, tri);
            min_dist = std::min(min_dist, dist);
        }
        
        min_thickness = std::min(min_thickness, min_dist * 2.0); // Approximate thickness
    }
    
    return (min_thickness == std::numeric_limits<double>::max()) ? 0.0 : min_thickness;
}

bool AdvancedMeshAnalyzer::has_self_intersections(const Mesh& mesh) {
    // Simplified check - only test a sample of triangle pairs for performance
    size_t max_tests = std::min(mesh.triangles.size() * 10, size_t(10000));
    size_t tests_performed = 0;
    
    for (size_t i = 0; i < mesh.triangles.size() && tests_performed < max_tests; i++) {
        for (size_t j = i + 1; j < mesh.triangles.size() && tests_performed < max_tests; j++) {
            const auto& tri1 = mesh.triangles[i];
            const auto& tri2 = mesh.triangles[j];
            
            // Skip adjacent triangles (sharing vertices)
            bool adjacent = (tri1.v1 == tri2.v1 || tri1.v1 == tri2.v2 || tri1.v1 == tri2.v3 ||
                            tri1.v2 == tri2.v1 || tri1.v2 == tri2.v2 || tri1.v2 == tri2.v3 ||
                            tri1.v3 == tri2.v1 || tri1.v3 == tri2.v2 || tri1.v3 == tri2.v3);
            
            if (!adjacent && triangles_intersect(tri1, tri2)) {
                return true;
            }
            
            tests_performed++;
        }
    }
    
    return false;
}

double AdvancedMeshAnalyzer::calculate_triangle_quality(const Triangle& triangle) {
    // Calculate quality as ratio of inscribed to circumscribed circle radii
    // Quality = 4 * sqrt(3) * Area / (a² + b² + c²)
    
    Point3D a = triangle.v2 - triangle.v1;
    Point3D b = triangle.v3 - triangle.v2;
    Point3D c = triangle.v1 - triangle.v3;
    
    double len_a = a.length();
    double len_b = b.length();
    double len_c = c.length();
    
    if (len_a < EPSILON || len_b < EPSILON || len_c < EPSILON) {
        return 0.0; // Degenerate triangle
    }
    
    double area = triangle_area(triangle);
    if (area < MIN_TRIANGLE_AREA) {
        return 0.0;
    }
    
    double perimeter_sq = len_a * len_a + len_b * len_b + len_c * len_c;
    double quality = 4.0 * std::sqrt(3.0) * area / perimeter_sq;
    
    return std::min(quality, 1.0);
}

std::vector<size_t> AdvancedMeshAnalyzer::find_problematic_triangles(const Mesh& mesh) {
    std::vector<size_t> problematic;
    
    for (size_t i = 0; i < mesh.triangles.size(); i++) {
        const auto& tri = mesh.triangles[i];
        
        // Check for degenerate triangles
        double area = triangle_area(tri);
        if (area < MIN_TRIANGLE_AREA) {
            problematic.push_back(i);
            continue;
        }
        
        // Check for very poor quality
        double quality = calculate_triangle_quality(tri);
        if (quality < 0.01) {
            problematic.push_back(i);
            continue;
        }
        
        // Check for inverted normals (negative volume contribution)
        Point3D normal = calculate_triangle_normal(tri);
        if (normal.length() < EPSILON) {
            problematic.push_back(i);
        }
    }
    
    return problematic;
}

std::unordered_map<uint64_t, MeshEdge> AdvancedMeshAnalyzer::build_edge_adjacency(const Mesh& mesh) {
    std::unordered_map<uint64_t, MeshEdge> edge_map;
    
    for (size_t tri_idx = 0; tri_idx < mesh.triangles.size(); tri_idx++) {
        const auto& tri = mesh.triangles[tri_idx];
        
        // Get vertex indices
        size_t v1_idx = 0, v2_idx = 0, v3_idx = 0;
        
        // Find vertex indices (simplified - assumes vertices are stored in order)
        for (size_t v = 0; v < mesh.vertices.size(); v++) {
            if (mesh.vertices[v] == tri.v1) v1_idx = v;
            else if (mesh.vertices[v] == tri.v2) v2_idx = v;
            else if (mesh.vertices[v] == tri.v3) v3_idx = v;
        }
        
        // Add three edges
        std::vector<std::pair<size_t, size_t>> edges = {
            {v1_idx, v2_idx}, {v2_idx, v3_idx}, {v3_idx, v1_idx}
        };
        
        for (auto [va, vb] : edges) {
            uint64_t key = edge_key(va, vb);
            
            if (edge_map.find(key) == edge_map.end()) {
                edge_map[key] = MeshEdge(std::min(va, vb), std::max(va, vb));
            }
            
            edge_map[key].adjacent_triangles.push_back(tri_idx);
        }
    }
    
    return edge_map;
}

uint64_t AdvancedMeshAnalyzer::edge_key(size_t v1, size_t v2) {
    if (v1 > v2) std::swap(v1, v2);
    return (uint64_t(v1) << 32) | uint64_t(v2);
}

Point3D AdvancedMeshAnalyzer::calculate_triangle_normal(const Triangle& tri) {
    Point3D edge1 = tri.v2 - tri.v1;
    Point3D edge2 = tri.v3 - tri.v1;
    return cross_product(edge1, edge2);
}

double AdvancedMeshAnalyzer::triangle_area(const Triangle& tri) {
    Point3D normal = calculate_triangle_normal(tri);
    return normal.length() * 0.5;
}

bool AdvancedMeshAnalyzer::triangles_intersect(const Triangle& tri1, const Triangle& tri2) {
    // Simplified intersection test - just check bounding box overlap
    BoundingBox bbox1, bbox2;
    
    bbox1.min_point = Point3D(
        std::min({tri1.v1.x, tri1.v2.x, tri1.v3.x}),
        std::min({tri1.v1.y, tri1.v2.y, tri1.v3.y}),
        std::min({tri1.v1.z, tri1.v2.z, tri1.v3.z})
    );
    bbox1.max_point = Point3D(
        std::max({tri1.v1.x, tri1.v2.x, tri1.v3.x}),
        std::max({tri1.v1.y, tri1.v2.y, tri1.v3.y}),
        std::max({tri1.v1.z, tri1.v2.z, tri1.v3.z})
    );
    
    bbox2.min_point = Point3D(
        std::min({tri2.v1.x, tri2.v2.x, tri2.v3.x}),
        std::min({tri2.v1.y, tri2.v2.y, tri2.v3.y}),
        std::min({tri2.v1.z, tri2.v2.z, tri2.v3.z})
    );
    bbox2.max_point = Point3D(
        std::max({tri2.v1.x, tri2.v2.x, tri2.v3.x}),
        std::max({tri2.v1.y, tri2.v2.y, tri2.v3.y}),
        std::max({tri2.v1.z, tri2.v2.z, tri2.v3.z})
    );
    
    return bbox1.intersects(bbox2);
}

double AdvancedMeshAnalyzer::point_to_triangle_distance(const Point3D& point, const Triangle& triangle) {
    // Simplified distance calculation to triangle centroid
    Point3D centroid = (triangle.v1 + triangle.v2 + triangle.v3) / 3.0;
    return (point - centroid).length();
}

} // namespace geometry
} // namespace turbo_snail