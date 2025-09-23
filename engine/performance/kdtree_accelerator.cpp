/**
 * @file kdtree_accelerator.cpp
 * @brief Implementation of KD-tree for efficient spatial queries
 */

#include "kdtree_accelerator.hpp"
#include "../../utils/logging.hpp"
#include <chrono>
#include <algorithm>
#include <future>
#include <cmath>
#include <unordered_map>

namespace turbo_snail {
namespace performance {

KDTreeAccelerator::KDTreeAccelerator(const geometry::Mesh& mesh, const KDTreeParams& params)
    : mesh_(&mesh), params_(params) {

    auto start_time = std::chrono::high_resolution_clock::now();

    // Precompute triangle centroids for efficient splitting
    triangle_centroids_.reserve(mesh_->triangles.size());
    for (const auto& triangle : mesh_->triangles) {
        triangle_centroids_.push_back(triangle.centroid());
    }

    // Initialize triangle indices
    std::vector<size_t> triangle_indices(mesh_->triangles.size());
    for (size_t i = 0; i < mesh_->triangles.size(); i++) {
        triangle_indices[i] = i;
    }

    // Build KD-tree
    root_ = std::make_unique<KDTreeNode>();
    root_->bounds = mesh_->get_bounding_box();
    build_node(root_.get(), triangle_indices, 0);

    // Update statistics
    update_stats(root_.get());

    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.build_time_seconds = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("KD-tree built: " +
                                  std::to_string(stats_.total_nodes) + " nodes, " +
                                  "depth " + std::to_string(stats_.max_depth));
}

void KDTreeAccelerator::build_node(KDTreeNode* node,
                                  std::vector<size_t>& triangle_indices,
                                  size_t depth) {
    node->triangle_count = triangle_indices.size();
    node->depth = depth;

    // Check termination conditions
    if (triangle_indices.size() <= params_.max_triangles_per_leaf ||
        depth >= params_.max_depth) {
        node->type = KDTreeNodeType::LEAF;
        node->triangle_indices = std::move(triangle_indices);
        return;
    }

    // Calculate current bounds
    geometry::BoundingBox current_bounds;
    if (!current_bounds.is_valid && !triangle_indices.empty()) {
        current_bounds.min_point = mesh_->triangles[triangle_indices[0]].vertices[0];
        current_bounds.max_point = current_bounds.min_point;
        current_bounds.is_valid = true;

        for (size_t tri_idx : triangle_indices) {
            const auto& triangle = mesh_->triangles[tri_idx];
            for (const auto& vertex : triangle.vertices) {
                current_bounds.min_point.x = std::min(current_bounds.min_point.x, vertex.x);
                current_bounds.min_point.y = std::min(current_bounds.min_point.y, vertex.y);
                current_bounds.min_point.z = std::min(current_bounds.min_point.z, vertex.z);
                current_bounds.max_point.x = std::max(current_bounds.max_point.x, vertex.x);
                current_bounds.max_point.y = std::max(current_bounds.max_point.y, vertex.y);
                current_bounds.max_point.z = std::max(current_bounds.max_point.z, vertex.z);
            }
        }
    }

    node->bounds = current_bounds;

    // Find best splitting plane
    auto [split_axis, split_position] = find_best_split(triangle_indices, current_bounds, depth);

    if (split_axis == -1) {
        // No good split found, make leaf node
        node->type = KDTreeNodeType::LEAF;
        node->triangle_indices = std::move(triangle_indices);
        return;
    }

    // Partition triangles
    std::vector<size_t> left_triangles, right_triangles;
    partition_triangles(triangle_indices, left_triangles, right_triangles, split_axis, split_position);

    // Check if partitioning was effective
    if (left_triangles.empty() || right_triangles.empty()) {
        // Failed to split, make leaf node
        node->type = KDTreeNodeType::LEAF;
        node->triangle_indices = std::move(triangle_indices);
        return;
    }

    // Create internal node
    node->type = KDTreeNodeType::INTERNAL;
    node->split_axis = split_axis;
    node->split_position = split_position;

    // Recursively build child nodes
    node->left = std::make_unique<KDTreeNode>();
    build_node(node->left.get(), left_triangles, depth + 1);

    node->right = std::make_unique<KDTreeNode>();
    build_node(node->right.get(), right_triangles, depth + 1);
}

std::pair<int, double> KDTreeAccelerator::find_best_split(
    const std::vector<size_t>& triangle_indices,
    const geometry::BoundingBox& bounds,
    size_t depth) const {

    if (triangle_indices.size() < 2) {
        return {-1, 0.0};
    }

    int best_axis = -1;
    double best_position = 0.0;
    double best_cost = std::numeric_limits<double>::max();

    // Try all three axes
    for (int axis = 0; axis < 3; axis++) {
        // Collect split candidates (triangle centroids along this axis)
        std::vector<double> centroids;
        centroids.reserve(triangle_indices.size());

        for (size_t tri_idx : triangle_indices) {
            const auto& centroid = triangle_centroids_[tri_idx];
            centroids.push_back(axis == 0 ? centroid.x : axis == 1 ? centroid.y : centroid.z);
        }

        if (centroids.empty()) continue;

        // Sort centroids
        std::sort(centroids.begin(), centroids.end());

        // Try median split and a few other candidates
        std::vector<double> split_candidates;
        split_candidates.push_back(centroids[centroids.size() / 2]); // Median

        // Add some other candidates for better splits
        if (centroids.size() > 4) {
            split_candidates.push_back(centroids[centroids.size() / 4]);
            split_candidates.push_back(centroids[3 * centroids.size() / 4]);
        }

        for (double split_pos : split_candidates) {
            // Count triangles on each side of split
            size_t left_count = 0, right_count = 0;
            for (double centroid : centroids) {
                if (centroid < split_pos) {
                    left_count++;
                } else {
                    right_count++;
                }
            }

            if (left_count == 0 || right_count == 0) continue;

            // Calculate SAH cost
            double cost = calculate_sah_cost(bounds, axis, split_pos, left_count, right_count);

            if (cost < best_cost) {
                best_cost = cost;
                best_axis = axis;
                best_position = split_pos;
            }
        }
    }

    return {best_axis, best_position};
}

double KDTreeAccelerator::calculate_sah_cost(const geometry::BoundingBox& bounds,
                                            int axis, double position,
                                            size_t left_count, size_t right_count) const {
    // Calculate surface areas of child bounds
    geometry::BoundingBox left_bounds = bounds;
    geometry::BoundingBox right_bounds = bounds;

    if (axis == 0) {
        left_bounds.max_point.x = position;
        right_bounds.min_point.x = position;
    } else if (axis == 1) {
        left_bounds.max_point.y = position;
        right_bounds.min_point.y = position;
    } else {
        left_bounds.max_point.z = position;
        right_bounds.min_point.z = position;
    }

    // Calculate surface areas
    auto surface_area = [](const geometry::BoundingBox& bbox) {
        if (!bbox.is_valid) return 0.0;
        auto size = bbox.size();
        return 2.0 * (size.x * size.y + size.y * size.z + size.z * size.x);
    };

    double sa_left = surface_area(left_bounds);
    double sa_right = surface_area(right_bounds);
    double sa_total = surface_area(bounds);

    if (sa_total <= 0.0) return std::numeric_limits<double>::max();

    // SAH cost: traversal_cost + (area_left/area_total * left_count + area_right/area_total * right_count) * intersection_cost
    double traversal_cost = 1.0;
    double intersection_cost = 1.0;

    double cost = traversal_cost + (sa_left / sa_total * left_count + sa_right / sa_total * right_count) * intersection_cost;

    return cost;
}

void KDTreeAccelerator::partition_triangles(const std::vector<size_t>& input,
                                          std::vector<size_t>& left,
                                          std::vector<size_t>& right,
                                          int axis, double position) const {
    left.clear();
    right.clear();

    for (size_t tri_idx : input) {
        const auto& centroid = triangle_centroids_[tri_idx];
        double coord = axis == 0 ? centroid.x : axis == 1 ? centroid.y : centroid.z;

        if (coord < position) {
            left.push_back(tri_idx);
        } else {
            right.push_back(tri_idx);
        }
    }
}

NearestNeighborResult KDTreeAccelerator::find_nearest_neighbor(const geometry::Point3D& point) const {
    NearestNeighborResult result;
    size_t leaf_visits = 0;

    nearest_neighbor_search(root_.get(), point, result, leaf_visits);

    // Update search statistics
    stats_.total_searches++;
    // Could track search time here if needed

    return result;
}

void KDTreeAccelerator::nearest_neighbor_search(const KDTreeNode* node,
                                                const geometry::Point3D& point,
                                                NearestNeighborResult& best,
                                                size_t& leaf_visits) const {
    if (!node) return;

    if (node->is_leaf()) {
        leaf_visits++;
        if (leaf_visits > params_.max_leaf_visits && params_.enable_approximate_search) {
            return; // Early termination for approximate search
        }

        // Check all triangles in leaf
        for (size_t tri_idx : node->triangle_indices) {
            if (tri_idx >= mesh_->triangles.size()) continue;

            const auto& triangle = mesh_->triangles[tri_idx];
            geometry::Point3D closest_point;
            double distance = point_to_triangle_distance(point, triangle, closest_point);

            if (distance < best.distance) {
                best.distance = distance;
                best.triangle_index = tri_idx;
                best.closest_point = closest_point;
            }
        }
        return;
    }

    // Determine which side to visit first
    double coord = node->split_axis == 0 ? point.x :
                   node->split_axis == 1 ? point.y : point.z;

    const KDTreeNode* near_child = (coord < node->split_position) ? node->left.get() : node->right.get();
    const KDTreeNode* far_child = (coord < node->split_position) ? node->right.get() : node->left.get();

    // Search near side first
    nearest_neighbor_search(near_child, point, best, leaf_visits);

    // Check if we need to search far side
    double distance_to_plane = std::abs(coord - node->split_position);
    if (distance_to_plane < best.distance + params_.approximation_epsilon) {
        nearest_neighbor_search(far_child, point, best, leaf_visits);
    }
}

std::vector<NearestNeighborResult> KDTreeAccelerator::find_k_nearest_neighbors(
    const geometry::Point3D& point, size_t k) const {

    std::priority_queue<KNNQueueEntry> queue;

    // Start search from root
    if (root_) {
        knn_search(root_.get(), point, queue, k);
    }

    // Extract results from priority queue
    std::vector<NearestNeighborResult> results;
    while (!queue.empty() && results.size() < k) {
        const auto& entry = queue.top();
        results.push_back({entry.distance, 0}); // Triangle index needs to be filled
        queue.pop();
    }

    // Sort by distance
    std::sort(results.begin(), results.end(),
        [](const NearestNeighborResult& a, const NearestNeighborResult& b) {
            return a.distance < b.distance;
        });

    return results;
}

void KDTreeAccelerator::knn_search(const KDTreeNode* node,
                                  const geometry::Point3D& point,
                                  std::priority_queue<KNNQueueEntry>& queue,
                                  size_t k) const {
    if (!node) return;

    if (node->is_leaf()) {
        // Check all triangles in leaf
        for (size_t tri_idx : node->triangle_indices) {
            if (tri_idx >= mesh_->triangles.size()) continue;

            const auto& triangle = mesh_->triangles[tri_idx];
            geometry::Point3D closest_point;
            double distance = point_to_triangle_distance(point, triangle, closest_point);

            if (queue.size() < k || distance < queue.top().distance) {
                if (queue.size() >= k) {
                    queue.pop();
                }
                queue.emplace(distance, node);
            }
        }
        return;
    }

    // Determine which side to visit first
    double coord = node->split_axis == 0 ? point.x :
                   node->split_axis == 1 ? point.y : point.z;

    const KDTreeNode* near_child = (coord < node->split_position) ? node->left.get() : node->right.get();
    const KDTreeNode* far_child = (coord < node->split_position) ? node->right.get() : node->left.get();

    // Search near side first
    knn_search(near_child, point, queue, k);

    // Check if we need to search far side
    double distance_to_plane = std::abs(coord - node->split_position);
    if (queue.size() < k || distance_to_plane < queue.top().distance + params_.approximation_epsilon) {
        knn_search(far_child, point, queue, k);
    }
}

std::vector<NearestNeighborResult> KDTreeAccelerator::find_neighbors_in_radius(
    const geometry::Point3D& point, double radius) const {

    std::vector<NearestNeighborResult> results;
    if (root_) {
        radius_search(root_.get(), point, radius, results);
    }

    // Sort by distance
    std::sort(results.begin(), results.end(),
        [](const NearestNeighborResult& a, const NearestNeighborResult& b) {
            return a.distance < b.distance;
        });

    return results;
}

void KDTreeAccelerator::radius_search(const KDTreeNode* node,
                                     const geometry::Point3D& point,
                                     double radius,
                                     std::vector<NearestNeighborResult>& results) const {
    if (!node) return;

    if (node->is_leaf()) {
        // Check all triangles in leaf
        for (size_t tri_idx : node->triangle_indices) {
            if (tri_idx >= mesh_->triangles.size()) continue;

            const auto& triangle = mesh_->triangles[tri_idx];
            geometry::Point3D closest_point;
            double distance = point_to_triangle_distance(point, triangle, closest_point);

            if (distance <= radius) {
                results.push_back({tri_idx, distance, closest_point});
            }
        }
        return;
    }

    // Check if node bounds intersect with search sphere
    double coord = node->split_axis == 0 ? point.x :
                   node->split_axis == 1 ? point.y : point.z;

    double distance_to_plane = std::abs(coord - node->split_position);
    if (distance_to_plane > radius) {
        // Search only the near side
        const KDTreeNode* near_child = (coord < node->split_position) ? node->left.get() : node->right.get();
        radius_search(near_child, point, radius, results);
    } else {
        // Search both sides
        radius_search(node->left.get(), point, radius, results);
        radius_search(node->right.get(), point, radius, results);
    }
}

std::vector<size_t> KDTreeAccelerator::range_search(const geometry::BoundingBox& bbox) const {
    std::vector<size_t> results;
    if (root_) {
        range_search_recursive(root_.get(), bbox, results);
    }
    return results;
}

void KDTreeAccelerator::range_search_recursive(const KDTreeNode* node,
                                               const geometry::BoundingBox& bbox,
                                               std::vector<size_t>& results) const {
    if (!node) return;

    // Check if node bounds intersect with query bbox
    if (node->bounds.max_point.x < bbox.min_point.x ||
        node->bounds.min_point.x > bbox.max_point.x ||
        node->bounds.max_point.y < bbox.min_point.y ||
        node->bounds.min_point.y > bbox.max_point.y ||
        node->bounds.max_point.z < bbox.min_point.z ||
        node->bounds.min_point.z > bbox.max_point.z) {
        return;
    }

    if (node->is_leaf()) {
        // Add all triangles in leaf
        for (size_t tri_idx : node->triangle_indices) {
            results.push_back(tri_idx);
        }
    } else {
        // Search both children
        range_search_recursive(node->left.get(), bbox, results);
        range_search_recursive(node->right.get(), bbox, results);
    }
}

RayIntersection KDTreeAccelerator::ray_intersection(
    const geometry::Point3D& origin,
    const geometry::Point3D& direction,
    double max_distance) const {

    RayIntersection result;
    result.distance = max_distance;

    if (root_) {
        ray_intersection_recursive(root_.get(), origin, direction, max_distance, result);
    }

    return result;
}

void KDTreeAccelerator::ray_intersection_recursive(const KDTreeNode* node,
                                                  const geometry::Point3D& origin,
                                                  const geometry::Point3D& direction,
                                                  double max_distance,
                                                  RayIntersection& best) const {
    if (!node) return;

    // Check if ray intersects node bounds
    double t_min, t_max;
    if (!ray_aabb_intersection(origin, direction, node->bounds, t_min, t_max)) {
        return;
    }

    if (t_min >= best.distance) return;

    if (node->is_leaf()) {
        // Check all triangles in leaf
        for (size_t tri_idx : node->triangle_indices) {
            if (tri_idx >= mesh_->triangles.size()) continue;

            const auto& triangle = mesh_->triangles[tri_idx];
            double intersection_distance;

            if (ray_triangle_intersection(origin, direction, triangle, intersection_distance)) {
                if (intersection_distance < best.distance && intersection_distance > 1e-10) {
                    best.hit = true;
                    best.distance = intersection_distance;
                    best.triangle_index = tri_idx;
                    best.point = origin + direction * intersection_distance;

                    // Calculate normal
                    geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
                    geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
                    best.normal = geometry::Point3D(
                        edge1.y * edge2.z - edge1.z * edge2.y,
                        edge1.z * edge2.x - edge1.x * edge2.z,
                        edge1.x * edge2.y - edge1.y * edge2.x
                    ).normalized();
                }
            }
        }
    } else {
        // Determine order of child traversal
        double coord = node->split_axis == 0 ? origin.x :
                       node->split_axis == 1 ? origin.y : origin.z;
        double dir_coord = node->split_axis == 0 ? direction.x :
                         node->split_axis == 1 ? direction.y : direction.z;

        const KDTreeNode* first_child = (coord < node->split_position) ? node->left.get() : node->right.get();
        const KDTreeNode* second_child = (coord < node->split_position) ? node->right.get() : node->left.get();

        // Check if we need to traverse both children
        if (dir_coord == 0.0) {
            // Ray is parallel to splitting plane
            ray_intersection_recursive(first_child, origin, direction, max_distance, best);
        } else {
            double t_split = (node->split_position - coord) / dir_coord;

            if (t_split > 0 && t_split < best.distance) {
                // Ray crosses splitting plane, traverse both children in order
                ray_intersection_recursive(first_child, origin, direction, max_distance, best);
                ray_intersection_recursive(second_child, origin, direction, max_distance, best);
            } else {
                // Ray doesn't cross plane within valid distance, traverse only near child
                ray_intersection_recursive(first_child, origin, direction, max_distance, best);
            }
        }
    }
}

std::vector<size_t> KDTreeAccelerator::frustum_cull(
    const std::array<std::array<double, 4>, 4>& view_matrix,
    const std::array<std::array<double, 4>, 4>& projection_matrix,
    const std::array<int, 4>& viewport) const {

    // Simplified frustum culling - in production would use proper frustum planes
    std::vector<size_t> visible_triangles;

    // Extract view position (last column of view matrix inverse)
    geometry::Point3D view_position(view_matrix[0][3], view_matrix[1][3], view_matrix[2][3]);

    // Simple distance-based culling for now
    double max_distance = 100.0; // Arbitrary view distance

    if (root_) {
        frustum_cull_recursive(root_.get(), view_position, max_distance, visible_triangles);
    }

    return visible_triangles;
}

void KDTreeAccelerator::frustum_cull_recursive(const KDTreeNode* node,
                                              const geometry::Point3D& view_position,
                                              double max_distance,
                                              std::vector<size_t>& visible_triangles) const {
    if (!node) return;

    // Simple distance-based visibility test
    double node_distance = (node->bounds.center() - view_position).length();
    if (node_distance > max_distance) {
        return;
    }

    if (node->is_leaf()) {
        // Add all triangles in leaf as potentially visible
        for (size_t tri_idx : node->triangle_indices) {
            visible_triangles.push_back(tri_idx);
        }
    } else {
        // Check both children
        frustum_cull_recursive(node->left.get(), view_position, max_distance, visible_triangles);
        frustum_cull_recursive(node->right.get(), view_position, max_distance, visible_triangles);
    }
}

bool KDTreeAccelerator::is_point_inside(const geometry::Point3D& point) const {
    // Cast ray in random direction and count intersections
    geometry::Point3D direction(1.0, 0.37, 0.73);
    direction = direction / direction.length();

    RayIntersection intersection = ray_intersection(point, direction);
    return intersection.hit;
}

double KDTreeAccelerator::point_to_triangle_distance(const geometry::Point3D& point,
                                                   const geometry::Triangle& triangle,
                                                   geometry::Point3D& closest_point) const {
    // Same implementation as other accelerators
    const geometry::Point3D& a = triangle.vertices[0];
    const geometry::Point3D& b = triangle.vertices[1];
    const geometry::Point3D& c = triangle.vertices[2];

    geometry::Point3D ab = b - a;
    geometry::Point3D ac = c - a;
    geometry::Point3D ap = point - a;

    double d1 = ab.x * ap.x + ab.y * ap.y + ab.z * ap.z;
    double d2 = ac.x * ap.x + ac.y * ap.y + ac.z * ap.z;
    if (d1 <= 0.0 && d2 <= 0.0) {
        closest_point = a;
        return (point - a).length();
    }

    geometry::Point3D bp = point - b;
    double d3 = ab.x * bp.x + ab.y * bp.y + ab.z * bp.z;
    double d4 = ac.x * bp.x + ac.y * bp.y + ac.z * bp.z;
    if (d3 >= 0.0 && d4 <= d3) {
        closest_point = b;
        return (point - b).length();
    }

    double vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) {
        double v = d1 / (d1 - d3);
        closest_point = a + ab * v;
        return (point - closest_point).length();
    }

    geometry::Point3D cp = point - c;
    double d5 = ab.x * cp.x + ab.y * cp.y + ab.z * cp.z;
    double d6 = ac.x * cp.x + ac.y * cp.y + ac.z * cp.z;
    if (d6 >= 0.0 && d5 <= d6) {
        closest_point = c;
        return (point - c).length();
    }

    double vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) {
        double w = d2 / (d2 - d6);
        closest_point = a + ac * w;
        return (point - closest_point).length();
    }

    double va = d3 * d6 - d5 * d4;
    if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0) {
        double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        closest_point = b + (c - b) * w;
        return (point - closest_point).length();
    }

    // Point is inside triangle - distance to plane
    double denom = 1.0 / (va + vb + vc);
    double v = vb * denom;
    double w = vc * denom;

    closest_point = a + ab * v + ac * w;
    return (point - closest_point).length();
}

void KDTreeAccelerator::update_stats(const KDTreeNode* node, int depth) {
    if (!node) return;

    stats_.total_nodes++;
    stats_.max_depth = std::max(stats_.max_depth, static_cast<size_t>(depth));

    if (node->is_leaf()) {
        stats_.leaf_nodes++;
        stats_.avg_triangles_per_leaf += node->triangle_count;
    } else {
        stats_.internal_nodes++;
        update_stats(node->left.get(), depth + 1);
        update_stats(node->right.get(), depth + 1);
    }
}

KDTreeAccelerator::Stats KDTreeAccelerator::get_statistics() const {
    Stats result = stats_;

    if (result.leaf_nodes > 0) {
        result.avg_triangles_per_leaf /= result.leaf_nodes;
    }

    // Calculate balance factor
    result.balance_factor = calculate_balance_factor(root_.get());

    // Estimate memory usage
    result.memory_usage_mb = (sizeof(KDTreeNode) * result.total_nodes) / (1024.0 * 1024.0);

    return result;
}

double KDTreeAccelerator::calculate_balance_factor(const KDTreeNode* node) const {
    if (!node || node->is_leaf()) {
        return 0.0; // Leaf nodes are perfectly balanced
    }

    size_t left_size = count_nodes(node->left.get());
    size_t right_size = count_nodes(node->right.get());
    size_t total_size = left_size + right_size;

    if (total_size == 0) return 0.0;

    // Balance factor: 0.0 = perfectly balanced, 1.0 = completely unbalanced
    return std::abs(static_cast<double>(left_size - right_size) / total_size);
}

size_t KDTreeAccelerator::count_nodes(const KDTreeNode* node) const {
    if (!node) return 0;
    if (node->is_leaf()) return 1;

    return 1 + count_nodes(node->left.get()) + count_nodes(node->right.get());
}

bool KDTreeAccelerator::validate() const {
    return validate_node(root_.get());
}

bool KDTreeAccelerator::validate_node(const KDTreeNode* node) const {
    if (!node) return true;

    // Check bounds validity
    if (!node->bounds.is_valid) return false;

    if (node->is_leaf()) {
        // Check triangle indices
        for (size_t tri_idx : node->triangle_indices) {
            if (tri_idx >= mesh_->triangles.size()) return false;
        }
    } else {
        // Check internal node has children
        if (!node->left || !node->right) return false;

        // Check split axis is valid
        if (node->split_axis < 0 || node->split_axis > 2) return false;

        // Validate children
        return validate_node(node->left.get()) && validate_node(node->right.get());
    }

    return true;
}

void KDTreeAccelerator::balance_tree() {
    // Rebuild tree with better balancing
    utils::Logger::instance().info("Rebalancing KD-tree...");

    std::vector<size_t> triangle_indices(mesh_->triangles.size());
    for (size_t i = 0; i < mesh_->triangles.size(); i++) {
        triangle_indices[i] = i;
    }

    root_ = std::make_unique<KDTreeNode>();
    root_->bounds = mesh_->get_bounding_box();
    build_node(root_.get(), triangle_indices, 0);

    update_stats(root_.get());

    utils::Logger::instance().info("KD-tree rebalanced, new depth: " +
                                  std::to_string(stats_.max_depth));
}

// Ray-triangle intersection implementation
bool KDTreeAccelerator::ray_triangle_intersection(const geometry::Point3D& ray_origin,
                                                 const geometry::Point3D& ray_direction,
                                                 const geometry::Triangle& triangle,
                                                 double& distance) const {
    // Möller–Trumbore intersection algorithm
    geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
    geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];

    geometry::Point3D h = geometry::Point3D(
        ray_direction.y * edge2.z - ray_direction.z * edge2.y,
        ray_direction.z * edge2.x - ray_direction.x * edge2.z,
        ray_direction.x * edge2.y - ray_direction.y * edge2.x
    );

    double a = edge1.x * h.x + edge1.y * h.y + edge1.z * h.z;

    if (a > -1e-10 && a < 1e-10) {
        return false; // Ray is parallel to triangle
    }

    double f = 1.0 / a;
    geometry::Point3D s = ray_origin - triangle.vertices[0];
    double u = f * (s.x * h.x + s.y * h.y + s.z * h.z);

    if (u < 0.0 || u > 1.0) {
        return false;
    }

    geometry::Point3D q = geometry::Point3D(
        s.y * edge1.z - s.z * edge1.y,
        s.z * edge1.x - s.x * edge1.z,
        s.x * edge1.y - s.y * edge1.x
    );

    double v = f * (ray_direction.x * q.x + ray_direction.y * q.y + ray_direction.z * q.z);

    if (v < 0.0 || u + v > 1.0) {
        return false;
    }

    double t = f * (edge2.x * q.x + edge2.y * q.y + edge2.z * q.z);

    if (t > 1e-10) {
        distance = t;
        return true;
    }

    return false;
}

bool KDTreeAccelerator::ray_aabb_intersection(const geometry::Point3D& origin,
                                             const geometry::Point3D& direction,
                                             const geometry::BoundingBox& bbox,
                                             double& t_min, double& t_max) const {
    if (!bbox.is_valid) return false;

    double t_min_x = (bbox.min_point.x - origin.x) / direction.x;
    double t_max_x = (bbox.max_point.x - origin.x) / direction.x;
    if (t_min_x > t_max_x) std::swap(t_min_x, t_max_x);

    double t_min_y = (bbox.min_point.y - origin.y) / direction.y;
    double t_max_y = (bbox.max_point.y - origin.y) / direction.y;
    if (t_min_y > t_max_y) std::swap(t_min_y, t_max_y);

    double t_min_z = (bbox.min_point.z - origin.z) / direction.z;
    double t_max_z = (bbox.max_point.z - origin.z) / direction.z;
    if (t_min_z > t_max_z) std::swap(t_min_z, t_max_z);

    t_min = std::max({t_min_x, t_min_y, t_min_z});
    t_max = std::min({t_max_x, t_max_y, t_max_z});

    return t_min <= t_max && t_max >= 0;
}

// DynamicKDTree implementation
DynamicKDTree::DynamicKDTree(const geometry::Mesh& initial_mesh,
                           const KDTreeParams& params)
    : params_(params) {

    tree_ = std::make_unique<KDTreeAccelerator>(initial_mesh, params);

    // Store initial centroids for change detection
    for (const auto& triangle : initial_mesh.triangles) {
        old_centroids_[tree_->triangle_centroids_.size()] = triangle.centroid();
    }
}

void DynamicKDTree::update_triangles(const std::unordered_map<size_t, geometry::Triangle>& updated_triangles) {
    if (needs_rebuild()) {
        full_rebuild();
        return;
    }

    // Incremental update
    for (const auto& [tri_idx, new_triangle] : updated_triangles) {
        if (tri_idx < tree_->triangle_centroids_.size()) {
            geometry::Point3D new_centroid = new_triangle.centroid();
            geometry::Point3D old_centroid = old_centroids_[tri_idx];

            // Update centroid
            tree_->triangle_centroids_[tri_idx] = new_centroid;
            old_centroids_[tri_idx] = new_centroid;

            update_count_++;
        }
    }
}

bool DynamicKDTree::needs_rebuild() const {
    return update_count_ >= max_incremental_updates_;
}

void DynamicKDTree::full_rebuild() {
    utils::Logger::instance().info("Performing full KD-tree rebuild...");

    // Rebuild the tree
    tree_ = std::make_unique<KDTreeAccelerator>(*tree_->mesh_, params_);

    // Update centroids
    old_centroids_.clear();
    for (size_t i = 0; i < tree_->triangle_centroids_.size(); i++) {
        old_centroids_[i] = tree_->triangle_centroids_[i];
    }

    update_count_ = 0;

    utils::Logger::instance().info("KD-tree rebuild completed");
}

void DynamicKDTree::incremental_update() {
    // For now, just mark that updates have been processed
    // In a full implementation, this would update specific nodes
    utils::Logger::instance().info("Incremental KD-tree update (simplified)");
}

// PointCloudKDTree implementation
PointCloudKDTree::PointCloudKDTree(const std::vector<geometry::Point3D>& points,
                                   const KDTreeParams& params)
    : points_(points) {

    // Create a dummy mesh from points
    geometry::Mesh dummy_mesh;
    for (const auto& point : points) {
        geometry::Triangle dummy_triangle;
        dummy_triangle.vertices = {point, point, point}; // Degenerate triangle
        dummy_mesh.triangles.push_back(dummy_triangle);
    }

    kdtree_ = std::make_unique<KDTreeAccelerator>(dummy_mesh, params);
}

size_t PointCloudKDTree::find_nearest_point(const geometry::Point3D& point) const {
    auto result = kdtree_->find_nearest_neighbor(point);
    return result.triangle_index; // Using triangle index as point index
}

std::vector<size_t> PointCloudKDTree::find_k_nearest_points(const geometry::Point3D& point, size_t k) const {
    auto results = kdtree_->find_k_nearest_neighbors(point, k);
    std::vector<size_t> indices;
    for (const auto& result : results) {
        indices.push_back(result.triangle_index);
    }
    return indices;
}

std::vector<size_t> PointCloudKDTree::find_points_in_radius(const geometry::Point3D& point, double radius) const {
    auto results = kdtree_->find_neighbors_in_radius(point, radius);
    std::vector<size_t> indices;
    for (const auto& result : results) {
        indices.push_back(result.triangle_index);
    }
    return indices;
}

} // namespace performance
} // namespace turbo_snail