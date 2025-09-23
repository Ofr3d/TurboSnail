/**
 * @file mesh_repair.cpp
 * @brief Implementation of mesh repair and validation algorithms
 */

#include "mesh_repair.hpp"
#include "geometry_queries.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <sstream>

namespace turbo_snail {
namespace geometry {

// Validate mesh integrity and quality
MeshValidationResult MeshRepair::validate_mesh(const Mesh& mesh, bool use_connected_mesh) {
    MeshValidationResult result;
    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        if (mesh.triangles.empty()) {
            result.is_valid = false;
            result.issues.push_back("Mesh is empty");
            return result;
        }

        result.triangle_count = mesh.triangles.size();
        result.vertex_count = mesh.vertices.size();

        // Basic geometry validation
        validate_geometry(mesh, result);

        // Detailed topology validation using connected mesh
        if (use_connected_mesh) {
            validate_topology(mesh, result);
        }

        // Quality assessment
        validate_quality(mesh, result);

        // Calculate overall quality score
        result.mesh_quality_score = calculate_quality_score(mesh);

        result.is_valid = result.issues.empty() ||
                         (result.degenerate_triangle_count == 0 &&
                          result.non_manifold_edge_count == 0 &&
                          !result.has_self_intersections);

        auto end_time = std::chrono::high_resolution_clock::now();
        result.issues.push_back("Validation completed in " +
                               std::to_string(std::chrono::duration<double, std::milli>(end_time - start_time).count()) +
                               " ms");

    } catch (const std::exception& e) {
        result.is_valid = false;
        result.issues.push_back("Validation failed: " + std::string(e.what()));
    }

    return result;
}

// Validate basic geometry properties
void MeshRepair::validate_geometry(const Mesh& mesh, MeshValidationResult& result) {
    result.surface_area = 0.0;
    result.minimum_triangle_area = std::numeric_limits<float>::max();
    result.maximum_triangle_area = 0.0;
    double total_area = 0.0;

    std::unordered_set<size_t> used_vertices;

    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const Triangle& triangle = mesh.triangles[i];

        // Check triangle validity
        if (is_triangle_degenerate(triangle, result.minimum_triangle_area)) {
            result.degenerate_triangle_count++;
            result.problematic_triangles.push_back(i);
            result.has_degenerate_triangles = true;
        }

        // Calculate triangle area
        double area = triangle.area();
        total_area += area;
        result.minimum_triangle_area = std::min(result.minimum_triangle_area, static_cast<float>(area));
        result.maximum_triangle_area = std::max(result.maximum_triangle_area, static_cast<float>(area));

        // Track used vertices
        for (const auto& vertex : triangle.vertices) {
            for (size_t j = 0; j < mesh.vertices.size(); ++j) {
                if (mesh.vertices[j].distance_to(vertex) < 1e-10) {
                    used_vertices.insert(j);
                    break;
                }
            }
        }

        // Check for duplicate faces
        for (size_t j = i + 1; j < mesh.triangles.size(); ++j) {
            if (are_triangles_duplicate(triangle, mesh.triangles[j])) {
                result.has_duplicate_faces = true;
                result.problematic_triangles.push_back(i);
                result.problematic_triangles.push_back(j);
            }
        }
    }

    result.surface_area = static_cast<float>(total_area);
    result.average_triangle_area = static_cast<float>(total_area / mesh.triangles.size());

    // Check for isolated vertices
    result.isolated_vertex_count = mesh.vertices.size() - used_vertices.size();
    result.has_isolated_vertices = result.isolated_vertex_count > 0;

    // Calculate mesh volume
    result.volume = static_cast<float>(GeometryQueries::calculate_mesh_volume(mesh));
}

// Validate mesh topology using connected mesh
void MeshRepair::validate_topology(const Mesh& mesh, MeshValidationResult& result) {
    try {
        ConnectedMesh connected_mesh;
        auto build_result = connected_mesh.build_from_mesh(mesh);

        if (!build_result.success) {
            result.issues.push_back("Failed to build connected mesh: " + build_result.error_message);
            return;
        }

        result.is_manifold = connected_mesh.is_manifold();
        result.is_watertight = connected_mesh.is_watertight();

        auto boundary_edges = connected_mesh.find_boundary_edges();
        auto non_manifold_edges = connected_mesh.find_non_manifold_edges();

        result.boundary_edge_count = boundary_edges.size();
        result.non_manifold_edge_count = non_manifold_edges.size();
        result.has_holes = !boundary_edges.empty();
        result.has_non_manifold_edges = !non_manifold_edges.empty();

        result.edge_count = connected_mesh.edge_count();

        // Check for self-intersections (simplified check)
        detect_problems(connected_mesh, result);

    } catch (const std::exception& e) {
        result.issues.push_back("Topology validation failed: " + std::string(e.what()));
    }
}

// Validate mesh quality
void MeshRepair::validate_quality(const Mesh& mesh, MeshValidationResult& result) {
    if (result.degenerate_triangle_count > 0) {
        result.issues.push_back("Mesh contains " + std::to_string(result.degenerate_triangle_count) +
                               " degenerate triangles");
    }

    if (result.non_manifold_edge_count > 0) {
        result.issues.push_back("Mesh contains " + std::to_string(result.non_manifold_edge_count) +
                               " non-manifold edges");
    }

    if (result.has_holes) {
        result.issues.push_back("Mesh has " + std::to_string(result.boundary_edge_count) +
                               " boundary edges (not watertight)");
    }

    if (result.has_isolated_vertices) {
        result.issues.push_back("Mesh contains " + std::to_string(result.isolated_vertex_count) +
                               " isolated vertices");
    }

    if (result.has_duplicate_faces) {
        result.issues.push_back("Mesh contains duplicate faces");
    }

    if (result.volume < 0) {
        result.issues.push_back("Mesh has negative volume (inconsistent normals)");
        result.has_inconsistent_normals = true;
    }
}

// Detect problems using connected mesh
void MeshRepair::detect_problems(const ConnectedMesh& connected_mesh, MeshValidationResult& result) {
    // Check for self-intersections (simplified)
    auto non_manifold_edges = connected_mesh.find_non_manifold_edges();
    if (!non_manifold_edges.empty()) {
        result.has_self_intersections = true;
        result.self_intersection_count = non_manifold_edges.size();
        result.problematic_edges.insert(result.problematic_edges.end(),
                                     non_manifold_edges.begin(), non_manifold_edges.end());
    }

    // Check for holes
    auto boundary_edges = connected_mesh.find_boundary_edges();
    if (!boundary_edges.empty()) {
        auto holes = find_holes(connected_mesh);
        result.hole_count = holes.size();
    }
}

// Repair mesh with specified options
MeshRepairResult MeshRepair::repair_mesh(Mesh& mesh, const MeshRepairOptions& options,
                                        std::function<void(float)> progress_callback) {
    MeshRepairResult result;
    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Initial validation
        MeshValidationResult initial_validation = validate_mesh(mesh, true);
        result.initial_quality = initial_validation.mesh_quality_score;

        report_progress(0.0f, progress_callback);

        // Apply repairs based on options
        if (options.remove_degenerate_triangles) {
            size_t removed = remove_degenerate_triangles(mesh, options.minimum_triangle_area);
            result.degenerate_triangles_removed = removed;
            report_progress(0.2f, progress_callback);
        }

        if (options.remove_duplicate_faces) {
            size_t removed = remove_duplicate_faces(mesh);
            result.duplicate_faces_removed = removed;
            report_progress(0.4f, progress_callback);
        }

        if (options.merge_nearby_vertices) {
            size_t merged = merge_nearby_vertices(mesh, options.vertex_merge_tolerance);
            result.vertices_merged = merged;
            report_progress(0.6f, progress_callback);
        }

        if (options.fix_inconsistent_normals) {
            size_t fixed = fix_normals(mesh);
            result.normals_fixed = fixed;
            report_progress(0.8f, progress_callback);
        }

        if (options.fill_holes) {
            size_t filled = make_watertight(mesh, options.hole_filling_max_size);
            result.holes_filled = filled;
        }

        if (options.remove_isolated_vertices) {
            size_t removed = remove_isolated_vertices(mesh);
            result.isolated_vertices_removed = removed;
        }

        report_progress(1.0f, progress_callback);

        // Final validation
        MeshValidationResult final_validation = validate_mesh(mesh, true);
        result.final_quality = final_validation.mesh_quality_score;
        result.quality_improvement = result.final_quality - result.initial_quality;

        auto end_time = std::chrono::high_resolution_clock::now();
        result.repair_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
        result.success = true;

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = std::string("Repair failed: ") + e.what();
    }

    return result;
}

// Quick validation
bool MeshRepair::quick_validate(const Mesh& mesh) {
    if (mesh.triangles.empty()) {
        return false;
    }

    // Basic checks
    for (const auto& triangle : mesh.triangles) {
        if (is_triangle_degenerate(triangle)) {
            return false;
        }
    }

    return true;
}

// Make mesh watertight
size_t MeshRepair::make_watertight(Mesh& mesh, double max_hole_size) {
    try {
        ConnectedMesh connected_mesh;
        auto build_result = connected_mesh.build_from_mesh(mesh);

        if (!build_result.success) {
            return 0;
        }

        auto holes = find_holes(connected_mesh);
        size_t holes_filled = 0;

        for (const auto& hole : holes) {
            if (fill_hole(mesh, hole, max_hole_size)) {
                holes_filled++;
            }
        }

        return holes_filled;

    } catch (const std::exception&) {
        return 0;
    }
}

// Remove degenerate triangles
size_t MeshRepair::remove_degenerate_triangles(Mesh& mesh, double min_area) {
    size_t original_count = mesh.triangles.size();

    mesh.triangles.erase(
        std::remove_if(mesh.triangles.begin(), mesh.triangles.end(),
                       [this, min_area](const Triangle& triangle) {
                           return is_triangle_degenerate(triangle, min_area);
                       }),
        mesh.triangles.end());

    return original_count - mesh.triangles.size();
}

// Merge nearby vertices
size_t MeshRepair::merge_nearby_vertices(Mesh& mesh, double tolerance) {
    if (mesh.vertices.empty()) {
        return 0;
    }

    size_t merged_count = 0;
    std::vector<bool> merged(mesh.vertices.size(), false);

    for (size_t i = 0; i < mesh.vertices.size(); ++i) {
        if (merged[i]) continue;

        for (size_t j = i + 1; j < mesh.vertices.size(); ++j) {
            if (merged[j]) continue;

            if (mesh.vertices[i].distance_to(mesh.vertices[j]) <= tolerance) {
                // Merge vertex j into vertex i
                for (auto& triangle : mesh.triangles) {
                    for (auto& vertex : triangle.vertices) {
                        if (vertex.distance_to(mesh.vertices[j]) < tolerance) {
                            vertex = mesh.vertices[i];
                            merged_count++;
                        }
                    }
                }
                merged[j] = true;
            }
        }
    }

    // Remove merged vertices
    mesh.vertices.erase(
        std::remove_if(mesh.vertices.begin(), mesh.vertices.end(),
                       [&merged](const Point3D&) {
                           size_t idx = &mesh.vertices[&vertex - &mesh.vertices[0]] - &mesh.vertices[0];
                           return merged[idx];
                       }),
        mesh.vertices.end());

    return merged_count;
}

// Fix inconsistent normals
size_t MeshRepair::fix_normals(Mesh& mesh) {
    size_t fixed_count = 0;

    // Calculate mesh center
    Point3D center(0, 0, 0);
    for (const auto& vertex : mesh.vertices) {
        center.x += vertex.x;
        center.y += vertex.y;
        center.z += vertex.z;
    }
    center.x /= mesh.vertices.size();
    center.y /= mesh.vertices.size();
    center.z /= mesh.vertices.size();

    for (auto& triangle : mesh.triangles) {
        Point3D centroid = triangle.centroid();
        Vector3D to_center = center - centroid;

        // Check if normal points inward
        if (triangle.normal.dot(to_center) > 0) {
            // Flip triangle vertices to reverse normal
            std::swap(triangle.vertices[1], triangle.vertices[2]);
            triangle.calculate_normal();
            fixed_count++;
        }
    }

    return fixed_count;
}

// Remove isolated vertices
size_t MeshRepair::remove_isolated_vertices(Mesh& mesh) {
    if (mesh.vertices.empty()) {
        return 0;
    }

    std::vector<bool> used(mesh.vertices.size(), false);

    // Mark used vertices
    for (const auto& triangle : mesh.triangles) {
        for (const auto& vertex : triangle.vertices) {
            for (size_t i = 0; i < mesh.vertices.size(); ++i) {
                if (mesh.vertices[i].distance_to(vertex) < 1e-10) {
                    used[i] = true;
                    break;
                }
            }
        }
    }

    // Remove unused vertices
    size_t original_count = mesh.vertices.size();
    mesh.vertices.erase(
        std::remove_if(mesh.vertices.begin(), mesh.vertices.end(),
                       [&used](const Point3D&) {
                           size_t idx = &mesh.vertices[&vertex - &mesh.vertices[0]] - &mesh.vertices[0];
                           return !used[idx];
                       }),
        mesh.vertices.end());

    return original_count - mesh.vertices.size();
}

// Remove duplicate faces
size_t MeshRepair::remove_duplicate_faces(Mesh& mesh) {
    size_t original_count = mesh.triangles.size();

    mesh.triangles.erase(
        std::unique(mesh.triangles.begin(), mesh.triangles.end(),
                   [this](const Triangle& a, const Triangle& b) {
                       return are_triangles_duplicate(a, b);
                   }),
        mesh.triangles.end());

    return original_count - mesh.triangles.size();
}

// Fix self-intersections (simplified)
size_t MeshRepair::fix_self_intersections(Mesh& mesh, int iterations) {
    size_t resolved_count = 0;

    for (int iter = 0; iter < iterations; ++iter) {
        auto intersections = find_self_intersections(mesh);

        for (const auto& intersection : intersections) {
            if (resolve_intersection(mesh, intersection)) {
                resolved_count++;
            }
        }
    }

    return resolved_count;
}

// Calculate mesh quality score
float MeshRepair::calculate_quality_score(const Mesh& mesh) {
    if (mesh.triangles.empty()) {
        return 0.0f;
    }

    float score = 1.0f;
    MeshValidationResult validation = validate_mesh(mesh, false);

    // Deduct points for various issues
    if (validation.degenerate_triangle_count > 0) {
        score *= 0.7f;
    }

    if (validation.has_non_manifold_edges) {
        score *= 0.8f;
    }

    if (validation.has_holes) {
        score *= 0.9f;
    }

    if (validation.has_self_intersections) {
        score *= 0.6f;
    }

    if (validation.has_isolated_vertices) {
        score *= 0.95f;
    }

    return std::max(0.0f, std::min(1.0f, score));
}

// Generate repair report
std::string MeshRepair::generate_report(const MeshValidationResult& validation_result,
                                        const MeshRepairResult& repair_result) {
    std::stringstream ss;

    ss << "=== Mesh Repair Report ===\n\n";

    ss << "Initial Quality Score: " << validation_result.mesh_quality_score << "\n";
    ss << "Final Quality Score: " << repair_result.final_quality << "\n";
    ss << "Quality Improvement: " << repair_result.quality_improvement << "\n";
    ss << "Repair Time: " << repair_result.repair_time_ms << " ms\n\n";

    ss << "=== Issues Found ===\n";
    if (validation_result.has_degenerate_triangles) {
        ss << "- Degenerate triangles: " << validation_result.degenerate_triangle_count << "\n";
    }
    if (validation_result.has_non_manifold_edges) {
        ss << "- Non-manifold edges: " << validation_result.non_manifold_edge_count << "\n";
    }
    if (validation_result.has_holes) {
        ss << "- Holes (boundary edges): " << validation_result.boundary_edge_count << "\n";
    }
    if (validation_result.has_self_intersections) {
        ss << "- Self-intersections: " << validation_result.self_intersection_count << "\n";
    }
    if (validation_result.has_isolated_vertices) {
        ss << "- Isolated vertices: " << validation_result.isolated_vertex_count << "\n";
    }
    if (validation_result.has_duplicate_faces) {
        ss << "- Duplicate faces: " << "Yes\n";
    }

    ss << "\n=== Repairs Applied ===\n";
    ss << "- Degenerate triangles removed: " << repair_result.degenerate_triangles_removed << "\n";
    ss << "- Vertices merged: " << repair_result.vertices_merged << "\n";
    ss << "- Normals fixed: " << repair_result.normals_fixed << "\n";
    ss << "- Holes filled: " << repair_result.holes_filled << "\n";
    ss << "- Isolated vertices removed: " << repair_result.isolated_vertices_removed << "\n";
    ss << "- Duplicate faces removed: " << repair_result.duplicate_faces_removed << "\n";
    ss << "- Self-intersections resolved: " << repair_result.self_intersections_resolved << "\n";

    return ss.str();
}

// Get recommended repair options
MeshRepairOptions MeshRepair::get_recommended_options(const MeshValidationResult& validation_result) {
    MeshRepairOptions options;

    if (validation_result.has_degenerate_triangles) {
        options.remove_degenerate_triangles = true;
    }

    if (validation_result.has_non_manifold_edges) {
        options.fix_non_manifold_edges = true;
        options.aggressive_repair = true;
    }

    if (validation_result.has_holes) {
        options.fill_holes = true;
    }

    if (validation_result.has_self_intersections) {
        options.resolve_self_intersections = true;
    }

    if (validation_result.has_isolated_vertices) {
        options.remove_isolated_vertices = true;
    }

    if (validation_result.has_duplicate_faces) {
        options.remove_duplicate_faces = true;
    }

    if (validation_result.has_inconsistent_normals) {
        options.fix_inconsistent_normals = true;
    }

    return options;
}

// Helper methods
bool MeshRepair::is_triangle_degenerate(const Triangle& triangle, double min_area) const {
    return triangle.area() < min_area;
}

bool MeshRepair::are_triangles_duplicate(const Triangle& t1, const Triangle& t2, double tolerance) const {
    // Check if triangles share the same vertices (in any order)
    std::vector<Point3D> vertices1 = {t1.vertices[0], t1.vertices[1], t1.vertices[2]};
    std::vector<Point3D> vertices2 = {t2.vertices[0], t2.vertices[1], t2.vertices[2]};

    int matches = 0;
    for (const auto& v1 : vertices1) {
        for (const auto& v2 : vertices2) {
            if (v1.distance_to(v2) < tolerance) {
                matches++;
                break;
            }
        }
    }

    return matches == 3;
}

// Find holes in mesh
std::vector<std::vector<size_t>> MeshRepair::find_holes(const ConnectedMesh& connected_mesh) const {
    std::vector<std::vector<size_t>> holes;
    auto boundary_edges = connected_mesh.find_boundary_edges();

    // Simple hole detection - this is a simplified version
    // A full implementation would trace boundary loops
    if (!boundary_edges.empty()) {
        holes.push_back(boundary_edges);
    }

    return holes;
}

// Fill a single hole
bool MeshRepair::fill_hole(Mesh& mesh, const std::vector<size_t>& hole_boundary, double max_hole_size) {
    if (hole_boundary.size() < 3) {
        return false;
    }

    // Simplified hole filling - just create a fan triangulation
    // A full implementation would use proper hole-filling algorithms
    std::vector<Point3D> boundary_vertices;
    for (size_t edge_idx : hole_boundary) {
        // This would need proper edge-to-vertex mapping
        // For now, return false as this is a simplified version
        return false;
    }

    // Create fan triangulation from hole boundary
    if (boundary_vertices.size() >= 3) {
        Point3D center(0, 0, 0);
        for (const auto& vertex : boundary_vertices) {
            center.x += vertex.x;
            center.y += vertex.y;
            center.z += vertex.z;
        }
        center.x /= boundary_vertices.size();
        center.y /= boundary_vertices.size();
        center.z /= boundary_vertices.size();

        for (size_t i = 0; i < boundary_vertices.size(); ++i) {
            size_t next_i = (i + 1) % boundary_vertices.size();
            Triangle triangle(center, boundary_vertices[i], boundary_vertices[next_i]);
            triangle.calculate_normal();
            mesh.triangles.push_back(triangle);
        }

        return true;
    }

    return false;
}

// Find self-intersections (simplified)
std::vector<std::pair<size_t, size_t>> MeshRepair::find_self_intersections(const Mesh& mesh) const {
    std::vector<std::pair<size_t, size_t>> intersections;

    // Simplified self-intersection detection
    // A full implementation would use spatial partitioning and robust intersection tests
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        for (size_t j = i + 1; j < mesh.triangles.size(); ++j) {
            if (GeometryQueries::triangle_triangle_intersection(mesh.triangles[i], mesh.triangles[j])) {
                intersections.emplace_back(i, j);
            }
        }
    }

    return intersections;
}

// Resolve self-intersection (simplified)
bool MeshRepair::resolve_intersection(Mesh& mesh, const std::pair<size_t, size_t>& intersecting_faces) {
    // Simplified intersection resolution - just remove one of the faces
    // A full implementation would use proper mesh surgery
    if (intersecting_faces.second < mesh.triangles.size()) {
        mesh.triangles.erase(mesh.triangles.begin() + intersecting_faces.second);
        return true;
    }
    return false;
}

// Report progress
void MeshRepair::report_progress(float progress, std::function<void(float)>& callback) const {
    if (callback) {
        callback(progress);
    }
}

} // namespace geometry
} // namespace turbo_snail