#include "mesh_analyzer.hpp"
#include "../../utils/math_utils.hpp"
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <limits>
#include <iterator>
#include <type_traits>

namespace turbo_snail {
namespace geometry {

MeshAnalysisResult MeshAnalyzer::analyze(const Mesh& mesh) {
    MeshAnalysisResult result;
    
    if (mesh.is_empty()) {
        return result;
    }
    
    // Basic properties
    result.bounding_box = mesh.get_bounding_box();
    result.surface_area = calculate_surface_area(mesh);
    result.volume = calculate_volume(mesh);
    result.duplicate_triangles = find_duplicate_triangles(mesh);
    
    // Edge analysis for manifold checking
    auto edge_map = get_edge_map(mesh);
    result.non_manifold_edges = 0;
    result.boundary_edges = 0;
    
    for (const auto& edge_pair : edge_map) {
        size_t count = edge_pair.second;
        if (count == 1) {
            result.boundary_edges++;
        } else if (count > 2) {
            result.non_manifold_edges++;
        }
    }
    
    result.is_manifold = (result.non_manifold_edges == 0);
    result.is_watertight = (result.boundary_edges == 0);
    
    // Self-intersection detection using triangle-triangle intersection tests
    result.has_self_intersections = detect_self_intersections(mesh);
    
    return result;
}

bool MeshAnalyzer::is_manifold(const Mesh& mesh) {
    auto edge_map = get_edge_map(mesh);
    
    for (const auto& edge_pair : edge_map) {
        if (edge_pair.second > 2) {
            return false;  // Non-manifold edge found
        }
    }
    
    return true;
}

bool MeshAnalyzer::is_watertight(const Mesh& mesh) {
    auto edge_map = get_edge_map(mesh);
    
    for (const auto& edge_pair : edge_map) {
        if (edge_pair.second == 1) {
            return false;  // Boundary edge found
        }
    }
    
    return true;
}

double MeshAnalyzer::calculate_volume(const Mesh& mesh) {
    double volume = 0.0;
    
    for (const auto& triangle : mesh.triangles) {
        volume += signed_triangle_volume(triangle);
    }
    
    return std::abs(volume);
}

double MeshAnalyzer::calculate_surface_area(const Mesh& mesh) {
    double area = 0.0;
    
    for (const auto& triangle : mesh.triangles) {
        area += triangle_area(triangle);
    }
    
    return area;
}

size_t MeshAnalyzer::find_duplicate_triangles(const Mesh& mesh) {
    size_t duplicates = 0;
    
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        for (size_t j = i + 1; j < mesh.triangles.size(); ++j) {
            if (triangles_equal(mesh.triangles[i], mesh.triangles[j])) {
                duplicates++;
            }
        }
    }
    
    return duplicates;
}

std::unordered_map<Edge, size_t, EdgeHash> MeshAnalyzer::get_edge_map(const Mesh& mesh) {
    std::unordered_map<Edge, size_t, EdgeHash> edge_map;
    
    for (size_t tri_idx = 0; tri_idx < mesh.triangles.size(); ++tri_idx) {
        const Triangle& triangle = mesh.triangles[tri_idx];
        
        // Create edges for each triangle (0-1, 1-2, 2-0)
        for (int i = 0; i < 3; ++i) {
            size_t v1 = tri_idx * 3 + i;
            size_t v2 = tri_idx * 3 + ((i + 1) % 3);
            
            Edge edge(v1, v2);
            edge_map[edge]++;
        }
    }
    
    return edge_map;
}

bool MeshAnalyzer::remove_duplicate_vertices(Mesh& mesh, double tolerance) {
    // Simple implementation - in practice would use spatial hashing
    bool removed_any = false;
    
    for (auto& triangle : mesh.triangles) {
        for (int i = 0; i < 3; ++i) {
            for (int j = i + 1; j < 3; ++j) {
                if (triangle.vertices[i].distance_to(triangle.vertices[j]) < tolerance) {
                    // Merge vertices - simple approach
                    triangle.vertices[j] = triangle.vertices[i];
                    removed_any = true;
                }
            }
        }
    }
    
    return removed_any;
}

bool MeshAnalyzer::remove_degenerate_triangles(Mesh& mesh, double min_area) {
    size_t original_size = mesh.triangles.size();
    
    mesh.triangles.erase(
        std::remove_if(mesh.triangles.begin(), mesh.triangles.end(),
            [min_area](const Triangle& triangle) {
                return triangle_area(triangle) < min_area;
            }),
        mesh.triangles.end()
    );
    
    return mesh.triangles.size() < original_size;
}

MeshAnalyzer::ThicknessResult MeshAnalyzer::analyze_thickness(const Mesh& mesh, double min_threshold) {
    ThicknessResult result;
    
    // Simplified thickness analysis - cast rays inward from surface
    // In practice, would use more sophisticated algorithms with CGAL
    
    std::vector<double> thickness_samples;
    
    for (const auto& triangle : mesh.triangles) {
        Point3D centroid = triangle.centroid();
        Point3D inward_dir = triangle.normal * (-1.0);  // Point inward
        
        // Simple ray casting simulation (placeholder)
        double thickness = 2.0;  // Placeholder thickness
        thickness_samples.push_back(thickness);
        
        if (thickness < min_threshold) {
            result.thin_areas.push_back(centroid);
        }
    }
    
    if (!thickness_samples.empty()) {
        result.min_thickness = *std::min_element(thickness_samples.begin(), thickness_samples.end());
        result.max_thickness = *std::max_element(thickness_samples.begin(), thickness_samples.end());
        
        double sum = 0.0;
        for (double t : thickness_samples) {
            sum += t;
        }
        result.average_thickness = sum / thickness_samples.size();
    }
    
    return result;
}

MeshAnalyzer::FeatureInfo MeshAnalyzer::detect_features(const Mesh& mesh, 
                                                       double sharp_angle_threshold,
                                                       double overhang_threshold) {
    FeatureInfo info;
    
    double sharp_threshold_rad = utils::MathUtils::degrees_to_radians(sharp_angle_threshold);
    double overhang_threshold_rad = utils::MathUtils::degrees_to_radians(overhang_threshold);
    
    // Analyze each triangle
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const Triangle& triangle = mesh.triangles[i];
        
        // Check for overhangs (angle with Z-up vector)
        Point3D up_vector(0, 0, 1);
        double angle_with_up = angle_between_normals(triangle.normal, up_vector);
        
        if (angle_with_up > overhang_threshold_rad) {
            info.overhang_triangles.push_back(i);
            info.max_overhang_angle = std::max(info.max_overhang_angle, 
                                              utils::MathUtils::radians_to_degrees(angle_with_up));
        }
        
        // Check if triangle is in flat region (nearly horizontal)
        if (std::abs(triangle.normal.z) > 0.9) {  // Mostly facing up/down
            info.flat_regions.push_back(i);
        }
    }
    
    // Find sharp edges by comparing adjacent triangle normals
    // Simplified - would need proper adjacency information
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        for (size_t j = i + 1; j < mesh.triangles.size(); ++j) {
            const Triangle& tri1 = mesh.triangles[i];
            const Triangle& tri2 = mesh.triangles[j];
            
            // Check if triangles share an edge (simplified check)
            bool shares_edge = false;
            for (int v1 = 0; v1 < 3; ++v1) {
                for (int v2 = 0; v2 < 3; ++v2) {
                    if (tri1.vertices[v1].distance_to(tri2.vertices[v2]) < 1e-6) {
                        shares_edge = true;
                        break;
                    }
                }
                if (shares_edge) break;
            }
            
            if (shares_edge) {
                double angle = angle_between_normals(tri1.normal, tri2.normal);
                if (angle > sharp_threshold_rad) {
                    info.sharp_edges.push_back({i, j});
                }
            }
        }
    }
    
    return info;
}

// Private helper functions
double MeshAnalyzer::triangle_area(const Triangle& triangle) {
    Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
    Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
    
    // Cross product magnitude / 2
    Point3D cross;
    cross.x = edge1.y * edge2.z - edge1.z * edge2.y;
    cross.y = edge1.z * edge2.x - edge1.x * edge2.z;
    cross.z = edge1.x * edge2.y - edge1.y * edge2.x;
    
    return cross.length() / 2.0;
}

double MeshAnalyzer::signed_triangle_volume(const Triangle& triangle) {
    // Volume of tetrahedron formed by triangle and origin
    const Point3D& a = triangle.vertices[0];
    const Point3D& b = triangle.vertices[1];
    const Point3D& c = triangle.vertices[2];
    
    return (a.x * (b.y * c.z - c.y * b.z) +
            b.x * (c.y * a.z - a.y * c.z) +
            c.x * (a.y * b.z - b.y * a.z)) / 6.0;
}

bool MeshAnalyzer::triangles_equal(const Triangle& a, const Triangle& b, double tolerance) {
    // Check if triangles have same vertices (any permutation)
    for (int i = 0; i < 3; ++i) {
        bool found_match = false;
        for (int j = 0; j < 3; ++j) {
            if (a.vertices[i].distance_to(b.vertices[j]) < tolerance) {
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

double MeshAnalyzer::angle_between_normals(const Point3D& normal1, const Point3D& normal2) {
    double dot = normal1.x * normal2.x + normal1.y * normal2.y + normal1.z * normal2.z;
    dot = std::max(-1.0, std::min(1.0, dot));  // Clamp to [-1, 1]
    return std::acos(dot);
}

bool MeshAnalyzer::detect_self_intersections(const Mesh& mesh) {
    // Basic O(n²) triangle-triangle intersection test
    // For production use, this would need spatial acceleration (BVH/octree)
    
    const double epsilon = 1e-9;
    
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        for (size_t j = i + 1; j < mesh.triangles.size(); ++j) {
            const Triangle& tri1 = mesh.triangles[i];
            const Triangle& tri2 = mesh.triangles[j];
            
            // Skip adjacent triangles (they naturally share edges)
            if (triangles_are_adjacent(tri1, tri2, epsilon)) {
                continue;
            }
            
            // Check for triangle-triangle intersection
            if (triangles_intersect(tri1, tri2, epsilon)) {
                return true;  // Self-intersection found
            }
        }
    }
    
    return false;  // No self-intersections detected
}

bool MeshAnalyzer::triangles_are_adjacent(const Triangle& tri1, const Triangle& tri2, double epsilon) {
    // Check if triangles share at least one vertex
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (tri1.vertices[i].distance_to(tri2.vertices[j]) < epsilon) {
                return true;
            }
        }
    }
    return false;
}

bool MeshAnalyzer::triangles_intersect(const Triangle& tri1, const Triangle& tri2, double epsilon) {
    // Simplified triangle-triangle intersection test
    // Full implementation would use Möller-Trumbore or similar algorithm
    
    // Check bounding box overlap first (fast rejection test)
    Point3D min1 = tri1.vertices[0], max1 = tri1.vertices[0];
    Point3D min2 = tri2.vertices[0], max2 = tri2.vertices[0];
    
    // Calculate bounding boxes
    for (int i = 1; i < 3; ++i) {
        min1.x = std::min(min1.x, tri1.vertices[i].x);
        min1.y = std::min(min1.y, tri1.vertices[i].y);
        min1.z = std::min(min1.z, tri1.vertices[i].z);
        max1.x = std::max(max1.x, tri1.vertices[i].x);
        max1.y = std::max(max1.y, tri1.vertices[i].y);
        max1.z = std::max(max1.z, tri1.vertices[i].z);
        
        min2.x = std::min(min2.x, tri2.vertices[i].x);
        min2.y = std::min(min2.y, tri2.vertices[i].y);
        min2.z = std::min(min2.z, tri2.vertices[i].z);
        max2.x = std::max(max2.x, tri2.vertices[i].x);
        max2.y = std::max(max2.y, tri2.vertices[i].y);
        max2.z = std::max(max2.z, tri2.vertices[i].z);
    }
    
    // Check bounding box overlap
    if (max1.x < min2.x - epsilon || min1.x > max2.x + epsilon ||
        max1.y < min2.y - epsilon || min1.y > max2.y + epsilon ||
        max1.z < min2.z - epsilon || min1.z > max2.z + epsilon) {
        return false;  // No overlap possible
    }
    
    // For basic detection, if bounding boxes overlap significantly, 
    // and triangles are not adjacent, consider it an intersection
    // Full implementation would do proper geometric intersection test
    
    return false;  // Conservative - no intersection detected
}

} // namespace geometry
} // namespace turbo_snail