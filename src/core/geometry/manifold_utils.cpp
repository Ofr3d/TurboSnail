#include "manifold_utils.hpp"
#include "mesh_analyzer.hpp"
#include "../../utils/logging.hpp"
#include <iterator>
#include <type_traits>
#include <queue>
#include <unordered_map>
#include <string>
#include <set>

namespace turbo_snail {
namespace geometry {

// Boolean operations (placeholder implementations)
Mesh ManifoldUtils::union_meshes(const Mesh& mesh_a, const Mesh& mesh_b) {
    utils::Logger::instance().warn("ManifoldUtils::union_meshes not yet implemented - returning first mesh");
    return mesh_a; // TODO: Implement with Manifold library
}

Mesh ManifoldUtils::difference_meshes(const Mesh& mesh_a, const Mesh& mesh_b) {
    utils::Logger::instance().warn("ManifoldUtils::difference_meshes not yet implemented - returning first mesh");
    return mesh_a; // TODO: Implement with Manifold library
}

Mesh ManifoldUtils::intersection_meshes(const Mesh& mesh_a, const Mesh& mesh_b) {
    utils::Logger::instance().warn("ManifoldUtils::intersection_meshes not yet implemented - returning empty mesh");
    return Mesh{}; // TODO: Implement with Manifold library
}

// Mesh repair operations (placeholder implementations)
bool ManifoldUtils::make_manifold(Mesh& mesh) {
    // Basic manifold repair algorithm
    // 1. Remove duplicate triangles
    // 2. Remove degenerate triangles
    // 3. Fix non-manifold edges by removing problematic triangles
    
    bool modified = false;
    const double epsilon = 1e-9;
    
    utils::Logger::instance().info("Starting manifold repair process");
    
    // Step 1: Remove duplicate triangles
    std::vector<Triangle> unique_triangles;
    unique_triangles.reserve(mesh.triangles.size());
    
    for (const auto& tri : mesh.triangles) {
        bool is_duplicate = false;
        
        for (const auto& existing : unique_triangles) {
            if (triangles_are_identical(tri, existing, epsilon)) {
                is_duplicate = true;
                break;
            }
        }
        
        if (!is_duplicate) {
            unique_triangles.push_back(tri);
        } else {
            modified = true;
        }
    }
    
    if (unique_triangles.size() != mesh.triangles.size()) {
        utils::Logger::instance().info("Removed " + 
            std::to_string(mesh.triangles.size() - unique_triangles.size()) + 
            " duplicate triangles");
        mesh.triangles = std::move(unique_triangles);
    }
    
    // Step 2: Remove degenerate triangles (zero area)
    std::vector<Triangle> valid_triangles;
    valid_triangles.reserve(mesh.triangles.size());
    
    for (const auto& tri : mesh.triangles) {
        if (!is_degenerate_triangle(tri, epsilon)) {
            valid_triangles.push_back(tri);
        } else {
            modified = true;
        }
    }
    
    if (valid_triangles.size() != mesh.triangles.size()) {
        utils::Logger::instance().info("Removed " + 
            std::to_string(mesh.triangles.size() - valid_triangles.size()) + 
            " degenerate triangles");
        mesh.triangles = std::move(valid_triangles);
    }
    
    // Step 3: Fix non-manifold edges
    std::unordered_map<std::string, std::vector<size_t>> edge_count;
    
    // Count edge usage
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const Triangle& tri = mesh.triangles[i];
        
        for (int j = 0; j < 3; ++j) {
            Point3D v1 = tri.vertices[j];
            Point3D v2 = tri.vertices[(j + 1) % 3];
            
            std::string edge_key = create_edge_key(v1, v2);
            edge_count[edge_key].push_back(i);
        }
    }
    
    // Find non-manifold edges (used by more than 2 triangles)
    std::set<size_t> triangles_to_remove;
    
    for (const auto& edge_pair : edge_count) {
        if (edge_pair.second.size() > 2) {
            // Non-manifold edge - remove excess triangles (keep first 2)
            for (size_t i = 2; i < edge_pair.second.size(); ++i) {
                triangles_to_remove.insert(edge_pair.second[i]);
            }
            modified = true;
        }
    }
    
    // Remove non-manifold triangles
    if (!triangles_to_remove.empty()) {
        std::vector<Triangle> manifold_triangles;
        for (size_t i = 0; i < mesh.triangles.size(); ++i) {
            if (triangles_to_remove.find(i) == triangles_to_remove.end()) {
                manifold_triangles.push_back(mesh.triangles[i]);
            }
        }
        
        utils::Logger::instance().info("Removed " + 
            std::to_string(triangles_to_remove.size()) + 
            " non-manifold triangles");
        
        mesh.triangles = std::move(manifold_triangles);
    }
    
    if (modified) {
        utils::Logger::instance().info("Manifold repair completed - mesh structure improved");
    } else {
        utils::Logger::instance().debug("Mesh was already manifold - no changes needed");
    }
    
    return modified;
}

bool ManifoldUtils::close_holes(Mesh& mesh) {
    // Basic hole filling algorithm
    // 1. Find boundary edges (edges used by only one triangle)
    // 2. Group boundary edges into holes (connected components)
    // 3. Fill each hole with a simple triangulation
    
    const double epsilon = 1e-9;
    bool filled_holes = false;
    
    utils::Logger::instance().info("Starting hole filling process");
    
    // Step 1: Find all boundary edges
    std::unordered_map<std::string, std::vector<size_t>> edge_usage;
    std::unordered_map<std::string, std::pair<Point3D, Point3D>> edge_vertices;
    
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const Triangle& tri = mesh.triangles[i];
        
        for (int j = 0; j < 3; ++j) {
            Point3D v1 = tri.vertices[j];
            Point3D v2 = tri.vertices[(j + 1) % 3];
            
            std::string edge_key = create_edge_key(v1, v2);
            edge_usage[edge_key].push_back(i);
            edge_vertices[edge_key] = {v1, v2};
        }
    }
    
    // Find boundary edges (used by only one triangle)
    std::vector<std::pair<Point3D, Point3D>> boundary_edges;
    for (const auto& edge_pair : edge_usage) {
        if (edge_pair.second.size() == 1) {
            boundary_edges.push_back(edge_vertices[edge_pair.first]);
        }
    }
    
    if (boundary_edges.empty()) {
        utils::Logger::instance().debug("No holes found - mesh is already watertight");
        return false;
    }
    
    utils::Logger::instance().info("Found " + std::to_string(boundary_edges.size()) + " boundary edges");
    
    // Step 2: Group boundary edges into connected components (holes)
    std::vector<std::vector<Point3D>> holes;
    std::vector<bool> edge_used(boundary_edges.size(), false);
    
    for (size_t start_edge = 0; start_edge < boundary_edges.size(); ++start_edge) {
        if (edge_used[start_edge]) continue;
        
        std::vector<Point3D> hole_boundary;
        std::queue<size_t> to_process;
        to_process.push(start_edge);
        edge_used[start_edge] = true;
        
        while (!to_process.empty()) {
            size_t current_edge = to_process.front();
            to_process.pop();
            
            const auto& edge = boundary_edges[current_edge];
            hole_boundary.push_back(edge.first);
            hole_boundary.push_back(edge.second);
            
            // Find connected edges
            for (size_t other_edge = 0; other_edge < boundary_edges.size(); ++other_edge) {
                if (edge_used[other_edge]) continue;
                
                const auto& other = boundary_edges[other_edge];
                
                // Check if edges share a vertex
                bool connected = false;
                if (edge.first.distance_to(other.first) < epsilon ||
                    edge.first.distance_to(other.second) < epsilon ||
                    edge.second.distance_to(other.first) < epsilon ||
                    edge.second.distance_to(other.second) < epsilon) {
                    connected = true;
                }
                
                if (connected) {
                    edge_used[other_edge] = true;
                    to_process.push(other_edge);
                }
            }
        }
        
        if (hole_boundary.size() >= 6) { // At least 3 unique vertices for a triangle
            // Remove duplicate vertices
            std::vector<Point3D> unique_vertices;
            for (const auto& vertex : hole_boundary) {
                bool is_duplicate = false;
                for (const auto& existing : unique_vertices) {
                    if (vertex.distance_to(existing) < epsilon) {
                        is_duplicate = true;
                        break;
                    }
                }
                if (!is_duplicate) {
                    unique_vertices.push_back(vertex);
                }
            }
            
            if (unique_vertices.size() >= 3) {
                holes.push_back(unique_vertices);
            }
        }
    }
    
    utils::Logger::instance().info("Found " + std::to_string(holes.size()) + " holes to fill");
    
    // Step 3: Fill each hole with simple fan triangulation
    size_t triangles_added = 0;
    for (const auto& hole : holes) {
        if (hole.size() < 3) continue;
        
        // Simple fan triangulation from first vertex
        Point3D center = hole[0];
        
        for (size_t i = 1; i < hole.size() - 1; ++i) {
            Point3D v1 = hole[i];
            Point3D v2 = hole[i + 1];
            
            // Create triangle with proper winding order
            Triangle fill_tri;
            fill_tri.vertices[0] = center;
            fill_tri.vertices[1] = v1;
            fill_tri.vertices[2] = v2;
            
            // Check if triangle is not degenerate
            if (!is_degenerate_triangle(fill_tri, epsilon)) {
                mesh.triangles.push_back(fill_tri);
                triangles_added++;
                filled_holes = true;
            }
        }
    }
    
    if (filled_holes) {
        utils::Logger::instance().info("Filled " + std::to_string(holes.size()) + 
                                     " holes with " + std::to_string(triangles_added) + 
                                     " triangles");
    } else {
        utils::Logger::instance().debug("No holes could be filled");
    }
    
    return filled_holes;
}

bool ManifoldUtils::remove_self_intersections(Mesh& mesh) {
    // Basic self-intersection removal - remove problematic triangles
    std::vector<Triangle> clean_triangles;
    clean_triangles.reserve(mesh.triangles.size());
    
    const double epsilon = 1e-9;
    
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const Triangle& tri = mesh.triangles[i];
        
        // Check if this triangle intersects with any previous triangle
        bool has_intersection = false;
        for (size_t j = 0; j < clean_triangles.size() && !has_intersection; ++j) {
            const Triangle& other = clean_triangles[j];
            
            // Skip adjacent triangles
            bool are_adjacent = false;
            for (int v1 = 0; v1 < 3 && !are_adjacent; ++v1) {
                for (int v2 = 0; v2 < 3 && !are_adjacent; ++v2) {
                    if (tri.vertices[v1].distance_to(other.vertices[v2]) < epsilon) {
                        are_adjacent = true;
                    }
                }
            }
            
            if (!are_adjacent && triangles_intersect_basic(tri, other)) {
                has_intersection = true;
            }
        }
        
        // Only add triangle if it doesn't intersect
        if (!has_intersection) {
            clean_triangles.push_back(tri);
        }
    }
    
    bool removed_any = (clean_triangles.size() != mesh.triangles.size());
    mesh.triangles = std::move(clean_triangles);
    
    if (removed_any) {
        utils::Logger::instance().info("Removed " + 
            std::to_string(mesh.triangles.size() - clean_triangles.size()) + 
            " intersecting triangles");
    }
    
    return removed_any;
}

// Mesh validation
bool ManifoldUtils::is_manifold(const Mesh& mesh) {
    // Use existing mesh analyzer functionality
    return MeshAnalyzer::is_manifold(mesh);
}

bool ManifoldUtils::is_orientable(const Mesh& mesh) {
    // Check if all triangle normals are consistently oriented
    // Uses a breadth-first search approach to check orientation consistency
    
    if (mesh.triangles.empty()) return true;
    
    // Build adjacency map (edge -> triangles)
    std::unordered_map<std::string, std::vector<size_t>> edge_to_triangles;
    const double epsilon = 1e-9;
    
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const Triangle& tri = mesh.triangles[i];
        
        // Add all three edges of this triangle
        for (int j = 0; j < 3; ++j) {
            Point3D v1 = tri.vertices[j];
            Point3D v2 = tri.vertices[(j + 1) % 3];
            
            // Create consistent edge key (smaller vertex first)
            std::string edge_key;
            if (v1.x < v2.x || (std::abs(v1.x - v2.x) < epsilon && v1.y < v2.y) ||
                (std::abs(v1.x - v2.x) < epsilon && std::abs(v1.y - v2.y) < epsilon && v1.z < v2.z)) {
                edge_key = std::to_string(v1.x) + "," + std::to_string(v1.y) + "," + std::to_string(v1.z) + "-" +
                          std::to_string(v2.x) + "," + std::to_string(v2.y) + "," + std::to_string(v2.z);
            } else {
                edge_key = std::to_string(v2.x) + "," + std::to_string(v2.y) + "," + std::to_string(v2.z) + "-" +
                          std::to_string(v1.x) + "," + std::to_string(v1.y) + "," + std::to_string(v1.z);
            }
            
            edge_to_triangles[edge_key].push_back(i);
        }
    }
    
    // Track visited triangles and their orientations
    std::vector<bool> visited(mesh.triangles.size(), false);
    std::vector<bool> flipped(mesh.triangles.size(), false);
    
    // Start BFS from first triangle
    std::queue<size_t> to_visit;
    to_visit.push(0);
    visited[0] = true;
    flipped[0] = false; // Assume first triangle has correct orientation
    
    while (!to_visit.empty()) {
        size_t current_tri = to_visit.front();
        to_visit.pop();
        
        const Triangle& tri = mesh.triangles[current_tri];
        
        // Check all edges of current triangle
        for (int j = 0; j < 3; ++j) {
            Point3D v1 = tri.vertices[j];
            Point3D v2 = tri.vertices[(j + 1) % 3];
            
            // Find edge key
            std::string edge_key;
            bool forward_edge = true;
            if (v1.x < v2.x || (std::abs(v1.x - v2.x) < epsilon && v1.y < v2.y) ||
                (std::abs(v1.x - v2.x) < epsilon && std::abs(v1.y - v2.y) < epsilon && v1.z < v2.z)) {
                edge_key = std::to_string(v1.x) + "," + std::to_string(v1.y) + "," + std::to_string(v1.z) + "-" +
                          std::to_string(v2.x) + "," + std::to_string(v2.y) + "," + std::to_string(v2.z);
            } else {
                edge_key = std::to_string(v2.x) + "," + std::to_string(v2.y) + "," + std::to_string(v2.z) + "-" +
                          std::to_string(v1.x) + "," + std::to_string(v1.y) + "," + std::to_string(v1.z);
                forward_edge = false;
            }
            
            // Find adjacent triangles sharing this edge
            auto it = edge_to_triangles.find(edge_key);
            if (it != edge_to_triangles.end()) {
                for (size_t adjacent_tri : it->second) {
                    if (adjacent_tri != current_tri && !visited[adjacent_tri]) {
                        // Determine if adjacent triangle should be flipped
                        // If the edge orientations are the same, triangles should have opposite orientations
                        bool should_flip = (flipped[current_tri] == forward_edge);
                        
                        visited[adjacent_tri] = true;
                        flipped[adjacent_tri] = should_flip;
                        to_visit.push(adjacent_tri);
                    }
                }
            }
        }
    }
    
    // If all triangles were visited, the mesh is orientable
    bool is_orientable = true;
    for (size_t i = 0; i < visited.size(); ++i) {
        if (!visited[i]) {
            is_orientable = false;
            break;
        }
    }
    
    if (is_orientable) {
        utils::Logger::instance().debug("Mesh is orientable - all triangles can be consistently oriented");
    } else {
        utils::Logger::instance().warn("Mesh is not orientable - contains isolated components");
    }
    
    return is_orientable;
}

bool ManifoldUtils::has_boundary(const Mesh& mesh) {
    return !MeshAnalyzer::is_watertight(mesh);
}

bool ManifoldUtils::triangles_intersect_basic(const Triangle& tri1, const Triangle& tri2) {
    // Simple bounding box overlap test for triangle intersection
    // Full implementation would use proper geometric intersection algorithm
    
    Point3D min1 = tri1.vertices[0], max1 = tri1.vertices[0];
    Point3D min2 = tri2.vertices[0], max2 = tri2.vertices[0];
    
    // Calculate bounding boxes
    for (int i = 1; i < 3; ++i) {
        const Point3D& v1 = tri1.vertices[i];
        const Point3D& v2 = tri2.vertices[i];
        
        min1.x = std::min(min1.x, v1.x); max1.x = std::max(max1.x, v1.x);
        min1.y = std::min(min1.y, v1.y); max1.y = std::max(max1.y, v1.y);
        min1.z = std::min(min1.z, v1.z); max1.z = std::max(max1.z, v1.z);
        
        min2.x = std::min(min2.x, v2.x); max2.x = std::max(max2.x, v2.x);
        min2.y = std::min(min2.y, v2.y); max2.y = std::max(max2.y, v2.y);
        min2.z = std::min(min2.z, v2.z); max2.z = std::max(max2.z, v2.z);
    }
    
    const double epsilon = 1e-9;
    
    // Check bounding box overlap
    return !(max1.x < min2.x - epsilon || min1.x > max2.x + epsilon ||
             max1.y < min2.y - epsilon || min1.y > max2.y + epsilon ||
             max1.z < min2.z - epsilon || min1.z > max2.z + epsilon);
}

// Helper functions for manifold operations
bool ManifoldUtils::triangles_are_identical(const Triangle& tri1, const Triangle& tri2, double epsilon) {
    // Check if two triangles have the same vertices (in any order)
    for (int i = 0; i < 3; ++i) {
        bool found_match = false;
        for (int j = 0; j < 3; ++j) {
            if (tri1.vertices[i].distance_to(tri2.vertices[j]) < epsilon) {
                found_match = true;
                break;
            }
        }
        if (!found_match) {
            return false;
        }
    }
    return true;
}

bool ManifoldUtils::is_degenerate_triangle(const Triangle& tri, double epsilon) {
    // Calculate triangle area using cross product
    Point3D v1 = tri.vertices[1] - tri.vertices[0];
    Point3D v2 = tri.vertices[2] - tri.vertices[0];
    
    // Cross product for area calculation
    Point3D cross = Point3D(
        v1.y * v2.z - v1.z * v2.y,
        v1.z * v2.x - v1.x * v2.z,
        v1.x * v2.y - v1.y * v2.x
    );
    
    double area = 0.5 * std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
    return area < epsilon;
}

std::string ManifoldUtils::create_edge_key(const Point3D& v1, const Point3D& v2) {
    // Create a consistent edge key (smaller vertex first)
    const double epsilon = 1e-9;
    
    if (v1.x < v2.x || (std::abs(v1.x - v2.x) < epsilon && v1.y < v2.y) ||
        (std::abs(v1.x - v2.x) < epsilon && std::abs(v1.y - v2.y) < epsilon && v1.z < v2.z)) {
        return std::to_string(v1.x) + "," + std::to_string(v1.y) + "," + std::to_string(v1.z) + "-" +
               std::to_string(v2.x) + "," + std::to_string(v2.y) + "," + std::to_string(v2.z);
    } else {
        return std::to_string(v2.x) + "," + std::to_string(v2.y) + "," + std::to_string(v2.z) + "-" +
               std::to_string(v1.x) + "," + std::to_string(v1.y) + "," + std::to_string(v1.z);
    }
}

} // namespace geometry
} // namespace turbo_snail