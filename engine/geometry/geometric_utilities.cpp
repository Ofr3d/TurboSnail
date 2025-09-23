/**
 * @file geometric_utilities.cpp
 * @brief Implementation of geometric utilities and performance optimizations
 */

#include "geometric_utilities.hpp"
#include <algorithm>
#include <numeric>
#include <iostream>

namespace turbo_snail {
namespace geometry {

// TriangleMemoryPool implementation
TriangleMemoryPool::TriangleMemoryPool(size_t initial_capacity) {
    expand_pool(initial_capacity);
}

TriangleMemoryPool::~TriangleMemoryPool() {
    clear();
}

Triangle* TriangleMemoryPool::allocate() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (free_list_.empty()) {
        expand_pool(pool_.size() * 2);
    }

    Triangle* triangle = free_list_.back();
    free_list_.pop_back();
    allocations_++;

    return triangle;
}

void TriangleMemoryPool::deallocate(Triangle* triangle) {
    if (!triangle) return;

    std::lock_guard<std::mutex> lock(mutex_);
    free_list_.push_back(triangle);
    deallocations_++;
}

void TriangleMemoryPool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto* triangle : pool_) {
        delete triangle;
    }

    pool_.clear();
    free_list_.clear();
}

TriangleMemoryPool::PoolStats TriangleMemoryPool::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);

    PoolStats stats;
    stats.total_allocated = allocations_;
    stats.currently_allocated = pool_.size() - free_list_.size();
    stats.pool_size = pool_.size();
    stats.allocations = allocations_;
    stats.deallocations = deallocations_;

    return stats;
}

void TriangleMemoryPool::expand_pool(size_t new_capacity) {
    for (size_t i = pool_.size(); i < new_capacity; ++i) {
        Triangle* triangle = new Triangle();
        pool_.push_back(triangle);
        free_list_.push_back(triangle);
    }
}

// SIMDGeometry implementation
bool SIMDGeometry::simd_supported_ = false;

void SIMDGeometry::transform_vertices_simd(const std::vector<Point3D>& vertices,
                                           const Matrix3x3& matrix,
                                           std::vector<Point3D>& output_vertices) {
    output_vertices.resize(vertices.size());

    if (has_simd_support()) {
        // SIMD implementation would go here
        // For now, use standard implementation
        #pragma omp parallel for if(vertices.size() > 1000)
        for (size_t i = 0; i < vertices.size(); ++i) {
            const Point3D& v = vertices[i];
            Point3D& out = output_vertices[i];

            out.x = matrix.m[0][0] * v.x + matrix.m[0][1] * v.y + matrix.m[0][2] * v.z;
            out.y = matrix.m[1][0] * v.x + matrix.m[1][1] * v.y + matrix.m[1][2] * v.z;
            out.z = matrix.m[2][0] * v.x + matrix.m[2][1] * v.y + matrix.m[2][2] * v.z;
        }
    } else {
        // Standard implementation
        for (size_t i = 0; i < vertices.size(); ++i) {
            const Point3D& v = vertices[i];
            Point3D& out = output_vertices[i];

            out.x = matrix.m[0][0] * v.x + matrix.m[0][1] * v.y + matrix.m[0][2] * v.z;
            out.y = matrix.m[1][0] * v.x + matrix.m[1][1] * v.y + matrix.m[1][2] * v.z;
            out.z = matrix.m[2][0] * v.x + matrix.m[2][1] * v.y + matrix.m[2][2] * v.z;
        }
    }
}

void SIMDGeometry::calculate_triangle_areas_simd(const std::vector<Triangle>& triangles,
                                                 std::vector<double>& areas) {
    areas.resize(triangles.size());

    if (has_simd_support()) {
        // SIMD implementation would go here
        // For now, use standard implementation with OpenMP
        #pragma omp parallel for if(triangles.size() > 1000)
        for (size_t i = 0; i < triangles.size(); ++i) {
            areas[i] = triangles[i].area();
        }
    } else {
        // Standard implementation
        for (size_t i = 0; i < triangles.size(); ++i) {
            areas[i] = triangles[i].area();
        }
    }
}

void SIMDGeometry::calculate_triangle_normals_simd(const std::vector<Triangle>& triangles,
                                                  std::vector<Vector3D>& normals) {
    normals.resize(triangles.size());

    if (has_simd_support()) {
        // SIMD implementation would go here
        // For now, use standard implementation with OpenMP
        #pragma omp parallel for if(triangles.size() > 1000)
        for (size_t i = 0; i < triangles.size(); ++i) {
            const Triangle& tri = triangles[i];
            Vector3D edge1 = tri.vertices[1] - tri.vertices[0];
            Vector3D edge2 = tri.vertices[2] - tri.vertices[0];
            normals[i] = edge1.cross(edge2).normalized();
        }
    } else {
        // Standard implementation
        for (size_t i = 0; i < triangles.size(); ++i) {
            const Triangle& tri = triangles[i];
            Vector3D edge1 = tri.vertices[1] - tri.vertices[0];
            Vector3D edge2 = tri.vertices[2] - tri.vertices[0];
            normals[i] = edge1.cross(edge2).normalized();
        }
    }
}

bool SIMDGeometry::has_simd_support() {
    // This would check CPUID for SIMD instruction support
    // For now, return false to use standard implementations
    return false;
}

// WorkQueue implementation
WorkQueue::WorkQueue(size_t num_threads) {
    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back(&WorkQueue::worker_thread, this);
    }
}

WorkQueue::~WorkQueue() {
    shutdown_ = true;
    condition_.notify_all();

    for (auto& worker : workers_) {
        worker.join();
    }
}

void WorkQueue::add_work(std::unique_ptr<WorkItem> work) {
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        work_queue_.push(std::move(work));
        pending_count_++;
    }
    condition_.notify_one();
}

void WorkQueue::wait_for_completion() {
    std::unique_lock<std::mutex> lock(queue_mutex_);
    condition_.wait(lock, [this] { return pending_count_ == 0 && work_queue_.empty(); });
}

size_t WorkQueue::get_pending_count() const {
    return pending_count_;
}

void WorkQueue::worker_thread() {
    while (true) {
        std::unique_ptr<WorkItem> work;

        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            condition_.wait(lock, [this] { return !work_queue_.empty() || shutdown_; });

            if (shutdown_ && work_queue_.empty()) {
                return;
            }

            if (!work_queue_.empty()) {
                work = std::move(work_queue_.front());
                work_queue_.pop();
            }
        }

        if (work) {
            work->execute();
            pending_count_--;

            if (pending_count_ == 0) {
                condition_.notify_all();
            }
        }
    }
}

// Work item implementations
void ParallelMeshProcessor::VertexProcessorWorkItem::execute() {
    for (size_t i = start_; i < end_; ++i) {
        if (i < vertices_.size()) {
            processor_(vertices_[i]);
        }
    }
}

void ParallelMeshProcessor::TriangleProcessorWorkItem::execute() {
    for (size_t i = start_; i < end_; ++i) {
        if (i < triangles_.size()) {
            processor_(triangles_[i]);
        }
    }
}

// ParallelMeshProcessor implementation
ParallelMeshProcessor::ParallelMeshProcessor(const Options& options) : options_(options) {
    work_queue_ = std::make_unique<WorkQueue>(options_.num_threads);

    if (options_.use_memory_pool) {
        memory_pool_ = std::make_unique<TriangleMemoryPool>();
    }
}

void ParallelMeshProcessor::process_vertices_parallel(Mesh& mesh,
                                                        std::function<void(Point3D&)> processor,
                                                        ProgressCallback progress_callback) {
    if (mesh.vertices.empty()) {
        return;
    }

    size_t chunk_size = std::min(options_.chunk_size, mesh.vertices.size() / options_.num_threads + 1);
    size_t num_chunks = (mesh.vertices.size() + chunk_size - 1) / chunk_size;

    for (size_t i = 0; i < num_chunks; ++i) {
        size_t start = i * chunk_size;
        size_t end = std::min(start + chunk_size, mesh.vertices.size());

        auto work_item = std::make_unique<VertexProcessorWorkItem>(
            mesh.vertices, start, end, processor);

        work_queue_->add_work(std::move(work_item));

        if (progress_callback && (i % 10 == 0 || i == num_chunks - 1)) {
            float progress = static_cast<float>(i + 1) / num_chunks;
            progress_callback(progress, "Processing vertices");
        }
    }

    work_queue_->wait_for_completion();

    if (progress_callback) {
        progress_callback(1.0f, "Vertex processing complete");
    }
}

void ParallelMeshProcessor::process_triangles_parallel(Mesh& mesh,
                                                       std::function<void(Triangle&)> processor,
                                                       ProgressCallback progress_callback) {
    if (mesh.triangles.empty()) {
        return;
    }

    size_t chunk_size = std::min(options_.chunk_size, mesh.triangles.size() / options_.num_threads + 1);
    size_t num_chunks = (mesh.triangles.size() + chunk_size - 1) / chunk_size;

    for (size_t i = 0; i < num_chunks; ++i) {
        size_t start = i * chunk_size;
        size_t end = std::min(start + chunk_size, mesh.triangles.size());

        auto work_item = std::make_unique<TriangleProcessorWorkItem>(
            mesh.triangles, start, end, processor);

        work_queue_->add_work(std::move(work_item));

        if (progress_callback && (i % 10 == 0 || i == num_chunks - 1)) {
            float progress = static_cast<float>(i + 1) / num_chunks;
            progress_callback(progress, "Processing triangles");
        }
    }

    work_queue_->wait_for_completion();

    if (progress_callback) {
        progress_callback(1.0f, "Triangle processing complete");
    }
}

ParallelMeshProcessor::MeshStats ParallelMeshProcessor::calculate_mesh_stats_parallel(const Mesh& mesh) {
    MeshStats stats;
    stats.triangle_count = mesh.triangles.size();
    stats.vertex_count = mesh.vertices.size();

    if (mesh.triangles.empty()) {
        return stats;
    }

    // Calculate areas in parallel
    std::vector<double> areas(mesh.triangles.size());
    if (options_.use_simd) {
        SIMDGeometry::calculate_triangle_areas_simd(mesh.triangles, areas);
    } else {
        #pragma omp parallel for if(mesh.triangles.size() > 1000)
        for (size_t i = 0; i < mesh.triangles.size(); ++i) {
            areas[i] = mesh.triangles[i].area();
        }
    }

    // Sum areas
    stats.total_area = std::accumulate(areas.begin(), areas.end(), 0.0);

    // Find min/max areas
    auto [min_area, max_area] = std::minmax_element(areas.begin(), areas.end());
    stats.min_triangle_area = *min_area;
    stats.max_triangle_area = *max_area;
    stats.avg_triangle_area = stats.total_area / mesh.triangles.size();

    // Calculate volume
    stats.total_volume = GeometryQueries::calculate_mesh_volume(mesh);

    // Calculate center of mass
    stats.center_of_mass = GeometryQueries::calculate_mesh_center_of_mass(mesh);

    // Calculate bounding box
    stats.bounding_box = mesh.get_bounding_box();

    return stats;
}

// FastBVH implementation
FastBVH::FastBVH(const BuildOptions& options) : options_(options) {}

FastBVH::BuildResult FastBVH::build(const std::vector<Triangle>& triangles) {
    BuildResult result;
    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        if (triangles.empty()) {
            result.success = false;
            result.error_message = "No triangles provided";
            return result;
        }

        triangles_ = triangles;
        root_ = build_recursive(triangles_, 0, triangles_.size(), 0);

        if (options_.use_simd) {
            update_simd_structures();
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        result.build_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
        result.success = true;
        result.nodes_created = count_nodes(root_.get());
        result.tree_depth = calculate_max_depth(root_.get());
        result.sah_score = calculate_sah(root_->bounds, triangles_.size());

    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = std::string("BVH build failed: ") + e.what();
        clear();
    }

    return result;
}

const Triangle* FastBVH::ray_intersect(const Ray& ray, double max_distance) const {
    if (!root_) {
        return nullptr;
    }

    const Triangle* closest_triangle = nullptr;
    double closest_distance = max_distance;

    ray_intersect_node(root_.get(), ray, max_distance, closest_triangle, closest_distance);

    return closest_triangle;
}

bool FastBVH::sphere_intersect(const Sphere& sphere) const {
    if (!root_) {
        return false;
    }

    // Simple bounding box check first
    if (!GeometryQueries::sphere_intersects_aabb(sphere, root_->bounds)) {
        return false;
    }

    // Check triangles in the root (simplified - would use tree traversal)
    for (const auto& triangle : triangles_) {
        DistanceResult dist = GeometryQueries::point_triangle_distance(sphere.center, triangle);
        if (dist.distance <= sphere.radius) {
            return true;
        }
    }

    return false;
}

void FastBVH::clear() {
    root_.reset();
    triangles_.clear();
    simd_bounds_min_x_.clear();
    simd_bounds_min_y_.clear();
    simd_bounds_min_z_.clear();
    simd_bounds_max_x_.clear();
    simd_bounds_max_y_.clear();
    simd_bounds_max_z_.clear();
}

FastBVH::Stats FastBVH::get_stats() const {
    Stats stats;
    stats.node_count = count_nodes(root_.get());
    stats.triangle_count = triangles_.size();
    stats.max_depth = calculate_max_depth(root_.get());

    std::vector<size_t> depth_counts(stats.max_depth + 1, 0);
    calculate_depth_stats(root_.get(), 0, depth_counts);

    double sum_depth = 0;
    size_t leaf_count = 0;
    for (size_t i = 0; i < depth_counts.size(); ++i) {
        sum_depth += i * depth_counts[i];
        if (i > 0 || depth_counts[i] == 1) {  // Root or leaves
            leaf_count += depth_counts[i];
        }
    }

    stats.leaf_count = leaf_count;
    stats.average_depth = leaf_count > 0 ? sum_depth / leaf_count : 0.0;

    // Estimate memory usage
    size_t memory_bytes = sizeof(Node) * stats.node_count +
                         sizeof(Triangle) * stats.triangle_count +
                         (simd_bounds_min_x_.size() * 6 * sizeof(float));
    stats.memory_usage_mb = memory_bytes / (1024.0 * 1024.0);

    return stats;
}

// FastBVH private methods
std::unique_ptr<FastBVH::Node> FastBVH::build_recursive(const std::vector<Triangle>& triangles,
                                                         size_t start, size_t end, size_t depth) {
    auto node = std::make_unique<Node>();
    node->depth = depth;
    node->bounds = calculate_bounds(triangles, start, end);

    size_t triangle_count = end - start;

    // Check if we should make a leaf node
    if (triangle_count <= options_.max_leaf_size || depth >= options_.max_depth) {
        node->triangles.assign(triangles.begin() + start, triangles.begin() + end);
        return node;
    }

    // Find best split axis and position
    size_t best_axis = 0;
    double best_split = 0.0;
    double best_score = std::numeric_limits<double>::max();

    for (int axis = 0; axis < 3; ++axis) {
        // Try splitting at centroid
        double split = (node->bounds.min_point[axis] + node->bounds.max_point[axis]) * 0.5;

        // Calculate SAH score for this split
        size_t left_count = 0;
        size_t right_count = 0;

        for (size_t i = start; i < end; ++i) {
            double centroid = (triangles[i].vertices[0][axis] +
                             triangles[i].vertices[1][axis] +
                             triangles[i].vertices[2][axis]) / 3.0;

            if (centroid < split) {
                left_count++;
            } else {
                right_count++;
            }
        }

        if (left_count == 0 || right_count == 0) {
            continue;  // No improvement with this split
        }

        double sah_score = calculate_sah(node->bounds, triangle_count);
        if (sah_score < best_score) {
            best_score = sah_score;
            best_axis = axis;
            best_split = split;
        }
    }

    // If no good split found, make leaf node
    if (best_score == std::numeric_limits<double>::max()) {
        node->triangles.assign(triangles.begin() + start, triangles.begin() + end);
        return node;
    }

    // Split triangles and build children
    std::vector<Triangle> left_triangles, right_triangles;

    for (size_t i = start; i < end; ++i) {
        double centroid = (triangles[i].vertices[0][best_axis] +
                         triangles[i].vertices[1][best_axis] +
                         triangles[i].vertices[2][best_axis]) / 3.0;

        if (centroid < best_split) {
            left_triangles.push_back(triangles[i]);
        } else {
            right_triangles.push_back(triangles[i]);
        }
    }

    if (!left_triangles.empty()) {
        node->left = build_recursive(left_triangles, 0, left_triangles.size(), depth + 1);
    }

    if (!right_triangles.empty()) {
        node->right = build_recursive(right_triangles, 0, right_triangles.size(), depth + 1);
    }

    return node;
}

double FastBVH::calculate_sah(const BoundingBox& bounds, size_t triangle_count) const {
    if (!bounds.is_valid) {
        return std::numeric_limits<double>::max();
    }

    Vector3D size = bounds.max_point - bounds.min_point;
    double surface_area = 2.0 * (size.x * size.y + size.y * size.z + size.z * size.x);

    // Simple SAH: surface_area * triangle_count
    return surface_area * triangle_count;
}

BoundingBox FastBVH::calculate_bounds(const std::vector<Triangle>& triangles,
                                      size_t start, size_t end) const {
    if (start >= end) {
        return BoundingBox();
    }

    BoundingBox bounds;
    bounds.min_point = triangles[start].vertices[0];
    bounds.max_point = triangles[start].vertices[0];
    bounds.is_valid = true;

    for (size_t i = start; i < end; ++i) {
        for (const auto& vertex : triangles[i].vertices) {
            bounds.min_point.x = std::min(bounds.min_point.x, vertex.x);
            bounds.min_point.y = std::min(bounds.min_point.y, vertex.y);
            bounds.min_point.z = std::min(bounds.min_point.z, vertex.z);
            bounds.max_point.x = std::max(bounds.max_point.x, vertex.x);
            bounds.max_point.y = std::max(bounds.max_point.y, vertex.y);
            bounds.max_point.z = std::max(bounds.max_point.z, vertex.z);
        }
    }

    return bounds;
}

bool FastBVH::ray_intersect_node(const Node* node, const Ray& ray, double max_distance,
                                  const Triangle*& closest_triangle, double& closest_distance) const {
    if (!node) {
        return false;
    }

    // Check if ray intersects node bounds
    auto intersections = GeometryQueries::ray_aabb_intersection(ray, node->bounds);
    if (intersections.empty() || intersections[0] > closest_distance) {
        return false;
    }

    bool found_intersection = false;

    if (node->is_leaf()) {
        // Check all triangles in leaf
        for (const auto& triangle : node->triangles) {
            auto intersection = GeometryQueries::ray_triangle_intersection(ray, triangle);
            if (intersection.intersects && intersection.distance < closest_distance) {
                closest_distance = intersection.distance;
                closest_triangle = &triangle;
                found_intersection = true;
            }
        }
    } else {
        // Check children
        bool left_hit = ray_intersect_node(node->left.get(), ray, max_distance,
                                           closest_triangle, closest_distance);
        bool right_hit = ray_intersect_node(node->right.get(), ray, max_distance,
                                            closest_triangle, closest_distance);
        found_intersection = left_hit || right_hit;
    }

    return found_intersection;
}

void FastBVH::update_simd_structures() {
    // This would populate SIMD-friendly data structures
    // For now, just clear them
    simd_bounds_min_x_.clear();
    simd_bounds_min_y_.clear();
    simd_bounds_min_z_.clear();
    simd_bounds_max_x_.clear();
    simd_bounds_max_y_.clear();
    simd_bounds_max_z_.clear();
}

size_t FastBVH::count_nodes(const Node* node) const {
    if (!node) {
        return 0;
    }

    return 1 + count_nodes(node->left.get()) + count_nodes(node->right.get());
}

size_t FastBVH::calculate_max_depth(const Node* node) const {
    if (!node) {
        return 0;
    }

    return 1 + std::max(calculate_max_depth(node->left.get()),
                       calculate_max_depth(node->right.get()));
}

void FastBVH::calculate_depth_stats(const Node* node, size_t current_depth,
                                    std::vector<size_t>& depth_counts) const {
    if (!node) {
        return;
    }

    if (current_depth < depth_counts.size()) {
        depth_counts[current_depth]++;
    }

    calculate_depth_stats(node->left.get(), current_depth + 1, depth_counts);
    calculate_depth_stats(node->right.get(), current_depth + 1, depth_counts);
}

// FastMeshUtils implementations
std::vector<Triangle> FastMeshUtils::convex_hull(const std::vector<Point3D>& points) {
    if (points.size() < 4) {
        return {};  // Need at least 4 points for 3D convex hull
    }

    // Simplified convex hull using QuickHull algorithm
    std::vector<Triangle> hull_triangles;

    // Find initial tetrahedron
    std::vector<Point3D> tetrahedron = find_initial_tetrahedron(points);
    if (tetrahedron.size() < 4) {
        return {};
    }

    // Create initial tetrahedron faces
    hull_triangles.emplace_back(tetrahedron[0], tetrahedron[1], tetrahedron[2]);
    hull_triangles.emplace_back(tetrahedron[0], tetrahedron[3], tetrahedron[1]);
    hull_triangles.emplace_back(tetrahedron[0], tetrahedron[2], tetrahedron[3]);
    hull_triangles.emplace_back(tetrahedron[1], tetrahedron[3], tetrahedron[2]);

    // Fix normals to point outward
    Point3D center = (tetrahedron[0] + tetrahedron[1] + tetrahedron[2] + tetrahedron[3]) * 0.25;

    for (auto& triangle : hull_triangles) {
        Point3D centroid = triangle.centroid();
        Vector3D to_center = center - centroid;
        if (triangle.normal.dot(to_center) > 0) {
            // Flip normal
            std::swap(triangle.vertices[1], triangle.vertices[2]);
            triangle.calculate_normal();
        }
    }

    // This is a simplified version - full QuickHull would continue processing remaining points
    return hull_triangles;
}

Mesh FastMeshUtils::simplify_mesh(const Mesh& mesh, size_t target_count, double max_error) {
    if (mesh.triangles.size() <= target_count) {
        return mesh;  // No simplification needed
    }

    Mesh simplified = mesh;
    size_t current_count = simplified.triangles.size();

    // Simplified edge collapse algorithm
    // Full implementation would use quadric error metrics
    while (current_count > target_count) {
        // Find the best edge to collapse (simplified - just remove smallest triangles)
        size_t smallest_index = 0;
        double smallest_area = simplified.triangles[0].area();

        for (size_t i = 1; i < simplified.triangles.size(); ++i) {
            double area = simplified.triangles[i].area();
            if (area < smallest_area) {
                smallest_area = area;
                smallest_index = i;
            }
        }

        // Remove the smallest triangle
        simplified.triangles.erase(simplified.triangles.begin() + smallest_index);
        current_count--;

        if (smallest_area > max_error) {
            break;  // Stop if removing would exceed error threshold
        }
    }

    simplified.calculate_bounding_box();
    return simplified;
}

Mesh FastMeshUtils::smooth_mesh(const Mesh& mesh, int iterations, double factor) {
    Mesh smoothed = mesh;

    for (int iter = 0; iter < iterations; ++iter) {
        // Build vertex adjacency map
        std::unordered_map<size_t, std::vector<size_t>> vertex_adjacency;

        for (const auto& triangle : smoothed.triangles) {
            for (size_t i = 0; i < 3; ++i) {
                size_t vi = i;
                size_t vj = (i + 1) % 3;
                size_t vk = (i + 2) % 3;

                // Find vertex indices in the mesh vertices array
                // This is simplified - full implementation would need proper vertex indexing
            }
        }

        // Apply Laplacian smoothing (simplified)
        for (auto& triangle : smoothed.triangles) {
            for (auto& vertex : triangle.vertices) {
                // Simple smoothing - move vertex towards average of neighbors
                // This is a very basic implementation
                Point3D centroid = triangle.centroid();
                vertex = vertex + (centroid - vertex) * factor;
            }
        }
    }

    // Recalculate normals
    for (auto& triangle : smoothed.triangles) {
        triangle.calculate_normal();
    }

    smoothed.calculate_bounding_box();
    return smoothed;
}

Mesh FastMeshUtils::remesh_uniform(const Mesh& mesh, double target_length) {
    // Simplified remeshing - just return original mesh
    // Full implementation would use edge splitting, collapsing, and flipping
    return mesh;
}

std::vector<double> FastMeshUtils::calculate_curvature(const Mesh& mesh) {
    std::vector<double> curvature(mesh.vertices.size(), 0.0);

    // Simplified curvature calculation
    // Full implementation would use discrete differential geometry
    for (size_t i = 0; i < mesh.vertices.size(); ++i) {
        const Point3D& vertex = mesh.vertices[i];

        // Find adjacent triangles and calculate curvature approximation
        double curvature_sum = 0.0;
        int adjacent_count = 0;

        for (const auto& triangle : mesh.triangles) {
            for (const auto& tri_vertex : triangle.vertices) {
                if (vertex.distance_to(tri_vertex) < 1e-10) {
                    // Vertex belongs to this triangle
                    Vector3D normal = triangle.normal;
                    curvature_sum += normal.length();  // Simplified curvature measure
                    adjacent_count++;
                    break;
                }
            }
        }

        if (adjacent_count > 0) {
            curvature[i] = curvature_sum / adjacent_count;
        }
    }

    return curvature;
}

std::vector<std::pair<size_t, size_t>> FastMeshUtils::detect_features(const Mesh& mesh, double angle_threshold) {
    std::vector<std::pair<size_t, size_t>> feature_edges;

    // Simplified feature detection
    // Full implementation would use dihedral angles
    double threshold_cos = std::cos(angle_threshold * M_PI / 180.0);

    // This is simplified - full implementation would need proper edge connectivity
    for (size_t i = 0; i < mesh.triangles.size(); ++i) {
        for (size_t j = i + 1; j < mesh.triangles.size(); ++j) {
            const Triangle& tri1 = mesh.triangles[i];
            const Triangle& tri2 = mesh.triangles[j];

            // Check if triangles share an edge (simplified)
            int shared_vertices = 0;
            for (const auto& v1 : tri1.vertices) {
                for (const auto& v2 : tri2.vertices) {
                    if (v1.distance_to(v2) < 1e-10) {
                        shared_vertices++;
                        break;
                    }
                }
            }

            if (shared_vertices == 2) {
                // Triangles share an edge - check dihedral angle
                double dot_product = tri1.normal.dot(tri2.normal);
                if (std::abs(dot_product) < threshold_cos) {
                    // Sharp edge detected
                    feature_edges.emplace_back(i, j);
                }
            }
        }
    }

    return feature_edges;
}

// Private helper methods
Point3D FastMeshUtils::find_furthest_point(const std::vector<Point3D>& points, const Point3D& direction) {
    Point3D furthest = points[0];
    double max_distance = direction.dot(furthest);

    for (const auto& point : points) {
        double distance = direction.dot(point);
        if (distance > max_distance) {
            max_distance = distance;
            furthest = point;
        }
    }

    return furthest;
}

std::vector<Point3D> FastMeshUtils::find_initial_tetrahedron(const std::vector<Point3D>& points) {
    if (points.size() < 4) {
        return {};
    }

    std::vector<Point3D> tetrahedron;

    // Find point with min X
    Point3D p0 = points[0];
    for (const auto& point : points) {
        if (point.x < p0.x) {
            p0 = point;
        }
    }
    tetrahedron.push_back(p0);

    // Find furthest point from p0
    Point3D p1 = find_furthest_point(points, Point3D(1, 0, 0));
    tetrahedron.push_back(p1);

    // Find point furthest from line p0-p1
    Vector3D edge = p1 - p0;
    Point3D p2 = find_furthest_point(points, edge.cross(Vector3D(0, 1, 0)));
    tetrahedron.push_back(p2);

    // Find point furthest from plane p0-p1-p2
    Vector3D normal = (p1 - p0).cross(p2 - p0).normalized();
    Point3D p3 = find_furthest_point(points, normal);
    tetrahedron.push_back(p3);

    return tetrahedron;
}

void FastMeshUtils::quickhull_recursive(const std::vector<Point3D>& points,
                                       const std::vector<Point3D>& hull_facet,
                                       std::vector<Triangle>& hull_triangles) {
    // This is a placeholder for the full QuickHull recursive implementation
    // The complete implementation would process points outside each facet and recursively subdivide
}

// Quadric implementation for mesh simplification
FastMeshUtils::Quadric::Quadric()
    : a11(0), a12(0), a13(0), a14(0),
      a22(0), a23(0), a24(0),
      a33(0), a34(0), a44(0) {}

void FastMeshUtils::Quadric::add(const Quadric& other) {
    a11 += other.a11; a12 += other.a12; a13 += other.a13; a14 += other.a14;
    a22 += other.a22; a23 += other.a23; a24 += other.a24;
    a33 += other.a33; a34 += other.a34;
    a44 += other.a44;
}

double FastMeshUtils::Quadric::evaluate(const Point3D& point) const {
    return a11 * point.x * point.x +
           a22 * point.y * point.y +
           a33 * point.z * point.z +
           2 * a12 * point.x * point.y +
           2 * a13 * point.x * point.z +
           2 * a23 * point.y * point.z +
           2 * a14 * point.x +
           2 * a24 * point.y +
           2 * a34 * point.z +
           a44;
}

Point3D FastMeshUtils::Quadric::minimize() const {
    // Simplified - just return origin
    // Full implementation would solve the linear system
    return Point3D(0, 0, 0);
}

void FastMeshUtils::compute_edge_quadrics(const Mesh& mesh, std::vector<Quadric>& quadrics) {
    // Simplified quadric computation
    // Full implementation would properly compute quadric error metrics
    quadrics.resize(mesh.vertices.size());
}

double FastMeshUtils::calculate_collapse_error(const Quadric& q1, const Quadric& q2,
                                               const Point3D& target) {
    Quadric combined = q1;
    combined.add(q2);
    return combined.evaluate(target);
}

} // namespace geometry
} // namespace turbo_snail