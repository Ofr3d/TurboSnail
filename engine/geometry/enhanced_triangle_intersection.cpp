/**
 * @file enhanced_triangle_intersection.cpp
 * @brief Implementation of enhanced triangle-triangle intersection algorithms
 */

#include "enhanced_triangle_intersection.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace turbo_snail {
namespace geometry {

// Enhanced triangle-triangle intersection implementation
TriangleTriangleIntersection EnhancedTriangleIntersection::intersect_triangles(
    const Triangle& tri1,
    const Triangle& tri2,
    const Parameters& params) {

    auto start_time = std::chrono::high_resolution_clock::now();
    TriangleTriangleIntersection result;

    // Fast early rejection using bounding boxes
    if (params.enable_edge_tests) {
        BoundingBox bbox1 = tri1.get_bounding_box();
        BoundingBox bbox2 = tri2.get_bounding_box();

        if (!GeometryQueries::aabb_intersects_aabb(bbox1, bbox2)) {
            auto end_time = std::chrono::high_resolution_clock::now();
            result.computation_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
            return result;
        }
    }

    // Check for coplanar triangles
    result.coplanar = are_triangles_coplanar(tri1, tri2, params.tolerance);

    if (result.coplanar && params.enable_coplanar_handling) {
        result = intersect_coplanar_triangles(tri1, tri2, params.tolerance);
    } else {
        // Use separating axis theorem for non-coplanar triangles
        switch (params.method) {
            case Method::SEPARATING_AXIS:
                result.intersects = separating_axis_test(tri1, tri2, params.tolerance);
                break;
            case Method::FAST_APPROXIMATION:
                result.intersects = fast_intersection_test(tri1, tri2, params.tolerance);
                break;
            case Method::HYBRID:
                // Try fast approximation first, fall back to SAT if needed
                result.intersects = fast_intersection_test(tri1, tri2, params.tolerance);
                if (result.intersects && params.compute_contact_info) {
                    result.intersects = separating_axis_test(tri1, tri2, params.tolerance);
                }
                break;
        }
    }

    if (result.intersects) {
        // Compute detailed intersection information
        if (params.compute_contact_info) {
            compute_contact_info(tri1, tri2, result, params.tolerance);
        }

        if (params.compute_intersection_geometry) {
            compute_intersection_geometry(tri1, tri2, result, params.tolerance);
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.computation_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    return result;
}

// Fast intersection test (boolean only)
bool EnhancedTriangleIntersection::fast_intersection_test(
    const Triangle& tri1,
    const Triangle& tri2,
    double tolerance) {

    // Face plane separation test
    if (!face_plane_separation_test(tri1, tri2, tolerance)) {
        return false;
    }

    // Edge-edge separation test (sample a few edges for speed)
    Vector3D edge1 = tri1.vertices[1] - tri1.vertices[0];
    Vector3D edge2 = tri2.vertices[1] - tri2.vertices[0];

    Vector3D separating_axis = edge1.cross(edge2);
    if (separating_axis.length() > tolerance) {
        separating_axis = separating_axis.normalized();

        auto interval1 = project_triangle_onto_axis(tri1, separating_axis);
        auto interval2 = project_triangle_onto_axis(tri2, separating_axis);

        if (!intervals_overlap(interval1, interval2, tolerance)) {
            return false;
        }
    }

    return true;
}

// Check if triangles are coplanar
bool EnhancedTriangleIntersection::are_triangles_coplanar(
    const Triangle& tri1,
    const Triangle& tri2,
    double tolerance) {

    // Check if all vertices of tri2 are on the plane of tri1
    Plane plane(tri1.vertices[0], tri1.normal);

    for (const auto& vertex : tri2.vertices) {
        double distance = std::abs(plane.distance_to(vertex));
        if (distance > tolerance) {
            return false;
        }
    }

    return true;
}

// Intersect coplanar triangles
TriangleTriangleIntersection EnhancedTriangleIntersection::intersect_coplanar_triangles(
    const Triangle& tri1,
    const Triangle& tri2,
    double tolerance) {

    TriangleTriangleIntersection result;
    result.coplanar = true;

    // Find all edge intersections
    auto edge_intersections = find_edge_intersections(tri1, tri2, tolerance);

    if (!edge_intersections.empty()) {
        result.intersects = true;
        result.edge_intersection = true;

        for (const auto& edge_intersection : edge_intersections) {
            result.intersection_points.push_back(edge_intersection.intersection_point);
        }

        // Create intersection segments if multiple points found
        if (edge_intersections.size() >= 2) {
            LineSegment3D segment(
                edge_intersections[0].intersection_point,
                edge_intersections[1].intersection_point);
            result.intersection_segments.push_back(segment);
        }
    }

    // Check for vertex containment
    for (const auto& vertex : tri1.vertices) {
        if (robust_point_in_triangle(vertex, tri2, tolerance)) {
            result.intersects = true;
            result.vertex_containment = true;
            result.intersection_points.push_back(vertex);
        }
    }

    for (const auto& vertex : tri2.vertices) {
        if (robust_point_in_triangle(vertex, tri1, tolerance)) {
            result.intersects = true;
            result.vertex_containment = true;
            result.intersection_points.push_back(vertex);
        }
    }

    return result;
}

// Find edge-edge intersections
std::vector<EdgeEdgeIntersection> EnhancedTriangleIntersection::find_edge_intersections(
    const Triangle& tri1,
    const Triangle& tri2,
    double tolerance) {

    std::vector<EdgeEdgeIntersection> intersections;

    // Test all edge pairs
    for (int i = 0; i < 3; ++i) {
        Point3D edge1_start = tri1.vertices[i];
        Point3D edge1_end = tri1.vertices[(i + 1) % 3];

        for (int j = 0; j < 3; ++j) {
            Point3D edge2_start = tri2.vertices[j];
            Point3D edge2_end = tri2.vertices[(j + 1) % 3];

            auto intersection = compute_edge_intersection(
                edge1_start, edge1_end, edge2_start, edge2_end, tolerance);

            if (intersection.intersects) {
                intersection.normal = compute_edge_normal(
                    edge1_start, edge1_end, tri1.normal);
                intersections.push_back(intersection);
            }
        }
    }

    return intersections;
}

// Robust point in triangle test
bool EnhancedTriangleIntersection::robust_point_in_triangle(
    const Point3D& point,
    const Triangle& triangle,
    double tolerance) {

    // Project point onto triangle plane
    Plane plane(triangle.vertices[0], triangle.normal);
    Point3D projected = plane.project(point);

    // Check if projected point is within tolerance of original point
    if (projected.distance_to(point) > tolerance) {
        return false;
    }

    // Use barycentric coordinates with improved numerical stability
    Vector3D v0 = triangle.vertices[1] - triangle.vertices[0];
    Vector3D v1 = triangle.vertices[2] - triangle.vertices[0];
    Vector3D v2 = projected - triangle.vertices[0];

    double d00 = v0.dot(v0);
    double d01 = v0.dot(v1);
    double d11 = v1.dot(v1);
    double d20 = v2.dot(v0);
    double d21 = v2.dot(v1);

    double denom = d00 * d11 - d01 * d01;
    if (std::abs(denom) < tolerance) {
        // Degenerate triangle, use edge tests
        return is_point_on_edge(projected, triangle.vertices[0], triangle.vertices[1], tolerance) ||
               is_point_on_edge(projected, triangle.vertices[1], triangle.vertices[2], tolerance) ||
               is_point_on_edge(projected, triangle.vertices[2], triangle.vertices[0], tolerance);
    }

    double v = (d11 * d20 - d01 * d21) / denom;
    double w = (d00 * d21 - d01 * d20) / denom;
    double u = 1.0 - v - w;

    // Allow for numerical tolerance
    return (v >= -tolerance && w >= -tolerance && u >= -tolerance &&
            v <= 1.0 + tolerance && w <= 1.0 + tolerance && u <= 1.0 + tolerance);
}

// Compute separating axis for edge-edge test
Vector3D EnhancedTriangleIntersection::compute_separating_axis(
    const Point3D& edge1_start,
    const Point3D& edge1_end,
    const Point3D& edge2_start,
    const Point3D& edge2_end) {

    Vector3D edge1 = edge1_end - edge1_start;
    Vector3D edge2 = edge2_end - edge2_start;

    Vector3D axis = edge1.cross(edge2);
    return axis.normalized();
}

// Project triangle onto axis
std::pair<double, double> EnhancedTriangleIntersection::project_triangle_onto_axis(
    const Triangle& triangle,
    const Vector3D& axis) {

    double min_proj = std::numeric_limits<double>::max();
    double max_proj = std::numeric_limits<double>::lowest();

    for (const auto& vertex : triangle.vertices) {
        double proj = vertex.dot(axis);
        min_proj = std::min(min_proj, proj);
        max_proj = std::max(max_proj, proj);
    }

    return {min_proj, max_proj};
}

// Check if two intervals overlap
bool EnhancedTriangleIntersection::intervals_overlap(
    const std::pair<double, double>& interval1,
    const std::pair<double, double>& interval2,
    double tolerance) {

    double max1 = interval1.second;
    double min1 = interval1.first;
    double max2 = interval2.second;
    double min2 = interval2.first;

    return (max1 >= min2 - tolerance) && (max2 >= min1 - tolerance);
}

// Compute edge-edge intersection
EdgeEdgeIntersection EnhancedTriangleIntersection::compute_edge_intersection(
    const Point3D& edge1_start,
    const Point3D& edge1_end,
    const Point3D& edge2_start,
    const Point3D& edge2_end,
    double tolerance) {

    EdgeEdgeIntersection result;

    Vector3D edge1 = edge1_end - edge1_start;
    Vector3D edge2 = edge2_end - edge2_start;

    // Check if edges are parallel
    Vector3D cross_product = edge1.cross(edge2);
    if (cross_product.length() < tolerance) {
        return result;  // Parallel edges
    }

    Vector3D edge_start_diff = edge2_start - edge1_start;

    // Solve system of equations
    double s = edge_start_diff.cross(edge2).dot(cross_product) / cross_product.dot(cross_product);
    double t = edge_start_diff.cross(edge1).dot(cross_product) / cross_product.dot(cross_product);

    // Check if intersection is within edge bounds
    if (s >= -tolerance && s <= 1.0 + tolerance &&
        t >= -tolerance && t <= 1.0 + tolerance) {

        result.intersects = true;
        result.parameter_s = std::max(0.0, std::min(1.0, s));
        result.parameter_t = std::max(0.0, std::min(1.0, t));

        result.intersection_point = edge1_start + edge1 * result.parameter_s;
    }

    return result;
}

// Separating axis theorem implementation
bool EnhancedTriangleIntersection::separating_axis_test(
    const Triangle& tri1,
    const Triangle& tri2,
    double tolerance) {

    // Face plane separation tests
    if (!face_plane_separation_test(tri1, tri2, tolerance)) {
        return false;
    }

    // Edge-edge separation tests
    if (!edge_edge_separation_test(tri1, tri2, tolerance)) {
        return false;
    }

    return true;
}

// Face plane separation test
bool EnhancedTriangleIntersection::face_plane_separation_test(
    const Triangle& tri1,
    const Triangle& tri2,
    double tolerance) {

    // Test tri1's face normal
    Vector3D normal1 = tri1.normal;
    auto interval1 = project_triangle_onto_axis(tri1, normal1);
    auto interval2 = project_triangle_onto_axis(tri2, normal1);

    if (!intervals_overlap(interval1, interval2, tolerance)) {
        return false;
    }

    // Test tri2's face normal
    Vector3D normal2 = tri2.normal;
    interval1 = project_triangle_onto_axis(tri1, normal2);
    interval2 = project_triangle_onto_axis(tri2, normal2);

    if (!intervals_overlap(interval1, interval2, tolerance)) {
        return false;
    }

    return true;
}

// Edge-edge separation test
bool EnhancedTriangleIntersection::edge_edge_separation_test(
    const Triangle& tri1,
    const Triangle& tri2,
    double tolerance) {

    // Test all edge-edge pairs
    for (int i = 0; i < 3; ++i) {
        Point3D edge1_start = tri1.vertices[i];
        Point3D edge1_end = tri1.vertices[(i + 1) % 3];

        for (int j = 0; j < 3; ++j) {
            Point3D edge2_start = tri2.vertices[j];
            Point3D edge2_end = tri2.vertices[(j + 1) % 3];

            Vector3D separating_axis = compute_separating_axis(
                edge1_start, edge1_end, edge2_start, edge2_end);

            if (separating_axis.length() > tolerance) {
                auto interval1 = project_triangle_onto_axis(tri1, separating_axis);
                auto interval2 = project_triangle_onto_axis(tri2, separating_axis);

                if (!intervals_overlap(interval1, interval2, tolerance)) {
                    return false;
                }
            }
        }
    }

    return true;
}

// Vertex containment test
bool EnhancedTriangleIntersection::vertex_containment_test(
    const Triangle& tri1,
    const Triangle& tri2,
    double tolerance) {

    // Check if any vertex of tri1 is inside tri2
    for (const auto& vertex : tri1.vertices) {
        if (robust_point_in_triangle(vertex, tri2, tolerance)) {
            return true;
        }
    }

    // Check if any vertex of tri2 is inside tri1
    for (const auto& vertex : tri2.vertices) {
        if (robust_point_in_triangle(vertex, tri1, tolerance)) {
            return true;
        }
    }

    return false;
}

// Compute contact information
void EnhancedTriangleIntersection::compute_contact_info(
    const Triangle& tri1,
    const Triangle& tri2,
    TriangleTriangleIntersection& result,
    double tolerance) {

    if (!result.intersects) {
        return;
    }

    // Compute contact normal (average of triangle normals)
    result.contact_normal = (tri1.normal + tri2.normal).normalized();

    // Compute penetration depth
    if (result.coplanar) {
        result.penetration_depth = 0.0;
    } else {
        // Simple penetration depth approximation
        Plane plane1(tri1.vertices[0], tri1.normal);
        double max_penetration = 0.0;

        for (const auto& vertex : tri2.vertices) {
            double penetration = std::abs(plane1.distance_to(vertex));
            max_penetration = std::max(max_penetration, penetration);
        }

        result.penetration_depth = max_penetration;
    }

    // Find contact point (average of intersection points)
    if (!result.intersection_points.empty()) {
        Point3D sum(0.0, 0.0, 0.0);
        for (const auto& point : result.intersection_points) {
            sum = sum + point;
        }
        result.contact_point = sum * (1.0 / result.intersection_points.size());
    } else {
        // Use closest points as contact
        result.contact_point = (tri1.centroid() + tri2.centroid()) * 0.5;
    }
}

// Compute intersection geometry
void EnhancedTriangleIntersection::compute_intersection_geometry(
    const Triangle& tri1,
    const Triangle& tri2,
    TriangleTriangleIntersection& result,
    double tolerance) {

    if (result.coplanar) {
        // For coplanar triangles, intersection is already computed
        return;
    }

    // For non-coplanar triangles, compute line segment intersection
    auto edge_intersections = find_edge_intersections(tri1, tri2, tolerance);

    if (edge_intersections.size() >= 2) {
        result.edge_intersection = true;
        LineSegment3D segment(
            edge_intersections[0].intersection_point,
            edge_intersections[1].intersection_point);
        result.intersection_segments.push_back(segment);

        result.intersection_points.push_back(edge_intersections[0].intersection_point);
        result.intersection_points.push_back(edge_intersections[1].intersection_point);
    } else if (edge_intersections.size() == 1) {
        result.intersection_points.push_back(edge_intersections[0].intersection_point);
    }
}

// Utility: Check if point is on edge
bool EnhancedTriangleIntersection::is_point_on_edge(
    const Point3D& point,
    const Point3D& edge_start,
    const Point3D& edge_end,
    double tolerance) {

    Vector3D edge = edge_end - edge_start;
    Vector3D to_point = point - edge_start;

    double edge_length_sq = edge.dot(edge);
    if (edge_length_sq < tolerance * tolerance) {
        return point.distance_to(edge_start) < tolerance;
    }

    double t = to_point.dot(edge) / edge_length_sq;
    if (t < -tolerance || t > 1.0 + tolerance) {
        return false;
    }

    Point3D projected = edge_start + edge * std::max(0.0, std::min(1.0, t));
    return point.distance_to(projected) < tolerance;
}

// Utility: Check if edges are parallel
bool EnhancedTriangleIntersection::are_edges_parallel(
    const Point3D& edge1_start,
    const Point3D& edge1_end,
    const Point3D& edge2_start,
    const Point3D& edge2_end,
    double tolerance) {

    Vector3D edge1 = edge1_end - edge1_start;
    Vector3D edge2 = edge2_end - edge2_start;

    Vector3D cross = edge1.cross(edge2);
    return cross.length() < tolerance;
}

// Utility: Compute edge normal
Vector3D EnhancedTriangleIntersection::compute_edge_normal(
    const Point3D& edge_start,
    const Point3D& edge_end,
    const Vector3D& reference_normal) {

    Vector3D edge = edge_end - edge_start;
    Vector3D normal = edge.cross(reference_normal).normalized();
    return normal;
}

// Batch triangle intersection implementation
BatchTriangleIntersection::BatchResult BatchTriangleIntersection::process_batch_intersections(
    const Mesh& mesh1,
    const Mesh& mesh2,
    const BatchParameters& params) {

    auto start_time = std::chrono::high_resolution_clock::now();
    BatchResult result;

    if (params.use_parallel_processing) {
        parallel_batch_process(mesh1, mesh2, result, params);
    } else {
        spatial_partitioning_batch_process(mesh1, mesh2, result, params);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.total_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
    result.average_time_per_pair_ms = result.total_pairs_tested > 0 ?
        result.total_time_ms / result.total_pairs_tested : 0.0;

    return result;
}

// Find intersecting pairs
std::vector<std::pair<size_t, size_t>> BatchTriangleIntersection::find_intersecting_pairs(
    const Mesh& mesh1,
    const Mesh& mesh2,
    const BatchParameters& params) {

    BatchResult batch_result = process_batch_intersections(mesh1, mesh2, params);

    std::vector<std::pair<size_t, size_t>> pairs;
    for (size_t i = 0; i < batch_result.intersections.size(); ++i) {
        if (batch_result.intersections[i].intersects) {
            // This is simplified - in practice you'd need to track triangle indices
            // For now, return empty as the batch processing doesn't track individual pairs
        }
    }

    return pairs;
}

// Spatial partitioning batch processing
void BatchTriangleIntersection::spatial_partitioning_batch_process(
    const Mesh& mesh1,
    const Mesh& mesh2,
    BatchResult& result,
    const BatchParameters& params) {

    // Simple spatial partitioning using bounding box grid
    BoundingBox combined_bbox = mesh1.get_bounding_box();
    combined_bbox.expand(mesh2.get_bounding_box());

    // For now, use simple pairwise testing with early rejection
    for (size_t i = 0; i < mesh1.triangles.size(); i += params.batch_size) {
        for (size_t j = 0; j < mesh2.triangles.size(); j += params.batch_size) {
            size_t end_i = std::min(i + params.batch_size, mesh1.triangles.size());
            size_t end_j = std::min(j + params.batch_size, mesh2.triangles.size());

            for (size_t ti = i; ti < end_i; ++ti) {
                for (size_t tj = j; tj < end_j; ++tj) {
                    result.total_pairs_tested++;

                    if (params.early_rejection &&
                        !early_rejection_test(mesh1.triangles[ti], mesh2.triangles[tj],
                                            params.early_rejection_tolerance)) {
                        continue;
                    }

                    auto intersection = EnhancedTriangleIntersection::intersect_triangles(
                        mesh1.triangles[ti], mesh2.triangles[tj],
                        {params.method, params.early_rejection_tolerance, false, false});

                    if (intersection.intersects) {
                        result.intersections.push_back(intersection);
                        result.intersections_found++;
                    }
                }
            }
        }
    }
}

// Parallel batch processing
void BatchTriangleIntersection::parallel_batch_process(
    const Mesh& mesh1,
    const Mesh& mesh2,
    BatchResult& result,
    const BatchParameters& params) {

    // This is a simplified parallel implementation
    // In practice, you'd use proper thread pools and work queues

    std::mutex result_mutex;
    std::vector<std::thread> workers;

    size_t num_threads = std::thread::hardware_concurrency();
    size_t triangles_per_thread = mesh1.triangles.size() / num_threads;

    auto worker_func = [&](size_t start_idx, size_t end_idx) {
        for (size_t i = start_idx; i < end_idx && i < mesh1.triangles.size(); ++i) {
            for (size_t j = 0; j < mesh2.triangles.size(); ++j) {
                if (params.early_rejection &&
                    !early_rejection_test(mesh1.triangles[i], mesh2.triangles[j],
                                        params.early_rejection_tolerance)) {
                    continue;
                }

                auto intersection = EnhancedTriangleIntersection::intersect_triangles(
                    mesh1.triangles[i], mesh2.triangles[j],
                    {params.method, params.early_rejection_tolerance, false, false});

                if (intersection.intersects) {
                    std::lock_guard<std::mutex> lock(result_mutex);
                    result.intersections.push_back(intersection);
                    result.intersections_found++;
                }
            }
        }
    };

    for (size_t i = 0; i < num_threads; ++i) {
        size_t start = i * triangles_per_thread;
        size_t end = (i == num_threads - 1) ? mesh1.triangles.size() : start + triangles_per_thread;
        workers.emplace_back(worker_func, start, end);
    }

    for (auto& worker : workers) {
        worker.join();
    }

    result.total_pairs_tested = mesh1.triangles.size() * mesh2.triangles.size();
}

// Early rejection test
bool BatchTriangleIntersection::early_rejection_test(
    const Triangle& tri1,
    const Triangle& tri2,
    double tolerance) {

    BoundingBox bbox1 = tri1.get_bounding_box();
    BoundingBox bbox2 = tri2.get_bounding_box();

    return GeometryQueries::aabb_intersects_aabb(bbox1, bbox2);
}

} // namespace geometry
} // namespace turbo_snail