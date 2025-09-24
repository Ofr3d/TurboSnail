/**
 * @file mesh_plane_intersection.cpp
 * @brief Implementation of Real Mesh-Plane Intersection Algorithm
 */

#include "mesh_plane_intersection.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/memory_monitor.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <thread>
#include <atomic>
#include <stdexcept>

namespace turbo_snail {
namespace geometry {

MeshPlaneIntersector::MeshPlaneIntersector() {
    grid_width_ = 0;
    grid_height_ = 0;
    grid_depth_ = 0;
    cell_size_ = 1.0;
    spatial_index_built_ = false;

    // Initialize new spatial indexing structures
    layer_index_ = std::make_unique<SpatialLayerIndex>(1.0); // 1mm buckets
    early_rejection_filter_ = std::make_unique<EarlyRejectionFilter>();
}

MeshPlaneIntersector::~MeshPlaneIntersector() {
    clear_spatial_index();
}

SliceIntersectionResult MeshPlaneIntersector::intersect_mesh(const Mesh& mesh, 
                                                            double z_height,
                                                            const IntersectionParameters& params) {
    Point3D plane_point(0, 0, z_height);
    Point3D plane_normal(0, 0, 1);  // Z-up normal
    
    return intersect_mesh_with_plane(mesh, plane_point, plane_normal, params);
}

SliceIntersectionResult MeshPlaneIntersector::intersect_mesh_with_plane(const Mesh& mesh,
                                                                        const Point3D& plane_point,
                                                                        const Point3D& plane_normal,
                                                                        const IntersectionParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    SliceIntersectionResult result;
    
    if (mesh.triangles.empty()) {
        return result;
    }
    
    update_progress(0.0);
    
    // Build enhanced spatial acceleration if requested
    if (params.use_spatial_acceleration) {
        // Try to build spatial layer index first (preferred method)
        if (!layer_index_->is_valid()) {
            if (layer_index_->build_index(mesh)) {
                // Build early rejection filter for additional optimization
                early_rejection_filter_->precompute_z_bounds(mesh);
                utils::Logger::instance().info("🚀 Spatial layer indexing activated - O(1) queries enabled");
            } else {
                // Fallback to legacy spatial grid
                if (!spatial_index_built_) {
                    build_spatial_index(mesh, params);
                }
            }
        }
    }
    
    update_progress(0.1);
    
    // Process triangles to find intersections with memory safety
    auto& memory_monitor = utils::MemoryMonitor::instance();
    size_t required_mb = memory_monitor.estimate_vector_memory_mb<TrianglePlaneIntersection>(mesh.triangles.size());
    
    if (!memory_monitor.can_allocate(required_mb)) {
        utils::Logger::instance().error("🚫 Insufficient memory for triangle intersection results (" + 
                                       std::to_string(required_mb) + "MB required)");
        return result; // Return empty result
    }
    
    if (!memory_monitor.safe_vector_resize(result.triangle_intersections, mesh.triangles.size())) {
        utils::Logger::instance().error("🚫 Failed to allocate memory for triangle intersections");
        return result; // Return empty result  
    }
    result.triangles_processed = static_cast<int>(mesh.triangles.size());
    
    // Adaptive parallel processing threshold based on hardware
    size_t parallel_threshold = std::max(static_cast<size_t>(100), static_cast<size_t>(std::thread::hardware_concurrency()) * 50UL);
    
    // Check if we can use enhanced spatial acceleration for Z-plane intersection
    bool use_layer_index = layer_index_->is_valid() &&
                          std::abs(plane_normal.x) < 1e-6 &&
                          std::abs(plane_normal.y) < 1e-6 &&
                          std::abs(plane_normal.z - 1.0) < 1e-6;

    bool use_legacy_culling = !use_layer_index && spatial_index_built_ &&
                              std::abs(plane_normal.x) < 1e-6 &&
                              std::abs(plane_normal.y) < 1e-6 &&
                              std::abs(plane_normal.z - 1.0) < 1e-6;

    if (use_layer_index) {
        // ENHANCED SPATIAL ACCELERATION: O(1) layer queries with early rejection
        std::vector<IndexedTriangle> candidate_triangles = layer_index_->get_triangles_for_layer(
            plane_point.z, params.tolerance * 10);

        // Apply early rejection filter for additional optimization
        std::vector<IndexedTriangle> filtered_triangles;
        filtered_triangles.reserve(candidate_triangles.size());

        for (const auto& tri : candidate_triangles) {
            if (!early_rejection_filter_->can_reject_triangle(tri.triangle_id, plane_point.z, params.tolerance)) {
                filtered_triangles.push_back(tri);
            }
        }

        // Initialize all results as no intersection
        std::fill(result.triangle_intersections.begin(), result.triangle_intersections.end(), TrianglePlaneIntersection{});

        size_t candidates_before_rejection = candidate_triangles.size();
        size_t candidates_after_rejection = filtered_triangles.size();
        double rejection_rate = candidates_before_rejection > 0 ?
            100.0 * (candidates_before_rejection - candidates_after_rejection) / candidates_before_rejection : 0.0;

        utils::Logger::instance().info("🎯 Early rejection: " +
                                      std::to_string(candidates_before_rejection) + " → " +
                                      std::to_string(candidates_after_rejection) + " (" +
                                      std::to_string(rejection_rate) + "% rejected)");

        if (params.parallel_processing && filtered_triangles.size() > parallel_threshold) {
            // Parallel processing of filtered triangles only
            std::atomic<size_t> current_candidate{0};
            std::vector<std::thread> threads;
            int num_threads = std::min(params.max_threads, static_cast<int>(std::thread::hardware_concurrency()));

            auto worker = [&]() {
                size_t candidate_index;
                while ((candidate_index = current_candidate.fetch_add(1)) < filtered_triangles.size()) {
                    const auto& tri = filtered_triangles[candidate_index];
                    result.triangle_intersections[tri.triangle_id] = intersect_triangle_with_plane(
                        tri.triangle, tri.triangle_id, plane_point, plane_normal, params);
                }
            };

            for (int i = 0; i < num_threads; ++i) {
                threads.emplace_back(worker);
            }

            for (auto& thread : threads) {
                thread.join();
            }
        } else {
            // Sequential processing of filtered triangles only
            size_t progress_interval = std::max(static_cast<size_t>(1), filtered_triangles.size() / 100UL);

            for (size_t i = 0; i < filtered_triangles.size(); ++i) {
                const auto& tri = filtered_triangles[i];
                result.triangle_intersections[tri.triangle_id] = intersect_triangle_with_plane(
                    tri.triangle, tri.triangle_id, plane_point, plane_normal, params);

                if (i % progress_interval == 0) {
                    update_progress(0.1 + 0.5 * (i / double(filtered_triangles.size())));
                }
            }
        }

        // Update statistics to reflect enhanced spatial culling efficiency
        result.triangles_processed = static_cast<int>(filtered_triangles.size());
    } else if (use_legacy_culling) {
        // LEGACY SPATIAL ACCELERATION: Fallback for non-Z planes or layer index failure
        std::vector<int> candidate_triangles = get_triangles_near_plane(plane_point.z, params.tolerance * 10);

        // Initialize all results as no intersection
        std::fill(result.triangle_intersections.begin(), result.triangle_intersections.end(), TrianglePlaneIntersection{});

        if (params.parallel_processing && candidate_triangles.size() > parallel_threshold) {
            // Parallel processing of candidate triangles only
            std::atomic<size_t> current_candidate{0};
            std::vector<std::thread> threads;
            int num_threads = std::min(params.max_threads, static_cast<int>(std::thread::hardware_concurrency()));

            auto worker = [&]() {
                size_t candidate_index;
                while ((candidate_index = current_candidate.fetch_add(1)) < candidate_triangles.size()) {
                    int triangle_id = candidate_triangles[candidate_index];
                    result.triangle_intersections[triangle_id] = intersect_triangle_with_plane(
                        mesh.triangles[triangle_id], triangle_id, plane_point, plane_normal, params);
                }
            };

            for (int i = 0; i < num_threads; ++i) {
                threads.emplace_back(worker);
            }

            for (auto& thread : threads) {
                thread.join();
            }
        } else {
            // Sequential processing of candidate triangles only
            size_t progress_interval = std::max(static_cast<size_t>(1), candidate_triangles.size() / 100UL);

            for (size_t i = 0; i < candidate_triangles.size(); ++i) {
                int triangle_id = candidate_triangles[i];
                result.triangle_intersections[triangle_id] = intersect_triangle_with_plane(
                    mesh.triangles[triangle_id], triangle_id, plane_point, plane_normal, params);

                if (i % progress_interval == 0) {
                    update_progress(0.1 + 0.5 * (i / double(candidate_triangles.size())));
                }
            }
        }

        // Update statistics to reflect spatial culling efficiency
        result.triangles_processed = static_cast<int>(candidate_triangles.size());
    } else {
        // Fallback to full triangle processing
        if (params.parallel_processing && mesh.triangles.size() > parallel_threshold) {
            process_triangles_parallel(mesh, plane_point, plane_normal, params, result.triangle_intersections);
        } else {
            // Sequential processing with adaptive progress reporting
            size_t progress_interval = std::max(static_cast<size_t>(1), mesh.triangles.size() / 100UL); // Update every 1%
            
            for (size_t i = 0; i < mesh.triangles.size(); ++i) {
                result.triangle_intersections[i] = intersect_triangle_with_plane(
                    mesh.triangles[i], static_cast<int>(i), plane_point, plane_normal, params);
                
                if (i % progress_interval == 0) {
                    update_progress(0.1 + 0.5 * (i / double(mesh.triangles.size())));
                }
            }
        }
    }
    
    update_progress(0.6);
    
    // Collect intersection segments
    for (const auto& tri_intersection : result.triangle_intersections) {
        if (tri_intersection.intersects) {
            result.intersections_found++;
            
            switch (tri_intersection.type) {
                case TrianglePlaneIntersection::SEGMENT:
                    result.intersection_segments.push_back(tri_intersection.intersection_segment);
                    break;
                case TrianglePlaneIntersection::COPLANAR:
                    result.coplanar_triangles++;
                    // Process coplanar triangle - convert to polygon edges
                    if (!tri_intersection.coplanar_polygon.empty()) {
                        for (size_t i = 0; i < tri_intersection.coplanar_polygon.size(); ++i) {
                            size_t next = (i + 1) % tri_intersection.coplanar_polygon.size();
                            result.intersection_segments.emplace_back(
                                tri_intersection.coplanar_polygon[i],
                                tri_intersection.coplanar_polygon[next]
                            );
                        }
                    }
                    break;
                default:
                    break;
            }
        }
    }
    
    update_progress(0.7);
    
    // Post-process segments
    if (params.merge_collinear) {
        merge_collinear_segments(result.intersection_segments, params.collinear_tolerance);
    }
    
    if (params.fix_intersection_gaps) {
        fix_segment_gaps(result.intersection_segments, params.gap_fill_tolerance);
    }
    
    update_progress(0.8);
    
    // Extract contours
    auto contour_start_time = std::chrono::high_resolution_clock::now();
    
    result.extracted_contours = extract_contours_from_segments(result.intersection_segments, params);
    result.contours_extracted = static_cast<int>(result.extracted_contours.size());
    
    auto contour_end_time = std::chrono::high_resolution_clock::now();
    result.contour_extraction_time = std::chrono::duration<double>(contour_end_time - contour_start_time).count();
    
    update_progress(0.9);
    
    // Calculate statistics
    result.total_contour_length = 0.0;
    for (const auto& contour : result.extracted_contours) {
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t next = (i + 1) % contour.size();
            result.total_contour_length += contour[i].distance_to(contour[next]);
        }
    }
    
    if (!result.intersection_segments.empty()) {
        double total_segment_length = 0.0;
        for (const auto& segment : result.intersection_segments) {
            total_segment_length += segment.length();
        }
        result.average_segment_length = total_segment_length / result.intersection_segments.size();
    }
    
    // Calculate total time
    auto end_time = std::chrono::high_resolution_clock::now();
    result.total_processing_time = std::chrono::duration<double>(end_time - start_time).count();
    result.intersection_time = result.total_processing_time - result.contour_extraction_time;
    
    update_progress(1.0);
    
    return result;
}

void MeshPlaneIntersector::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

TrianglePlaneIntersection MeshPlaneIntersector::intersect_triangle_with_plane(const Triangle& triangle,
                                                                             int triangle_id,
                                                                             const Point3D& plane_point,
                                                                             const Point3D& plane_normal,
                                                                             const IntersectionParameters& params) {
    TrianglePlaneIntersection result;
    result.triangle_id = triangle_id;
    
    // Calculate distances from vertices to plane
    double d1 = point_plane_distance(triangle.vertices[0], plane_point, plane_normal);
    double d2 = point_plane_distance(triangle.vertices[1], plane_point, plane_normal);
    double d3 = point_plane_distance(triangle.vertices[2], plane_point, plane_normal);
    
    // Check for coplanar triangle
    if (std::abs(d1) < params.tolerance && 
        std::abs(d2) < params.tolerance && 
        std::abs(d3) < params.tolerance) {
        
        if (params.include_coplanar) {
            result.intersects = true;
            result.type = TrianglePlaneIntersection::COPLANAR;
            result.coplanar_polygon = project_triangle_to_plane(triangle, plane_point, plane_normal);
        }
        return result;
    }
    
    // Count vertices on each side of plane
    int positive_side = 0, negative_side = 0;
    if (d1 > params.tolerance) positive_side++; else if (d1 < -params.tolerance) negative_side++;
    if (d2 > params.tolerance) positive_side++; else if (d2 < -params.tolerance) negative_side++;
    if (d3 > params.tolerance) positive_side++; else if (d3 < -params.tolerance) negative_side++;
    
    // No intersection if all vertices on same side
    if (positive_side == 3 || negative_side == 3) {
        return result; // No intersection
    }
    
    // Find intersection points
    std::vector<Point3D> intersection_points;
    
    // Check each edge for intersection
    if ((d1 > params.tolerance && d2 < -params.tolerance) || (d1 < -params.tolerance && d2 > params.tolerance)) {
        Point3D intersection = intersect_line_with_plane(triangle.vertices[0], triangle.vertices[1], 
                                                        plane_point, plane_normal);
        intersection_points.push_back(intersection);
    }
    
    if ((d2 > params.tolerance && d3 < -params.tolerance) || (d2 < -params.tolerance && d3 > params.tolerance)) {
        Point3D intersection = intersect_line_with_plane(triangle.vertices[1], triangle.vertices[2], 
                                                        plane_point, plane_normal);
        intersection_points.push_back(intersection);
    }
    
    if ((d3 > params.tolerance && d1 < -params.tolerance) || (d3 < -params.tolerance && d1 > params.tolerance)) {
        Point3D intersection = intersect_line_with_plane(triangle.vertices[2], triangle.vertices[0], 
                                                        plane_point, plane_normal);
        intersection_points.push_back(intersection);
    }
    
    // Process intersection points
    if (intersection_points.size() == 2) {
        // Normal case - line segment intersection
        result.intersects = true;
        result.type = TrianglePlaneIntersection::SEGMENT;
        
        // Project to 2D (assuming Z-plane for now)
        Point2D start(intersection_points[0].x, intersection_points[0].y);
        Point2D end(intersection_points[1].x, intersection_points[1].y);
        result.intersection_segment = LineSegment2D(start, end);
        
    } else if (intersection_points.size() == 1) {
        // Tangent intersection at single point
        result.intersects = true;
        result.type = TrianglePlaneIntersection::POINT;
        result.intersection_point = Point2D(intersection_points[0].x, intersection_points[0].y);
    }
    
    // Validate result if requested
    if (params.validate_intersections && result.intersects) {
        if (!validate_intersection_result(result, triangle, params)) {
            result.intersects = false;
            result.type = TrianglePlaneIntersection::NO_INTERSECTION;
        }
    }
    
    return result;
}

TrianglePlaneIntersection MeshPlaneIntersector::intersect_triangle_with_z_plane(const Triangle& triangle,
                                                                               int triangle_id,
                                                                               double z_height,
                                                                               const IntersectionParameters& params) {
    Point3D plane_point(0, 0, z_height);
    Point3D plane_normal(0, 0, 1);
    return intersect_triangle_with_plane(triangle, triangle_id, plane_point, plane_normal, params);
}

double MeshPlaneIntersector::point_plane_distance(const Point3D& point, 
                                                  const Point3D& plane_point,
                                                  const Point3D& plane_normal) {
    Point3D to_point = point - plane_point;
    return to_point.dot(plane_normal);
}

Point3D MeshPlaneIntersector::intersect_line_with_plane(const Point3D& line_start, 
                                                       const Point3D& line_end,
                                                       const Point3D& plane_point, 
                                                       const Point3D& plane_normal) {
    Point3D line_direction = line_end - line_start;
    Point3D to_plane = plane_point - line_start;
    
    double denominator = line_direction.dot(plane_normal);
    if (std::abs(denominator) < 1e-10) {
        // Line is parallel to plane - return start point
        return line_start;
    }
    
    double t = to_plane.dot(plane_normal) / denominator;
    return line_start + line_direction * t;
}

Polygon MeshPlaneIntersector::project_triangle_to_plane(const Triangle& triangle,
                                                       const Point3D& plane_point,
                                                       const Point3D& plane_normal) {
    Polygon result;
    result.reserve(3);
    
    for (const auto& vertex : triangle.vertices) {
        Point2D projected = project_point_to_plane(vertex, plane_point, plane_normal);
        result.push_back(projected);
    }
    
    return result;
}

Point2D MeshPlaneIntersector::project_point_to_plane(const Point3D& point,
                                                    const Point3D& plane_point,
                                                    const Point3D& plane_normal) {
    // For Z-plane, simple projection
    // In full implementation, would handle arbitrary plane orientations
    return Point2D(point.x, point.y);
}

Polygons MeshPlaneIntersector::extract_contours_from_segments(const std::vector<LineSegment2D>& segments,
                                                             const IntersectionParameters& params) {
    if (segments.empty()) {
        return Polygons{};
    }
    
    // Build connectivity graph
    std::vector<std::vector<int>> graph = build_segment_graph(segments, params.tolerance);
    
    // Trace contours
    Polygons contours;
    std::vector<bool> used_segments(segments.size(), false);
    
    for (size_t i = 0; i < segments.size(); ++i) {
        if (!used_segments[i]) {
            Polygon contour = trace_contour_from_graph(graph, segments, static_cast<int>(i), used_segments);
            if (contour.size() >= 3) { // Valid polygon needs at least 3 points
                contours.push_back(contour);
            }
        }
    }
    
    // Clean up contours
    validate_contours(contours);
    remove_degenerate_contours(contours);
    
    return contours;
}

std::vector<std::vector<int>> MeshPlaneIntersector::build_segment_graph(const std::vector<LineSegment2D>& segments,
                                                                       double tolerance) {
    std::vector<std::vector<int>> graph(segments.size());
    
    // Connect segments that share endpoints
    for (size_t i = 0; i < segments.size(); ++i) {
        for (size_t j = i + 1; j < segments.size(); ++j) {
            const auto& seg1 = segments[i];
            const auto& seg2 = segments[j];
            
            // Check if segments connect at endpoints
            bool connects = false;
            if (seg1.end.distance_to(seg2.start) < tolerance) connects = true;
            else if (seg1.end.distance_to(seg2.end) < tolerance) connects = true;
            else if (seg1.start.distance_to(seg2.start) < tolerance) connects = true;
            else if (seg1.start.distance_to(seg2.end) < tolerance) connects = true;
            
            if (connects) {
                graph[i].push_back(static_cast<int>(j));
                graph[j].push_back(static_cast<int>(i));
            }
        }
    }
    
    return graph;
}

Polygon MeshPlaneIntersector::trace_contour_from_graph(const std::vector<std::vector<int>>& graph,
                                                      const std::vector<LineSegment2D>& segments,
                                                      int start_segment,
                                                      std::vector<bool>& used_segments) {
    Polygon contour;
    int current_segment = start_segment;
    used_segments[current_segment] = true;
    
    // Add first segment
    contour.push_back(segments[current_segment].start);
    contour.push_back(segments[current_segment].end);
    
    Point2D last_point = segments[current_segment].end;
    
    // Follow connections
    while (true) {
        int next_segment = -1;
        
        // Find next connected segment
        for (int connected : graph[current_segment]) {
            if (!used_segments[connected]) {
                next_segment = connected;
                break;
            }
        }
        
        if (next_segment == -1) {
            break; // No more connections
        }
        
        used_segments[next_segment] = true;
        
        // Add next segment points (avoiding duplicates)
        const auto& next_seg = segments[next_segment];
        if (last_point.distance_to(next_seg.start) < last_point.distance_to(next_seg.end)) {
            // Use start -> end direction
            if (last_point.distance_to(next_seg.start) > 1e-6) {
                contour.push_back(next_seg.start);
            }
            contour.push_back(next_seg.end);
            last_point = next_seg.end;
        } else {
            // Use end -> start direction  
            if (last_point.distance_to(next_seg.end) > 1e-6) {
                contour.push_back(next_seg.end);
            }
            contour.push_back(next_seg.start);
            last_point = next_seg.start;
        }
        
        current_segment = next_segment;
    }
    
    return contour;
}

void MeshPlaneIntersector::merge_collinear_segments(std::vector<LineSegment2D>& segments, double tolerance) {
    bool merged_any = true;
    
    while (merged_any) {
        merged_any = false;
        
        for (size_t i = 0; i < segments.size(); ++i) {
            for (size_t j = i + 1; j < segments.size(); ++j) {
                if (segments_are_collinear(segments[i], segments[j], tolerance)) {
                    // Merge segments
                    segments[i] = merge_segments(segments[i], segments[j]);
                    segments.erase(segments.begin() + j);
                    merged_any = true;
                    break;
                }
            }
            if (merged_any) break;
        }
    }
}

bool MeshPlaneIntersector::segments_are_collinear(const LineSegment2D& seg1, 
                                                 const LineSegment2D& seg2, 
                                                 double tolerance) {
    // Check if segments are collinear and adjacent
    // Simplified check - full implementation would be more robust
    return (seg1.end.distance_to(seg2.start) < tolerance) ||
           (seg1.start.distance_to(seg2.end) < tolerance);
}

LineSegment2D MeshPlaneIntersector::merge_segments(const LineSegment2D& seg1, const LineSegment2D& seg2) {
    // Find the two farthest apart endpoints
    std::vector<Point2D> points = {seg1.start, seg1.end, seg2.start, seg2.end};
    
    double max_distance = 0.0;
    Point2D farthest1, farthest2;
    
    for (size_t i = 0; i < points.size(); ++i) {
        for (size_t j = i + 1; j < points.size(); ++j) {
            double distance = points[i].distance_to(points[j]);
            if (distance > max_distance) {
                max_distance = distance;
                farthest1 = points[i];
                farthest2 = points[j];
            }
        }
    }
    
    return LineSegment2D(farthest1, farthest2);
}

void MeshPlaneIntersector::fix_segment_gaps(std::vector<LineSegment2D>& segments, double tolerance) {
    // Find and fix small gaps between segment endpoints
    for (size_t i = 0; i < segments.size(); ++i) {
        for (size_t j = i + 1; j < segments.size(); ++j) {
            auto& seg1 = segments[i];
            auto& seg2 = segments[j];
            
            // Check various gap configurations and fix
            if (seg1.end.distance_to(seg2.start) < tolerance) {
                // Connect end of seg1 to start of seg2
                Point2D midpoint((seg1.end.x + seg2.start.x) * 0.5, (seg1.end.y + seg2.start.y) * 0.5);
                seg1.end = midpoint;
                seg2.start = midpoint;
            }
            // Add other gap fix cases as needed
        }
    }
}

void MeshPlaneIntersector::build_spatial_index(const Mesh& mesh, const IntersectionParameters& params) {
    clear_spatial_index();
    
    if (mesh.triangles.empty()) {
        return;
    }
    
    // Calculate mesh bounding box
    auto bbox = mesh.get_bounding_box();
    if (!bbox.is_valid) {
        return;
    }
    
    grid_origin_ = bbox.min_point;
    
    // Calculate grid dimensions with SAFETY LIMITS
    Point3D size = bbox.size();
    
    // CRITICAL MEMORY SAFETY: Prevent extremely small cell sizes that cause huge grids
    double max_dimension = std::max({size.x, size.y, size.z});
    if (max_dimension < 1e-6) {
        // Mesh is too small for spatial indexing
        return;
    }
    
    // Ensure minimum cell size to prevent memory explosion
    double min_cell_size = max_dimension / 1000.0; // Maximum 1000 cells per dimension
    cell_size_ = std::max(max_dimension / params.spatial_grid_size, min_cell_size);
    
    // Calculate grid dimensions with bounds checking
    grid_width_ = std::max(1, std::min(1000, static_cast<int>(size.x / cell_size_) + 1));
    grid_height_ = std::max(1, std::min(1000, static_cast<int>(size.y / cell_size_) + 1));
    grid_depth_ = std::max(1, std::min(1000, static_cast<int>(size.z / cell_size_) + 1));
    
    // MEMORY SAFETY: Check total grid size before allocation
    size_t total_cells = static_cast<size_t>(grid_width_) * grid_height_ * grid_depth_;
    const size_t MAX_CELLS = 1000000; // 1M cells max (reasonable memory usage)
    
    if (total_cells > MAX_CELLS) {
        // Grid would be too large - disable spatial acceleration
        utils::Logger::instance().warn("⚠️ Spatial grid too large (" + std::to_string(total_cells) + 
                                      " cells), disabling spatial acceleration");
        return;
    }
    
    // Initialize grid with exception handling
    try {
        spatial_grid_.resize(grid_width_);
        for (auto& column : spatial_grid_) {
            column.resize(grid_height_);
            for (auto& row : column) {
                row.resize(grid_depth_);
            }
        }
    } catch (const std::bad_alloc& e) {
        utils::Logger::instance().error("💥 Memory allocation failed in spatial grid: " + std::string(e.what()));
        clear_spatial_index();
        return;
    } catch (const std::length_error& e) {
        utils::Logger::instance().error("💥 Vector too long in spatial grid: " + std::string(e.what()));
        clear_spatial_index();
        return;
    }
    
    // Add triangles to grid cells
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& triangle = mesh.triangles[i];
        
        // Find triangle bounding box
        Point3D tri_min = triangle.vertices[0];
        Point3D tri_max = triangle.vertices[0];
        
        for (const auto& vertex : triangle.vertices) {
            tri_min.x = std::min(tri_min.x, vertex.x);
            tri_min.y = std::min(tri_min.y, vertex.y);
            tri_min.z = std::min(tri_min.z, vertex.z);
            tri_max.x = std::max(tri_max.x, vertex.x);
            tri_max.y = std::max(tri_max.y, vertex.y);
            tri_max.z = std::max(tri_max.z, vertex.z);
        }
        
        // Add triangle to overlapping grid cells
        int min_x = std::max(0, static_cast<int>((tri_min.x - grid_origin_.x) / cell_size_));
        int max_x = std::min(grid_width_ - 1, static_cast<int>((tri_max.x - grid_origin_.x) / cell_size_));
        int min_y = std::max(0, static_cast<int>((tri_min.y - grid_origin_.y) / cell_size_));
        int max_y = std::min(grid_height_ - 1, static_cast<int>((tri_max.y - grid_origin_.y) / cell_size_));
        int min_z = std::max(0, static_cast<int>((tri_min.z - grid_origin_.z) / cell_size_));
        int max_z = std::min(grid_depth_ - 1, static_cast<int>((tri_max.z - grid_origin_.z) / cell_size_));
        
        for (int x = min_x; x <= max_x; ++x) {
            for (int y = min_y; y <= max_y; ++y) {
                for (int z = min_z; z <= max_z; ++z) {
                    spatial_grid_[x][y][z].triangle_indices.push_back(static_cast<int>(i));
                    spatial_grid_[x][y][z].min_z = tri_min.z;
                    spatial_grid_[x][y][z].max_z = tri_max.z;
                }
            }
        }
    }
    
    spatial_index_built_ = true;
}

void MeshPlaneIntersector::clear_spatial_index() {
    // Clear new spatial indexing structures
    if (layer_index_) {
        layer_index_->clear();
    }
    if (early_rejection_filter_) {
        early_rejection_filter_->clear();
    }

    // Clear legacy spatial grid
    spatial_grid_.clear();
    spatial_index_built_ = false;
}

std::vector<int> MeshPlaneIntersector::get_triangles_near_plane(double z_height, double tolerance) {
    std::vector<int> candidate_triangles;
    
    if (!spatial_index_built_ || spatial_grid_.empty()) {
        return candidate_triangles;
    }
    
    // Query all grid cells that might intersect with the plane
    double min_z = z_height - tolerance;
    double max_z = z_height + tolerance;
    
    for (int x = 0; x < grid_width_; ++x) {
        for (int y = 0; y < grid_height_; ++y) {
            for (int z = 0; z < grid_depth_; ++z) {
                const auto& cell = spatial_grid_[x][y][z];
                
                // Check if cell's Z range intersects with plane range
                if (cell.max_z >= min_z && cell.min_z <= max_z) {
                    for (int triangle_id : cell.triangle_indices) {
                        candidate_triangles.push_back(triangle_id);
                    }
                }
            }
        }
    }
    
    // Remove duplicates (triangle might be in multiple cells)
    std::sort(candidate_triangles.begin(), candidate_triangles.end());
    candidate_triangles.erase(
        std::unique(candidate_triangles.begin(), candidate_triangles.end()),
        candidate_triangles.end()
    );
    
    return candidate_triangles;
}

bool MeshPlaneIntersector::validate_intersection_result(const TrianglePlaneIntersection& result,
                                                       const Triangle& triangle,
                                                       const IntersectionParameters& params) {
    // Basic validation - could be enhanced
    if (result.type == TrianglePlaneIntersection::SEGMENT) {
        return result.intersection_segment.length() > params.tolerance;
    }
    
    return true;
}

void MeshPlaneIntersector::validate_contours(Polygons& contours) {
    // Remove invalid contours
    auto it = std::remove_if(contours.begin(), contours.end(),
        [](const Polygon& contour) {
            return contour.size() < 3; // Need at least 3 points for valid polygon
        });
    
    contours.erase(it, contours.end());
}

void MeshPlaneIntersector::remove_degenerate_contours(Polygons& contours, double min_area) {
    // Remove contours with very small area
    auto it = std::remove_if(contours.begin(), contours.end(),
        [min_area](const Polygon& contour) {
            // Calculate polygon area (simplified)
            if (contour.size() < 3) return true;
            
            double area = 0.0;
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t next = (i + 1) % contour.size();
                area += contour[i].x * contour[next].y - contour[next].x * contour[i].y;
            }
            area = std::abs(area) * 0.5;
            
            return area < min_area;
        });
    
    contours.erase(it, contours.end());
}

void MeshPlaneIntersector::process_triangles_parallel(const Mesh& mesh,
                                                     const Point3D& plane_point,
                                                     const Point3D& plane_normal,
                                                     const IntersectionParameters& params,
                                                     std::vector<TrianglePlaneIntersection>& results) {
    // Simple parallel processing using std::thread
    int num_threads = std::min(params.max_threads, static_cast<int>(std::thread::hardware_concurrency()));
    std::vector<std::thread> threads;
    std::atomic<size_t> current_triangle{0};
    
    auto worker = [&]() {
        size_t triangle_index;
        while ((triangle_index = current_triangle.fetch_add(1)) < mesh.triangles.size()) {
            results[triangle_index] = intersect_triangle_with_plane(
                mesh.triangles[triangle_index], 
                static_cast<int>(triangle_index),
                plane_point, 
                plane_normal, 
                params);
        }
    };
    
    // Launch worker threads
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker);
    }
    
    // Wait for completion
    for (auto& thread : threads) {
        thread.join();
    }
}

void MeshPlaneIntersector::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

// Convenience function implementations
Polygons slice_mesh_at_z(const Mesh& mesh, double z_height) {
    MeshPlaneIntersector intersector;
    auto result = intersector.intersect_mesh(mesh, z_height);
    return result.extracted_contours;
}

std::vector<Polygons> slice_mesh_at_heights(const Mesh& mesh, 
                                           const std::vector<double>& z_heights) {
    if (mesh.triangles.empty() || z_heights.empty()) {
        return std::vector<Polygons>(z_heights.size());
    }
    
    // SIMPLE PATH: For small models, use straightforward processing
    if (mesh.triangles.size() < 1000) {
        std::vector<Polygons> results(z_heights.size());
        MeshPlaneIntersector simple_intersector;
        
        // Use optimized parameters - spatial acceleration benefits all mesh sizes
        IntersectionParameters simple_params;
        simple_params.use_spatial_acceleration = true;  // Always enable for better performance
        simple_params.parallel_processing = true;      // Enable for better utilization
        simple_params.tolerance = 1e-6;
        
        for (size_t i = 0; i < z_heights.size(); ++i) {
            auto result = simple_intersector.intersect_mesh(mesh, z_heights[i], simple_params);
            results[i] = result.extracted_contours;
        }
        
        return results;
    }
    
    // ULTRA-OPTIMIZATION 1: Smart triangle culling - pre-filter triangles (for large models)
    double min_z = *std::min_element(z_heights.begin(), z_heights.end());
    double max_z = *std::max_element(z_heights.begin(), z_heights.end());
    
    // Create culled mesh with only triangles that can intersect our Z range
    std::vector<size_t> relevant_triangle_indices;
    // MEMORY SAFETY: Reserve with bounds checking
    size_t reserve_size = std::min(mesh.triangles.size(), static_cast<size_t>(100000));
    relevant_triangle_indices.reserve(reserve_size);
    
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& tri = mesh.triangles[i];
        
        // Find triangle Z bounds
        double tri_min_z = std::min({tri.vertices[0].z, tri.vertices[1].z, tri.vertices[2].z});
        double tri_max_z = std::max({tri.vertices[0].z, tri.vertices[1].z, tri.vertices[2].z});
        
        // Only include triangles that can intersect our Z range
        if (tri_max_z >= min_z && tri_min_z <= max_z) {
            relevant_triangle_indices.push_back(i);
        }
    }
    
    // Create culled mesh
    Mesh culled_mesh;
    // MEMORY SAFETY: Reserve culled mesh with bounds checking
    size_t culled_reserve_size = std::min(relevant_triangle_indices.size(), static_cast<size_t>(100000));
    culled_mesh.triangles.reserve(culled_reserve_size);
    for (size_t idx : relevant_triangle_indices) {
        culled_mesh.triangles.push_back(mesh.triangles[idx]);
    }
    
    // MEMORY SAFETY: Dynamic chunk size based on available memory
    auto& memory_monitor = utils::MemoryMonitor::instance();
    const size_t SAFE_CHUNK_SIZE = memory_monitor.can_allocate(500) ? 100000 : 25000; // Adapt chunk size to available memory
    bool use_chunked_processing = culled_mesh.triangles.size() > SAFE_CHUNK_SIZE;
    
    if (culled_mesh.triangles.size() < mesh.triangles.size() * 0.1) {
        // Huge culling success - over 90% triangles eliminated!
        use_chunked_processing = false; // Use fast path for small remaining sets
    }
    
    // CRITICAL OPTIMIZATION: Build spatial index ONCE and share it
    MeshPlaneIntersector master_intersector;
    IntersectionParameters params;
    params.use_spatial_acceleration = true;
    // MEMORY SAFETY: Ensure reasonable spatial grid size
    int triangle_count = static_cast<int>(culled_mesh.triangles.size());
    int suggested_grid_size = std::max(8, std::min(64, static_cast<int>(std::sqrt(triangle_count / 10.0))));
    params.spatial_grid_size = suggested_grid_size;
    params.parallel_processing = true; // Enable parallel processing
    
    // Build spatial index ONCE for culled mesh - HUGE performance gain
    master_intersector.build_spatial_index(culled_mesh, params);
    
    // PERFORMANCE OPTIMIZATION: Parallel processing using all CPU cores
    std::vector<Polygons> results(z_heights.size());
    
    // Use thread pool for parallel slicing
    const size_t num_threads = std::min(static_cast<size_t>(std::thread::hardware_concurrency()), z_heights.size());
    std::vector<std::thread> threads;
    threads.reserve(num_threads);
    
    // Atomic counter for work distribution
    std::atomic<size_t> work_index(0);
    
    // Worker function - each thread gets a COPY of the pre-built spatial index
    auto worker = [&]() {
        MeshPlaneIntersector local_intersector = master_intersector; // Copy with spatial index
        size_t index;
        while ((index = work_index.fetch_add(1)) < z_heights.size()) {
            // Skip spatial index rebuild - already done!
            IntersectionParameters local_params = params;
            local_params.use_spatial_acceleration = false; // Don't rebuild - already have it!
            
            Point3D plane_point(0, 0, z_heights[index]);
            Point3D plane_normal(0, 0, 1);
            auto result = local_intersector.intersect_mesh_with_plane(culled_mesh, plane_point, plane_normal, local_params);
            results[index] = result.extracted_contours;
        }
    };
    
    // Launch worker threads
    for (size_t i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker);
    }
    
    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }
    
    return results;
}

double get_cross_section_area(const Mesh& mesh, double z_height) {
    auto contours = slice_mesh_at_z(mesh, z_height);
    
    double total_area = 0.0;
    for (const auto& contour : contours) {
        if (contour.size() >= 3) {
            // Calculate polygon area using shoelace formula
            double area = 0.0;
            for (size_t i = 0; i < contour.size(); ++i) {
                size_t next = (i + 1) % contour.size();
                area += contour[i].x * contour[next].y - contour[next].x * contour[i].y;
            }
            total_area += std::abs(area) * 0.5;
        }
    }
    
    return total_area;
}

Point3D find_optimal_slice_direction(const Mesh& mesh) {
    // For now, return standard Z-up direction
    // Full implementation would analyze mesh geometry
    return Point3D(0, 0, 1);
}

} // namespace geometry
} // namespace turbo_snail