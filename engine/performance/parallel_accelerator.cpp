/**
 * @file parallel_accelerator.cpp
 * @brief Multi-threaded spatial acceleration construction and traversal implementation
 */

#include "parallel_accelerator.hpp"
#include <algorithm>
#include <numeric>
#include <iostream>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <queue>
#include <future>
#include <chrono>
#include <sstream>

namespace turbo_snail {
namespace performance {

// TaskQueue Implementation
TaskQueue::TaskQueue(size_t max_size) : max_size_(max_size) {}

void TaskQueue::push(const ParallelTask& task) {
    std::unique_lock<std::mutex> lock(mutex_);
    not_full_.wait(lock, [this] { return queue_.size() < max_size_; });
    queue_.push(task);
    not_empty_.notify_one();
}

bool TaskQueue::try_pop(ParallelTask& task) {
    std::unique_lock<std::mutex> lock(mutex_, std::try_to_lock);
    if (!lock || queue_.empty()) {
        return false;
    }
    task = queue_.top();
    queue_.pop();
    not_full_.notify_one();
    return true;
}

bool TaskQueue::pop(ParallelTask& task) {
    std::unique_lock<std::mutex> lock(mutex_);
    not_empty_.wait(lock, [this] { return !queue_.empty(); });
    task = queue_.top();
    queue_.pop();
    not_full_.notify_one();
    return true;
}

bool TaskQueue::empty() const {
    std::unique_lock<std::mutex> lock(mutex_);
    return queue_.empty();
}

size_t TaskQueue::size() const {
    std::unique_lock<std::mutex> lock(mutex_);
    return queue_.size();
}

// WorkerThread Implementation
WorkerThread::WorkerThread(size_t thread_id, TaskQueue& task_queue, TaskQueue& steal_queue,
                         std::atomic<bool>& shutdown_flag, const ParallelParams& params)
    : thread_id_(thread_id), task_queue_(task_queue), steal_queue_(steal_queue),
      shutdown_flag_(shutdown_flag), params_(params), tasks_processed_(0), busy_time_(0.0) {

    thread_ = std::thread(&WorkerThread::run, this);
}

void WorkerThread::run() {
    last_idle_time_ = std::chrono::high_resolution_clock::now();

    while (!shutdown_flag_.load()) {
        process_tasks();

        if (params_.work_stealing) {
            try_steal_work();
        }

        last_idle_time_ = std::chrono::high_resolution_clock::now();
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
}

void WorkerThread::join() {
    if (thread_.joinable()) {
        thread_.join();
    }
}

void WorkerThread::process_tasks() {
    ParallelTask task;
    while (task_queue_.try_pop(task)) {
        auto start_time = std::chrono::high_resolution_clock::now();

        task.function();

        auto end_time = std::chrono::high_resolution_clock::now();
        double task_duration = std::chrono::duration<double>(end_time - start_time).count();

        tasks_processed_++;
        busy_time_ += task_duration;
    }
}

void WorkerThread::try_steal_work() {
    ParallelTask task;
    if (steal_queue_.try_pop(task)) {
        auto start_time = std::chrono::high_resolution_clock::now();

        task.function();

        auto end_time = std::chrono::high_resolution_clock::now();
        double task_duration = std::chrono::duration<double>(end_time - start_time).count();

        tasks_processed_++;
        busy_time_ += task_duration;
    }
}

// ParallelEngine Implementation
ParallelEngine::ParallelEngine(const ParallelParams& params)
    : params_(params), shutdown_flag_(false) {

    if (params_.num_threads == 0) {
        params_.num_threads = std::thread::hardware_concurrency();
    }

    initialize_workers();
}

ParallelEngine::~ParallelEngine() {
    shutdown();
}

void ParallelEngine::initialize_workers() {
    // Create task queues for each worker
    task_queues_.reserve(params_.num_threads);
    for (size_t i = 0; i < params_.num_threads; ++i) {
        task_queues_.push_back(std::make_unique<TaskQueue>(params_.task_queue_size));
    }

    // Create worker threads
    workers_.reserve(params_.num_threads);
    for (size_t i = 0; i < params_.num_threads; ++i) {
        TaskQueue& steal_queue = task_queues_[(i + 1) % params_.num_threads].get();
        workers_.push_back(std::make_unique<WorkerThread>(
            i, task_queues_[i].get(), steal_queue, shutdown_flag_, params_
        ));
    }
}

void ParallelEngine::submit_task(const ParallelTask& task) {
    // Simple round-robin distribution
    size_t queue_idx = stats_.total_tasks_submitted % params_.num_threads;
    task_queues_[queue_idx]->push(task);
    stats_.total_tasks_submitted++;
}

void ParallelEngine::wait_for_completion() {
    bool all_empty = false;
    while (!all_empty) {
        all_empty = true;
        for (auto& queue : task_queues_) {
            if (!queue->empty()) {
                all_empty = false;
                break;
            }
        }
        if (!all_empty) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
}

ParallelEngine::Stats ParallelEngine::get_statistics() const {
    std::unique_lock<std::mutex> lock(stats_mutex_);

    // Calculate total statistics from all workers
    size_t total_tasks = 0;
    double total_busy_time = 0.0;

    for (auto& worker : workers_) {
        // Note: In a real implementation, we'd need thread-safe access to worker stats
        // For now, we'll use the atomic counters
        total_tasks += worker->tasks_processed_.load();
        total_busy_time += worker->busy_time_.load();
    }

    stats_.total_tasks_completed = total_tasks;
    stats_.avg_task_time = total_tasks > 0 ? total_busy_time / total_tasks : 0.0;

    double total_time = std::chrono::duration<double>(
        std::chrono::high_resolution_clock::now().time_since_epoch()
    ).count();

    stats_.cpu_utilization = total_time > 0 ? (total_busy_time / (params_.num_threads * total_time)) * 100.0 : 0.0;
    stats_.active_threads = params_.num_threads;

    return stats_;
}

void ParallelEngine::shutdown() {
    shutdown_flag_ = true;

    // Notify all workers to wake up
    for (auto& queue : task_queues_) {
        ParallelTask dummy_task(ParallelTask::Type::CUSTOM, [] {});
        queue->push(dummy_task);
    }

    // Wait for all workers to finish
    for (auto& worker : workers_) {
        worker->join();
    }

    workers_.clear();
    task_queues_.clear();
}

// ParallelSpatialAccelerator Implementation
ParallelSpatialAccelerator::ParallelSpatialAccelerator(const geometry::Mesh& mesh,
                                                      const ParallelParams& parallel_params)
    : mesh_(&mesh), parallel_params_(parallel_params) {

    engine_ = std::make_unique<ParallelEngine>(parallel_params);

    // Initialize acceleration structures
    bvh_ = std::make_unique<BVHAccelerator>(mesh);
    octree_ = std::make_unique<OctreeAccelerator>(mesh);
    kdtree_ = std::make_unique<KDTreeAccelerator>(mesh);
    hash_grid_ = std::make_unique<SpatialHashGrid>(mesh);
    simd_accel_ = std::make_unique<SIMDAccelerator>();
}

void ParallelSpatialAccelerator::build_all_structures() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // Submit parallel build tasks
    ParallelTask bvh_task(ParallelTask::Type::BUILD_BVH,
        [this] { parallel_build_bvh(); }, 1);

    ParallelTask octree_task(ParallelTask::Type::BUILD_OCTREE,
        [this] { parallel_build_octree(); }, 1);

    ParallelTask kdtree_task(ParallelTask::Type::BUILD_KDTREE,
        [this] { parallel_build_kdtree(); }, 1);

    ParallelTask hash_grid_task(ParallelTask::Type::BUILD_HASH_GRID,
        [this] { parallel_build_hash_grid(); }, 1);

    engine_->submit_task(bvh_task);
    engine_->submit_task(octree_task);
    engine_->submit_task(kdtree_task);
    engine_->submit_task(hash_grid_task);

    // Wait for all builds to complete
    engine_->wait_for_completion();

    auto end_time = std::chrono::high_resolution_clock::now();
    double total_time = std::chrono::duration<double>(end_time - start_time).count();

    parallel_stats_.total_parallel_tasks = 4;
    parallel_stats_.parallel_efficiency = total_time > 0 ?
        (parallel_stats_.bvh_build_time + parallel_stats_.octree_build_time +
         parallel_stats_.kdtree_build_time + parallel_stats_.hash_grid_build_time) /
        (4 * total_time) : 0.0;
}

std::vector<RayIntersection> ParallelSpatialAccelerator::parallel_ray_cast(
    const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays) const {

    std::vector<RayIntersection> results(rays.size());
    const size_t chunk_size = parallel_params_.chunk_size;

    // Calculate work distribution
    auto work_distribution = ParallelUtils::calculate_work_distribution(
        rays.size(), parallel_params_.num_threads, chunk_size);

    // Submit parallel ray casting tasks
    for (const auto& work : work_distribution) {
        ParallelTask ray_task(ParallelTask::Type::RAY_CAST,
            [this, &rays, &results, work] {
                parallel_ray_cast_impl(rays, results, work.first, work.second);
            }, 2);

        engine_->submit_task(ray_task);
    }

    engine_->wait_for_completion();
    return results;
}

std::vector<std::pair<double, size_t>> ParallelSpatialAccelerator::parallel_nearest_neighbors(
    const std::vector<geometry::Point3D>& points) const {

    std::vector<std::pair<double, size_t>> results(points.size());
    const size_t chunk_size = parallel_params_.chunk_size;

    // Calculate work distribution
    auto work_distribution = ParallelUtils::calculate_work_distribution(
        points.size(), parallel_params_.num_threads, chunk_size);

    // Submit parallel nearest neighbor tasks
    for (const auto& work : work_distribution) {
        ParallelTask neighbor_task(ParallelTask::Type::NEAREST_NEIGHBOR,
            [this, &points, &results, work] {
                parallel_nearest_neighbors_impl(points, results, work.first, work.second);
            }, 2);

        engine_->submit_task(neighbor_task);
    }

    engine_->wait_for_completion();
    return results;
}

void ParallelSpatialAccelerator::parallel_build_bvh() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // In a real implementation, this would use parallel BVH construction
    // For now, we'll use the existing serial implementation
    // bvh_->build();

    auto end_time = std::chrono::high_resolution_clock::now();
    parallel_stats_.bvh_build_time =
        std::chrono::duration<double>(end_time - start_time).count();
}

void ParallelSpatialAccelerator::parallel_build_octree() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // Parallel octree construction would go here
    // octree_->build_parallel();

    auto end_time = std::chrono::high_resolution_clock::now();
    parallel_stats_.octree_build_time =
        std::chrono::duration<double>(end_time - start_time).count();
}

void ParallelSpatialAccelerator::parallel_build_kdtree() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // Parallel KD-tree construction would go here
    // kdtree_->build_parallel();

    auto end_time = std::chrono::high_resolution_clock::now();
    parallel_stats_.kdtree_build_time =
        std::chrono::duration<double>(end_time - start_time).count();
}

void ParallelSpatialAccelerator::parallel_build_hash_grid() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // Parallel hash grid construction would go here
    // hash_grid_->build_parallel();

    auto end_time = std::chrono::high_resolution_clock::now();
    parallel_stats_.hash_grid_build_time =
        std::chrono::duration<double>(end_time - start_time).count();
}

void ParallelSpatialAccelerator::parallel_ray_cast_impl(
    const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays,
    std::vector<RayIntersection>& results,
    size_t start_idx, size_t end_idx) const {

    for (size_t i = start_idx; i < end_idx && i < rays.size(); ++i) {
        results[i] = bvh_->cast_ray(rays[i].first, rays[i].second);
    }
}

void ParallelSpatialAccelerator::parallel_nearest_neighbors_impl(
    const std::vector<geometry::Point3D>& points,
    std::vector<std::pair<double, size_t>>& results,
    size_t start_idx, size_t end_idx) const {

    for (size_t i = start_idx; i < end_idx && i < points.size(); ++i) {
        results[i] = bvh_->find_closest_triangle(points[i]);
    }
}

// ParallelMeshProcessor Implementation
ParallelMeshProcessor::ParallelMeshProcessor(
    const std::vector<const geometry::Mesh*>& meshes,
    const ParallelParams& parallel_params)
    : meshes_(meshes), parallel_params_(parallel_params) {

    engine_ = std::make_unique<ParallelEngine>(parallel_params);
}

void ParallelMeshProcessor::build_all_accelerators() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // Submit parallel build tasks for each mesh
    for (size_t i = 0; i < meshes_.size(); ++i) {
        ParallelTask build_task(ParallelTask::Type::MESH_PROCESSING,
            [this, i] { build_mesh_accelerator(i); }, 1);

        engine_->submit_task(build_task);
    }

    engine_->wait_for_completion();

    auto end_time = std::chrono::high_resolution_clock::now();
    batch_stats_.total_build_time =
        std::chrono::duration<double>(end_time - start_time).count();
    batch_stats_.avg_build_time_per_mesh = meshes_.size() > 0 ?
        batch_stats_.total_build_time / meshes_.size() : 0.0;
    batch_stats_.parallel_efficiency = 0.9; // Estimated efficiency
}

void ParallelMeshProcessor::build_mesh_accelerator(size_t mesh_idx) {
    if (mesh_idx >= meshes_.size()) return;

    auto accelerator = std::make_unique<ParallelSpatialAccelerator>(
        *meshes_[mesh_idx], parallel_params_);

    accelerator->build_all_structures();

    // Store the accelerator (thread-safe insertion would be needed)
    // mesh_accelerators_[mesh_idx] = std::move(accelerator);

    batch_stats_.total_accelerators_built++;
}

// ParallelCollisionDetection Implementation
ParallelCollisionDetection::ParallelCollisionDetection(
    const ParallelParams& parallel_params)
    : parallel_params_(parallel_params) {

    collision_system_ = std::make_unique<CollisionDetectionSystem>();
    engine_ = std::make_unique<ParallelEngine>(parallel_params);
}

void ParallelCollisionDetection::add_object(std::shared_ptr<CollisionObject> object) {
    collision_system_->add_object(object);
}

void ParallelCollisionDetection::parallel_update() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // Submit parallel collision detection tasks
    ParallelTask broad_phase_task(ParallelTask::Type::COLLISION_DETECTION,
        [this] { parallel_broad_phase(); }, 1);

    engine_->submit_task(broad_phase_task);
    engine_->wait_for_completion();

    // Perform narrow phase on the results
    const auto& collision_pairs = collision_system_->get_collision_pairs();
    if (!collision_pairs.empty()) {
        ParallelTask narrow_phase_task(ParallelTask::Type::COLLISION_DETECTION,
            [this, collision_pairs] { parallel_narrow_phase(collision_pairs); }, 1);

        engine_->submit_task(narrow_phase_task);
        engine_->wait_for_completion();
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    parallel_stats_.total_update_time =
        std::chrono::duration<double>(end_time - start_time).count();
}

void ParallelCollisionDetection::parallel_broad_phase() {
    auto start_time = std::chrono::high_resolution_clock::now();

    // Parallel broad-phase implementation would go here
    collision_system_->update();

    auto end_time = std::chrono::high_resolution_clock::now();
    parallel_stats_.broad_phase_time =
        std::chrono::duration<double>(end_time - start_time).count();
}

void ParallelCollisionDetection::parallel_narrow_phase(
    const std::vector<CollisionPair>& broad_phase_pairs) {

    auto start_time = std::chrono::high_resolution_clock::now();

    // Parallel narrow-phase implementation would go here
    // For now, use the serial implementation
    // collision_system_->narrow_phase_detection();

    auto end_time = std::chrono::high_resolution_clock::now();
    parallel_stats_.narrow_phase_time =
        std::chrono::duration<double>(end_time - start_time).count();
}

const std::vector<CollisionPair>& ParallelCollisionDetection::get_collision_pairs() const {
    return collision_system_->get_collision_pairs();
}

// SIMDParallelAccelerator Implementation
SIMDParallelAccelerator::SIMDParallelAccelerator(
    const geometry::Mesh& mesh,
    const SIMDParams& simd_params,
    const ParallelParams& parallel_params)
    : simd_params_(simd_params), parallel_params_(parallel_params) {

    parallel_accel_ = std::make_unique<ParallelSpatialAccelerator>(mesh, parallel_params);
    simd_bvh_ = std::make_unique<SIMDBVHAccelerator>(mesh, simd_params);
}

std::vector<RayIntersection> SIMDParallelAccelerator::simd_parallel_ray_cast(
    const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays) const {

    std::vector<RayIntersection> results;

    // Process rays in SIMD packets when possible, use parallel processing for packets
    const size_t simd_packet_size = simd_params_.packet_size;

    for (size_t i = 0; i < rays.size(); i += simd_packet_size) {
        size_t packet_end = std::min(i + simd_packet_size, rays.size());

        ParallelTask packet_task(ParallelTask::Type::RAY_CAST,
            [this, &rays, &results, i, packet_end] {
                process_simd_packets(rays, results, i, packet_end);
            }, 2);

        // This would be submitted to the parallel engine
        // process_simd_packets(rays, results, i, packet_end);
    }

    // Fallback to parallel processing for now
    return parallel_accel_->parallel_ray_cast(rays);
}

void SIMDParallelAccelerator::process_simd_packets(
    const std::vector<std::pair<geometry::Point3D, geometry::Point3D>>& rays,
    std::vector<RayIntersection>& results,
    size_t start_idx, size_t end_idx) const {

    // Process rays in SIMD packets
    const size_t simd_packet_size = simd_params_.packet_size;

    for (size_t i = start_idx; i < end_idx; i += simd_packet_size) {
        size_t packet_end = std::min(i + simd_packet_size, end_idx);

        if (packet_end - i >= simd_packet_size) {
            // Full SIMD packet processing
            std::array<geometry::Point3D, 8> origins;
            std::array<geometry::Point3D, 8> directions;

            for (size_t j = 0; j < simd_packet_size && (i + j) < packet_end; ++j) {
                origins[j] = rays[i + j].first;
                directions[j] = rays[i + j].second;
            }

            auto packet_results = simd_bvh_->trace_rays_8(origins, directions);

            for (size_t j = 0; j < simd_packet_size && (i + j) < packet_end; ++j) {
                results.push_back(packet_results[j]);
            }
        } else {
            // Remaining rays processed individually
            for (size_t j = i; j < packet_end; ++j) {
                auto result = parallel_accel_->parallel_ray_cast({rays[j]});
                results.push_back(result[0]);
            }
        }
    }
}

// ParallelUtils Implementation
size_t ParallelUtils::get_optimal_thread_count(size_t workload_size, size_t chunk_size) {
    if (workload_size == 0 || chunk_size == 0) return 1;

    size_t hardware_threads = std::thread::hardware_concurrency();
    size_t required_chunks = (workload_size + chunk_size - 1) / chunk_size;

    // Don't use more threads than chunks or hardware
    return std::min(required_chunks, hardware_threads);
}

std::vector<std::pair<size_t, size_t>> ParallelUtils::calculate_work_distribution(
    size_t total_work, size_t num_threads, size_t min_chunk_size) {

    if (total_work == 0) return {};
    if (num_threads == 0) num_threads = 1;

    std::vector<std::pair<size_t, size_t>> distribution;
    size_t base_chunk_size = total_work / num_threads;
    size_t remainder = total_work % num_threads;

    size_t current_start = 0;
    for (size_t i = 0; i < num_threads; ++i) {
        size_t chunk_size = base_chunk_size + (i < remainder ? 1 : 0);

        if (chunk_size >= min_chunk_size) {
            distribution.emplace_back(current_start, current_start + chunk_size);
            current_start += chunk_size;
        }
    }

    // Handle any remaining work
    if (current_start < total_work) {
        distribution.emplace_back(current_start, total_work);
    }

    return distribution;
}

} // namespace performance
} // namespace turbo_snail

// Template implementations
#include "parallel_accelerator.tpp"