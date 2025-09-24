/**
 * @file optimized_mesh_plane_intersection.hpp
 * @brief Optimized Mesh-Plane Intersection with Auto-Tuning Integration
 *
 * This enhanced version of the mesh-plane intersection algorithm integrates
 * with the auto-tuning system to dynamically select optimal algorithms
 * and parameters based on hardware capabilities and mesh characteristics.
 */

#ifndef OPTIMIZED_MESH_PLANE_INTERSECTION_HPP
#define OPTIMIZED_MESH_PLANE_INTERSECTION_HPP

#include "mesh_plane_intersection.hpp"
#include "../optimization/auto_tuning_system.hpp"
#include "../memory/memory_optimization_system.hpp"
#include <memory>

namespace turbo_snail {
namespace geometry {

/**
 * @brief Optimized mesh-plane intersection with auto-tuning
 */
class OptimizedMeshPlaneIntersector : public MeshPlaneIntersector {
public:
    /**
     * @brief Constructor with auto-tuning integration
     */
    OptimizedMeshPlaneIntersector();

    /**
     * @brief Destructor
     */
    ~OptimizedMeshPlaneIntersector();

    /**
     * @brief Optimized mesh intersection with auto-tuning
     * @param mesh Input mesh to slice
     * @param z_height Z coordinate of cutting plane
     * @param auto_tuner Auto-tuning system for optimization
     * @return Optimized intersection result
     */
    SliceIntersectionResult intersect_mesh_optimized(const Mesh& mesh,
                                                   double z_height,
                                                   optimization::AutoTuningSystem& auto_tuner);

    /**
     * @brief Batch optimized mesh intersection for multiple layers
     * @param mesh Input mesh to slice
     * @param z_heights Vector of Z coordinates to slice at
     * @param auto_tuner Auto-tuning system for optimization
     * @return Vector of intersection results (one per slice)
     */
    std::vector<SliceIntersectionResult> intersect_mesh_batch_optimized(
        const Mesh& mesh,
        const std::vector<double>& z_heights,
        optimization::AutoTuningSystem& auto_tuner);

    /**
     * @brief Get optimization statistics
     */
    struct OptimizationStats {
        size_t total_calls = 0;
        size_t gpu_accelerated_calls = 0;
        size_t parallel_calls = 0;
        size_t streaming_calls = 0;
        double average_speedup = 1.0;
        double total_time_saved_sec = 0.0;
        double memory_saved_mb = 0.0;

        OptimizationStats() = default;
    };

    const OptimizationStats& get_optimization_stats() const;

    /**
     * @brief Reset optimization statistics
     */
    void reset_stats();

private:
    // Core optimization components
    std::unique_ptr<memory::MemoryOptimizationSystem> memory_system_;
    OptimizationStats stats_;

    // Algorithm selection and configuration
    optimization::AlgorithmConfig get_optimized_config(
        const Mesh& mesh,
        double z_height,
        optimization::AutoTuningSystem& auto_tuner);

    // Optimized intersection implementations
    SliceIntersectionResult intersect_mesh_baseline(const Mesh& mesh,
                                                   double z_height,
                                                   const optimization::AlgorithmConfig& config);

    SliceIntersectionResult intersect_mesh_parallel(const Mesh& mesh,
                                                   double z_height,
                                                   const optimization::AlgorithmConfig& config);

    SliceIntersectionResult intersect_mesh_gpu(const Mesh& mesh,
                                              double z_height,
                                              const optimization::AlgorithmConfig& config);

    SliceIntersectionResult intersect_mesh_streaming(const Mesh& mesh,
                                                     double z_height,
                                                     const optimization::AlgorithmConfig& config);

    // Memory-optimized implementations
    SliceIntersectionResult intersect_mesh_memory_optimized(const Mesh& mesh,
                                                           double z_height,
                                                           const optimization::AlgorithmConfig& config);

    // Hybrid approaches
    SliceIntersectionResult intersect_mesh_hybrid(const Mesh& mesh,
                                                double z_height,
                                                const optimization::AlgorithmConfig& config);

    // Performance monitoring
    void record_performance(const optimization::AlgorithmConfig& config,
                           double execution_time,
                           const optimization::MeshCharacteristics& mesh_chars,
                           optimization::AutoTuningSystem& auto_tuner);

    // Thread pool for parallel processing
    class ThreadPool {
    public:
        explicit ThreadPool(int num_threads);
        ~ThreadPool();

        template<typename F>
        void enqueue(F&& task);

        void wait_for_all();

    private:
        std::vector<std::thread> workers_;
        std::queue<std::function<void()>> tasks_;
        std::mutex queue_mutex_;
        std::condition_variable condition_;
        std::atomic<bool> stop_{false};
    };

    std::unique_ptr<ThreadPool> thread_pool_;
};

/**
 * @brief High-level convenience functions with auto-tuning
 */

/**
 * @brief Optimized mesh slicing at Z height with auto-tuning
 */
Polygons slice_mesh_at_z_optimized(const Mesh& mesh,
                                 double z_height,
                                 optimization::AutoTuningSystem& auto_tuner);

/**
 * @brief Batch optimized mesh slicing with auto-tuning
 */
std::vector<Polygons> slice_mesh_at_heights_optimized(
    const Mesh& mesh,
    const std::vector<double>& z_heights,
    optimization::AutoTuningSystem& auto_tuner);

/**
 * @brief Auto-tuned cross-section analysis
 */
struct CrossSectionAnalysis {
    double area = 0.0;
    double perimeter = 0.0;
    double complexity_score = 0.0;
    double processing_time_sec = 0.0;
    optimization::AlgorithmConfig used_config;
};

CrossSectionAnalysis analyze_cross_section_optimized(
    const Mesh& mesh,
    double z_height,
    optimization::AutoTuningSystem& auto_tuner);

} // namespace geometry
} // namespace turbo_snail

#endif // OPTIMIZED_MESH_PLANE_INTERSECTION_HPP