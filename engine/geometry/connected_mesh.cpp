/**
 * @file connected_mesh.cpp
 * @brief Implementation of connected mesh data structures
 */

#include "connected_mesh.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <unordered_set>
#include <iostream>

namespace turbo_snail {
namespace geometry {

// Build connected mesh from triangle mesh
ConnectedMesh::BuildResult ConnectedMesh::build_from_mesh(const Mesh& mesh) {
    BuildResult result;
    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        if (mesh.triangles.empty()) {
            result.success = false;
            result.error_message = "Input mesh is empty";
            return result;
        }

        // Initialize basic mesh data
        initialize_from_mesh(mesh);

        // Build connectivity information
        build_connectivity(mesh, result);

        // Calculate face properties
        calculate_face_properties();

        // Validate connectivity
        validate_connectivity(result);

        auto end_time = std::chrono::high_resolution_clock::now();
        result.build_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
        result.success = true;

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = std::string("Build failed: ") + e.what();
        clear();
    }

    return result;
}

// Clear all mesh data
void ConnectedMesh::clear() {
    vertices_.clear();
    faces_.clear();
    half_edges_.clear();
    edge_to_half_edge_.clear();
}

// Get adjacent faces to a vertex
std::vector<size_t> ConnectedMesh::get_adjacent_faces(size_t vertex_index) const {
    std::vector<size_t> adjacent_faces;
    std::unordered_set<size_t> face_set;

    if (vertex_index >= vertices_.size()) {
        return adjacent_faces;
    }

    const ConnectedVertex& vertex = vertices_[vertex_index];
    for (size_t edge_index : vertex.outgoing_edges) {
        if (edge_index < half_edges_.size()) {
            const HalfEdge& edge = half_edges_[edge_index];
            face_set.insert(edge.face_index);
        }
    }

    adjacent_faces.insert(adjacent_faces.end(), face_set.begin(), face_set.end());
    return adjacent_faces;
}

// Get adjacent vertices (1-ring neighborhood)
std::vector<size_t> ConnectedMesh::get_adjacent_vertices(size_t vertex_index) const {
    std::vector<size_t> adjacent_vertices;
    std::unordered_set<size_t> vertex_set;

    if (vertex_index >= vertices_.size()) {
        return adjacent_vertices;
    }

    const ConnectedVertex& vertex = vertices_[vertex_index];
    for (size_t edge_index : vertex.outgoing_edges) {
        if (edge_index < half_edges_.size()) {
            const HalfEdge& edge = half_edges_[edge_index];
            size_t next_vertex_index = half_edges_[edge.next_edge].vertex_index;
            vertex_set.insert(next_vertex_index);
        }
    }

    adjacent_vertices.insert(adjacent_vertices.end(), vertex_set.begin(), vertex_set.end());
    return adjacent_vertices;
}

// Get adjacent edges
std::vector<size_t> ConnectedMesh::get_adjacent_edges(size_t vertex_index) const {
    if (vertex_index >= vertices_.size()) {
        return {};
    }
    return vertices_[vertex_index].outgoing_edges;
}

// Get face vertices in order
std::vector<size_t> ConnectedMesh::get_face_vertices(size_t face_index) const {
    std::vector<size_t> face_vertices;

    if (face_index >= faces_.size()) {
        return face_vertices;
    }

    const ConnectedFace& face = faces_[face_index];
    if (face.edges.empty()) {
        return face_vertices;
    }

    // Traverse face edges to get vertices in order
    size_t start_edge = face.edges[0];
    size_t current_edge = start_edge;

    do {
        if (current_edge >= half_edges_.size()) {
            break;
        }

        const HalfEdge& edge = half_edges_[current_edge];
        face_vertices.push_back(edge.vertex_index);
        current_edge = edge.next_edge;
    } while (current_edge != start_edge && !face_vertices.empty());

    return face_vertices;
}

// Get opposite edge
std::optional<size_t> ConnectedMesh::get_opposite_edge(size_t edge_index) const {
    if (edge_index >= half_edges_.size()) {
        return std::nullopt;
    }

    const HalfEdge& edge = half_edges_[edge_index];
    if (edge.is_boundary) {
        return std::nullopt;
    }

    return edge.opposite_edge;
}

// Check if edge is on boundary
bool ConnectedMesh::is_boundary_edge(size_t edge_index) const {
    if (edge_index >= half_edges_.size()) {
        return false;
    }
    return half_edges_[edge_index].is_boundary;
}

// Check if vertex is on boundary
bool ConnectedMesh::is_boundary_vertex(size_t vertex_index) const {
    if (vertex_index >= vertices_.size()) {
        return false;
    }

    const ConnectedVertex& vertex = vertices_[vertex_index];
    for (size_t edge_index : vertex.outgoing_edges) {
        if (edge_index < half_edges_.size() && half_edges_[edge_index].is_boundary) {
            return true;
        }
    }
    return false;
}

// Find boundary edges
std::vector<size_t> ConnectedMesh::find_boundary_edges() const {
    std::vector<size_t> boundary_edges;

    for (size_t i = 0; i < half_edges_.size(); ++i) {
        if (half_edges_[i].is_boundary) {
            boundary_edges.push_back(i);
        }
    }

    return boundary_edges;
}

// Find boundary vertices
std::vector<size_t> ConnectedMesh::find_boundary_vertices() const {
    std::vector<size_t> boundary_vertices;

    for (size_t i = 0; i < vertices_.size(); ++i) {
        if (is_boundary_vertex(i)) {
            boundary_vertices.push_back(i);
        }
    }

    return boundary_vertices;
}

// Check if mesh is manifold
bool ConnectedMesh::is_manifold() const {
    for (size_t i = 0; i < half_edges_.size(); ++i) {
        const HalfEdge& edge = half_edges_[i];

        // Count adjacent faces for this edge
        size_t face_count = 1;  // Current edge has one face
        if (!edge.is_boundary) {
            face_count++;  // Has opposite edge, so second face
        }

        // In manifold mesh, each edge should have at most 2 faces
        if (face_count > 2) {
            return false;
        }
    }
    return true;
}

// Check if mesh is watertight
bool ConnectedMesh::is_watertight() const {
    return find_boundary_edges().empty();
}

// Find non-manifold edges
std::vector<size_t> ConnectedMesh::find_non_manifold_edges() const {
    std::vector<size_t> non_manifold_edges;

    // Build edge-to-faces mapping
    std::unordered_map<uint64_t, std::vector<size_t>> edge_faces;

    for (size_t i = 0; i < half_edges_.size(); ++i) {
        const HalfEdge& edge = half_edges_[i];
        size_t next_vertex = half_edges_[edge.next_edge].vertex_index;
        uint64_t edge_key = create_edge_key(edge.vertex_index, next_vertex);

        edge_faces[edge_key].push_back(edge.face_index);
    }

    // Find edges with more than 2 faces
    for (const auto& [edge_key, faces] : edge_faces) {
        if (faces.size() > 2) {
            // Find corresponding half-edges
            for (size_t i = 0; i < half_edges_.size(); ++i) {
                const HalfEdge& edge = half_edges_[i];
                size_t next_vertex = half_edges_[edge.next_edge].vertex_index;
                uint64_t current_key = create_edge_key(edge.vertex_index, next_vertex);

                if (current_key == edge_key) {
                    non_manifold_edges.push_back(i);
                }
            }
        }
    }

    return non_manifold_edges;
}

// Find non-manifold vertices
std::vector<size_t> ConnectedMesh::find_non_manifold_vertices() const {
    std::vector<size_t> non_manifold_vertices;

    for (size_t i = 0; i < vertices_.size(); ++i) {
        const ConnectedVertex& vertex = vertices_[i];
        std::unordered_set<size_t> adjacent_faces;

        // Collect all adjacent faces
        for (size_t edge_index : vertex.outgoing_edges) {
            if (edge_index < half_edges_.size()) {
                adjacent_faces.insert(half_edges_[edge_index].face_index);
            }
        }

        // Check vertex topology
        // Non-manifold vertices have complex neighborhood relationships
        if (vertex.outgoing_edges.size() > adjacent_faces.size() + 2) {
            non_manifold_vertices.push_back(i);
        }
    }

    return non_manifold_vertices;
}

// Calculate vertex normal
Vector3D ConnectedMesh::calculate_vertex_normal(size_t vertex_index) const {
    Vector3D normal(0.0, 0.0, 0.0);

    if (vertex_index >= vertices_.size()) {
        return normal;
    }

    const ConnectedVertex& vertex = vertices_[vertex_index];

    // Collect adjacent faces
    std::vector<size_t> adjacent_faces = get_adjacent_faces(vertex_index);

    if (adjacent_faces.empty()) {
        return normal;
    }

    // Weight by face area
    for (size_t face_index : adjacent_faces) {
        if (face_index < faces_.size()) {
            const ConnectedFace& face = faces_[face_index];
            normal = normal + face.normal * face.area;
        }
    }

    return normal.normalized();
}

// Calculate all vertex normals
void ConnectedMesh::calculate_all_vertex_normals() {
    for (size_t i = 0; i < vertices_.size(); ++i) {
        vertices_[i].normal = calculate_vertex_normal(i);
    }
}

// Convert back to basic mesh format
Mesh ConnectedMesh::to_mesh() const {
    Mesh mesh;

    if (!is_valid()) {
        return mesh;
    }

    // Copy vertices
    for (const auto& vertex : vertices_) {
        mesh.vertices.push_back(vertex.position);
    }

    // Create triangles from faces
    for (const auto& face : faces_) {
        std::vector<size_t> face_vertices = get_face_vertices(face.index);

        if (face_vertices.size() >= 3) {
            Triangle triangle(
                vertices_[face_vertices[0]].position,
                vertices_[face_vertices[1]].position,
                vertices_[face_vertices[2]].position
            );
            triangle.normal = face.normal;
            mesh.triangles.push_back(triangle);
        }
    }

    mesh.calculate_bounding_box();
    return mesh;
}

// Get mesh bounding box
BoundingBox ConnectedMesh::get_bounding_box() const {
    BoundingBox bbox;
    bbox.is_valid = false;

    if (vertices_.empty()) {
        return bbox;
    }

    bbox.min_point = vertices_[0].position;
    bbox.max_point = vertices_[0].position;
    bbox.is_valid = true;

    for (const auto& vertex : vertices_) {
        bbox.min_point.x = std::min(bbox.min_point.x, vertex.position.x);
        bbox.min_point.y = std::min(bbox.min_point.y, vertex.position.y);
        bbox.min_point.z = std::min(bbox.min_point.z, vertex.position.z);
        bbox.max_point.x = std::max(bbox.max_point.x, vertex.position.x);
        bbox.max_point.y = std::max(bbox.max_point.y, vertex.position.y);
        bbox.max_point.z = std::max(bbox.max_point.z, vertex.position.z);
    }

    return bbox;
}

// Private helper methods
uint64_t ConnectedMesh::create_edge_key(size_t v1, size_t v2) const {
    if (v1 > v2) {
        std::swap(v1, v2);
    }
    return (static_cast<uint64_t>(v1) << 32) | v2;
}

void ConnectedMesh::initialize_from_mesh(const Mesh& mesh) {
    vertices_.clear();
    faces_.clear();
    half_edges_.clear();
    edge_to_half_edge_.clear();

    // Extract unique vertices
    std::unordered_map<Point3D, size_t> vertex_map;
    for (const auto& triangle : mesh.triangles) {
        for (const auto& vertex : triangle.vertices) {
            if (vertex_map.find(vertex) == vertex_map.end()) {
                size_t vertex_index = vertices_.size();
                vertex_map[vertex] = vertex_index;
                vertices_.emplace_back(vertex, vertex_index);
            }
        }
    }

    // Create faces
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];

        // Find vertex indices
        size_t v0 = vertex_map[triangle.vertices[0]];
        size_t v1 = vertex_map[triangle.vertices[1]];
        size_t v2 = vertex_map[triangle.vertices[2]];

        ConnectedFace face;
        face.index = i;
        face.normal = triangle.normal;
        faces_.push_back(face);
    }

    // Create faces
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];

        // Find vertex indices
        size_t v0 = vertex_map[triangle.vertices[0]];
        size_t v1 = vertex_map[triangle.vertices[1]];
        size_t v2 = vertex_map[triangle.vertices[2]];

        ConnectedFace face;
        face.index = i;
        face.normal = triangle.normal;
        faces_.push_back(face);
    }
}

void ConnectedMesh::build_connectivity(const Mesh& mesh, BuildResult& result) {
    edge_to_half_edge_.clear();

    // Extract unique vertices mapping again for this method
    std::unordered_map<Point3D, size_t> vertex_map;
    for (const auto& vertex : vertices_) {
        vertex_map[vertex.position] = vertex.index;
    }

    // Create half-edges for each face
    for (size_t face_index = 0; face_index < faces_.size(); ++face_index) {
        std::vector<size_t> face_half_edges;

        // Get vertices for this face
        const auto& triangle = mesh.triangles[face_index];

        // Find vertex indices using the mapping
        size_t v0 = vertex_map[triangle.vertices[0]];
        size_t v1 = vertex_map[triangle.vertices[1]];
        size_t v2 = vertex_map[triangle.vertices[2]];

        // Create three half-edges for the triangle
        for (int j = 0; j < 3; ++j) {
            size_t current_v, next_v;
            if (j == 0) { current_v = v0; next_v = v1; }
            else if (j == 1) { current_v = v1; next_v = v2; }
            else { current_v = v2; next_v = v0; }

            size_t edge_index = half_edges_.size();
            HalfEdge edge(current_v, face_index, 0, 0, true);  // Initially marked as boundary

            half_edges_.push_back(edge);
            face_half_edges.push_back(edge_index);
            vertices_[current_v].outgoing_edges.push_back(edge_index);

            // Map edge to half-edge
            uint64_t edge_key = create_edge_key(current_v, next_v);
            edge_to_half_edge_[edge_key] = edge_index;
        }

        // Connect half-edges in the face
        half_edges_[face_half_edges[0]].next_edge = face_half_edges[1];
        half_edges_[face_half_edges[1]].next_edge = face_half_edges[2];
        half_edges_[face_half_edges[2]].next_edge = face_half_edges[0];

        faces_[face_index].edges = face_half_edges;
    }

    result.edges_created = half_edges_.size();

    // Find opposite edges (connectivity)
    for (size_t i = 0; i < half_edges_.size(); ++i) {
        HalfEdge& edge = half_edges_[i];
        size_t next_vertex = half_edges_[edge.next_edge].vertex_index;
        uint64_t opposite_key = create_edge_key(next_vertex, edge.vertex_index);

        auto it = edge_to_half_edge_.find(opposite_key);
        if (it != edge_to_half_edge_.end() && it->second != i) {
            edge.opposite_edge = it->second;
            edge.is_boundary = false;
        }
    }
}

void ConnectedMesh::validate_connectivity(BuildResult& result) {
    result.is_manifold = is_manifold();
    result.is_watertight = is_watertight();

    std::vector<size_t> boundary_edges = find_boundary_edges();
    std::vector<size_t> non_manifold_edges = find_non_manifold_edges();

    result.boundary_edges = boundary_edges.size();
    result.non_manifold_edges = non_manifold_edges.size();
}

void ConnectedMesh::calculate_face_properties() {
    for (auto& face : faces_) {
        std::vector<size_t> face_vertices = get_face_vertices(face.index);

        if (face_vertices.size() >= 3) {
            // Calculate centroid
            Point3D centroid(0.0, 0.0, 0.0);
            for (size_t vertex_index : face_vertices) {
                if (vertex_index < vertices_.size()) {
                    const Point3D& pos = vertices_[vertex_index].position;
                    centroid.x += pos.x;
                    centroid.y += pos.y;
                    centroid.z += pos.z;
                }
            }
            centroid.x /= face_vertices.size();
            centroid.y /= face_vertices.size();
            centroid.z /= face_vertices.size();
            face.centroid = centroid;

            // Calculate area (already have normal)
            if (face_vertices.size() == 3) {
                const Point3D& v0 = vertices_[face_vertices[0]].position;
                const Point3D& v1 = vertices_[face_vertices[1]].position;
                const Point3D& v2 = vertices_[face_vertices[2]].position;

                Vector3D edge1 = v1 - v0;
                Vector3D edge2 = v2 - v0;
                Vector3D cross = edge1.cross(edge2);
                face.area = cross.length() * 0.5;
            }
        }
    }
}

// Mesh topology analysis
MeshTopologyAnalyzer::AnalysisResult MeshTopologyAnalyzer::analyze_topology(const Mesh& mesh) {
    AnalysisResult result;

    // Build connected mesh for detailed analysis
    ConnectedMesh connected_mesh;
    auto build_result = connected_mesh.build_from_mesh(mesh);

    if (!build_result.success) {
        result.issues.push_back("Failed to build connected mesh: " + build_result.error_message);
        return result;
    }

    return analyze_connected_topology(connected_mesh);
}

MeshTopologyAnalyzer::AnalysisResult MeshTopologyAnalyzer::analyze_connected_topology(
    const ConnectedMesh& connected_mesh) {

    AnalysisResult result;

    result.vertex_count = connected_mesh.vertex_count();
    result.face_count = connected_mesh.face_count();
    result.edge_count = connected_mesh.edge_count();
    result.is_manifold = connected_mesh.is_manifold();
    result.is_watertight = connected_mesh.is_watertight();
    result.has_boundary = !connected_mesh.find_boundary_edges().empty();

    auto boundary_edges = connected_mesh.find_boundary_edges();
    auto non_manifold_edges = connected_mesh.find_non_manifold_edges();
    auto non_manifold_vertices = connected_mesh.find_non_manifold_vertices();

    result.boundary_edges = boundary_edges.size();
    result.non_manifold_edges = non_manifold_edges.size();
    result.non_manifold_vertices = non_manifold_vertices.size();

    // Calculate Euler characteristic: V - E + F
    result.euler_characteristic = static_cast<double>(result.vertex_count) -
                                   static_cast<double>(result.edge_count / 2) +  // Divide by 2 as we have half-edges
                                   static_cast<double>(result.face_count);

    calculate_genus(result);
    identify_issues(connected_mesh, result);

    return result;
}

void MeshTopologyAnalyzer::calculate_euler_characteristic(AnalysisResult& result) {
    // Euler characteristic for polyhedron: V - E + F = 2(1 - g) where g is genus
    // For our half-edge structure, each edge is counted twice (once per direction)
    double unique_edges = static_cast<double>(result.edge_count) / 2.0;
    result.euler_characteristic = static_cast<double>(result.vertex_count) -
                                  unique_edges + static_cast<double>(result.face_count);
}

void MeshTopologyAnalyzer::calculate_genus(AnalysisResult& result) {
    if (result.is_watertight && result.is_manifold) {
        // For closed orientable manifold: χ = 2(1 - g)
        // So g = 1 - χ/2
        result.genus = static_cast<size_t>(std::max(0.0, 1.0 - result.euler_characteristic / 2.0));
    } else {
        result.genus = 0;  // Cannot reliably calculate genus for non-closed meshes
    }
}

void MeshTopologyAnalyzer::identify_issues(const ConnectedMesh& connected_mesh, AnalysisResult& result) {
    if (!result.is_manifold) {
        result.issues.push_back("Mesh is not manifold - contains edges with more than 2 adjacent faces");
        result.problematic_edges = connected_mesh.find_non_manifold_edges();
    }

    if (!result.is_watertight) {
        result.issues.push_back("Mesh has boundary edges - not watertight");
        auto boundary_edges = connected_mesh.find_boundary_edges();
        result.problematic_edges.insert(result.problematic_edges.end(),
                                      boundary_edges.begin(), boundary_edges.end());
    }

    if (result.non_manifold_vertices > 0) {
        result.issues.push_back("Mesh contains non-manifold vertices");
        result.problematic_vertices = connected_mesh.find_non_manifold_vertices();
    }

    if (result.euler_characteristic > 2.5) {
        result.issues.push_back("Unusually high Euler characteristic - may indicate mesh errors");
    }
}

} // namespace geometry
} // namespace turbo_snail