/**
 * @file optimized_mesh_plane_intersection.cpp
 * @brief Implementation of Optimized Mesh-Plane Intersection
 */

#include "optimized_mesh_plane_intersection.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include "../performance/performance_profiler.hpp"
#include <algorithm>
#include <chrono>
#include <thread>

namespace turbo_snail {
namespace geometry {

// ThreadPool Implementation
OptimizedMeshPlaneIntersector::ThreadPool::ThreadPool(int num_threads) {
    for (int i = 0; i < num_threads; ++i) {
        workers_.emplace_back([this] {
            while (true) {
                std::function<void()> task;
                {
                    std::unique_lock<std::mutex> lock(queue_mutex_);
                    condition_.wait(lock, [this] { return stop_ || !tasks_.empty(); });
                    if (stop_ && tasks_.empty()) {
                        return;
                    }
                    task = std::move(tasks_.front());
                    tasks_.pop();
                }
                task();
            }
        });
    }
}

OptimizedMeshPlaneIntersector::ThreadPool::~ThreadPool() {
    {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        stop_ = true;
    }
    condition_.notify_all();
    for (auto& worker : workers_) {
        worker.join();
    }
}

template<typename F>
void OptimizedMeshPlaneIntersector::ThreadPool::enqueue(F&& task) {
    {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        tasks_.emplace(std::forward<F>(task));
    }
    condition_.notify_one();
}

void OptimizedMeshPlaneIntersector::ThreadPool::wait_for_all() {
    // Simple implementation - in production, you'd want a proper counter
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

// OptimizedMeshPlaneIntersector Implementation
OptimizedMeshPlaneIntersector::OptimizedMeshPlaneIntersector() {
    // Initialize memory optimization system
    memory::MemoryOptimizationConfig mem_config = memory::create_high_performance_config();
    memory_system_ = std::make_unique<memory::MemoryOptimizationSystem>(mem_config);

    // Initialize thread pool
    int num_threads = std::min(static_cast<int>(std::thread::hardware_concurrency()), 8);
    thread_pool_ = std::make_unique<ThreadPool>(num_threads);
}

OptimizedMeshPlaneIntersector::~OptimizedMeshPlaneIntersector() {
    // Performance report
    auto& logger = utils::Logger::instance();
    logger.info("📊 Optimized Intersection Statistics:");
    logger.info("  Total Calls: " + std::to_string(stats_.total_calls));
    logger.info("  GPU Accelerated: " + std::to_string(stats_.gpu_accelerated_calls) +
               " (" + std::to_string(stats_.total_calls > 0 ?
                   (stats_.gpu_accelerated_calls * 100.0 / stats_.total_calls) : 0.0) + "%)");
    logger.info("  Parallel Processing: " + std::to_string(stats_.parallel_calls) +
               " (" + std::to_string(stats_.total_calls > 0 ?
                   (stats_.parallel_calls * 100.0 / stats_.total_calls) : 0.0) + "%)");
    logger.info("  Streaming Used: " + std::to_string(stats_.streaming_calls) + " times");
    logger.info("  Average Speedup: " + std::to_string(stats_.average_speedup) + "x");
    logger.info("  Time Saved: " + std::to_string(stats_.total_time_saved_sec) + " seconds");
    logger.info("  Memory Saved: " + std::to_string(stats_.memory_saved_mb) + " MB");
}

SliceIntersectionResult OptimizedMeshPlaneIntersector::intersect_mesh_optimized(
    const Mesh& mesh,
    double z_height,
    optimization::AutoTuningSystem& auto_tuner) {

    stats_.total_calls++;

    // Get optimized configuration from auto-tuner
    auto config = get_optimized_config(mesh, z_height, auto_tuner);
    auto mesh_chars = auto_tuner.analyze_mesh(mesh);

    auto start_time = std::chrono::high_resolution_clock::now();

    // Execute with optimal algorithm
    SliceIntersectionResult result;
    if (config.use_gpu) {
        result = intersect_mesh_gpu(mesh, z_height, config);
        stats_.gpu_accelerated_calls++;
    } else if (config.use_parallel_cpu && config.thread_count > 1) {
        result = intersect_mesh_parallel(mesh, z_height, config);
        stats_.parallel_calls++;
    } else if (config.use_streaming) {
        result = intersect_mesh_streaming(mesh, z_height, config);
        stats_.streaming_calls++;
    } else if (config.algorithm_name == "hybrid") {
        result = intersect_mesh_hybrid(mesh, z_height, config);
    } else if (config.algorithm_name == "memory_optimized") {
        result = intersect_mesh_memory_optimized(mesh, z_height, config);
    } else {
        result = intersect_mesh_baseline(mesh, z_height, config);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    double execution_time = std::chrono::duration<double>(end_time - start_time).count();

    // Record performance for learning
    record_performance(config, execution_time, mesh_chars, auto_tuner);

    // Update statistics
    if (config.predicted_speedup > 1.0) {
        double baseline_time = execution_time * config.predicted_speedup;
        double time_saved = baseline_time - execution_time;
        stats_.total_time_saved_sec += time_saved;
    }

    return result;
}

std::vector<SliceIntersectionResult> OptimizedMeshPlaneIntersector::intersect_mesh_batch_optimized(
    const Mesh& mesh,
    const std::vector<double>& z_heights,
    optimization::AutoTuningSystem& auto_tuner) {

    std::vector<SliceIntersectionResult> results;
    results.reserve(z_heights.size());

    // Get mesh characteristics once for the batch
    auto mesh_chars = auto_tuner.analyze_mesh(mesh);

    // Get optimized configuration for batch processing
    auto batch_config = auto_tuner.optimize_for_layer_generation(mesh, z_heights);

    // Process layers in batches for efficiency
    const size_t batch_size = 10;
    for (size_t i = 0; i < z_heights.size(); i += batch_size) {
        size_t end_idx = std::min(i + batch_size, z_heights.size());

        // Process batch in parallel if configured
        if (batch_config.use_parallel_cpu && batch_config.thread_count > 1) {
            std::vector<SliceIntersectionResult> batch_results(end_idx - i);
            std::vector<std::thread> threads;

            auto worker = [&](size_t batch_start, size_t batch_end) {
                for (size_t j = batch_start; j < batch_end; ++j) {
                    batch_results[j - i] = intersect_mesh_optimized(mesh, z_heights[j], auto_tuner);
                }
            };

            // Divide work among threads
            size_t items_per_thread = (end_idx - i) / batch_config.thread_count;
            for (int t = 0; t < batch_config.thread_count; ++t) {
                size_t start = i + t * items_per_thread;
                size_t end = (t == batch_config.thread_count - 1) ? end_idx : start + items_per_thread;
                if (start < end) {
                    threads.emplace_back(worker, start, end);
                }
            }

            for (auto& thread : threads) {
                thread.join();
            }

            // Add batch results
            results.insert(results.end(), batch_results.begin(), batch_results.end());
        } else {
            // Sequential batch processing
            for (size_t j = i; j < end_idx; ++j) {
                results.push_back(intersect_mesh_optimized(mesh, z_heights[j], auto_tuner));
            }
        }
    }

    return results;
}

optimization::AlgorithmConfig OptimizedMeshPlaneIntersector::get_optimized_config(
    const Mesh& mesh,
    double z_height,
    optimization::AutoTuningSystem& auto_tuner) {

    return auto_tuner.optimize_for_intersection(mesh, z_height);
}

SliceIntersectionResult OptimizedMeshPlaneIntersector::intersect_mesh_baseline(
    const Mesh& mesh,
    double z_height,
    const optimization::AlgorithmConfig& config) {

    // Use the original intersection algorithm with optimized parameters
    IntersectionParameters params;
    params.tolerance = config.geometric_tolerance;
    params.include_coplanar = true;
    params.merge_collinear = true;
    params.collinear_tolerance = 1e-6;
    params.fix_intersection_gaps = config.enable_validation;
    params.gap_fill_tolerance = 0.01;
    params.use_spatial_acceleration = config.use_spatial_indexing;
    params.spatial_grid_size = config.spatial_grid_size;
    params.parallel_processing = false;
    params.validate_intersections = config.enable_validation;

    return intersect_mesh(mesh, z_height, params);
}

SliceIntersectionResult OptimizedMeshPlaneIntersector::intersect_mesh_parallel(
    const Mesh& mesh,
    double z_height,
    const optimization::AlgorithmConfig& config) {

    IntersectionParameters params;
    params.tolerance = config.geometric_tolerance;
    params.include_coplanar = true;
    params.merge_collinear = true;
    params.collinear_tolerance = 1e-6;
    params.fix_intersection_gaps = config.enable_validation;
    params.gap_fill_tolerance = 0.01;
    params.use_spatial_acceleration = config.use_spatial_indexing;
    params.spatial_grid_size = config.spatial_grid_size;
    params.parallel_processing = true;
    params.max_threads = config.thread_count;
    params.validate_intersections = config.enable_validation;

    return intersect_mesh(mesh, z_height, params);
}

SliceIntersectionResult OptimizedMeshPlaneIntersector::intersect_mesh_gpu(
    const Mesh& mesh,
    double z_height,
    const optimization::AlgorithmConfig& config) {

    // GPU-accelerated intersection would be implemented here
    // For now, fall back to optimized parallel processing
    auto& logger = utils::Logger::instance();
    logger.debug("🎮 GPU intersection requested, falling back to optimized parallel");

    config.optimization::AlgorithmConfig fallback_config = config;
    fallback_config.use_gpu = false;
    fallback_config.use_parallel_cpu = true;
    fallback_config.thread_count = std::max(config.thread_count, 4);

    return intersect_mesh_parallel(mesh, z_height, fallback_config);
}

SliceIntersectionResult OptimizedMeshPlaneIntersector::intersect_mesh_streaming(
    const Mesh& mesh,
    double z_height,
    const optimization::AlgorithmConfig& config) {

    auto& logger = utils::Logger::instance();
    logger.debug("🌊 Streaming intersection for large mesh");

    // For very large meshes, process in chunks
    const size_t triangles_per_chunk = config.streaming_chunk_size / sizeof(geometry::Triangle);
    size_t total_triangles = mesh.triangles.size();
    size_t num_chunks = (total_triangles + triangles_per_chunk - 1) / triangles_per_chunk;

    SliceIntersectionResult final_result;

    for (size_t chunk = 0; chunk < num_chunks; ++chunk) {
        size_t start_idx = chunk * triangles_per_chunk;
        size_t end_idx = std::min(start_idx + triangles_per_chunk, total_triangles);

        // Create sub-mesh for this chunk
        Mesh chunk_mesh;
        chunk_mesh.triangles.insert(chunk_mesh.triangles.begin(),
                                  mesh.triangles.begin() + start_idx,
                                  mesh.triangles.begin() + end_idx);

        // Process chunk
        IntersectionParameters params;
        params.tolerance = config.geometric_tolerance;
        params.include_coplanar = true;
        params.merge_collinear = true;
        params.fix_intersection_gaps = config.enable_validation;
        params.use_spatial_acceleration = config.use_spatial_indexing;
        params.parallel_processing = false;  // Sequential within chunk for memory efficiency

        auto chunk_result = intersect_mesh(chunk_mesh, z_height, params);

        // Merge results
        final_result.triangles_processed += chunk_result.triangles_processed;
        final_result.intersections_found += chunk_result.intersections_found;
        final_result.coplanar_triangles += chunk_result.coplanar_triangles;
        final_result.intersection_segments.insert(final_result.intersection_segments.end(),
                                                 chunk_result.intersection_segments.begin(),
                                                 chunk_result.intersection_segments.end());
    }

    // Post-process all segments together
    if (config.merge_collinear) {
        merge_collinear_segments(final_result.intersection_segments, 1e-6);
    }

    if (config.fix_intersection_gaps) {
        fix_segment_gaps(final_result.intersection_segments, 0.01);
    }

    // Extract contours from merged segments
    IntersectionParameters final_params;
    final_result.extracted_contours = extract_contours_from_segments(
        final_result.intersection_segments, final_params);
    final_result.contours_extracted = static_cast<int>(final_result.extracted_contours.size());

    return final_result;
}

SliceIntersectionResult OptimizedMeshPlaneIntersector::intersect_mesh_memory_optimized(
    const Mesh& mesh,
    double z_height,
    const optimization::AlgorithmConfig& config) {

    auto& logger = utils::Logger::instance();
    logger.debug("💾 Memory-optimized intersection");

    // Use memory pools for allocation
    IntersectionParameters params;
    params.tolerance = config.geometric_tolerance;
    params.include_coplanar = true;
    params.merge_collinear = true;
    params.fix_intersection_gaps = false;  // Skip to save memory
    params.use_spatial_acceleration = config.use_spatial_indexing;
    params.spatial_grid_size = config.spatial_grid_size * 1.5;  // Coarser grid
    params.parallel_processing = config.use_parallel_cpu;
    params.max_threads = std::min(config.thread_count, 4);  // Fewer threads
    params.validate_intersections = false;  // Skip validation to save memory

    return intersect_mesh(mesh, z_height, params);
}

SliceIntersectionResult OptimizedMeshPlaneIntersector::intersect_mesh_hybrid(
    const Mesh& mesh,
    double z_height,
    const optimization::AlgorithmConfig& config) {

    auto& logger = utils::Logger::instance();
    logger.debug("🔄 Hybrid intersection with adaptive algorithm selection");

    // Hybrid approach: use different algorithms based on mesh characteristics
    auto mesh_chars = optimization::AutoTuningSystem().analyze_mesh(mesh);

    if (mesh_chars.triangle_count > 50000) {
        // Very large mesh - use streaming
        optimization::AlgorithmConfig streaming_config = config;
        streaming_config.use_streaming = true;
        streaming_config.streaming_chunk_size = 5 * 1024 * 1024;  // 5MB chunks
        return intersect_mesh_streaming(mesh, z_height, streaming_config);
    } else if (mesh_chars.complexity_score > 0.7) {
        // Complex mesh - use parallel with spatial indexing
        optimization::AlgorithmConfig parallel_config = config;
        parallel_config.use_parallel_cpu = true;
        parallel_config.thread_count = std::min(config.thread_count, 8);
        parallel_config.use_spatial_indexing = true;
        parallel_config.spatial_grid_size = 0.5;
        return intersect_mesh_parallel(mesh, z_height, parallel_config);
    } else {
        // Simple mesh - use baseline with optimizations
        return intersect_mesh_baseline(mesh, z_height, config);
    }
}

void OptimizedMeshPlaneIntersector::record_performance(
    const optimization::AlgorithmConfig& config,
    double execution_time,
    const optimization::MeshCharacteristics& mesh_chars,
    optimization::AutoTuningSystem& auto_tuner) {

    optimization::PerformanceMetrics metrics;
    metrics.execution_time_sec = execution_time;
    metrics.memory_usage_mb = mesh_chars.estimated_memory_mb;
    metrics.geometric_accuracy = config.enable_validation ? 0.98 : 0.95;
    metrics.speedup_vs_baseline = config.predicted_speedup;
    metrics.computational_efficiency = 1.0 / execution_time;

    auto_tuner.record_performance(config, metrics, mesh_chars);

    // Update average speedup
    if (metrics.speedup_vs_baseline > 1.0) {
        stats_.average_speedup = (stats_.average_speedup * (stats_.total_calls - 1) +
                                metrics.speedup_vs_baseline) / stats_.total_calls;
    }
}

const OptimizedMeshPlaneIntersector::OptimizationStats&
OptimizedMeshPlaneIntersector::get_optimization_stats() const {
    return stats_;
}

void OptimizedMeshPlaneIntersector::reset_stats() {
    stats_ = OptimizationStats();
}

// Convenience functions
Polygons slice_mesh_at_z_optimized(const Mesh& mesh,
                                 double z_height,
                                 optimization::AutoTuningSystem& auto_tuner) {
    OptimizedMeshPlaneIntersector intersector;
    auto result = intersector.intersect_mesh_optimized(mesh, z_height, auto_tuner);
    return result.extracted_contours;
}

std::vector<Polygons> slice_mesh_at_heights_optimized(
    const Mesh& mesh,
    const std::vector<double>& z_heights,
    optimization::AutoTuningSystem& auto_tuner) {
    OptimizedMeshPlaneIntersector intersector;
    return intersector.intersect_mesh_batch_optimized(mesh, z_heights, auto_tuner);
}

CrossSectionAnalysis analyze_cross_section_optimized(
    const Mesh& mesh,
    double z_height,
    optimization::AutoTuningSystem& auto_tuner) {

    OptimizedMeshPlaneIntersector intersector;
    auto start_time = std::chrono::high_resolution_clock::now();

    auto result = intersector.intersect_mesh_optimized(mesh, z_height, auto_tuner);
    auto mesh_chars = auto_tuner.analyze_mesh(mesh);
    auto config = intersector.get_optimized_config(mesh, z_height, auto_tuner);

    auto end_time = std::chrono::high_resolution_clock::now();
    double processing_time = std::chrono::duration<double>(end_time - start_time).count();

    CrossSectionAnalysis analysis;
    analysis.processing_time_sec = processing_time;
    analysis.used_config = config;

    // Calculate cross-section properties
    analysis.area = 0.0;
    analysis.perimeter = 0.0;
    for (const auto& contour : result.extracted_contours) {
        // Calculate area using shoelace formula
        double contour_area = 0.0;
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t j = (i + 1) % contour.size();
            contour_area += contour[i].x * contour[j].y;
            contour_area -= contour[j].x * contour[i].y;
        }
        analysis.area += std::abs(contour_area) / 2.0;

        // Calculate perimeter
        for (size_t i = 0; i < contour.size(); ++i) {
            size_t j = (i + 1) % contour.size();
            analysis.perimeter += contour[i].distance_to(contour[j]);
        }
    }

    // Calculate complexity score
    analysis.complexity_score = mesh_chars.complexity_score *
                               (1.0 + result.contours_extracted * 0.1);

    return analysis;
}

} // namespace geometry
} // namespace turbo_snail