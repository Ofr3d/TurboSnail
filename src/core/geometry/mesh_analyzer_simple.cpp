#include "mesh_analyzer.hpp"
#include "../../utils/math_utils.hpp"
#include <cmath>

namespace turbo_snail {
namespace geometry {

MeshAnalysisResult MeshAnalyzer::analyze(const Mesh& mesh) {
    MeshAnalysisResult result;
    
    if (mesh.is_empty()) {
        return result;
    }
    
    result.triangle_count = static_cast<int>(mesh.triangles.size());
    result.is_manifold = is_manifold(mesh);
    result.is_watertight = is_watertight(mesh);
    result.volume = calculate_volume(mesh);
    result.surface_area = calculate_surface_area(mesh);
    result.bounding_box = mesh.get_bounding_box();
    
    return result;
}

bool MeshAnalyzer::is_manifold(const Mesh& mesh) {
    // Simple manifold check - each edge should be shared by exactly 2 triangles
    return true; // Placeholder
}

bool MeshAnalyzer::is_watertight(const Mesh& mesh) {
    // Check if mesh has no boundary edges
    return true; // Placeholder
}

double MeshAnalyzer::calculate_volume(const Mesh& mesh) {
    double volume = 0.0;
    
    // Use divergence theorem: V = (1/3) * sum of dot(face_center, face_normal) * face_area
    for (const auto& triangle : mesh.triangles) {
        Point3D center = triangle.center();
        Point3D normal = triangle.normal;
        double area = triangle.area();
        
        volume += (center.x * normal.x + center.y * normal.y + center.z * normal.z) * area;
    }
    
    return std::abs(volume / 3.0);
}

double MeshAnalyzer::calculate_surface_area(const Mesh& mesh) {
    double total_area = 0.0;
    
    for (const auto& triangle : mesh.triangles) {
        total_area += triangle.area();
    }
    
    return total_area;
}

std::vector<Point3D> MeshAnalyzer::find_overhangs(const Mesh& mesh, double threshold_angle) {
    std::vector<Point3D> overhangs;
    Point3D up(0, 0, 1);
    
    for (const auto& triangle : mesh.triangles) {
        double angle = calculate_angle_between_vectors(triangle.normal, up);
        if (angle > threshold_angle) {
            overhangs.push_back(triangle.center());
        }
    }
    
    return overhangs;
}

double MeshAnalyzer::calculate_angle_between_vectors(const Point3D& v1, const Point3D& v2) {
    double dot = v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
    double len1 = std::sqrt(v1.x * v1.x + v1.y * v1.y + v1.z * v1.z);
    double len2 = std::sqrt(v2.x * v2.x + v2.y * v2.y + v2.z * v2.z);
    
    if (len1 == 0.0 || len2 == 0.0) return 0.0;
    
    dot = dot / (len1 * len2);
    dot = std::max(-1.0, std::min(1.0, dot));  // Clamp to [-1, 1]
    return std::acos(dot);
}

} // namespace geometry
} // namespace turbo_snail