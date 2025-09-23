/**
 * @file parallel_accelerator.hpp
 * @brief Multi-threaded spatial acceleration construction and traversal
 */

#pragma once

#include "../geometry/geometry_types.hpp"
#include "spatial_accelerator.hpp"
#include "bvh_accelerator.hpp"
#include "octree_accelerator.hpp"
#include "kdtree_accelerator.hpp"
#include "spatial_hash_grid.hpp"
#include "simd_accelerator.hpp"
#include "collision_detection.hpp"
#include <vector>
#include <memory>
#include <future>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <queue>
#include <thread>
#include <functional>

namespace turbo_snail {
namespace performance {

/**
 * @brief Parallel processing parameters
 */
struct ParallelParams {
    size_t num_threads = 0;          // 0 = auto-detect
    size_t task_queue_size = 1000;   // Size of task queue
    bool work_stealing = true;        // Enable work stealing
    size_t chunk_size = 64;          // Size of work chunks
    bool affinity_mask = true;        // Set thread affinity
    bool numa_aware = true;          // NUMA-aware allocation
    double load_balance_threshold = 0.1;  // Load balancing threshold
};

/**
 * @brief Task for parallel execution
 */
struct ParallelTask {
    enum class Type {
        BUILD_BVH,
        BUILD_OCTREE,
        BUILD_KDTREE,
        BUILD_HASH_GRID,
        RAY_CAST,
        NEAREST_NEIGHBOR,
        RADIUS_SEARCH,
        MESH_PROCESSING,
        COLLISION_DETECTION,
        CUSTOM
    };

    Type type;
    std::function<void()> function;
    size_t priority = 0;
    double timestamp = 0.0;

    ParallelTask(Type t, std::function<void()> f, size_t p = 0)
        : type(t), function(f), priority(p) {
        timestamp = std::chrono::duration<double>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    }

    bool operator<(const ParallelTask& other) const {
        return priority < other.priority;
    }
};

/**
 * @brief Thread-safe task queue
 */
class TaskQueue {
public:
    explicit TaskQueue(size_t max_size = 1000);

    void push(const ParallelTask& task);
    bool try_pop(ParallelTask& task);
    bool pop(ParallelTask& task);
    bool empty() const;
    size_t size() const;

private:
    mutable std::mutex mutex_;
    std::condition_variable not_empty_;
    std::condition_variable not_full_;
    std::priority_queue<ParallelTask> queue_;
    size_t max_size_;
};

/**
 * @brief Worker thread for parallel execution
 */
class WorkerThread {
public:
    WorkerThread(size_t thread_id, TaskQueue& task_queue, TaskQueue& steal_queue,
               std::atomic<bool>& shutdown_flag, const ParallelParams& params);

    void run();
    void join();

private:
    size_t thread_id_;
    TaskQueue& task_queue_;
    TaskQueue& steal_queue_;
    std::atomic<bool>& shutdown_flag_;
    ParallelParams params_;
    std::thread thread_;
    std::atomic<size_t> tasks_processed_;
    std::atomic<double> busy_time_;
    std::chrono::high_resolution_clock::time_point last_idle_time_;

    void process_tasks();
    void try_steal_work();
};

/**
 * @brief Parallel execution engine
 */
class ParallelEngine {
public:
    /**
     * @brief Constructor
     */
    explicit ParallelEngine(const ParallelParams& params = ParallelParams{});

    /**
     * @brief Destructor
     */
    ~ParallelEngine();

    /**
     * @brief Submit task for execution
     */
    void submit_task(const ParallelTask& task);

    /**
     * @brief Wait for all tasks to complete
     */
    void wait_for_completion();

    /**
     * @brief Get engine statistics
     */
    struct Stats {
        size_t total_tasks_submitted = 0;
        size_t total_tasks_completed = 0;
        double avg_task_time = 0.0;
        double cpu_utilization = 0.0;
        size_t work_stolen_tasks = 0;
        size_t idle_time = 0;
        size_t active_threads = 0;
    };

    Stats get_statistics() const;

    /**
     * @brief Shutdown engine
     */
    void shutdown();

private:
    ParallelParams params_;
    std::vector<std::unique_ptr<TaskQueue>> task_queues_;
    std::vector<std::unique_ptr<WorkerThread>> workers_;
    std::atomic<bool> shutdown_flag_;
    mutable std::mutex stats_mutex_;
    Stats stats_;

    void initialize_workers();
    void finalize_workers();
};

/**
 * @brief Parallel spatial acceleration system
 */
class ParallelSpatialAccelerator {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param parallel_params Parallel processing parameters
     */
    explicit ParallelSpatialAccelerator(const geometry::Mesh& mesh,
                                       const ParallelParams& parallel_params = ParallelParams{});

    /**
     * @brief Build all acceleration structures in parallel
     */
    void build_all_structures();

    /**
     * @brief Parallel ray casting against multiple acceleration structures
     */
    std::vector<RayIntersection> parallel_ray_cast(
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays
    ) const;

    /**
     * @brief Parallel nearest neighbor search
     */
    std::vector<std::pair<double, size_t>> parallel_nearest_neighbors(
        const std::vector<geometry::Point3D>& points
    ) const;

    /**
     * @brief Parallel radius search
     */
    std::vector<std::vector<size_t>> parallel_radius_search(
        const std::vector<std::pair<geometry::Point3D, double>>& queries
    ) const;

    /**
     * @brief Get parallel performance statistics
     */
    struct ParallelStats {
        double bvh_build_time = 0.0;
        double octree_build_time = 0.0;
        double kdtree_build_time = 0.0;
        double hash_grid_build_time = 0.0;
        double ray_cast_speedup = 0.0;
        double neighbor_search_speedup = 0.0;
        size_t total_parallel_tasks = 0;
        double parallel_efficiency = 0.0;
    };

    ParallelStats get_parallel_stats() const;

private:
    const geometry::Mesh* mesh_;
    ParallelParams parallel_params_;
    std::unique_ptr<ParallelEngine> engine_;

    // Acceleration structures
    std::unique_ptr<BVHAccelerator> bvh_;
    std::unique_ptr<OctreeAccelerator> octree_;
    std::unique_ptr<KDTreeAccelerator> kdtree_;
    std::unique_ptr<SpatialHashGrid> hash_grid_;
    std::unique_ptr<SIMDAccelerator> simd_accel_;

    mutable ParallelStats parallel_stats_;

    /**
     * @brief Build individual structures in parallel
     */
    void parallel_build_bvh();
    void parallel_build_octree();
    void parallel_build_kdtree();
    void parallel_build_hash_grid();

    /**
     * @brief Parallel ray casting implementation
     */
    void parallel_ray_cast_impl(
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays,
        std::vector<RayIntersection>& results,
        size_t start_idx, size_t end_idx
    ) const;

    /**
     * @brief Parallel nearest neighbor implementation
     */
    void parallel_nearest_neighbors_impl(
        const std::vector<geometry::Point3D>& points,
        std::vector<std::pair<double, size_t>>& results,
        size_t start_idx, size_t end_idx
    ) const;
};

/**
 * @brief Batch mesh processing with parallel acceleration
 */
class ParallelMeshProcessor {
public:
    /**
     * @brief Constructor
     * @param meshes Vector of meshes to process
     * @param parallel_params Parallel processing parameters
     */
    explicit ParallelMeshProcessor(
        const std::vector<const geometry::Mesh*>& meshes,
        const ParallelParams& parallel_params = ParallelParams{}
    );

    /**
     * @brief Build acceleration structures for all meshes in parallel
     */
    void build_all_accelerators();

    /**
     * @brief Process ray casting queries across all meshes
     */
    std::vector<std::vector<RayIntersection>> batch_ray_cast(
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays_per_mesh
    ) const;

    /**
     * @brief Find nearest neighbors across all meshes
     */
    std::vector<std::pair<double, std::pair<size_t, size_t>>> find_nearest_across_meshes(
        const geometry::Point3D& point
    ) const;

    /**
     * @brief Get batch processing statistics
     */
    struct BatchStats {
        size_t total_meshes = 0;
        double total_build_time = 0.0;
        double avg_build_time_per_mesh = 0.0;
        double parallel_efficiency = 0.0;
        size_t total_accelerators_built = 0;
    };

    BatchStats get_batch_stats() const;

private:
    std::vector<const geometry::Mesh*> meshes_;
    ParallelParams parallel_params_;
    std::unique_ptr<ParallelEngine> engine_;
    std::vector<std::unique_ptr<ParallelSpatialAccelerator>> mesh_accelerators_;
    mutable BatchStats batch_stats_;

    /**
     * @brief Build individual mesh accelerators
     */
    void build_mesh_accelerator(size_t mesh_idx);
};

/**
 * @brief Parallel collision detection system
 */
class ParallelCollisionDetection {
public:
    /**
     * @brief Constructor
     * @param parallel_params Parallel processing parameters
     */
    explicit ParallelCollisionDetection(
        const ParallelParams& parallel_params = ParallelParams{}
    );

    /**
     * @brief Add collision object
     */
    void add_object(std::shared_ptr<CollisionObject> object);

    /**
     * @brief Update collision detection in parallel
     */
    void parallel_update();

    /**
     * @brief Get all collision pairs
     */
    const std::vector<CollisionPair>& get_collision_pairs() const;

    /**
     * @brief Get parallel collision statistics
     */
    struct ParallelCollisionStats {
        double broad_phase_time = 0.0;
        double narrow_phase_time = 0.0;
        double total_update_time = 0.0;
        size_t total_collision_pairs = 0;
        double parallel_efficiency = 0.0;
        size_t threads_utilized = 0;
    };

    ParallelCollisionStats get_parallel_stats() const;

private:
    std::unique_ptr<CollisionDetectionSystem> collision_system_;
    ParallelParams parallel_params_;
    std::unique_ptr<ParallelEngine> engine_;
    mutable ParallelCollisionStats parallel_stats_;

    /**
     * @brief Parallel broad-phase implementation
     */
    void parallel_broad_phase();

    /**
     * @brief Parallel narrow-phase implementation
     */
    void parallel_narrow_phase(const std::vector<CollisionPair>& broad_phase_pairs);
};

/**
 * @brief SIMD-aware parallel processing
 */
class SIMDParallelAccelerator {
public:
    /**
     * @brief Constructor
     * @param mesh Input mesh
     * @param simd_params SIMD parameters
     * @param parallel_params Parallel processing parameters
     */
    explicit SIMDParallelAccelerator(
        const geometry::Mesh& mesh,
        const SIMDParams& simd_params = SIMDParams{},
        const ParallelParams& parallel_params = ParallelParams{}
    );

    /**
     * @brief High-throughput SIMD + parallel ray casting
     */
    std::vector<RayIntersection> simd_parallel_ray_cast(
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays
    ) const;

    /**
     * @brief Mixed SIMD + parallel processing for complex queries
     */
    std::vector<std::vector<NearestNeighborResult>> hybrid_knn_search(
        const std::vector<std::pair<geometry::Point3D, size_t>>& queries
    ) const;

    /**
     * @brief Get hybrid performance statistics
     */
    struct HybridStats {
        double simd_speedup = 0.0;
        double parallel_speedup = 0.0;
        double hybrid_speedup = 0.0;
        size_t simd_packets_processed = 0;
        size_t parallel_tasks_used = 0;
        double cpu_utilization = 0.0;
        double memory_bandwidth_utilization = 0.0;
    };

    HybridStats get_hybrid_stats() const;

private:
    std::unique_ptr<ParallelSpatialAccelerator> parallel_accel_;
    std::unique_ptr<SIMDBVHAccelerator> simd_bvh_;
    SIMDParams simd_params_;
    ParallelParams parallel_params_;
    mutable HybridStats hybrid_stats_;

    /**
     * @brief Process SIMD ray packets in parallel
     */
    void process_simd_packets(
        const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays,
        std::vector<RayIntersection>& results,
        size_t start_idx, size_t end_idx
    ) const;
};

/**
 * @brief Utility functions for parallel processing
 */
namespace ParallelUtils {
    /**
     * @brief Parallel for loop
     */
    template<typename Function>
    void parallel_for(size_t start, size_t end, size_t chunk_size, Function func,
                     ParallelEngine& engine);

    /**
     * @brief Parallel reduce operation
     */
    template<typename T, typename ReduceFunc>
    T parallel_reduce(const std::vector<T>& data, T initial, ReduceFunc func,
                      ParallelEngine& engine);

    /**
     * @brief Parallel transform operation
     */
    template<typename InputIt, typename OutputIt, typename TransformFunc>
    void parallel_transform(InputIt first, InputIt last, OutputIt result,
                           TransformFunc func, ParallelEngine& engine);

    /**
     * @brief Get optimal thread count for given workload
     */
    size_t get_optimal_thread_count(size_t workload_size, size_t chunk_size = 64);

    /**
     * @brief Load balancing for parallel tasks
     */
    std::vector<std::pair<size_t, size_t>> calculate_work_distribution(
        size_t total_work, size_t num_threads, size_t min_chunk_size = 1
    );
};

} // namespace performance
} // namespace turbo_snail

// Template implementations
#include "parallel_accelerator.tpp"