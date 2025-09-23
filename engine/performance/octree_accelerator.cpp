/**
 * @file octree_accelerator.cpp
 * @brief Implementation of dynamic octree with LOD management
 */

#include "octree_accelerator.hpp"
#include "../../utils/logging.hpp"
#include <chrono>
#include <algorithm>
#include <future>
#include <queue>
#include <cmath>

namespace turbo_snail {
namespace performance {

OctreeAccelerator::OctreeAccelerator(const geometry::Mesh& mesh, const OctreeParams& params)
    : mesh_(&mesh), params_(params) {

    auto start_time = std::chrono::high_resolution_clock::now();

    // Initialize root node
    root_ = std::make_unique<OctreeNode>();
    root_->bounds = mesh_->get_bounding_box();
    root_->type = OctreeNodeType::INTERNAL;
    root_->lod_level = 0;

    // Build octree
    build_node(root_.get(), 0);

    // Update statistics
    update_stats(root_.get());

    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.build_time_seconds = std::chrono::duration<double>(end_time - start_time).count();

    utils::Logger::instance().info("Octree built: " +
                                  std::to_string(stats_.total_nodes) + " nodes, " +
                                  "depth " + std::to_string(stats_.max_depth));
}

OctreeAccelerator::~OctreeAccelerator() {
    // Cleanup is handled by unique_ptr destructors
}

void OctreeAccelerator::build_node(OctreeNode* node, size_t depth) {
    if (!node || !node->bounds.is_valid) return;

    // Check termination conditions
    auto size = node->bounds.size();
    double min_dimension = std::min({size.x, size.y, size.z});

    if (min_dimension < params_.min_cell_size ||
        depth >= params_.max_depth ||
        node->triangle_indices.size() <= params_.max_triangles_per_cell) {

        node->type = OctreeNodeType::LEAF;
        node->lod_level = static_cast<uint8_t>(depth);
        return;
    }

    // Subdivide node
    subdivide_node(node, depth);
}

void OctreeAccelerator::subdivide_node(OctreeNode* node, size_t depth) {
    if (!node || !node->bounds.is_valid) return;

    auto center = node->bounds.center();

    // Create child nodes
    for (int i = 0; i < 8; i++) {
        Octant octant = static_cast<Octant>(i);
        auto child_bounds = create_child_bounds(node->bounds, octant);

        node->children[i] = std::make_unique<OctreeNode>();
        node->children[i]->bounds = child_bounds;
        node->children[i]->type = OctreeNodeType::EMPTY;
        node->children[i]->lod_level = node->lod_level + 1;
    }

    // Distribute triangles to children
    std::vector<std::vector<size_t>> child_triangles(8);

    for (size_t tri_idx : node->triangle_indices) {
        if (tri_idx >= mesh_->triangles.size()) continue;

        const auto& triangle = mesh_->triangles[tri_idx];
        auto tri_center = triangle.centroid();
        Octant octant = get_octant(tri_center, center);

        // Add to appropriate child
        child_triangles[static_cast<size_t>(octant)].push_back(tri_idx);

        // Check if triangle spans multiple children (broad phase assignment)
        for (int j = 0; j < 8; j++) {
            if (j != static_cast<int>(octant)) {
                auto child_bounds = create_child_bounds(node->bounds, static_cast<Octant>(j));

                // Simple check if any triangle vertex is in this child
                for (const auto& vertex : triangle.vertices) {
                    if (vertex.x >= child_bounds.min_point.x && vertex.x <= child_bounds.max_point.x &&
                        vertex.y >= child_bounds.min_point.y && vertex.y <= child_bounds.max_point.y &&
                        vertex.z >= child_bounds.min_point.z && vertex.z <= child_bounds.max_point.z) {
                        child_triangles[j].push_back(tri_idx);
                        break;
                    }
                }
            }
        }
    }

    // Process children
    node->active_children = 0;
    for (int i = 0; i < 8; i++) {
        if (!child_triangles[i].empty()) {
            node->children[i]->triangle_indices = std::move(child_triangles[i]);
            node->children[i]->triangle_count = node->children[i]->triangle_indices.size();
            node->children[i]->type = OctreeNodeType::INTERNAL;

            build_node(node->children[i].get(), depth + 1);
            node->active_children |= (1 << i);
        } else {
            node->children[i]->type = OctreeNodeType::EMPTY;
        }
    }

    // Clear parent's triangle indices (now distributed to children)
    node->triangle_indices.clear();
    node->triangle_count = 0;
}

Octant OctreeAccelerator::get_octant(const geometry::Point3D& point,
                                   const geometry::Point3D& center) const {
    bool x_high = point.x >= center.x;
    bool y_high = point.y >= center.y;
    bool z_high = point.z >= center.z;

    if (!x_high && !y_high && !z_high) return Octant::BOTTOM_LEFT_FRONT;
    if (x_high && !y_high && !z_high) return Octant::BOTTOM_RIGHT_FRONT;
    if (!x_high && y_high && !z_high) return Octant::BOTTOM_LEFT_BACK;
    if (x_high && y_high && !z_high) return Octant::BOTTOM_RIGHT_BACK;
    if (!x_high && !y_high && z_high) return Octant::TOP_LEFT_FRONT;
    if (x_high && !y_high && z_high) return Octant::TOP_RIGHT_FRONT;
    if (!x_high && y_high && z_high) return Octant::TOP_LEFT_BACK;
    return Octant::TOP_RIGHT_BACK;
}

geometry::BoundingBox OctreeAccelerator::create_child_bounds(
    const geometry::BoundingBox& parent_bounds, Octant octant) const {

    geometry::BoundingBox child_bounds = parent_bounds;
    auto center = parent_bounds.center();

    switch (octant) {
        case Octant::BOTTOM_LEFT_FRONT:
            child_bounds.max_point = center;
            break;
        case Octant::BOTTOM_RIGHT_FRONT:
            child_bounds.min_point.x = center.x;
            child_bounds.max_point.y = center.y;
            child_bounds.max_point.z = center.z;
            break;
        case Octant::BOTTOM_LEFT_BACK:
            child_bounds.min_point.y = center.y;
            child_bounds.max_point.x = center.x;
            child_bounds.max_point.z = center.z;
            break;
        case Octant::BOTTOM_RIGHT_BACK:
            child_bounds.min_point.x = center.x;
            child_bounds.min_point.y = center.y;
            child_bounds.max_point.z = center.z;
            break;
        case Octant::TOP_LEFT_FRONT:
            child_bounds.min_point.z = center.z;
            child_bounds.max_point.x = center.x;
            child_bounds.max_point.y = center.y;
            break;
        case Octant::TOP_RIGHT_FRONT:
            child_bounds.min_point.x = center.x;
            child_bounds.min_point.z = center.z;
            child_bounds.max_point.y = center.y;
            break;
        case Octant::TOP_LEFT_BACK:
            child_bounds.min_point.y = center.y;
            child_bounds.min_point.z = center.z;
            child_bounds.max_point.x = center.x;
            break;
        case Octant::TOP_RIGHT_BACK:
            child_bounds.min_point = center;
            break;
    }

    return child_bounds;
}

RayIntersection OctreeAccelerator::cast_ray(const geometry::Point3D& origin,
                                           const geometry::Point3D& direction,
                                           double max_distance) const {
    RayIntersection result;
    result.distance = max_distance;

    if (!root_) return result;

    std::stack<const OctreeNode*> stack;
    stack.push(root_.get());

    while (!stack.empty()) {
        const OctreeNode* node = stack.top();
        stack.pop();

        if (!node || node->is_empty()) continue;

        // Check if ray intersects node bounds
        double t_min, t_max;
        if (!ray_node_intersection(origin, direction, node, t_min, t_max)) {
            continue;
        }

        if (t_min >= result.distance) continue;

        if (node->is_leaf()) {
            // Check triangles in leaf node
            for (size_t tri_idx : node->triangle_indices) {
                if (tri_idx >= mesh_->triangles.size()) continue;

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
            // Push children in approximate order of distance
            std::vector<std::pair<double, const OctreeNode*>> child_nodes;

            for (int i = 0; i < 8; i++) {
                if (node->children[i] && !node->children[i]->is_empty()) {
                    double child_t_min, child_t_max;
                    if (ray_node_intersection(origin, direction, node->children[i].get(), child_t_min, child_t_max)) {
                        child_nodes.emplace_back(child_t_min, node->children[i].get());
                    }
                }
            }

            // Sort by distance and push in reverse order
            std::sort(child_nodes.begin(), child_nodes.end());
            for (auto it = child_nodes.rbegin(); it != child_nodes.rend(); ++it) {
                stack.push(it->second);
            }
        }
    }

    return result;
}

bool OctreeAccelerator::ray_node_intersection(const geometry::Point3D& origin,
                                              const geometry::Point3D& direction,
                                              const OctreeNode* node,
                                              double& t_min, double& t_max) const {
    if (!node || !node->bounds.is_valid) return false;

    return ray_aabb_intersection(origin, direction, node->bounds, t_min, t_max);
}

bool OctreeAccelerator::ray_aabb_intersection(const geometry::Point3D& origin,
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

std::pair<double, size_t> OctreeAccelerator::find_closest_triangle(
    const geometry::Point3D& point, double max_distance) const {

    double min_distance = max_distance;
    size_t closest_triangle = SIZE_MAX;

    if (!root_) return {min_distance, closest_triangle};

    // Track query for adaptive refinement
    if (params_.dynamic_refinement) {
        recent_queries_.push_back(point);
        query_counter_++;
        if (recent_queries_.size() > 1000) { // Limit history size
            recent_queries_.erase(recent_queries_.begin());
        }
    }

    std::stack<const OctreeNode*> stack;
    stack.push(root_.get());

    while (!stack.empty()) {
        const OctreeNode* node = stack.top();
        stack.pop();

        if (!node || node->is_empty()) continue;

        double node_distance = point_node_distance(point, node);
        if (node_distance >= min_distance) continue;

        if (node->is_leaf()) {
            // Check triangles in leaf node
            for (size_t tri_idx : node->triangle_indices) {
                if (tri_idx >= mesh_->triangles.size()) continue;

                const auto& triangle = mesh_->triangles[tri_idx];
                double distance = point_triangle_distance(point, triangle);

                if (distance < min_distance) {
                    min_distance = distance;
                    closest_triangle = tri_idx;
                }
            }
        } else {
            // Push children in order of distance
            std::vector<std::pair<double, const OctreeNode*>> child_nodes;

            for (int i = 0; i < 8; i++) {
                if (node->children[i] && !node->children[i]->is_empty()) {
                    double child_distance = point_node_distance(point, node->children[i].get());
                    child_nodes.emplace_back(child_distance, node->children[i].get());
                }
            }

            // Sort by distance and push in reverse order
            std::sort(child_nodes.begin(), child_nodes.end());
            for (auto it = child_nodes.rbegin(); it != child_nodes.rend(); ++it) {
                stack.push(it->second);
            }
        }
    }

    return {min_distance, closest_triangle};
}

double OctreeAccelerator::point_node_distance(const geometry::Point3D& point,
                                             const OctreeNode* node) const {
    if (!node || !node->bounds.is_valid) return std::numeric_limits<double>::max();

    double dx = std::max({node->bounds.min_point.x - point.x, 0.0, point.x - node->bounds.max_point.x});
    double dy = std::max({node->bounds.min_point.y - point.y, 0.0, point.y - node->bounds.max_point.y});
    double dz = std::max({node->bounds.min_point.z - point.z, 0.0, point.z - node->bounds.max_point.z});

    return std::sqrt(dx*dx + dy*dy + dz*dz);
}

std::vector<size_t> OctreeAccelerator::find_triangles_in_radius(
    const geometry::Point3D& point, double radius) const {

    std::vector<size_t> triangles;

    if (!root_) return triangles;

    std::stack<const OctreeNode*> stack;
    stack.push(root_.get());

    while (!stack.empty()) {
        const OctreeNode* node = stack.top();
        stack.pop();

        if (!node || node->is_empty()) continue;

        double node_distance = point_node_distance(point, node);
        if (node_distance > radius) continue;

        if (node->is_leaf()) {
            // Check triangles in leaf node
            for (size_t tri_idx : node->triangle_indices) {
                if (tri_idx >= mesh_->triangles.size()) continue;

                const auto& triangle = mesh_->triangles[tri_idx];
                double distance = point_triangle_distance(point, triangle);

                if (distance <= radius) {
                    triangles.push_back(tri_idx);
                }
            }
        } else {
            // Push all children
            for (int i = 0; i < 8; i++) {
                if (node->children[i] && !node->children[i]->is_empty()) {
                    stack.push(node->children[i].get());
                }
            }
        }
    }

    return triangles;
}

std::vector<size_t> OctreeAccelerator::find_triangles_in_box(
    const geometry::BoundingBox& bbox) const {

    std::vector<size_t> triangles;

    if (!root_) return triangles;

    std::stack<const OctreeNode*> stack;
    stack.push(root_.get());

    while (!stack.empty()) {
        const OctreeNode* node = stack.top();
        stack.pop();

        if (!node || node->is_empty()) continue;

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
            // Add all triangles in leaf node
            for (size_t tri_idx : node->triangle_indices) {
                triangles.push_back(tri_idx);
            }
        } else {
            // Push all children
            for (int i = 0; i < 8; i++) {
                if (node->children[i] && !node->children[i]->is_empty()) {
                    stack.push(node->children[i].get());
                }
            }
        }
    }

    return triangles;
}

bool OctreeAccelerator::is_point_inside(const geometry::Point3D& point) const {
    // Cast ray in random direction and count intersections
    geometry::Point3D direction(1.0, 0.37, 0.73);
    direction = direction / direction.length();

    RayIntersection intersection = cast_ray(point, direction);
    return intersection.hit;
}

void OctreeAccelerator::refine_adaptive(const std::vector<geometry::Point3D>& query_points) {
    if (!params_.dynamic_refinement || !root_) return;

    auto start_time = std::chrono::high_resolution_clock::now();

    // Analyze query density
    std::vector<size_t> node_query_count(1000, 0); // Simplified for example

    // Mark nodes for refinement based on query density
    std::stack<OctreeNode*> stack;
    stack.push(root_.get());

    while (!stack.empty()) {
        OctreeNode* node = stack.top();
        stack.pop();

        if (!node) continue;

        // Calculate query density for this node
        double query_density = 0.0;
        for (const auto& query_point : query_points) {
            if (point_node_distance(query_point, node) < node->bounds.size().length() * 0.5) {
                query_density++;
            }
        }

        // Refine node if it meets criteria
        if (node->is_leaf() &&
            query_density > params_.max_triangles_per_cell &&
            node->lod_level < params_.max_depth) {

            auto size = node->bounds.size();
            double min_dimension = std::min({size.x, size.y, size.z});

            if (min_dimension > params_.min_cell_size) {
                subdivide_node(node, node->lod_level);
            }
        }

        // Push children
        if (!node->is_leaf()) {
            for (int i = 0; i < 8; i++) {
                if (node->children[i]) {
                    stack.push(node->children[i].get());
                }
            }
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.refinement_time_seconds += std::chrono::duration<double>(end_time - start_time).count();

    // Update statistics after refinement
    update_stats(root_.get());
}

void OctreeAccelerator::prune_empty_nodes() {
    if (!root_) return;

    size_t pruned = prune_node(root_.get());
    stats_.pruned_nodes += pruned;

    if (pruned > 0) {
        update_stats(root_.get());
        utils::Logger::instance().info("Octree pruned: " + std::to_string(pruned) + " nodes removed");
    }
}

bool OctreeAccelerator::prune_node(OctreeNode* node) {
    if (!node) return false;

    size_t pruned_count = 0;

    if (!node->is_leaf()) {
        // Process children first
        for (int i = 0; i < 8; i++) {
            if (node->children[i]) {
                pruned_count += prune_node(node->children[i].get());
            }
        }

        // Check if all children are empty
        bool all_children_empty = true;
        for (int i = 0; i < 8; i++) {
            if (node->children[i] && !node->children[i]->is_empty()) {
                all_children_empty = false;
                break;
            }
        }

        if (all_children_empty) {
            // Convert to empty node
            for (int i = 0; i < 8; i++) {
                node->children[i].reset();
            }
            node->active_children = 0;
            node->type = OctreeNodeType::EMPTY;
            pruned_count += 8; // Removed 8 children
        }
    }

    return pruned_count;
}

void OctreeAccelerator::update_lod_levels(const geometry::Point3D& view_position,
                                         const geometry::Point3D& view_direction) {
    if (!params_.enable_lod || !root_) return;

    update_lod_recursive(root_.get(), view_position, view_direction);
}

void OctreeAccelerator::update_lod_recursive(OctreeNode* node,
                                             const geometry::Point3D& view_position,
                                             const geometry::Point3D& view_direction,
                                             uint8_t parent_lod) {
    if (!node) return;

    // Calculate LOD level based on distance and view direction
    uint8_t lod_level = select_lod_level(view_position, view_position, node->bounds);
    node->lod_level = std::max(parent_lod, lod_level);

    if (!node->is_leaf()) {
        for (int i = 0; i < 8; i++) {
            if (node->children[i]) {
                update_lod_recursive(node->children[i].get(), view_position, view_direction, node->lod_level);
            }
        }
    }
}

uint8_t OctreeAccelerator::select_lod_level(const geometry::Point3D& query_point,
                                            const geometry::Point3D& view_position,
                                            const geometry::BoundingBox& node_bounds) const {
    double distance = (query_point - view_position).length();
    double node_size = node_bounds.size().length();

    // Calculate LOD level based on distance relative to node size
    double relative_distance = distance / node_size;

    if (relative_distance < params_.lod_threshold) {
        return 0; // Highest detail
    } else if (relative_distance < params_.lod_threshold * 2) {
        return 1;
    } else if (relative_distance < params_.lod_threshold * 4) {
        return 2;
    } else {
        return 3; // Lowest detail
    }
}

void OctreeAccelerator::update_stats(const OctreeNode* node, int depth) const {
    if (!node) return;

    stats_.total_nodes++;
    stats_.max_depth = std::max(stats_.max_depth, static_cast<size_t>(depth));

    switch (node->type) {
        case OctreeNodeType::LEAF:
            stats_.leaf_nodes++;
            stats_.avg_triangles_per_leaf += node->triangle_indices.size();
            stats_.avg_lod_level += node->lod_level;
            break;
        case OctreeNodeType::INTERNAL:
            stats_.internal_nodes++;
            break;
        case OctreeNodeType::EMPTY:
            stats_.empty_nodes++;
            break;
    }

    // Process children
    if (!node->is_leaf()) {
        for (int i = 0; i < 8; i++) {
            if (node->children[i]) {
                update_stats(node->children[i].get(), depth + 1);
            }
        }
    }
}

OctreeAccelerator::Stats OctreeAccelerator::get_statistics() const {
    Stats result = stats_;

    if (result.leaf_nodes > 0) {
        result.avg_triangles_per_leaf /= result.leaf_nodes;
        result.avg_lod_level /= result.leaf_nodes;
    }

    // Estimate memory usage
    result.memory_usage_mb = (sizeof(OctreeNode) * result.total_nodes) / (1024.0 * 1024.0);

    return result;
}

bool OctreeAccelerator::validate() const {
    return validate_node(root_.get(), 0);
}

bool OctreeAccelerator::validate_node(const OctreeNode* node, int depth) const {
    if (!node) return true;

    // Check bounds validity
    if (!node->bounds.is_valid) return false;

    if (node->is_leaf()) {
        // Check triangle indices
        for (size_t tri_idx : node->triangle_indices) {
            if (tri_idx >= mesh_->triangles.size()) return false;
        }
    } else if (!node->is_empty()) {
        // Check internal node has valid children
        size_t valid_children = 0;
        for (int i = 0; i < 8; i++) {
            if (node->children[i]) {
                valid_children++;
                if (!validate_node(node->children[i].get(), depth + 1)) {
                    return false;
                }
            }
        }

        if (valid_children != (node->active_children & 0xFF)) {
            return false;
        }
    }

    return true;
}

// Ray-triangle intersection implementation (same as BVH)
bool OctreeAccelerator::ray_triangle_intersection(const geometry::Point3D& ray_origin,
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

double OctreeAccelerator::point_triangle_distance(const geometry::Point3D& point,
                                                 const geometry::Triangle& triangle) const {
    // Proper point-to-triangle distance calculation (same as BVH)
    const geometry::Point3D& a = triangle.vertices[0];
    const geometry::Point3D& b = triangle.vertices[1];
    const geometry::Point3D& c = triangle.vertices[2];

    geometry::Point3D ab = b - a;
    geometry::Point3D ac = c - a;
    geometry::Point3D ap = point - a;

    double d1 = ab.x * ap.x + ab.y * ap.y + ab.z * ap.z;
    double d2 = ac.x * ap.x + ac.y * ap.y + ac.z * ap.z;
    if (d1 <= 0.0 && d2 <= 0.0) {
        return (point - a).length();
    }

    geometry::Point3D bp = point - b;
    double d3 = ab.x * bp.x + ab.y * bp.y + ab.z * bp.z;
    double d4 = ac.x * bp.x + ac.y * bp.y + ac.z * bp.z;
    if (d3 >= 0.0 && d4 <= d3) {
        return (point - b).length();
    }

    double vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) {
        double v = d1 / (d1 - d3);
        geometry::Point3D closest = a + ab * v;
        return (point - closest).length();
    }

    geometry::Point3D cp = point - c;
    double d5 = ab.x * cp.x + ab.y * cp.y + ab.z * cp.z;
    double d6 = ac.x * cp.x + ac.y * cp.y + ac.z * cp.z;
    if (d6 >= 0.0 && d5 <= d6) {
        return (point - c).length();
    }

    double vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) {
        double w = d2 / (d2 - d6);
        geometry::Point3D closest = a + ac * w;
        return (point - closest).length();
    }

    double va = d3 * d6 - d5 * d4;
    if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0) {
        double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        geometry::Point3D closest = b + (c - b) * w;
        return (point - closest).length();
    }

    double denom = 1.0 / (va + vb + vc);
    double v = vb * denom;
    double w = vc * denom;

    geometry::Point3D closest = a + ab * v + ac * w;
    return (point - closest).length();
}

// OctreeSpatialHash implementation
OctreeSpatialHash::OctreeSpatialHash(const OctreeAccelerator& octree, size_t hash_size)
    : octree_(octree), hash_size_(hash_size) {
    hash_table_.resize(hash_size_);
    update_hash_table();
}

size_t OctreeSpatialHash::hash_point(const geometry::Point3D& point) const {
    // Simple hash function
    uint32_t hash = static_cast<uint32_t>(point.x * 73856093) ^
                   static_cast<uint32_t>(point.y * 19349663) ^
                   static_cast<uint32_t>(point.z * 83492791);
    return hash % hash_size_;
}

void OctreeSpatialHash::update_hash_table() {
    // Clear hash table
    for (auto& bucket : hash_table_) {
        bucket.clear();
    }

    // Build spatial hash from octree
    std::stack<const OctreeNode*> stack;
    stack.push(octree_.root_.get());

    while (!stack.empty()) {
        const OctreeNode* node = stack.top();
        stack.pop();

        if (!node || node->is_empty()) continue;

        if (node->is_leaf()) {
            // Hash triangle indices based on node center
            auto center = node->bounds.center();
            size_t hash = hash_point(center);

            for (size_t tri_idx : node->triangle_indices) {
                hash_table_[hash].push_back(tri_idx);
            }
        } else {
            // Push children
            for (int i = 0; i < 8; i++) {
                if (node->children[i] && !node->children[i]->is_empty()) {
                    stack.push(node->children[i].get());
                }
            }
        }
    }
}

std::vector<size_t> OctreeSpatialHash::find_neighbors(
    const geometry::Point3D& point, size_t k_neighbors) const {

    std::vector<size_t> neighbors;
    size_t hash = hash_point(point);

    // Get candidates from hash bucket
    const auto& candidates = hash_table_[hash];

    // Find k nearest neighbors
    std::vector<std::pair<double, size_t>> distance_pairs;
    for (size_t tri_idx : candidates) {
        if (tri_idx >= octree_.mesh_->triangles.size()) continue;

        const auto& triangle = octree_.mesh_->triangles[tri_idx];
        double distance = octree_.point_triangle_distance(point, triangle);
        distance_pairs.emplace_back(distance, tri_idx);
    }

    // Sort by distance and take k nearest
    std::sort(distance_pairs.begin(), distance_pairs.end());
    size_t count = std::min(k_neighbors, distance_pairs.size());

    for (size_t i = 0; i < count; i++) {
        neighbors.push_back(distance_pairs[i].second);
    }

    return neighbors;
}

void OctreeSpatialHash::insert_query(const geometry::Point3D& point) {
    // Could be used for adaptive refinement tracking
    size_t hash = hash_point(point);
    // For now, this is a placeholder for future adaptive refinement
}

} // namespace performance
} // namespace turbo_snail