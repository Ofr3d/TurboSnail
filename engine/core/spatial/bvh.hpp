/**
 * @file bvh.hpp
 * @brief Bounding Volume Hierarchy (BVH) for spatial indexing
 */

#pragma once

#include <vector>
#include <memory>
#include <optional>
#include <algorithm>
#include <chrono>
#include <thread>
#include "core/geometry/geometry_types.hpp"

namespace turbo_snail {

/**
 * @brief Axis-Aligned Bounding Box (AABB)
 */
struct AABB {
    geometry::Vector3D min;
    geometry::Vector3D max;

    AABB() : min{0, 0, 0}, max{0, 0, 0} {}
    AABB(const geometry::Vector3D& min, const geometry::Vector3D& max) : min(min), max(max) {}

    /**
     * @brief Check if this AABB intersects with another
     */
    bool intersects(const AABB& other) const {
        return (min.x <= other.max.x && max.x >= other.min.x) &&
               (min.y <= other.max.y && max.y >= other.min.y) &&
               (min.z <= other.max.z && max.z >= other.min.z);
    }

    /**
     * @brief Expand this AABB to include a point
     */
    void expand(const geometry::Vector3D& point) {
        min.x = std::min(min.x, point.x);
        min.y = std::min(min.y, point.y);
        min.z = std::min(min.z, point.z);
        max.x = std::max(max.x, point.x);
        max.y = std::max(max.y, point.y);
        max.z = std::max(max.z, point.z);
    }

    /**
     * @brief Get the surface area of the AABB
     */
    double surface_area() const {
        double dx = max.x - min.x;
        double dy = max.y - min.y;
        double dz = max.z - min.z;
        return 2.0 * (dx * dy + dy * dz + dz * dx);
    }

    /**
     * @brief Get the center of the AABB
     */
    geometry::Vector3D center() const {
        return geometry::Vector3D{
            (min.x + max.x) * 0.5,
            (min.y + max.y) * 0.5,
            (min.z + max.z) * 0.5
        };
    }
};

/**
 * @brief BVH Node structure
 */
template<typename T>
struct BVHNode {
    AABB bounds;
    std::unique_ptr<BVHNode<T>> left;
    std::unique_ptr<BVHNode<T>> right;
    std::vector<T> objects;  // Only for leaf nodes

    bool is_leaf() const {
        return !left && !right;
    }
};

/**
 * @brief Bounding Volume Hierarchy (BVH) for fast spatial queries
 *
 * This BVH implementation provides O(log n) spatial queries for ray intersection,
 * nearest neighbor, and range queries.
 */
template<typename T>
class BVH {
public:
    /**
     * @brief BVH build parameters for tuning performance and quality
     */
    struct BuildParameters {
        int max_leaf_size = 4;                    // Maximum objects per leaf node
        bool use_surface_area_heuristic = true;   // Use SAH for better tree quality
        double sah_intersection_cost = 1.0;        // Relative cost of intersection test
        double sah_traversal_cost = 0.1;          // Relative cost of node traversal
        bool enable_caching = true;                // Enable build result caching
        double memory_budget_mb = 512.0;          // Maximum memory usage in MB
        bool enable_parallel_build = false;         // Enable multi-threaded building
        int max_threads = std::thread::hardware_concurrency(); // Thread limit for parallel builds
    };

    /**
     * @brief Build result with diagnostics
     */
    struct BuildResult {
        bool success = false;
        std::string error_message;
        size_t nodes_built = 0;
        double build_time_ms = 0.0;
        double tree_quality_score = 0.0;          // SAH score (lower is better)
        size_t memory_used_bytes = 0;
    };

    /**
     * @brief Object accessor interface - must be specialized for type T
     */
    struct ObjectAccessor {
        virtual ~ObjectAccessor() = default;
        virtual AABB get_bounds(const T& obj) const = 0;
        virtual geometry::Vector3D get_center(const T& obj) const = 0;
    };

    /**
     * @brief Constructor
     * @param accessor Object accessor for getting bounds and centers
     */
    explicit BVH(std::unique_ptr<ObjectAccessor> accessor)
        : accessor_(std::move(accessor)) {}

    /**
     * @brief Build the BVH from a set of objects (legacy method)
     * @param objects Vector of objects to index
     */
    void build(const std::vector<T>& objects) {
        BuildParameters default_params;
        auto result = build_with_diagnostics(objects, default_params);
        if (!result.success) {
            throw std::runtime_error("BVH build failed: " + result.error_message);
        }
    }

    /**
     * @brief Build the BVH with custom parameters
     * @param objects Vector of objects to index
     * @param params Build parameters for tuning performance
     * @return BuildResult with diagnostics
     */
    BuildResult build_with_diagnostics(const std::vector<T>& objects,
                                       const BuildParameters& params = BuildParameters{}) {
        BuildResult result;
        auto start_time = std::chrono::high_resolution_clock::now();

        try {
            if (objects.empty()) {
                result.success = true;
                result.error_message = "Empty object set - BVH built as null";
                root_ = nullptr;
                return result;
            }

            // Validate parameters
            if (params.max_leaf_size <= 0) {
                result.success = false;
                result.error_message = "max_leaf_size must be positive";
                return result;
            }

            if (params.memory_budget_mb <= 0) {
                result.success = false;
                result.error_message = "memory_budget_mb must be positive";
                return result;
            }

            // Estimate memory usage
            size_t estimated_memory = estimate_memory_usage(objects.size(), params);
            if (estimated_memory > params.memory_budget_mb * 1024 * 1024) {
                result.success = false;
                result.error_message = "Estimated memory usage (" +
                                     std::to_string(estimated_memory / (1024 * 1024)) +
                                     "MB) exceeds budget (" +
                                     std::to_string(params.memory_budget_mb) + "MB)";
                return result;
            }

            // Store parameters for potential rebuilds
            current_params_ = params;

            // Build the tree
            if (params.use_surface_area_heuristic) {
                root_ = build_sah_recursive(objects, 0, objects.size(), result);
            } else {
                root_ = build_recursive(objects, 0, objects.size(), params);
            }

            // Calculate build statistics
            auto end_time = std::chrono::high_resolution_clock::now();
            result.build_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
            result.nodes_built = count_nodes(root_.get());
            result.memory_used_bytes = estimated_memory;
            result.tree_quality_score = calculate_sah_score(root_.get());
            result.success = true;

        } catch (const std::exception& e) {
            result.success = false;
            result.error_message = "BVH build failed: " + std::string(e.what());
            root_ = nullptr;
        }

        return result;
    }

    /**
     * @brief Find all objects that intersect with a given AABB
     * @param query_bounds Query bounding box
     * @return Vector of intersecting objects
     */
    std::vector<T> query(const AABB& query_bounds) const {
        std::vector<T> results;
        query_recursive(root_.get(), query_bounds, results);
        return results;
    }

    /**
     * @brief Find the nearest object to a given point
     * @param point Query point
     * @return Optional containing the nearest object or empty if none found
     */
    std::optional<T> find_nearest(const geometry::Vector3D& point) const {
        std::optional<T> nearest;
        double min_distance = std::numeric_limits<double>::max();
        find_nearest_recursive(root_.get(), point, nearest, min_distance);
        return nearest;
    }

    /**
     * @brief Clear the BVH
     */
    void clear() {
        root_ = nullptr;
    }

    /**
     * @brief Check if BVH is built
     */
    bool is_built() const {
        return root_ != nullptr;
    }

private:
    std::unique_ptr<ObjectAccessor> accessor_;
    std::unique_ptr<BVHNode<T>> root_;
    BuildParameters current_params_;

    // Enhanced building methods
    std::unique_ptr<BVHNode<T>> build_recursive(const std::vector<T>& objects,
                                               size_t start, size_t end,
                                               const BuildParameters& params);

    std::unique_ptr<BVHNode<T>> build_sah_recursive(const std::vector<T>& objects,
                                                    size_t start, size_t end,
                                                    BuildResult& result);

    // Utility methods
    size_t count_nodes(const BVHNode<T>* node) const;
    size_t estimate_memory_usage(size_t object_count, const BuildParameters& params) const;
    double calculate_sah_score(const BVHNode<T>* node) const;

    /**
     * @brief Recursively build the BVH
     */
    std::unique_ptr<BVHNode<T>> build_recursive(const std::vector<T>& objects, size_t start, size_t end) {
        auto node = std::make_unique<BVHNode<T>>();

        // Calculate bounds for all objects in this node
        node->bounds = calculate_bounds(objects, start, end);

        // If we have few enough objects, make this a leaf node
        if (end - start <= 4) {  // Threshold for leaf nodes
            node->objects.insert(node->objects.end(), objects.begin() + start, objects.begin() + end);
            return node;
        }

        // Choose split axis (largest dimension)
        geometry::Vector3D size = {
            node->bounds.max.x - node->bounds.min.x,
            node->bounds.max.y - node->bounds.min.y,
            node->bounds.max.z - node->bounds.min.z
        };
        int axis = (size.x > size.y) ? (size.x > size.z ? 0 : 2) : (size.y > size.z ? 1 : 2);

        // Sort objects along the chosen axis
        std::vector<T> sorted_objects(objects.begin() + start, objects.begin() + end);
        std::sort(sorted_objects.begin(), sorted_objects.end(),
            [this, axis](const T& a, const T& b) {
                geometry::Vector3D center_a = accessor_->get_center(a);
                geometry::Vector3D center_b = accessor_->get_center(b);
                return center_a[axis] < center_b[axis];
            });

        // Split the objects
        size_t mid = sorted_objects.size() / 2;

        // Build left and right subtrees
        std::vector<T> left_objects(sorted_objects.begin(), sorted_objects.begin() + mid);
        std::vector<T> right_objects(sorted_objects.begin() + mid, sorted_objects.end());

        node->left = build_recursive(left_objects, 0, left_objects.size());
        node->right = build_recursive(right_objects, 0, right_objects.size());

        return node;
    }

    /**
     * @brief Calculate bounds for a range of objects
     */
    AABB calculate_bounds(const std::vector<T>& objects, size_t start, size_t end) const {
        if (start >= end) return AABB();

        AABB bounds = accessor_->get_bounds(objects[start]);
        for (size_t i = start + 1; i < end; ++i) {
            AABB obj_bounds = accessor_->get_bounds(objects[i]);
            bounds.min.x = std::min(bounds.min.x, obj_bounds.min.x);
            bounds.min.y = std::min(bounds.min.y, obj_bounds.min.y);
            bounds.min.z = std::min(bounds.min.z, obj_bounds.min.z);
            bounds.max.x = std::max(bounds.max.x, obj_bounds.max.x);
            bounds.max.y = std::max(bounds.max.y, obj_bounds.max.y);
            bounds.max.z = std::max(bounds.max.z, obj_bounds.max.z);
        }
        return bounds;
    }

    /**
     * @brief Recursively query for intersecting objects
     */
    void query_recursive(const BVHNode<T>* node, const AABB& query_bounds, std::vector<T>& results) const {
        if (!node || !node->bounds.intersects(query_bounds)) {
            return;
        }

        if (node->is_leaf()) {
            for (const auto& obj : node->objects) {
                AABB obj_bounds = accessor_->get_bounds(obj);
                if (obj_bounds.intersects(query_bounds)) {
                    results.push_back(obj);
                }
            }
        } else {
            query_recursive(node->left.get(), query_bounds, results);
            query_recursive(node->right.get(), query_bounds, results);
        }
    }

    /**
     * @brief Recursively find the nearest object
     */
    void find_nearest_recursive(const BVHNode<T>* node, const geometry::Vector3D& point,
                               std::optional<T>& nearest, double& min_distance) const {
        if (!node) return;

        // Check if point is within node bounds (with some tolerance)
        AABB expanded_bounds = node->bounds;
        expanded_bounds.min.x -= min_distance;
        expanded_bounds.min.y -= min_distance;
        expanded_bounds.min.z -= min_distance;
        expanded_bounds.max.x += min_distance;
        expanded_bounds.max.y += min_distance;
        expanded_bounds.max.z += min_distance;

        geometry::Vector3D node_min = expanded_bounds.min;
        geometry::Vector3D node_max = expanded_bounds.max;

        if (point.x < node_min.x || point.x > node_max.x ||
            point.y < node_min.y || point.y > node_max.y ||
            point.z < node_min.z || point.z > node_max.z) {
            return;
        }

        if (node->is_leaf()) {
            for (const auto& obj : node->objects) {
                geometry::Vector3D center = accessor_->get_center(obj);
                double distance = std::sqrt(
                    (point.x - center.x) * (point.x - center.x) +
                    (point.y - center.y) * (point.y - center.y) +
                    (point.z - center.z) * (point.z - center.z)
                );

                if (distance < min_distance) {
                    min_distance = distance;
                    nearest = obj;
                }
            }
        } else {
            find_nearest_recursive(node->left.get(), point, nearest, min_distance);
            find_nearest_recursive(node->right.get(), point, nearest, min_distance);
        }
    }
};

} // namespace turbo_snail