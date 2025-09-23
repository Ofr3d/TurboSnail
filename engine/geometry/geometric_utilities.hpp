/**
 * @file geometric_utilities.hpp
 * @brief Geometric utilities and performance optimizations
 *
 * This module provides high-performance geometric operations,
 * memory pools, and SIMD optimizations for mesh processing.
 */

#pragma once

#include "geometry_types.hpp"
#include "geometry_queries.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Memory pool for efficient triangle allocation
 */
class TriangleMemoryPool {
public:
    /**
     * @brief Constructor
     * @param initial_capacity Initial pool capacity
     */
    explicit TriangleMemoryPool(size_t initial_capacity = 10000);

    /**
     * @brief Destructor
     */
    ~TriangleMemoryPool();

    /**
     * @brief Allocate a triangle
     * @return Pointer to allocated triangle
     */
    Triangle* allocate();

    /**
     * @brief Deallocate a triangle
     * @param triangle Triangle to deallocate
     */
    void deallocate(Triangle* triangle);

    /**
     * @brief Clear the pool
     */
    void clear();

    /**
     * @brief Get pool statistics
     */
    struct PoolStats {
        size_t total_allocated = 0;
        size_t currently_allocated = 0;
        size_t pool_size = 0;
        size_t allocations = 0;
        size_t deallocations = 0;
    };

    PoolStats get_stats() const;

private:
    std::vector<Triangle*> pool_;
    std::vector<Triangle*> free_list_;
    mutable std::mutex mutex_;

    // Statistics
    std::atomic<size_t> allocations_{0};
    std::atomic<size_t> deallocations_{0};

    void expand_pool(size_t new_capacity);
};

/**
 * @brief Vectorized geometric operations using SIMD
 */
class SIMDGeometry {
public:
    /**
     * @brief Transform multiple vertices with a matrix (SIMD optimized)
     * @param vertices Input vertices
     * @param matrix Transformation matrix
     * @param output_vertices Output vertices
     */
    static void transform_vertices_simd(const std::vector<Point3D>& vertices,
                                        const Matrix3x3& matrix,
                                        std::vector<Point3D>& output_vertices);

    /**
     * @brief Calculate multiple triangle areas (SIMD optimized)
     * @param triangles Input triangles
     * @param areas Output areas
     */
    static void calculate_triangle_areas_simd(const std::vector<Triangle>& triangles,
                                              std::vector<double>& areas);

    /**
     * @brief Calculate multiple triangle normals (SIMD optimized)
     * @param triangles Input triangles
     * @param normals Output normals
     */
    static void calculate_triangle_normals_simd(const std::vector<Triangle>& triangles,
                                                std::vector<Vector3D>& normals);

    /**
     * @brief Check if CPU supports SIMD instructions
     */
    static bool has_simd_support();

private:
    static bool simd_supported_;
};

/**
 * @brief Thread-safe work queue for parallel processing
 */
class WorkQueue {
public:
    /**
     * @brief Work item interface
     */
    class WorkItem {
    public:
        virtual ~WorkItem() = default;
        virtual void execute() = 0;
    };

    /**
     * @brief Constructor
     * @param num_threads Number of worker threads
     */
    explicit WorkQueue(size_t num_threads = std::thread::hardware_concurrency());

    /**
     * @brief Destructor
     */
    ~WorkQueue();

    /**
     * @brief Add work item to queue
     * @param work Work item to add
     */
    void add_work(std::unique_ptr<WorkItem> work);

    /**
     * @brief Wait for all work to complete
     */
    void wait_for_completion();

    /**
     * @brief Get number of pending work items
     */
    size_t get_pending_count() const;

private:
    void worker_thread();

    std::vector<std::thread> workers_;
    std::queue<std::unique_ptr<WorkItem>> work_queue_;
    mutable std::mutex queue_mutex_;
    std::condition_variable condition_;
    std::atomic<bool> shutdown_{false};
    std::atomic<size_t> pending_count_{0};
};

/**
 * @brief Parallel mesh processing utilities
 */
class ParallelMeshProcessor {
public:
    /**
     * @brief Processing options
     */
    struct Options {
        size_t num_threads = std::thread::hardware_concurrency();
        size_t chunk_size = 1000;  // Items per work chunk
        bool use_simd = true;
        bool use_memory_pool = true;
        bool enable_progress_reporting = false;

        Options() = default;
    };

    /**
     * @brief Progress callback
     */
    using ProgressCallback = std::function<void(float, const std::string&)>;

    /**
     * @brief Constructor
     * @param options Processing options
     */
    explicit ParallelMeshProcessor(const Options& options = Options());

    /**
     * @brief Process mesh vertices in parallel
     * @param mesh Input mesh
     * @param processor Vertex processing function
     * @param progress_callback Optional progress callback
     */
    void process_vertices_parallel(Mesh& mesh,
                                   std::function<void(Point3D&)> processor,
                                   ProgressCallback progress_callback = nullptr);

    /**
     * @brief Process mesh triangles in parallel
     * @param mesh Input mesh
     * @param processor Triangle processing function
     * @param progress_callback Optional progress callback
     */
    void process_triangles_parallel(Mesh& mesh,
                                    std::function<void(Triangle&)> processor,
                                    ProgressCallback progress_callback = nullptr);

    /**
     * @brief Calculate mesh statistics in parallel
     * @param mesh Input mesh
     * @return Mesh statistics
     */
    struct MeshStats {
        double total_area = 0.0;
        double total_volume = 0.0;
        Point3D center_of_mass;
        BoundingBox bounding_box;
        size_t triangle_count = 0;
        size_t vertex_count = 0;
        double min_triangle_area = std::numeric_limits<double>::max();
        double max_triangle_area = 0.0;
        double avg_triangle_area = 0.0;
    };

    MeshStats calculate_mesh_stats_parallel(const Mesh& mesh);

private:
    Options options_;
    std::unique_ptr<WorkQueue> work_queue_;
    std::unique_ptr<TriangleMemoryPool> memory_pool_;

    // Parallel processing work items
    class VertexProcessorWorkItem : public WorkQueue::WorkItem {
    public:
        VertexProcessorWorkItem(std::vector<Point3D>& vertices, size_t start, size_t end,
                                std::function<void(Point3D&)> processor)
            : vertices_(vertices), start_(start), end_(end), processor_(processor) {}

        void execute() override;

    private:
        std::vector<Point3D>& vertices_;
        size_t start_;
        size_t end_;
        std::function<void(Point3D&)> processor_;
    };

    class TriangleProcessorWorkItem : public WorkQueue::WorkItem {
    public:
        TriangleProcessorWorkItem(std::vector<Triangle>& triangles, size_t start, size_t end,
                                  std::function<void(Triangle&)> processor)
            : triangles_(triangles), start_(start), end_(end), processor_(processor) {}

        void execute() override;

    private:
        std::vector<Triangle>& triangles_;
        size_t start_;
        size_t end_;
        std::function<void(Triangle&)> processor_;
    };
};

/**
 * @brief High-performance bounding volume hierarchy with SIMD
 */
class FastBVH {
public:
    /**
     * @brief Build options
     */
    struct BuildOptions {
        bool use_sah = true;           // Use surface area heuristic
        bool use_simd = true;         // Use SIMD for intersection tests
        size_t max_leaf_size = 8;     // Maximum objects per leaf
        size_t max_depth = 20;        // Maximum tree depth
        double min_split_gain = 0.1;  // Minimum gain for splitting

        BuildOptions() = default;
    };

    /**
     * @brief Build result with diagnostics
     */
    struct BuildResult {
        bool success = false;
        std::string error_message;
        double build_time_ms = 0.0;
        size_t nodes_created = 0;
        size_t tree_depth = 0;
        double sah_score = 0.0;  // Surface area heuristic score
    };

    /**
     * @brief Constructor
     * @param options Build options
     */
    explicit FastBVH(const BuildOptions& options = BuildOptions());

    /**
     * @brief Build BVH from triangles
     * @param triangles Input triangles
     * @return Build result
     */
    BuildResult build(const std::vector<Triangle>& triangles);

    /**
     * @brief Ray-BVH intersection (SIMD optimized)
     * @param ray Input ray
     * @param max_distance Maximum intersection distance
     * @return Closest intersection or nullptr
     */
    const Triangle* ray_intersect(const Ray& ray, double max_distance = std::numeric_limits<double>::max()) const;

    /**
     * @brief Sphere-BVH intersection
     * @param sphere Input sphere
     * @return True if sphere intersects any triangle
     */
    bool sphere_intersect(const Sphere& sphere) const;

    /**
     * @brief Clear BVH
     */
    void clear();

    /**
     * @brief Get BVH statistics
     */
    struct Stats {
        size_t node_count = 0;
        size_t leaf_count = 0;
        size_t triangle_count = 0;
        size_t max_depth = 0;
        double average_depth = 0.0;
        double memory_usage_mb = 0.0;
    };

    Stats get_stats() const;

private:
    struct Node {
        BoundingBox bounds;
        std::vector<Triangle> triangles;  // Only for leaf nodes
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
        size_t depth = 0;

        bool is_leaf() const { return !left && !right; }
    };

    BuildOptions options_;
    std::unique_ptr<Node> root_;
    std::vector<Triangle> triangles_;  // Owned triangle data

    // SIMD acceleration structures
    std::vector<float> simd_bounds_min_x_;
    std::vector<float> simd_bounds_min_y_;
    std::vector<float> simd_bounds_min_z_;
    std::vector<float> simd_bounds_max_x_;
    std::vector<float> simd_bounds_max_y_;
    std::vector<float> simd_bounds_max_z_;

    // Internal methods
    std::unique_ptr<Node> build_recursive(const std::vector<Triangle>& triangles,
                                          size_t start, size_t end, size_t depth);
    double calculate_sah(const BoundingBox& bounds, size_t triangle_count) const;
    BoundingBox calculate_bounds(const std::vector<Triangle>& triangles,
                                size_t start, size_t end) const;
    bool ray_intersect_node(const Node* node, const Ray& ray, double max_distance,
                             const Triangle*& closest_triangle, double& closest_distance) const;
    void update_simd_structures();
    size_t count_nodes(const Node* node) const;
    size_t calculate_max_depth(const Node* node) const;
    void calculate_depth_stats(const Node* node, size_t current_depth,
                                std::vector<size_t>& depth_counts) const;
};

/**
 * @brief High-performance mesh utilities
 */
class FastMeshUtils {
public:
    /**
     * @brief Calculate mesh convex hull (QuickHull algorithm)
     * @param points Input points
     * @return Convex hull triangles
     */
    static std::vector<Triangle> convex_hull(const std::vector<Point3D>& points);

    /**
     * @brief Simplify mesh using edge collapse (Quadric Error Metrics)
     * @param mesh Input mesh
     * @param target_count Target triangle count
     * @param max_error Maximum allowed error
     * @return Simplified mesh
     */
    static Mesh simplify_mesh(const Mesh& mesh, size_t target_count, double max_error = 0.1);

    /**
     * @brief Smooth mesh using Laplacian smoothing
     * @param mesh Input mesh
     * @param iterations Number of smoothing iterations
     * @param factor Smoothing factor (0.0 = no smoothing, 1.0 = maximum smoothing)
     * @return Smoothed mesh
     */
    static Mesh smooth_mesh(const Mesh& mesh, int iterations = 3, double factor = 0.5);

    /**
     * @brief Remesh with uniform edge length
     * @param mesh Input mesh
     * @param target_length Target edge length
     * @return Remeshed mesh
     */
    static Mesh remesh_uniform(const Mesh& mesh, double target_length);

    /**
     * @brief Calculate mesh curvature
     * @param mesh Input mesh
     * @return Vertex curvature values
     */
    static std::vector<double> calculate_curvature(const Mesh& mesh);

    /**
     * @brief Detect mesh features (edges, corners)
     * @param mesh Input mesh
     * @param angle_threshold Feature angle threshold in degrees
     * @return Feature edges (pairs of vertex indices)
     */
    static std::vector<std::pair<size_t, size_t>> detect_features(const Mesh& mesh, double angle_threshold = 30.0);

private:
    // Convex hull helpers
    static Point3D find_furthest_point(const std::vector<Point3D>& points, const Point3D& direction);
    static std::vector<Point3D> find_initial_tetrahedron(const std::vector<Point3D>& points);
    static void quickhull_recursive(const std::vector<Point3D>& points,
                                   const std::vector<Point3D>& hull_facet,
                                   std::vector<Triangle>& hull_triangles);

    // Mesh simplification helpers
    struct Quadric {
        double a11, a12, a13, a14;
        double a22, a23, a24;
        double a33, a34;
        double a44;

        Quadric();
        void add(const Quadric& other);
        double evaluate(const Point3D& point) const;
        Point3D minimize() const;
    };

    static void compute_edge_quadrics(const Mesh& mesh, std::vector<Quadric>& quadrics);
    static double calculate_collapse_error(const Quadric& q1, const Quadric& q2,
                                           const Point3D& target);
};

} // namespace geometry
} // namespace turbo_snail