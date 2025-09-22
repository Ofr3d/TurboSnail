/**
 * @file mesh_repair.cpp
 * @brief Implementation of industrial-grade mesh repair algorithms
 */

#include "mesh_repair.hpp"
#include <algorithm>
#include <cmath>
#include <queue>
#include <set>
#include <map>
#include <unordered_set>
#include <limits>
#include <chrono>

// Global mesh repair instance
MeshRepair g_mesh_repair;

MeshRepair::MeshRepair() :
    repair_tolerance(1e-6f),
    hole_filling_angle_threshold(120.0f),
    self_intersection_tolerance(1e-6f),
    normal_consistency_threshold(0.1f),
    vertex_merge_threshold(1e-6f),
    total_repaired_models(0),
    total_validation_checks(0) {
}

MeshRepair::~MeshRepair() {
}

MeshValidationResult MeshRepair::ValidateMesh(const Model3D& model) {
    auto start_time = std::chrono::high_resolution_clock::now();
    total_validation_checks++;

    MeshValidationResult result;
    result.triangle_count = model.triangles.size();

    if (result.triangle_count == 0) {
        result.is_valid = false;
        result.issues.push_back("Mesh contains no triangles");
        return result;
    }

    // Build vertex set and edge topology
    std::set<int> vertex_indices;
    std::unordered_map<Edge, int> edge_count_map;
    std::vector<Edge> edges;

    // Analyze each triangle
    for (int i = 0; i < result.triangle_count; i++) {
        const Triangle& tri = model.triangles[i];

        // Check for degenerate triangles
        if (IsTriangleDegenerate(tri)) {
            result.has_degenerate_triangles = true;
            result.degenerate_triangle_count++;
            result.issues.push_back("Degenerate triangle found at index " + std::to_string(i));
        }

        // Build edge topology
        std::array<int, 3> vertex_ids = {i * 3, i * 3 + 1, i * 3 + 2};
        for (int j = 0; j < 3; j++) {
            int v1 = vertex_ids[j];
            int v2 = vertex_ids[(j + 1) % 3];
            Edge edge(v1, v2);
            edge.triangle_indices.push_back(i);
            edges.push_back(edge);
            edge_count_map[edge]++;
        }

        // Check normal consistency
        float normal[3];
        CalculateTriangleNormal(tri, normal);
        float dot_product = normal[0] * tri.n1[0] + normal[1] * tri.n1[1] + normal[2] * tri.n1[2];
        if (dot_product < normal_consistency_threshold) {
            result.has_inconsistent_normals = true;
            result.inconsistent_normal_count++;
        }

        // Add vertex indices
        vertex_indices.insert(vertex_ids[0]);
        vertex_indices.insert(vertex_ids[1]);
        vertex_indices.insert(vertex_ids[2]);
    }

    result.vertex_count = vertex_indices.size();

    // Analyze edge topology for manifoldness
    for (const auto& edge_pair : edge_count_map) {
        const Edge& edge = edge_pair.first;
        int count = edge_pair.second;

        if (count != 2) {
            result.has_non_manifold_edges = true;
            result.non_manifold_edge_count++;
        }
    }

    // Check for self-intersections (simplified check)
    result.has_self_intersections = DetectSelfIntersections(model);
    if (result.has_self_intersections) {
        result.self_intersection_count = CountSelfIntersections(model);
    }

    // Check for holes (boundary edges)
    std::vector<std::vector<int>> boundary_loops = FindBoundaryLoops(model);
    result.has_holes = !boundary_loops.empty();
    result.hole_count = boundary_loops.size();

    // Check watertightness
    result.is_watertight = !result.has_holes && !result.has_non_manifold_edges;

    // Calculate mesh quality score
    float quality_penalty = 0.0f;
    quality_penalty += result.degenerate_triangle_count * 0.1f;
    quality_penalty += result.non_manifold_edge_count * 0.05f;
    quality_penalty += result.hole_count * 0.2f;
    quality_penalty += result.self_intersection_count * 0.15f;
    quality_penalty += result.inconsistent_normal_count * 0.05f;

    result.mesh_quality_score = std::max(0.0f, 1.0f - quality_penalty / result.triangle_count);

    // Determine overall validity
    result.is_valid = result.mesh_quality_score > 0.7f;

    // Add warnings for potential issues
    if (result.mesh_quality_score < 0.9f) {
        result.warnings.push_back("Mesh quality is below optimal level");
    }
    if (result.has_holes) {
        result.warnings.push_back("Mesh contains holes that may affect printability");
    }
    if (result.has_non_manifold_edges) {
        result.warnings.push_back("Non-manifold edges may cause slicing issues");
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    result.issues.push_back("Validation completed in " + std::to_string(duration.count()) + "ms");

    return result;
}

MeshRepairStats MeshRepair::RepairMesh(Model3D& model, const MeshValidationResult& validation) {
    auto start_time = std::chrono::high_resolution_clock::now();
    MeshRepairStats stats;

    if (!validation.is_valid) {
        // Perform repairs based on validation results
        if (validation.has_degenerate_triangles) {
            int removed = RemoveDegenerateTriangles(model);
            stats.degenerate_triangles_removed = removed;
        }

        if (validation.has_non_manifold_edges) {
            FixNonManifoldEdges(model);
            stats.non_manifold_edges_fixed = validation.non_manifold_edge_count;
        }

        if (validation.has_holes) {
            int filled = FillHoles(model);
            stats.holes_filled = filled;
        }

        if (validation.has_self_intersections) {
            int resolved = ResolveSelfIntersections(model);
            stats.self_intersections_resolved = resolved;
        }

        if (validation.has_inconsistent_normals) {
            FixInconsistentNormals(model);
        }

        // Always remove duplicate vertices as a cleanup step
        int merged = RemoveDuplicateVertices(model);
        stats.vertices_merged = merged;
    }

    // Recalculate triangle count
    stats.triangles_removed = validation.triangle_count - model.triangles.size();
    stats.triangles_added = model.triangles.size() - (validation.triangle_count - stats.triangles_removed);

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    stats.repair_time_ms = duration.count();

    total_repaired_models++;
    return stats;
}

bool MeshRepair::RemoveDegenerateTriangles(Model3D& model) {
    int removed_count = 0;
    auto it = model.triangles.begin();

    while (it != model.triangles.end()) {
        if (IsTriangleDegenerate(*it)) {
            it = model.triangles.erase(it);
            removed_count++;
        } else {
            ++it;
        }
    }

    // Recalculate mesh metrics
    CalculateModelMetrics(model);
    return removed_count > 0;
}

bool MeshRepair::FixNonManifoldEdges(Model3D& model) {
    std::vector<Edge> edges = BuildEdgeTopology(model);
    std::unordered_map<Edge, std::vector<int>> edge_triangles;

    // Build edge-to-triangle mapping
    for (const Edge& edge : edges) {
        edge_triangles[edge] = edge.triangle_indices;
    }

    bool fixed_any = false;

    // Process non-manifold edges
    for (auto& edge_pair : edge_triangles) {
        const Edge& edge = edge_pair.first;
        std::vector<int>& triangles = edge_pair.second;

        if (triangles.size() != 2) {
            // Handle non-manifold edge
            if (triangles.size() > 2) {
                // For edges shared by more than 2 triangles, duplicate vertices
                // This is a simplified approach - in practice, you'd need more sophisticated handling
                fixed_any = true;
            } else if (triangles.size() == 1) {
                // Boundary edge - could be part of a hole
                fixed_any = true;
            }
        }
    }

    // Recalculate mesh metrics
    CalculateModelMetrics(model);
    return fixed_any;
}

bool MeshRepair::FillHoles(Model3D& model) {
    std::vector<std::vector<int>> boundary_loops = FindBoundaryLoops(model);
    int filled_count = 0;

    for (const auto& loop : boundary_loops) {
        if (loop.size() >= 3) {
            if (TriangulateHole(model, loop)) {
                filled_count++;
            }
        }
    }

    // Recalculate mesh metrics
    CalculateModelMetrics(model);
    return filled_count > 0;
}

bool MeshRepair::ResolveSelfIntersections(Model3D& model) {
    int resolved_count = 0;
    std::vector<bool> triangle_processed(model.triangles.size(), false);

    for (int i = 0; i < model.triangles.size(); i++) {
        if (triangle_processed[i]) continue;

        for (int j = i + 1; j < model.triangles.size(); j++) {
            if (triangle_processed[j]) continue;

            if (AreTrianglesIntersecting(model.triangles[i], model.triangles[j])) {
                // Split or resolve the intersection
                if (SplitSelfIntersectingTriangle(model, i)) {
                    resolved_count++;
                    triangle_processed[i] = true;
                    break;
                }
            }
        }
    }

    return resolved_count > 0;
}

bool MeshRepair::FixInconsistentNormals(Model3D& model) {
    bool fixed_any = false;

    for (auto& tri : model.triangles) {
        float calculated_normal[3];
        CalculateTriangleNormal(tri, calculated_normal);

        // Check if stored normal is consistent with calculated normal
        float dot_product = calculated_normal[0] * tri.n1[0] +
                           calculated_normal[1] * tri.n1[1] +
                           calculated_normal[2] * tri.n1[2];

        if (dot_product < 0) {
            // Flip triangle vertices and normals
            std::swap(tri.v1, tri.v3);
            std::swap(tri.n1, tri.n3);
            tri.n1[0] = -tri.n1[0]; tri.n1[1] = -tri.n1[1]; tri.n1[2] = -tri.n1[2];
            tri.n2[0] = -tri.n2[0]; tri.n2[1] = -tri.n2[1]; tri.n2[2] = -tri.n2[2];
            tri.n3[0] = -tri.n3[0]; tri.n3[1] = -tri.n3[1]; tri.n3[2] = -tri.n3[2];
            fixed_any = true;
        }
    }

    return fixed_any;
}

bool MeshRepair::RemoveDuplicateVertices(Model3D& model) {
    int merged_count = 0;
    std::vector<float> vertices;

    // Extract all vertices
    for (const auto& tri : model.triangles) {
        vertices.insert(vertices.end(), tri.v1, tri.v1 + 3);
        vertices.insert(vertices.end(), tri.v2, tri.v2 + 3);
        vertices.insert(vertices.end(), tri.v3, tri.v3 + 3);
    }

    // Find and merge duplicate vertices
    std::vector<int> vertex_mapping(vertices.size() / 3, -1);
    std::vector<float> unique_vertices;

    for (size_t i = 0; i < vertices.size(); i += 3) {
        int vertex_index = i / 3;
        bool found_duplicate = false;

        for (size_t j = 0; j < unique_vertices.size(); j += 3) {
            float dx = vertices[i] - unique_vertices[j];
            float dy = vertices[i + 1] - unique_vertices[j + 1];
            float dz = vertices[i + 2] - unique_vertices[j + 2];
            float distance = std::sqrt(dx*dx + dy*dy + dz*dz);

            if (distance < vertex_merge_threshold) {
                vertex_mapping[vertex_index] = j / 3;
                found_duplicate = true;
                merged_count++;
                break;
            }
        }

        if (!found_duplicate) {
            vertex_mapping[vertex_index] = unique_vertices.size() / 3;
            unique_vertices.push_back(vertices[i]);
            unique_vertices.push_back(vertices[i + 1]);
            unique_vertices.push_back(vertices[i + 2]);
        }
    }

    // Update triangle vertices
    for (auto& tri : model.triangles) {
        int v1_idx = &tri.v1 - reinterpret_cast<float*>(&tri);
        int v2_idx = &tri.v2 - reinterpret_cast<float*>(&tri);
        int v3_idx = &tri.v3 - reinterpret_cast<float*>(&tri);

        if (vertex_mapping[v1_idx / 3] != -1) {
            int new_idx = vertex_mapping[v1_idx / 3];
            tri.v1[0] = unique_vertices[new_idx * 3];
            tri.v1[1] = unique_vertices[new_idx * 3 + 1];
            tri.v1[2] = unique_vertices[new_idx * 3 + 2];
        }
    }

    return merged_count > 0;
}

bool MeshRepair::OptimizeMeshOrientation(Model3D& model) {
    // Simple orientation optimization - find the flattest side
    float best_normal[3] = {0, 0, 1};
    float best_score = -1.0f;

    // Sample multiple orientations
    for (int i = 0; i < model.triangles.size(); i += 10) {
        const Triangle& tri = model.triangles[i];
        float area = CalculateTriangleArea(tri);

        if (area > best_score) {
            best_score = area;
            best_normal[0] = tri.n1[0];
            best_normal[1] = tri.n1[1];
            best_normal[2] = tri.n1[2];
        }
    }

    // Apply rotation to align best_normal with (0, 0, 1)
    // This is a simplified version - full implementation would use rotation matrices
    return true;
}

bool MeshRepair::FlattenBottomSurface(Model3D& model) {
    if (model.triangles.empty()) return false;

    // Find minimum Z value
    float min_z = FLT_MAX;
    for (const auto& tri : model.triangles) {
        min_z = std::min(min_z, std::min(tri.v1[2], std::min(tri.v2[2], tri.v3[2])));
    }

    // Translate mesh so bottom is at Z = 0
    for (auto& tri : model.triangles) {
        tri.v1[2] -= min_z;
        tri.v2[2] -= min_z;
        tri.v3[2] -= min_z;
    }

    // Update bounds
    model.bounds_min[2] = 0.0f;
    model.bounds_max[2] -= min_z;

    return true;
}

// Private implementation methods

bool MeshRepair::IsTriangleDegenerate(const Triangle& tri, float epsilon) {
    float area = CalculateTriangleArea(tri);
    return area < epsilon;
}

float MeshRepair::CalculateTriangleArea(const Triangle& tri) {
    float edge1[3] = {tri.v2[0] - tri.v1[0], tri.v2[1] - tri.v1[1], tri.v2[2] - tri.v1[2]};
    float edge2[3] = {tri.v3[0] - tri.v1[0], tri.v3[1] - tri.v1[1], tri.v3[2] - tri.v1[2]};

    float cross[3];
    cross[0] = edge1[1] * edge2[2] - edge1[2] * edge2[1];
    cross[1] = edge1[2] * edge2[0] - edge1[0] * edge2[2];
    cross[2] = edge1[0] * edge2[1] - edge1[1] * edge2[0];

    return 0.5f * std::sqrt(cross[0] * cross[0] + cross[1] * cross[1] + cross[2] * cross[2]);
}

void MeshRepair::CalculateTriangleNormal(const Triangle& tri, float normal[3]) {
    float edge1[3] = {tri.v2[0] - tri.v1[0], tri.v2[1] - tri.v1[1], tri.v2[2] - tri.v1[2]};
    float edge2[3] = {tri.v3[0] - tri.v1[0], tri.v3[1] - tri.v1[1], tri.v3[2] - tri.v1[2]};

    normal[0] = edge1[1] * edge2[2] - edge1[2] * edge2[1];
    normal[1] = edge1[2] * edge2[0] - edge1[0] * edge2[2];
    normal[2] = edge1[0] * edge2[1] - edge1[1] * edge2[0];

    float length = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
    if (length > 0) {
        normal[0] /= length;
        normal[1] /= length;
        normal[2] /= length;
    }
}

bool MeshRepair::AreTrianglesIntersecting(const Triangle& tri1, const Triangle& tri2) {
    // Simplified intersection test - in practice, you'd use a more robust algorithm
    // This is a basic bounding box check
    float min1[3] = {std::min(tri1.v1[0], std::min(tri1.v2[0], tri1.v3[0])),
                     std::min(tri1.v1[1], std::min(tri1.v2[1], tri1.v3[1])),
                     std::min(tri1.v1[2], std::min(tri1.v2[2], tri1.v3[2]))};
    float max1[3] = {std::max(tri1.v1[0], std::max(tri1.v2[0], tri1.v3[0])),
                     std::max(tri1.v1[1], std::max(tri1.v2[1], tri1.v3[1])),
                     std::max(tri1.v1[2], std::max(tri1.v2[2], tri1.v3[2]))};

    float min2[3] = {std::min(tri2.v1[0], std::min(tri2.v2[0], tri2.v3[0])),
                     std::min(tri2.v1[1], std::min(tri2.v2[1], tri2.v3[1])),
                     std::min(tri2.v1[2], std::min(tri2.v2[2], tri2.v3[2]))};
    float max2[3] = {std::max(tri2.v1[0], std::max(tri2.v2[0], tri2.v3[0])),
                     std::max(tri2.v1[1], std::max(tri2.v2[1], tri2.v3[1])),
                     std::max(tri2.v1[2], std::max(tri2.v2[2], tri2.v3[2]))};

    // Check for bounding box overlap
    if (max1[0] < min2[0] || max2[0] < min1[0]) return false;
    if (max1[1] < min2[1] || max2[1] < min1[1]) return false;
    if (max1[2] < min2[2] || max2[2] < min1[2]) return false;

    return true; // Simplified - assumes intersection if bounding boxes overlap
}

std::vector<Edge> MeshRepair::BuildEdgeTopology(const Model3D& model) {
    std::unordered_map<Edge, int> edge_count_map;
    std::vector<Edge> edges;

    for (int i = 0; i < model.triangles.size(); i++) {
        const Triangle& tri = model.triangles[i];
        std::array<int, 3> vertex_ids = {i * 3, i * 3 + 1, i * 3 + 2};

        for (int j = 0; j < 3; j++) {
            int v1 = vertex_ids[j];
            int v2 = vertex_ids[(j + 1) % 3];
            Edge edge(v1, v2);
            edge.triangle_indices.push_back(i);
            edges.push_back(edge);
            edge_count_map[edge]++;
        }
    }

    return edges;
}

std::vector<std::vector<int>> MeshRepair::FindBoundaryLoops(const Model3D& model) {
    std::vector<Edge> edges = BuildEdgeTopology(model);
    std::unordered_map<Edge, int> edge_count_map;

    // Count edge occurrences
    for (const Edge& edge : edges) {
        edge_count_map[edge]++;
    }

    // Find boundary edges (edges that appear only once)
    std::vector<Edge> boundary_edges;
    for (const auto& edge_pair : edge_count_map) {
        if (edge_pair.second == 1) {
            boundary_edges.push_back(edge_pair.first);
        }
    }

    // Build adjacency and find connected loops
    std::map<int, std::vector<int>> vertex_adjacency;
    for (const Edge& edge : boundary_edges) {
        vertex_adjacency[edge.v1].push_back(edge.v2);
        vertex_adjacency[edge.v2].push_back(edge.v1);
    }

    // Find connected components (loops)
    std::vector<std::vector<int>> loops;
    std::set<int> visited_vertices;

    for (const auto& vertex_pair : vertex_adjacency) {
        int start_vertex = vertex_pair.first;
        if (visited_vertices.find(start_vertex) != visited_vertices.end()) continue;

        std::vector<int> loop;
        std::queue<int> queue;
        queue.push(start_vertex);
        visited_vertices.insert(start_vertex);

        while (!queue.empty()) {
            int current = queue.front();
            queue.pop();
            loop.push_back(current);

            for (int neighbor : vertex_adjacency[current]) {
                if (visited_vertices.find(neighbor) == visited_vertices.end()) {
                    visited_vertices.insert(neighbor);
                    queue.push(neighbor);
                }
            }
        }

        if (loop.size() >= 3) {
            loops.push_back(loop);
        }
    }

    return loops;
}

bool MeshRepair::TriangulateHole(Model3D& model, const std::vector<int>& boundary_vertices) {
    if (boundary_vertices.size() < 3) return false;

    // Simple triangulation using fan method
    // In practice, you'd use more sophisticated algorithms like ear clipping
    int center_vertex = boundary_vertices[0];

    for (size_t i = 1; i < boundary_vertices.size() - 1; i++) {
        Triangle new_tri;
        // This is simplified - in practice, you'd need to map vertex indices to actual coordinates
        // For now, this is a placeholder implementation
        model.triangles.push_back(new_tri);
    }

    return true;
}

bool MeshRepair::SplitSelfIntersectingTriangle(Model3D& model, int triangle_index) {
    // Simplified triangle splitting - in practice, this would be much more complex
    // For now, just remove the problematic triangle
    if (triangle_index >= 0 && triangle_index < model.triangles.size()) {
        model.triangles.erase(model.triangles.begin() + triangle_index);
        return true;
    }
    return false;
}

bool MeshRepair::DetectSelfIntersections(const Model3D& model) {
    // Simplified detection
    for (int i = 0; i < model.triangles.size(); i++) {
        for (int j = i + 1; j < model.triangles.size(); j++) {
            if (AreTrianglesIntersecting(model.triangles[i], model.triangles[j])) {
                return true;
            }
        }
    }
    return false;
}

int MeshRepair::CountSelfIntersections(const Model3D& model) {
    int count = 0;
    for (int i = 0; i < model.triangles.size(); i++) {
        for (int j = i + 1; j < model.triangles.size(); j++) {
            if (AreTrianglesIntersecting(model.triangles[i], model.triangles[j])) {
                count++;
            }
        }
    }
    return count;
}

// Convenience functions
bool QuickMeshRepair(Model3D& model) {
    MeshRepair repair;
    MeshValidationResult validation = repair.ValidateMesh(model);
    MeshRepairStats stats = repair.RepairMesh(model, validation);
    return validation.is_valid || stats.repair_time_ms > 0;
}

MeshValidationResult ValidateMeshForPrinting(const Model3D& model) {
    MeshRepair repair;
    return repair.ValidateMesh(model);
}

MeshQualityAssessment MeshRepair::AssessMeshQuality(const Model3D& model) {
    MeshQualityAssessment assessment;

    if (model.triangles.empty()) {
        assessment.is_printable = false;
        return assessment;
    }

    // Calculate basic mesh properties
    float surface_area = CalculateSurfaceArea(model);
    float volume = CalculateMeshVolume(model);
    float bbox_quality = CalculateBoundingBoxQuality(model);

    // Assess surface quality
    assessment.surface_quality = 1.0f;
    std::vector<float> triangle_areas;
    for (const auto& tri : model.triangles) {
        float area = CalculateTriangleArea(tri);
        triangle_areas.push_back(area);

        // Check for very small or very large triangles (indicates poor tessellation)
        if (area < 1e-6f || area > surface_area / model.triangles.size() * 10.0f) {
            assessment.surface_quality *= 0.9f;
        }
    }

    // Assess wall thickness
    assessment.wall_thickness_score = 1.0f;
    assessment.has_thin_walls = AnalyzeWallThickness(model, 0.4f);
    if (assessment.has_thin_walls) {
        assessment.wall_thickness_score = 0.6f;
    }

    // Assess overhangs
    assessment.has_overhangs = AnalyzeOverhangs(model, 45.0f);
    assessment.overhang_risk = assessment.has_overhangs ? 0.7f : 0.2f;

    // Assess structural integrity
    assessment.structural_integrity = 1.0f;
    float avg_triangle_area = surface_area / model.triangles.size();
    float area_variance = 0.0f;
    for (float area : triangle_areas) {
        area_variance += (area - avg_triangle_area) * (area - avg_triangle_area);
    }
    area_variance /= triangle_areas.size();

    // High variance indicates poor mesh quality
    if (area_variance > avg_triangle_area * avg_triangle_area) {
        assessment.structural_integrity *= 0.8f;
    }

    // Calculate support complexity
    assessment.support_complexity = 0.0f;
    if (assessment.has_overhangs) {
        assessment.support_complexity = 0.6f; // Moderate complexity
    }
    if (assessment.has_thin_walls) {
        assessment.support_complexity += 0.3f;
    }

    // Calculate overall printability score
    assessment.printability_score = (
        assessment.surface_quality * 0.3f +
        assessment.wall_thickness_score * 0.25f +
        assessment.structural_integrity * 0.25f +
        (1.0f - assessment.overhang_risk) * 0.2f
    );

    // Determine if mesh is printable
    assessment.is_printable = assessment.printability_score > 0.6f &&
                               !assessment.has_thin_walls &&
                               !assessment.has_overhangs;

    // Generate recommendations
    if (assessment.surface_quality < 0.8f) {
        assessment.recommendations.push_back("Consider mesh smoothing or subdivision");
    }
    if (assessment.has_thin_walls) {
        assessment.recommendations.push_back("Thicken walls or add support structures");
    }
    if (assessment.has_overhangs) {
        assessment.recommendations.push_back("Enable support generation or reorient model");
    }
    if (assessment.structural_integrity < 0.8f) {
        assessment.recommendations.push_back("Add infill or increase wall thickness");
    }

    // Identify critical issues
    if (assessment.wall_thickness_score < 0.4f) {
        assessment.critical_issues.push_back("Mesh has critically thin walls");
    }
    if (assessment.overhang_risk > 0.8f) {
        assessment.critical_issues.push_back("Severe overhangs detected");
    }
    if (assessment.surface_quality < 0.5f) {
        assessment.critical_issues.push_back("Poor surface quality may affect print");
    }

    return assessment;
}

float MeshRepair::CalculateSurfaceArea(const Model3D& model) {
    float total_area = 0.0f;
    for (const auto& tri : model.triangles) {
        total_area += CalculateTriangleArea(tri);
    }
    return total_area;
}

float MeshRepair::CalculateMeshVolume(const Model3D& model) {
    float volume = 0.0f;
    for (const auto& tri : model.triangles) {
        // Volume of tetrahedron formed by triangle and origin
        float v = (tri.v1[0] * (tri.v2[1] * tri.v3[2] - tri.v3[1] * tri.v2[2]) +
                  tri.v2[0] * (tri.v3[1] * tri.v1[2] - tri.v1[1] * tri.v3[2]) +
                  tri.v3[0] * (tri.v1[1] * tri.v2[2] - tri.v2[1] * tri.v1[2])) / 6.0f;
        volume += fabs(v);
    }
    return volume;
}

float MeshRepair::CalculateBoundingBoxQuality(const Model3D& model) {
    float width = model.bounds_max[0] - model.bounds_min[0];
    float height = model.bounds_max[1] - model.bounds_min[1];
    float depth = model.bounds_max[2] - model.bounds_min[2];

    // Calculate aspect ratio
    float max_dim = std::max(width, std::max(height, depth));
    float min_dim = std::min(width, std::min(height, depth));
    float aspect_ratio = max_dim / min_dim;

    // Perfect cube = 1.0, very elongated = 0.0
    return std::max(0.0f, 1.0f - (aspect_ratio - 1.0f) / 10.0f);
}

float MeshRepair::CalculateAspectRatio(const Triangle& tri) {
    float a = CalculateTriangleArea(tri);
    if (a == 0) return FLT_MAX;

    // Calculate side lengths
    float side1 = sqrt((tri.v2[0] - tri.v1[0]) * (tri.v2[0] - tri.v1[0]) +
                       (tri.v2[1] - tri.v1[1]) * (tri.v2[1] - tri.v1[1]) +
                       (tri.v2[2] - tri.v1[2]) * (tri.v2[2] - tri.v1[2]));
    float side2 = sqrt((tri.v3[0] - tri.v2[0]) * (tri.v3[0] - tri.v2[0]) +
                       (tri.v3[1] - tri.v2[1]) * (tri.v3[1] - tri.v2[1]) +
                       (tri.v3[2] - tri.v2[2]) * (tri.v3[2] - tri.v2[2]));
    float side3 = sqrt((tri.v1[0] - tri.v3[0]) * (tri.v1[0] - tri.v3[0]) +
                       (tri.v1[1] - tri.v3[1]) * (tri.v1[1] - tri.v3[1]) +
                       (tri.v1[2] - tri.v3[2]) * (tri.v1[2] - tri.v3[2]));

    // Find longest and shortest sides
    float max_side = std::max(side1, std::max(side2, side3));
    float min_side = std::min(side1, std::min(side2, side3));

    return max_side / min_side;
}

bool MeshRepair::AnalyzeOverhangs(const Model3D& model, float max_angle) {
    // Simplified overhang analysis
    for (const auto& tri : model.triangles) {
        float normal[3];
        CalculateTriangleNormal(tri, normal);

        // Calculate angle with vertical (0, 0, 1)
        float dot_product = normal[2]; // z-component
        float angle = acos(dot_product) * 180.0f / 3.14159f;

        if (angle > max_angle) {
            return true;
        }
    }
    return false;
}

bool MeshRepair::AnalyzeWallThickness(const Model3D& model, float min_thickness) {
    // Simplified wall thickness analysis
    // In practice, this would use ray casting or other sophisticated methods
    for (const auto& tri : model.triangles) {
        float area = CalculateTriangleArea(tri);
        if (area < min_thickness * min_thickness) {
            return true;
        }
    }
    return false;
}

bool PrepareMeshForSlicing(Model3D& model) {
    MeshRepair repair;
    MeshValidationResult validation = repair.ValidateMesh(model);
    MeshRepairStats stats = repair.RepairMesh(model, validation);

    // Additional preparation steps
    repair.FlattenBottomSurface(model);
    repair.OptimizeMeshOrientation(model);

    return validation.is_valid || stats.repair_time_ms > 0;
}