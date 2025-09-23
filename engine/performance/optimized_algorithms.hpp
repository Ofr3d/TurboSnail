/**
 * @file optimized_algorithms.hpp
 * @brief High-performance implementations of critical slicing algorithms
 *
 * Provides optimized versions of mesh intersection, BVH operations, and G-code generation
 * with SIMD acceleration, multithreading, and algorithmic improvements.
 */

#pragma once

#include "../performance/performance_profiler.hpp"
#include "../geometry/geometry_types.hpp"
#include "../performance/geometric_memory_pools.hpp"
#include "../performance/mesh_cache_system.hpp"
#include <vector>
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <future>
#include <algorithm>
#include <immintrin.h> // For SIMD intrinsics

namespace turbo_snail {
namespace performance {

/**
 * @brief SIMD-accelerated triangle-plane intersection
 */
class OptimizedTriangleIntersector {
public:
    /**
     * @brief Intersection result with SIMD optimization
     */
    struct SIMDIntersectionResult {
        __m256d x_coords;  // X coordinates of intersection points (4 at once)
        __m256d y_coords;  // Y coordinates of intersection points (4 at once)
        __m256d z_coords;  // Z coordinates (all same for plane intersection)
        __m256i triangle_ids;  // Triangle indices
        __m256i entry_flags;  // Entry/exit flags
        int valid_count;  // Number of valid intersections (0-4)
    };

    /**
     * @brief Batch intersection using SIMD
     * @param triangles Array of 4 triangles (aligned to 32-byte boundary)
     * @param plane_z Z coordinate of intersection plane
     * @param plane_normal Normal vector of plane
     * @return SIMD intersection result
     */
    static SIMDIntersectionResult intersect_4_triangles_simd(
        const geometry::Triangle* triangles,
        double plane_z,
        const geometry::Point3D& plane_normal);

    /**
     * @brief Convert SIMD result to standard format
     */
    static std::vector<geometry::Point2D> convert_simd_result(
        const SIMDIntersectionResult& simd_result);

    /**
     * @brief Batch process triangles for maximum SIMD throughput
     */
    static std::vector<geometry::Point2D> intersect_mesh_simd(
        const geometry::Mesh& mesh,
        double plane_z,
        const geometry::Point3D& plane_normal = {0, 0, 1});

    /**
     * @brief Multithreaded SIMD intersection
     */
    static std::vector<geometry::Point2D> intersect_mesh_parallel_simd(
        const geometry::Mesh& mesh,
        double plane_z,
        int thread_count = 0);

private:
    static constexpr int SIMD_WIDTH = 4;  // AVX2 processes 4 doubles at once
    static bool is_simd_available();
    static geometry::Triangle* align_triangles_for_simd(const std::vector<geometry::Triangle>& triangles);
};

/**
 * @brief Optimized BVH with cache-friendly layout
 */
class OptimizedBVH {
public:
    /**
     * @brief Cache-optimized BVH node
     */
    struct alignas(32) OptimizedBVHNode {
        geometry::BoundingBox bounds;      // 24 bytes
        union {
            uint32_t left_child;          // Left child index (if not leaf)
            uint32_t triangle_start;      // Start index (if leaf)
        };
        union {
            uint32_t right_child;         // Right child index (if not leaf)
            uint32_t triangle_count;      // Triangle count (if leaf)
        };
        uint32_t parent;                  // Parent index for traversal
        uint8_t is_leaf;                  // Leaf flag
        uint8_t pad[7];                   // Padding to 32 bytes
    };

    /**
     * @brief Build optimized BVH using SAH (Surface Area Heuristic)
     */
    static std::unique_ptr<OptimizedBVHNode[]> build_optimized_bvh(
        const std::vector<geometry::Triangle>& triangles);

    /**
     * @brief Ray casting with optimized traversal
     */
    static bool cast_ray_optimized(
        const OptimizedBVHNode* nodes,
        const geometry::Point3D& ray_origin,
        const geometry::Point3D& ray_direction,
        const std::vector<geometry::Triangle>& triangles,
        geometry::Point3D& hit_point,
        geometry::Point3D& hit_normal);

    /**
     * @brief Frustum culling for view optimization
     */
    static std::vector<size_t> cull_frustum_optimized(
        const OptimizedBVHNode* nodes,
        const geometry::Frustum& frustum,
        const std::vector<geometry::Triangle>& triangles);

    /**
     * @brief Batch nearest neighbor queries
     */
    static std::vector<std::pair<double, size_t>> find_nearest_neighbors_batch(
        const OptimizedBVHNode* nodes,
        const std::vector<geometry::Point3D>& query_points,
        const std::vector<geometry::Triangle>& triangles,
        double max_distance = std::numeric_limits<double>::max());

private:
    static constexpr int MAX_BVH_DEPTH = 32;
    static constexpr int LEAF_THRESHOLD = 8;

    struct BuildContext {
        std::vector<geometry::Triangle> triangles;
        std::vector<OptimizedBVHNode> nodes;
        std::vector<uint32_t> triangle_indices;
    };

    static uint32_t build_node_recursive(BuildContext& ctx, uint32_t start, uint32_t count, uint32_t parent, int depth);
    static double calculate_sah(const geometry::BoundingBox& bounds, uint32_t left_count, uint32_t right_count);
    static std::pair<uint32_t, uint32_t> find_best_split(BuildContext& ctx, uint32_t start, uint32_t count);
};

/**
 * @brief High-performance polygon operations
 */
class OptimizedPolygonOps {
public:
    /**
     * @brief Union operation using sweep-line algorithm
     */
    static std::vector<std::vector<geometry::Point2D>> union_polygons_optimized(
        const std::vector<std::vector<geometry::Point2D>>& polygons_a,
        const std::vector<std::vector<geometry::Point2D>>& polygons_b);

    /**
     * @brief Difference operation
     */
    static std::vector<std::vector<geometry::Point2D>> difference_polygons_optimized(
        const std::vector<std::vector<geometry::Point2D>>& polygons_a,
        const std::vector<std::vector<geometry::Point2D>>& polygons_b);

    /**
     * @brief Intersection operation
     */
    static std::vector<std::vector<geometry::Point2D>> intersect_polygons_optimized(
        const std::vector<std::vector<geometry::Point2D>>& polygons_a,
        const std::vector<std::vector<geometry::Point2D>>& polygons_b);

    /**
     * @brief Offset polygon (inset/outset) with adaptive subdivision
     */
    static std::vector<std::vector<geometry::Point2D>> offset_polygon_optimized(
        const std::vector<geometry::Point2D>& polygon,
        double offset_distance,
        int quality_level = 1);

    /**
     * @brief Simplify polygon using Douglas-Peucker with adaptive threshold
     */
    static std::vector<geometry::Point2D> simplify_polygon_adaptive(
        const std::vector<geometry::Point2D>& polygon,
        double max_error = 0.1,
        double min_feature_size = 0.01);

    /**
     * @brief Calculate polygon area using shoelace formula (SIMD optimized)
     */
    static double calculate_polygon_area_simd(const std::vector<geometry::Point2D>& polygon);

    /**
     * @brief Point-in-polygon test using ray casting (optimized)
     */
    static bool point_in_polygon_optimized(
        const geometry::Point2D& point,
        const std::vector<std::vector<geometry::Point2D>>& polygons);

private:
    struct SweepEvent {
        geometry::Point2D point;
        int polygon_id;
        bool is_left_endpoint;
        int edge_id;
    };

    static std::vector<SweepEvent> create_sweep_events(
        const std::vector<std::vector<geometry::Point2D>>& polygons);
    static std::vector<std::vector<geometry::Point2D>> process_sweep_events(
        const std::vector<SweepEvent>& events);
};

/**
 * @brief Optimized G-code generation
 */
class OptimizedGCodeGenerator {
public:
    /**
     * @brief G-code generation configuration
     */
    struct Config {
        double travel_speed = 150.0;         // mm/s
        double print_speed = 50.0;          // mm/s
        double outer_wall_speed = 35.0;     // mm/s
        double inner_wall_speed = 50.0;     // mm/s
        double infill_speed = 60.0;         // mm/s
        double support_speed = 40.0;        // mm/s
        double first_layer_speed = 20.0;    // mm/s
        double z_hop_height = 0.4;          // mm
        double retraction_distance = 1.0;   // mm
        double retraction_speed = 25.0;     // mm/s
        double unretract_extra = 0.0;       // mm
        double wipe_distance = 0.0;         // mm
        double minimum_travel_distance = 3.0; // mm
        bool arc_welding = true;            // Enable arc welding for smooth curves
        double arc_welding_tolerance = 0.05; // mm
        bool pressure_advance = false;      // Pressure advance for better extrusion
        double pressure_advance_factor = 0.04;
    };

    /**
     * @brief Toolpath segment
     */
    struct ToolpathSegment {
        enum class Type {
            EXTRUDE,
            TRAVEL,
            RETRACT,
            DERETRACT,
            WIPE
        };

        Type type;
        geometry::Point3D start_point;
        geometry::Point3D end_point;
        double speed = 0.0;
        double extrusion_amount = 0.0;
        double fan_speed = 0.0;
        double temperature = 0.0;
    };

    /**
     * @brief Generate optimized G-code from toolpaths
     */
    static std::string generate_gcode_optimized(
        const std::vector<ToolpathSegment>& toolpaths,
        const Config& config = Config{});

    /**
     * @brief Optimize toolpaths for minimum travel distance
     */
    static std::vector<ToolpathSegment> optimize_toolpaths_travel(
        const std::vector<ToolpathSegment>& toolpaths);

    /**
     * @brief Apply arc welding to reduce G-code lines
     */
    static std::vector<ToolpathSegment> apply_arc_welding(
        const std::vector<ToolpathSegment>& toolpaths,
        double tolerance = 0.05);

    /**
     * @brief Generate time-optimized G-code with lookahead
     */
    static std::string generate_gcode_with_lookahead(
        const std::vector<ToolpathSegment>& toolpaths,
        const Config& config = Config{},
        int lookahead_distance = 10);

    /**
     * @brief Estimate print time with acceleration modeling
     */
    static double estimate_print_time_advanced(
        const std::vector<ToolpathSegment>& toolpaths,
        const Config& config = Config{});

private:
    struct LookaheadNode {
        geometry::Point3D position;
        double speed;
        double extrusion;
        double max_entry_speed;
        double max_exit_speed;
        double distance;
    };

    static std::vector<LookaheadNode> build_lookahead_graph(
        const std::vector<ToolpathSegment>& toolpaths);
    static void apply_pressure_advance(std::vector<ToolpathSegment>& toolpaths, double factor);
    static std::string generate_segment_gcode(const ToolpathSegment& segment, const Config& config);
};

/**
 * @brief Parallel mesh processor for multi-threaded operations
 */
class ParallelMeshProcessor {
public:
    /**
     * @brief Processing task configuration
     */
    struct TaskConfig {
        int thread_count = 0;                    // 0 = auto-detect
        int batch_size = 1000;                  // Triangles per batch
        bool enable_simd = true;                // Use SIMD when available
        bool enable_memory_pooling = true;      // Use geometric memory pools
        bool enable_caching = true;             // Cache intermediate results
    };

    /**
     * @brief Process mesh in parallel with auto-scaling
     */
    template<typename ResultType>
    static std::vector<ResultType> process_mesh_parallel(
        const geometry::Mesh& mesh,
        std::function<ResultType(const geometry::Triangle&, size_t)> processor,
        const TaskConfig& config = TaskConfig{}) {

        SCOPED_TIMER("ParallelMeshProcessor::process_mesh_parallel");

        if (mesh.triangles.empty()) {
            return {};
        }

        // Determine optimal thread count
        int threads = config.thread_count > 0 ? config.thread_count :
                       std::min(static_cast<int>(std::thread::hardware_concurrency()), 16);

        // Create thread pool
        std::vector<std::future<std::vector<ResultType>>> futures;
        std::vector<std::thread> workers;
        std::mutex work_mutex;
        std::condition_variable work_cv;
        std::atomic<size_t> next_triangle{0};
        std::atomic<bool> done{false};
        std::vector<ResultType> results;

        // Work function
        auto work_function = [&]() {
            std::vector<ResultType> local_results;
            local_results.reserve(config.batch_size);

            while (true) {
                size_t start_idx = next_triangle.fetch_add(config.batch_size);
                if (start_idx >= mesh.triangles.size()) {
                    break;
                }

                size_t end_idx = std::min(start_idx + config.batch_size, mesh.triangles.size());

                // Process batch
                for (size_t i = start_idx; i < end_idx; ++i) {
                    local_results.push_back(processor(mesh.triangles[i], i));
                }
            }

            return local_results;
        };

        // Launch worker threads
        for (int i = 0; i < threads; ++i) {
            futures.push_back(std::async(std::launch::async, work_function));
        }

        // Collect results
        std::vector<std::vector<ResultType>> partial_results;
        for (auto& future : futures) {
            partial_results.push_back(future.get());
        }

        // Flatten results
        for (auto& partial : partial_results) {
            results.insert(results.end(),
                          std::make_move_iterator(partial.begin()),
                          std::make_move_iterator(partial.end()));
        }

        return results;
    }

    /**
     * @brief Parallel mesh slicing with load balancing
     */
    static std::vector<std::vector<geometry::Point2D>> slice_mesh_parallel(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights,
        const TaskConfig& config = TaskConfig{});

    /**
     * @brief Parallel support structure generation
     */
    static std::vector<geometry::Point2D> generate_support_parallel(
        const geometry::Mesh& mesh,
        double threshold_angle = 45.0,
        const TaskConfig& config = TaskConfig{});

private:
    struct WorkBatch {
        size_t start_triangle;
        size_t end_triangle;
        std::vector<double> layer_heights;
    };

    static std::vector<WorkBatch> create_balanced_batches(
        const geometry::Mesh& mesh,
        const std::vector<double>& layer_heights,
        int batch_count);
};

/**
 * @brief Memory-efficient mesh streaming for large models
 */
class MeshStreamer {
public:
    /**
     * @brief Stream configuration
     */
    struct StreamConfig {
        size_t chunk_size = 50000;          // Triangles per chunk
        bool enable_compression = true;      // Compress chunks in memory
        int compression_level = 3;           // Zstd compression level
        size_t max_memory_mb = 512;         // Maximum memory usage
    };

    /**
     * @brief Create streaming mesh from file
     */
    static std::unique_ptr<MeshStreamer> create_from_file(
        const std::string& filename,
        const StreamConfig& config = StreamConfig{});

    /**
     * @brief Create streaming mesh from memory
     */
    static std::unique_ptr<MeshStreamer> create_from_memory(
        const std::vector<geometry::Triangle>& triangles,
        const StreamConfig& config = StreamConfig{});

    /**
     * @brief Get next chunk of triangles
     */
    virtual std::vector<geometry::Triangle> get_next_chunk() = 0;

    /**
     * @brief Check if more chunks available
     */
    virtual bool has_more_chunks() const = 0;

    /**
     * @brief Get total triangle count
     */
    virtual size_t get_total_triangles() const = 0;

    /**
     * @brief Reset stream to beginning
     */
    virtual void reset() = 0;

    virtual ~MeshStreamer() = default;
};

/**
 * @brief GPU-accelerated mesh operations (when available)
 */
class GPUAccelerator {
public:
    /**
     * @brief Check if GPU acceleration is available
     */
    static bool is_gpu_available();

    /**
     * @brief Initialize GPU acceleration
     */
    static bool initialize_gpu();

    /**
     * @brief GPU-accelerated triangle-plane intersection
     */
    static std::vector<geometry::Point2D> intersect_mesh_gpu(
        const geometry::Mesh& mesh,
        double plane_z,
        const geometry::Point3D& plane_normal = {0, 0, 1});

    /**
     * @brief GPU-accelerated BVH construction
     */
    static std::string build_bvh_gpu(const geometry::Mesh& mesh);

    /**
     * @brief GPU-accelerated polygon clipping
     */
    static std::vector<std::vector<geometry::Point2D>> clip_polygons_gpu(
        const std::vector<std::vector<geometry::Point2D>>& polygons,
        const geometry::BoundingBox& clip_box);

    /**
     * @brief Get GPU performance statistics
     */
    struct GPUStats {
        bool gpu_available = false;
        std::string gpu_name;
        size_t gpu_memory_mb = 0;
        double gpu_utilization_percent = 0.0;
        double compute_throughput_gflops = 0.0;
        size_t kernels_executed = 0;
        double total_gpu_time_ms = 0.0;
    };

    static GPUStats get_gpu_stats();

    /**
     * @brief Shutdown GPU acceleration
     */
    static void shutdown_gpu();
};

/**
 * @brief Algorithm performance profiler and optimizer
 */
class AlgorithmOptimizer {
public:
    /**
     * @brief Profile algorithm performance with different configurations
     */
    template<typename Algorithm, typename Result, typename... Args>
    static struct ProfileResult {
        std::string algorithm_name;
        double average_time_ms = 0.0;
        double min_time_ms = std::numeric_limits<double>::max();
        double max_time_ms = 0.0;
        double std_deviation_ms = 0.0;
        size_t iterations = 0;
        Result result;
        std::unordered_map<std::string, double> metrics;
    } profile_algorithm(
        const std::string& algorithm_name,
        Algorithm algorithm,
        int iterations = 10,
        Args&&... args) {

        ProfileResult<Result> profile;
        profile.algorithm_name = algorithm_name;
        profile.iterations = iterations;

        std::vector<double> times;
        times.reserve(iterations);

        for (int i = 0; i < iterations; ++i) {
            auto start = std::chrono::high_resolution_clock::now();
            auto result = algorithm(std::forward<Args>(args)...);
            auto end = std::chrono::high_resolution_clock::now();

            double time_ms = std::chrono::duration_cast<std::chrono::microseconds>(
                end - start).count() / 1000.0;

            times.push_back(time_ms);

            // Keep the result from the last iteration
            if (i == iterations - 1) {
                profile.result = result;
            }
        }

        // Calculate statistics
        profile.average_time_ms = std::accumulate(times.begin(), times.end(), 0.0) / times.size();
        profile.min_time_ms = *std::min_element(times.begin(), times.end());
        profile.max_time_ms = *std::max_element(times.begin(), times.end());

        // Calculate standard deviation
        double variance = 0.0;
        for (double time : times) {
            double diff = time - profile.average_time_ms;
            variance += diff * diff;
        }
        variance /= times.size();
        profile.std_deviation_ms = std::sqrt(variance);

        return profile;
    }

    /**
     * @brief Auto-select best algorithm based on input characteristics
     */
    template<typename AlgorithmFunc>
    static AlgorithmFunc select_best_algorithm(
        const std::vector<std::pair<std::string, AlgorithmFunc>>& algorithms,
        const std::function<double(const AlgorithmFunc&)>& fitness_function) {

        AlgorithmFunc best_algorithm = algorithms[0].second;
        double best_fitness = fitness_function(best_algorithm);

        for (const auto& [name, algorithm] : algorithms) {
            double fitness = fitness_function(algorithm);
            if (fitness > best_fitness) {
                best_fitness = fitness;
                best_algorithm = algorithm;
            }
        }

        return best_algorithm;
    }

    /**
     * @brief Adaptive algorithm selection based on input size
     */
    static std::string select_intersection_algorithm(size_t triangle_count);
    static std::string select_bvh_algorithm(size_t triangle_count, size_t query_count);
    static std::string select_gcode_algorithm(size_t toolpath_segments);
};

} // namespace performance
} // namespace turbo_snail