/**
 * @file bvh_accelerator.cpp
 * @brief Implementation of BVH with SAH optimization
 */

#include "bvh_accelerator.hpp"
#include "../../utils/logging.hpp"
#include <chrono>
#include <algorithm>
#include <future>
#include <unordered_set>
#include <queue>
#include <stack>

namespace turbo_snail {
namespace performance {

BVHAccelerator::BVHAccelerator(const geometry::Mesh& mesh, const BVHParams& params)
    : mesh_(&mesh), params_(params) {

    auto start_time = std::chrono::high_resolution_clock::now();

    // Initialize triangle indices
    triangle_indices_.resize(mesh.triangles.size());
    for (size_t i = 0; i < mesh.triangles.size(); i++) {
        triangle_indices_[i] = i;
    }

    // Build BVH
    root_ = std::make_unique<BVHNode>();
    root_->bounds = mesh_->get_bounding_box();
    build_node(root_.get(), 0, mesh.triangles.size(), 0);

    // Update statistics
    update_stats(root_.get());

    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.build_time_seconds = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("BVH built: " +
                                  std::to_string(stats_.total_nodes) + " nodes, " +
                                  "depth " + std::to_string(stats_.max_depth));
}

void BVHAccelerator::build_node(BVHNode* node, size_t start, size_t end, int depth) {
    node->triangle_start = start;
    node->triangle_count = end - start;

    // Check if we should make this a leaf node
    if (node->triangle_count <= params_.max_triangles_per_leaf ||
        depth >= params_.max_depth) {
        node->type = BVHNodeType::LEAF;
        return;
    }

    // Find best split
    int split_axis = -1;
    double split_position = 0.0;

    if (params_.use_sah) {
        auto [axis, pos] = find_sah_split(start, end, node->bounds);
        split_axis = axis;
        split_position = pos;
    } else {
        // Simple median split on longest axis
        auto size = node->bounds.size();
        if (size.x >= size.y && size.x >= size.z) {
            split_axis = 0; // X axis
        } else if (size.y >= size.z) {
            split_axis = 1; // Y axis
        } else {
            split_axis = 2; // Z axis
        }

        // Find median position
        std::vector<double> centroids(node->triangle_count);
        for (size_t i = start; i < end; i++) {
            size_t tri_idx = triangle_indices_[i];
            const auto& triangle = mesh_->triangles[tri_idx];
            auto centroid = triangle.centroid();
            centroids[i - start] = split_axis == 0 ? centroid.x :
                                  split_axis == 1 ? centroid.y : centroid.z;
        }

        std::nth_element(centroids.begin(),
                        centroids.begin() + centroids.size() / 2,
                        centroids.end());
        split_position = centroids[centroids.size() / 2];
    }

    // Partition triangles
    size_t split_idx = partition_triangles(start, end, split_axis, split_position);

    // Check if partitioning was effective
    if (split_idx == start || split_idx == end) {
        // Failed to split, make leaf node
        node->type = BVHNodeType::LEAF;
        return;
    }

    // Create child nodes
    node->type = BVHNodeType::INTERNAL;
    node->split_axis = split_axis;
    node->split_position = split_position;

    node->left = std::make_unique<BVHNode>();
    node->left->bounds = calculate_bounds(start, split_idx);
    build_node(node->left.get(), start, split_idx, depth + 1);

    node->right = std::make_unique<BVHNode>();
    node->right->bounds = calculate_bounds(split_idx, end);
    build_node(node->right.get(), split_idx, end, depth + 1);
}

geometry::BoundingBox BVHAccelerator::calculate_bounds(size_t start, size_t end) const {
    geometry::BoundingBox bounds;
    bounds.is_valid = false;

    if (start >= end) return bounds;

    bounds.min_point = mesh_->triangles[triangle_indices_[start]].vertices[0];
    bounds.max_point = bounds.min_point;
    bounds.is_valid = true;

    for (size_t i = start; i < end; i++) {
        size_t tri_idx = triangle_indices_[i];
        const auto& triangle = mesh_->triangles[tri_idx];

        for (const auto& vertex : triangle.vertices) {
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

std::pair<int, double> BVHAccelerator::find_sah_split(size_t start, size_t end,
                                                       const geometry::BoundingBox& bounds) const {
    if (end - start <= 1) {
        return {-1, 0.0};
    }

    int best_axis = -1;
    double best_position = 0.0;
    double best_cost = std::numeric_limits<double>::max();

    double surface_area = 2.0 * (
        (bounds.max_point.x - bounds.min_point.x) * (bounds.max_point.y - bounds.min_point.y) +
        (bounds.max_point.y - bounds.min_point.y) * (bounds.max_point.z - bounds.min_point.z) +
        (bounds.max_point.z - bounds.min_point.z) * (bounds.max_point.x - bounds.min_point.x)
    );

    // Try all three axes
    for (int axis = 0; axis < 3; axis++) {
        // Create bins
        std::vector<size_t> bin_counts(params_.bin_count, 0);
        std::vector<geometry::BoundingBox> bin_bounds(params_.bin_count);

        // Initialize bin bounds
        for (size_t i = 0; i < params_.bin_count; i++) {
            bin_bounds[i].is_valid = false;
        }

        // Assign triangles to bins
        double axis_min = axis == 0 ? bounds.min_point.x :
                           axis == 1 ? bounds.min_point.y : bounds.min_point.z;
        double axis_max = axis == 0 ? bounds.max_point.x :
                           axis == 1 ? bounds.max_point.y : bounds.max_point.z;

        if (axis_max - axis_min < 1e-10) continue;

        for (size_t i = start; i < end; i++) {
            size_t tri_idx = triangle_indices_[i];
            const auto& triangle = mesh_->triangles[tri_idx];
            auto centroid = triangle.centroid();

            double centroid_coord = axis == 0 ? centroid.x :
                                   axis == 1 ? centroid.y : centroid.z;

            size_t bin_idx = std::min(params_.bin_count - 1,
                static_cast<size_t>((centroid_coord - axis_min) / (axis_max - axis_min) * params_.bin_count));

            bin_counts[bin_idx]++;

            // Update bin bounds
            if (!bin_bounds[bin_idx].is_valid) {
                bin_bounds[bin_idx].min_point = triangle.vertices[0];
                bin_bounds[bin_idx].max_point = triangle.vertices[0];
                bin_bounds[bin_idx].is_valid = true;
            }

            for (const auto& vertex : triangle.vertices) {
                bin_bounds[bin_idx].min_point.x = std::min(bin_bounds[bin_idx].min_point.x, vertex.x);
                bin_bounds[bin_idx].min_point.y = std::min(bin_bounds[bin_idx].min_point.y, vertex.y);
                bin_bounds[bin_idx].min_point.z = std::min(bin_bounds[bin_idx].min_point.z, vertex.z);

                bin_bounds[bin_idx].max_point.x = std::max(bin_bounds[bin_idx].max_point.x, vertex.x);
                bin_bounds[bin_idx].max_point.y = std::max(bin_bounds[bin_idx].max_point.y, vertex.y);
                bin_bounds[bin_idx].max_point.z = std::max(bin_bounds[bin_idx].max_point.z, vertex.z);
            }
        }

        // Evaluate splits between bins
        std::vector<size_t> left_counts(params_.bin_count - 1);
        std::vector<geometry::BoundingBox> left_bounds(params_.bin_count - 1);

        for (size_t i = 0; i < params_.bin_count - 1; i++) {
            left_counts[i] = (i == 0) ? bin_counts[0] : left_counts[i-1] + bin_counts[i];

            if (i == 0) {
                left_bounds[i] = bin_bounds[0];
            } else {
                left_bounds[i] = left_bounds[i-1];
                if (bin_bounds[i].is_valid) {
                    if (!left_bounds[i].is_valid) {
                        left_bounds[i] = bin_bounds[i];
                    } else {
                        left_bounds[i].min_point.x = std::min(left_bounds[i].min_point.x, bin_bounds[i].min_point.x);
                        left_bounds[i].min_point.y = std::min(left_bounds[i].min_point.y, bin_bounds[i].min_point.y);
                        left_bounds[i].min_point.z = std::min(left_bounds[i].min_point.z, bin_bounds[i].min_point.z);

                        left_bounds[i].max_point.x = std::max(left_bounds[i].max_point.x, bin_bounds[i].max_point.x);
                        left_bounds[i].max_point.y = std::max(left_bounds[i].max_point.y, bin_bounds[i].max_point.y);
                        left_bounds[i].max_point.z = std::max(left_bounds[i].max_point.z, bin_bounds[i].max_point.z);
                    }
                }
            }

            size_t right_count = (end - start) - left_counts[i] - bin_counts[i+1];

            geometry::BoundingBox right_bounds;
            for (size_t j = i+1; j < params_.bin_count; j++) {
                if (bin_bounds[j].is_valid) {
                    if (!right_bounds.is_valid) {
                        right_bounds = bin_bounds[j];
                    } else {
                        right_bounds.min_point.x = std::min(right_bounds.min_point.x, bin_bounds[j].min_point.x);
                        right_bounds.min_point.y = std::min(right_bounds.min_point.y, bin_bounds[j].min_point.y);
                        right_bounds.min_point.z = std::min(right_bounds.min_point.z, bin_bounds[j].min_point.z);

                        right_bounds.max_point.x = std::max(right_bounds.max_point.x, bin_bounds[j].max_point.x);
                        right_bounds.max_point.y = std::max(right_bounds.max_point.y, bin_bounds[j].max_point.y);
                        right_bounds.max_point.z = std::max(right_bounds.max_point.z, bin_bounds[j].max_point.z);
                    }
                }
            }

            double left_area = left_bounds.is_valid ? 2.0 * (
                (left_bounds.max_point.x - left_bounds.min_point.x) * (left_bounds.max_point.y - left_bounds.min_point.y) +
                (left_bounds.max_point.y - left_bounds.min_point.y) * (left_bounds.max_point.z - left_bounds.min_point.z) +
                (left_bounds.max_point.z - left_bounds.min_point.z) * (left_bounds.max_point.x - left_bounds.min_point.x)
            ) : 0.0;

            double right_area = right_bounds.is_valid ? 2.0 * (
                (right_bounds.max_point.x - right_bounds.min_point.x) * (right_bounds.max_point.y - right_bounds.min_point.y) +
                (right_bounds.max_point.y - right_bounds.min_point.y) * (right_bounds.max_point.z - right_bounds.min_point.z) +
                (right_bounds.max_point.z - right_bounds.min_point.z) * (right_bounds.max_point.x - right_bounds.min_point.x)
            ) : 0.0;

            double cost = params_.sah_cost_traversal +
                          (left_area * left_counts[i] + right_area * right_count) * params_.sah_cost_intersection / surface_area;

            if (cost < best_cost) {
                best_cost = cost;
                best_axis = axis;
                best_position = axis_min + (i + 1) * (axis_max - axis_min) / params_.bin_count;
            }
        }
    }

    return {best_axis, best_position};
}

size_t BVHAccelerator::partition_triangles(size_t start, size_t end, int axis, double position) {
    auto cmp = [this, axis, position](size_t a, size_t b) {
        const auto& tri_a = mesh_->triangles[a];
        const auto& tri_b = mesh_->triangles[b];
        auto centroid_a = tri_a.centroid();
        auto centroid_b = tri_b.centroid();

        double coord_a = axis == 0 ? centroid_a.x : axis == 1 ? centroid_a.y : centroid_a.z;
        double coord_b = axis == 0 ? centroid_b.x : axis == 1 ? centroid_b.y : centroid_b.z;

        return coord_a < position && coord_b >= position;
    };

    size_t first = start;
    size_t last = end - 1;

    while (first <= last) {
        size_t tri_idx = triangle_indices_[first];
        const auto& triangle = mesh_->triangles[tri_idx];
        auto centroid = triangle.centroid();

        double coord = axis == 0 ? centroid.x : axis == 1 ? centroid.y : centroid.z;

        if (coord < position) {
            first++;
        } else {
            std::swap(triangle_indices_[first], triangle_indices_[last]);
            last--;
        }
    }

    return first;
}

RayIntersection BVHAccelerator::cast_ray(const geometry::Point3D& origin,
                                        const geometry::Point3D& direction,
                                        double max_distance) const {
    RayIntersection result;
    result.distance = max_distance;

    if (!root_) return result;

    std::stack<BVHTraversalState> stack;
    BVHTraversalState initial;
    initial.node = root_.get();
    initial.t_min = 0.0;
    initial.t_max = max_distance;

    stack.push(initial);

    while (!stack.empty()) {
        BVHTraversalState current = stack.top();
        stack.pop();

        if (current.t_min >= result.distance) continue;

        if (current.node->is_leaf()) {
            // Check triangles in leaf node
            for (size_t i = 0; i < current.node->triangle_count; i++) {
                size_t tri_idx = triangle_indices_[current.node->triangle_start + i];
                const auto& triangle = mesh_->triangles[tri_idx];

                double intersection_distance;
                if (ray_triangle_intersection(origin, direction, triangle, intersection_distance)) {
                    if (intersection_distance < result.distance && intersection_distance > 1e-10) {
                        result.hit = true;
                        result.distance = intersection_distance;
                        result.triangle_index = tri_idx;
                        result.point = origin + direction * intersection_distance;

                        // Calculate normal
                        geometry::Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
                        geometry::Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
                        result.normal = geometry::Point3D(
                            edge1.y * edge2.z - edge1.z * edge2.y,
                            edge1.z * edge2.x - edge1.x * edge2.z,
                            edge1.x * edge2.y - edge1.y * edge2.x
                        ).normalized();
                    }
                }
            }
        } else {
            // Check children
            double t_min_left, t_max_left, t_min_right, t_max_right;

            bool hit_left = ray_aabb_intersection(origin, direction, current.node->left->bounds,
                                                 t_min_left, t_max_left);
            bool hit_right = ray_aabb_intersection(origin, direction, current.node->right->bounds,
                                                  t_min_right, t_max_right);

            if (hit_left && hit_right) {
                // Push both children, order by distance
                if (t_min_left < t_min_right) {
                    stack.push({current.node->right.get(), t_min_right, t_max_right});
                    stack.push({current.node->left.get(), t_min_left, t_max_left});
                } else {
                    stack.push({current.node->left.get(), t_min_left, t_max_left});
                    stack.push({current.node->right.get(), t_min_right, t_max_right});
                }
            } else if (hit_left) {
                stack.push({current.node->left.get(), t_min_left, t_max_left});
            } else if (hit_right) {
                stack.push({current.node->right.get(), t_min_right, t_max_right});
            }
        }
    }

    return result;
}

bool BVHAccelerator::ray_aabb_intersection(const geometry::Point3D& origin,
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

std::pair<double, size_t> BVHAccelerator::find_closest_triangle(
    const geometry::Point3D& point, double max_distance) const {

    double min_distance = max_distance;
    size_t closest_triangle = SIZE_MAX;

    if (!root_) return {min_distance, closest_triangle};

    std::stack<const BVHNode*> stack;
    stack.push(root_.get());

    while (!stack.empty()) {
        const BVHNode* node = stack.top();
        stack.pop();

        double node_distance = point_aabb_distance(point, node->bounds);
        if (node_distance >= min_distance) continue;

        if (node->is_leaf()) {
            // Check triangles in leaf node
            for (size_t i = 0; i < node->triangle_count; i++) {
                size_t tri_idx = triangle_indices_[node->triangle_start + i];
                const auto& triangle = mesh_->triangles[tri_idx];

                double distance = point_triangle_distance(point, triangle);
                if (distance < min_distance) {
                    min_distance = distance;
                    closest_triangle = tri_idx;
                }
            }
        } else {
            // Push children in order of distance
            double left_distance = point_aabb_distance(point, node->left->bounds);
            double right_distance = point_aabb_distance(point, node->right->bounds);

            if (left_distance < right_distance) {
                stack.push(node->right.get());
                stack.push(node->left.get());
            } else {
                stack.push(node->left.get());
                stack.push(node->right.get());
            }
        }
    }

    return {min_distance, closest_triangle};
}

double BVHAccelerator::point_aabb_distance(const geometry::Point3D& point,
                                           const geometry::BoundingBox& bbox) const {
    if (!bbox.is_valid) return std::numeric_limits<double>::max();

    double dx = std::max({bbox.min_point.x - point.x, 0.0, point.x - bbox.max_point.x});
    double dy = std::max({bbox.min_point.y - point.y, 0.0, point.y - bbox.max_point.y});
    double dz = std::max({bbox.min_point.z - point.z, 0.0, point.z - bbox.max_point.z});

    return std::sqrt(dx*dx + dy*dy + dz*dz);
}

std::vector<size_t> BVHAccelerator::find_triangles_in_radius(
    const geometry::Point3D& point, double radius) const {

    std::vector<size_t> triangles;

    if (!root_) return triangles;

    std::stack<const BVHNode*> stack;
    stack.push(root_.get());

    while (!stack.empty()) {
        const BVHNode* node = stack.top();
        stack.pop();

        double node_distance = point_aabb_distance(point, node->bounds);
        if (node_distance > radius) continue;

        if (node->is_leaf()) {
            // Check triangles in leaf node
            for (size_t i = 0; i < node->triangle_count; i++) {
                size_t tri_idx = triangle_indices_[node->triangle_start + i];
                const auto& triangle = mesh_->triangles[tri_idx];

                double distance = point_triangle_distance(point, triangle);
                if (distance <= radius) {
                    triangles.push_back(tri_idx);
                }
            }
        } else {
            stack.push(node->left.get());
            stack.push(node->right.get());
        }
    }

    return triangles;
}

std::vector<size_t> BVHAccelerator::find_triangles_in_box(
    const geometry::BoundingBox& bbox) const {

    std::vector<size_t> triangles;

    if (!root_) return triangles;

    std::stack<const BVHNode*> stack;
    stack.push(root_.get());

    while (!stack.empty()) {
        const BVHNode* node = stack.top();
        stack.pop();

        // Check if node bounds intersect query box
        if (node->bounds.max_point.x < bbox.min_point.x ||
            node->bounds.min_point.x > bbox.max_point.x ||
            node->bounds.max_point.y < bbox.min_point.y ||
            node->bounds.min_point.y > bbox.max_point.y ||
            node->bounds.max_point.z < bbox.min_point.z ||
            node->bounds.min_point.z > bbox.max_point.z) {
            continue;
        }

        if (node->is_leaf()) {
            // Check triangles in leaf node
            for (size_t i = 0; i < node->triangle_count; i++) {
                size_t tri_idx = triangle_indices_[node->triangle_start + i];
                triangles.push_back(tri_idx);
            }
        } else {
            stack.push(node->left.get());
            stack.push(node->right.get());
        }
    }

    return triangles;
}

bool BVHAccelerator::is_point_inside(const geometry::Point3D& point) const {
    // Cast ray in random direction and count intersections
    geometry::Point3D direction(1.0, 0.37, 0.73);
    direction = direction / direction.length();

    RayIntersection intersection = cast_ray(point, direction);
    return intersection.hit;
}

void BVHAccelerator::update_stats(const BVHNode* node, int depth) {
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

BVHAccelerator::Stats BVHAccelerator::get_statistics() const {
    Stats result = stats_;
    if (result.leaf_nodes > 0) {
        result.avg_triangles_per_leaf /= result.leaf_nodes;
    }

    // Estimate memory usage
    result.memory_usage_mb = (sizeof(BVHNode) * result.total_nodes +
                            sizeof(size_t) * triangle_indices_.size()) / (1024.0 * 1024.0);

    return result;
}

bool BVHAccelerator::validate() const {
    return validate_node(root_.get());
}

bool BVHAccelerator::validate_node(const BVHNode* node) const {
    if (!node) return true;

    // Check bounds validity
    if (!node->bounds.is_valid) return false;

    if (node->is_leaf()) {
        // Check triangle indices
        if (node->triangle_start + node->triangle_count > triangle_indices_.size()) {
            return false;
        }

        // Verify all triangles are within bounds
        for (size_t i = 0; i < node->triangle_count; i++) {
            size_t tri_idx = triangle_indices_[node->triangle_start + i];
            if (tri_idx >= mesh_->triangles.size()) return false;

            const auto& triangle = mesh_->triangles[tri_idx];
            for (const auto& vertex : triangle.vertices) {
                if (vertex.x < node->bounds.min_point.x - 1e-10 ||
                    vertex.x > node->bounds.max_point.x + 1e-10 ||
                    vertex.y < node->bounds.min_point.y - 1e-10 ||
                    vertex.y > node->bounds.max_point.y + 1e-10 ||
                    vertex.z < node->bounds.min_point.z - 1e-10 ||
                    vertex.z > node->bounds.max_point.z + 1e-10) {
                    return false;
                }
            }
        }
    } else {
        // Check internal node has children
        if (!node->left || !node->right) return false;

        // Check child bounds are within parent bounds
        if (node->left->bounds.min_point.x < node->bounds.min_point.x - 1e-10 ||
            node->left->bounds.max_point.x > node->bounds.max_point.x + 1e-10 ||
            node->right->bounds.min_point.x < node->bounds.min_point.x - 1e-10 ||
            node->right->bounds.max_point.x > node->bounds.max_point.x + 1e-10) {
            return false;
        }

        // Recursively validate children
        return validate_node(node->left.get()) && validate_node(node->right.get());
    }

    return true;
}

// Ray-triangle intersection implementation (same as spatial_accelerator)
bool BVHAccelerator::ray_triangle_intersection(const geometry::Point3D& ray_origin,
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

double BVHAccelerator::point_triangle_distance(const geometry::Point3D& point,
                                              const geometry::Triangle& triangle) const {
    // Proper point-to-triangle distance calculation
    const geometry::Point3D& a = triangle.vertices[0];
    const geometry::Point3D& b = triangle.vertices[1];
    const geometry::Point3D& c = triangle.vertices[2];

    // Compute triangle edges
    geometry::Point3D ab = b - a;
    geometry::Point3D ac = c - a;
    geometry::Point3D ap = point - a;

    // Barycentric coordinates
    double d1 = ab.x * ap.x + ab.y * ap.y + ab.z * ap.z;
    double d2 = ac.x * ap.x + ac.y * ap.y + ac.z * ap.z;
    if (d1 <= 0.0 && d2 <= 0.0) {
        // Closest to vertex A
        return (point - a).length();
    }

    geometry::Point3D bp = point - b;
    double d3 = ab.x * bp.x + ab.y * bp.y + ab.z * bp.z;
    double d4 = ac.x * bp.x + ac.y * bp.y + ac.z * bp.z;
    if (d3 >= 0.0 && d4 <= d3) {
        // Closest to vertex B
        return (point - b).length();
    }

    double vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) {
        // Closest to edge AB
        double v = d1 / (d1 - d3);
        geometry::Point3D closest = a + ab * v;
        return (point - closest).length();
    }

    geometry::Point3D cp = point - c;
    double d5 = ab.x * cp.x + ab.y * cp.y + ab.z * cp.z;
    double d6 = ac.x * cp.x + ac.y * cp.y + ac.z * cp.z;
    if (d6 >= 0.0 && d5 <= d6) {
        // Closest to vertex C
        return (point - c).length();
    }

    double vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) {
        // Closest to edge AC
        double w = d2 / (d2 - d6);
        geometry::Point3D closest = a + ac * w;
        return (point - closest).length();
    }

    double va = d3 * d6 - d5 * d4;
    if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0) {
        // Closest to edge BC
        double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        geometry::Point3D closest = b + (c - b) * w;
        return (point - closest).length();
    }

    // Point is inside triangle - distance to plane
    double denom = 1.0 / (va + vb + vc);
    double v = vb * denom;
    double w = vc * denom;

    geometry::Point3D closest = a + ab * v + ac * w;
    return (point - closest).length();
}

// Parallel operations implementation
std::vector<RayIntersection> ParallelBVHOps::parallel_ray_cast(
    const BVHAccelerator& bvh,
    const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays
) {
    std::vector<RayIntersection> results(rays.size());

    const size_t num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<void>> futures;

    auto process_rays = [&](size_t start, size_t end) {
        for (size_t i = start; i < end; i++) {
            results[i] = bvh.cast_ray(rays[i].first, rays[i].second);
        }
    };

    size_t rays_per_thread = rays.size() / num_threads;

    for (size_t t = 0; t < num_threads; t++) {
        size_t start = t * rays_per_thread;
        size_t end = (t == num_threads - 1) ? rays.size() : start + rays_per_thread;

        futures.push_back(std::async(std::launch::async, process_rays, start, end));
    }

    for (auto& future : futures) {
        future.wait();
    }

    return results;
}

std::vector<std::pair<double, size_t>> ParallelBVHOps::parallel_closest_triangles(
    const BVHAccelerator& bvh,
    const std::vector<geometry::Point3D>& points,
    double max_distance
) {
    std::vector<std::pair<double, size_t>> results(points.size());

    const size_t num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<void>> futures;

    auto process_points = [&](size_t start, size_t end) {
        for (size_t i = start; i < end; i++) {
            results[i] = bvh.find_closest_triangle(points[i], max_distance);
        }
    };

    size_t points_per_thread = points.size() / num_threads;

    for (size_t t = 0; t < num_threads; t++) {
        size_t start = t * points_per_thread;
        size_t end = (t == num_threads - 1) ? points.size() : start + points_per_thread;

        futures.push_back(std::async(std::launch::async, process_points, start, end));
    }

    for (auto& future : futures) {
        future.wait();
    }

    return results;
}

std::vector<std::unique_ptr<BVHAccelerator>> ParallelBVHOps::parallel_build(
    const std::vector<const geometry::Mesh*>& meshes,
    const BVHParams& params
) {
    std::vector<std::unique_ptr<BVHAccelerator>> results(meshes.size());

    const size_t num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<void>> futures;

    auto build_mesh = [&](size_t start, size_t end) {
        for (size_t i = start; i < end; i++) {
            results[i] = std::make_unique<BVHAccelerator>(*meshes[i], params);
        }
    };

    size_t meshes_per_thread = meshes.size() / num_threads;

    for (size_t t = 0; t < num_threads; t++) {
        size_t start = t * meshes_per_thread;
        size_t end = (t == num_threads - 1) ? meshes.size() : start + meshes_per_thread;

        futures.push_back(std::async(std::launch::async, build_mesh, start, end));
    }

    for (auto& future : futures) {
        future.wait();
    }

    return results;
}

} // namespace performance
} // namespace turbo_snail