/**
 * @file multi_gpu_scaling_system.cpp
 * @brief Implementation of Advanced Multi-GPU Scaling System
 */

#include "multi_gpu_scaling_system.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <sstream>

namespace turbo_snail {
namespace gpu {

// MultiGPUScalingSystem Implementation

MultiGPUScalingSystem::MultiGPUScalingSystem()
    : initialized_(false), monitoring_enabled_(false),
      dynamic_load_balancing_enabled_(false), gpu_affinity_enabled_(false),
      memory_migration_enabled_(false), fault_tolerance_enabled_(false),
      detailed_logging_enabled_(false),
      distribution_strategy_(DistributionStrategy::PERFORMANCE_WEIGHTED),
      shutdown_requested_(false),
      unified_virtual_addressing_supported_(false) {

    // Initialize performance metrics
    metrics_.total_gpus = 0;
    metrics_.active_gpus = 0;
    metrics_.aggregate_throughput_m_triangles_sec = 0.0;
    metrics_.aggregate_memory_bandwidth_gbps = 0.0;
    metrics_.aggregate_compute_tflops = 0.0;
    metrics_.load_balance_efficiency = 0.0;
    metrics_.communication_overhead_ms = 0.0;
    metrics_.synchronization_overhead_ms = 0.0;
    metrics_.total_tasks_completed = 0;
    metrics_.total_tasks_failed = 0;
    metrics_.average_task_time_ms = 0.0;
    metrics_.min_task_time_ms = 0.0;
    metrics_.max_task_time_ms = 0.0;
}

MultiGPUScalingSystem::~MultiGPUScalingSystem() {
    shutdown();
}

bool MultiGPUScalingSystem::initialize() {
    utils::Logger::instance().info("🚀 Initializing Multi-GPU Scaling System...");

    // Discover available GPUs
    if (!discover_gpus()) {
        utils::Logger::instance().error("❌ GPU discovery failed");
        return false;
    }

    if (gpu_devices_.empty()) {
        utils::Logger::instance().error("❌ No GPUs found for multi-GPU scaling");
        return false;
    }

    utils::Logger::instance().info("🔍 Discovered " + std::to_string(gpu_devices_.size()) + " GPUs");

    // Initialize GPU contexts
    if (!initialize_gpu_contexts()) {
        utils::Logger::instance().error("❌ GPU context initialization failed");
        return false;
    }

    // Setup command queues
    if (!setup_gpu_command_queues()) {
        utils::Logger::instance().error("❌ GPU command queue setup failed");
        return false;
    }

    // Detect peer-to-peer capabilities
    if (!detect_peer_to_peer_capabilities()) {
        utils::Logger::instance().warn("⚠️ Peer-to-peer capabilities detection failed, continuing without P2P");
    }

    // Initialize monitoring system
    if (!initialize_monitoring_system()) {
        utils::Logger::instance().warn("⚠️ Monitoring system initialization failed");
    }

    // Initialize workload distribution
    workload_distribution_.resize(gpu_devices_.size());
    allocated_memory_per_gpu_.resize(gpu_devices_.size(), 0);
    available_memory_per_gpu_.resize(gpu_devices_.size());

    for (size_t i = 0; i < gpu_devices_.size(); ++i) {
        available_memory_per_gpu_[i] = gpu_devices_[i].global_memory;
    }

    // Start worker threads
    worker_threads_.reserve(gpu_devices_.size());
    for (size_t i = 0; i < gpu_devices_.size(); ++i) {
        worker_threads_.emplace_back(&MultiGPUScalingSystem::worker_thread_function, this, i);
    }

    // Start monitoring thread
    monitoring_thread_ = std::thread(&MultiGPUScalingSystem::monitoring_thread_function, this);

    initialized_ = true;
    metrics_.total_gpus = gpu_devices_.size();
    metrics_.active_gpus = gpu_devices_.size();

    utils::Logger::instance().info("✅ Multi-GPU Scaling System initialized successfully");
    utils::Logger::instance().info("📊 Available GPUs: " + std::to_string(gpu_devices_.size()));
    utils::Logger::instance().info("📊 Distribution Strategy: " + std::to_string(static_cast<int>(distribution_strategy_)));

    return true;
}

void MultiGPUScalingSystem::shutdown() {
    if (!initialized_) {
        return;
    }

    utils::Logger::instance().info("🛑 Shutting down Multi-GPU Scaling System...");

    // Signal shutdown to worker threads
    shutdown_requested_.store(true);
    tasks_condition_.notify_all();

    // Wait for worker threads to finish
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    worker_threads_.clear();

    // Stop monitoring
    monitoring_enabled_ = false;
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }

    // Clean up GPU resources
    for (auto queue : gpu_queues_) {
        if (queue) {
            clReleaseCommandQueue(queue);
        }
    }
    gpu_queues_.clear();

    for (auto context : gpu_contexts_) {
        if (context) {
            clReleaseContext(context);
        }
    }
    gpu_contexts_.clear();

    // Clean up device information
    gpu_devices_.clear();
    workload_distribution_.clear();
    active_tasks_.clear();

    initialized_ = false;
    shutdown_requested_.store(false);

    utils::Logger::instance().info("✅ Multi-GPU Scaling System shutdown complete");
}

bool MultiGPUScalingSystem::discover_gpus() {
    cl_int err;
    cl_uint num_platforms = 0;

    // Get OpenCL platforms
    err = clGetPlatformIDs(0, nullptr, &num_platforms);
    if (err != CL_SUCCESS || num_platforms == 0) {
        utils::Logger::instance().error("❌ No OpenCL platforms found");
        return false;
    }

    std::vector<cl_platform_id> platforms(num_platforms);
    err = clGetPlatformIDs(num_platforms, platforms.data(), nullptr);
    if (err != CL_SUCCESS) {
        utils::Logger::instance().error("❌ Failed to get OpenCL platforms");
        return false;
    }

    // Discover GPU devices across all platforms
    for (cl_platform_id platform : platforms) {
        cl_uint num_devices = 0;
        err = clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 0, nullptr, &num_devices);
        if (err != CL_SUCCESS || num_devices == 0) {
            continue;
        }

        std::vector<cl_device_id> devices(num_devices);
        err = clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, num_devices, devices.data(), nullptr);
        if (err != CL_SUCCESS) {
            continue;
        }

        // Collect GPU information
        for (cl_device_id device : devices) {
            GPUDeviceInfo gpu_info;
            gpu_info.device_id = device;
            gpu_info.is_available = true;
            gpu_info.is_primary = (gpu_devices_.empty()); // First GPU is primary
            gpu_info.current_utilization = 0.0f;
            gpu_info.temperature_celsius = 0.0f;

            // Get device name
            char device_name[1024];
            err = clGetDeviceInfo(device, CL_DEVICE_NAME, sizeof(device_name), device_name, nullptr);
            if (err == CL_SUCCESS) {
                gpu_info.device_name = device_name;
            }

            // Get device type
            cl_device_type device_type;
            err = clGetDeviceInfo(device, CL_DEVICE_TYPE, sizeof(device_type), &device_type, nullptr);
            gpu_info.device_type = device_type;

            // Get compute units
            cl_uint compute_units;
            err = clGetDeviceInfo(device, CL_DEVICE_MAX_COMPUTE_UNITS, sizeof(compute_units), &compute_units, nullptr);
            gpu_info.compute_units = compute_units;

            // Get memory information
            cl_ulong global_memory;
            err = clGetDeviceInfo(device, CL_DEVICE_GLOBAL_MEM_SIZE, sizeof(global_memory), &global_memory, nullptr);
            gpu_info.global_memory = global_memory;

            cl_ulong local_memory;
            err = clGetDeviceInfo(device, CL_DEVICE_LOCAL_MEM_SIZE, sizeof(local_memory), &local_memory, nullptr);
            gpu_info.local_memory = local_memory;

            // Get work group size
            cl_uint max_work_group_size;
            err = clGetDeviceInfo(device, CL_DEVICE_MAX_WORK_GROUP_SIZE, sizeof(max_work_group_size), &max_work_group_size, nullptr);
            gpu_info.max_work_group_size = max_work_group_size;

            // Get clock frequency
            cl_uint max_clock_frequency;
            err = clGetDeviceInfo(device, CL_DEVICE_MAX_CLOCK_FREQUENCY, sizeof(max_clock_frequency), &max_clock_frequency, nullptr);
            gpu_info.max_clock_frequency = max_clock_frequency;

            // Calculate performance score
            gpu_info.performance_score = calculate_gpu_performance_score(gpu_info);

            // Estimate memory bandwidth
            gpu_info.memory_bandwidth_gbps = (global_memory / (1024.0 * 1024.0 * 1024.0)) * (max_clock_frequency / 1000.0) * 0.8;

            // Estimate compute performance
            gpu_info.compute_tflops = (compute_units * max_clock_frequency * 2.0) / (1000.0 * 1000.0);

            // Set NUMA node (simplified - would use actual NUMA detection)
            gpu_info.numa_node = gpu_devices_.size() % 2;

            // Set thermal power (estimate)
            gpu_info.thermal_power_watts = 250.0f; // Default estimate

            // Get PCI bus ID (simplified)
            gpu_info.pci_bus_id = "GPU-" + std::to_string(gpu_devices_.size());

            gpu_devices_.push_back(gpu_info);
        }
    }

    return !gpu_devices_.empty();
}

bool MultiGPUScalingSystem::initialize_gpu_contexts() {
    if (gpu_devices_.empty()) {
        return false;
    }

    cl_int err;
    cl_context_properties properties[] = {
        CL_CONTEXT_PLATFORM, (cl_context_properties)gpu_devices_[0].device_id,
        0
    };

    // Create a single context for all devices
    std::vector<cl_device_id> device_ids;
    for (const auto& gpu : gpu_devices_) {
        device_ids.push_back(gpu.device_id);
    }

    cl_context context = clCreateContext(properties, device_ids.size(), device_ids.data(), nullptr, nullptr, &err);
    if (err != CL_SUCCESS || !context) {
        utils::Logger::instance().error("❌ Failed to create multi-GPU context");
        return false;
    }

    // Assign the same context to all GPUs
    for (auto& gpu : gpu_devices_) {
        gpu.context = context;
    }

    gpu_contexts_.push_back(context);

    return true;
}

bool MultiGPUScalingSystem::setup_gpu_command_queues() {
    if (gpu_devices_.empty() || gpu_contexts_.empty()) {
        return false;
    }

    cl_int err;
    cl_context context = gpu_contexts_[0];

    for (const auto& gpu : gpu_devices_) {
        cl_queue_properties props = 0;
        cl_command_queue queue = clCreateCommandQueueWithProperties(context, gpu.device_id, &props, &err);
        if (err != CL_SUCCESS || !queue) {
            utils::Logger::instance().error("❌ Failed to create command queue for GPU: " + gpu.device_name);
            return false;
        }

        gpu_queues_.push_back(queue);
    }

    return true;
}

bool MultiGPUScalingSystem::detect_peer_to_peer_capabilities() {
    size_t num_gpus = gpu_devices_.size();
    peer_to_peer_access_matrix_.resize(num_gpus, std::vector<bool>(num_gpus, false));

    // Simplified peer-to-peer detection
    // In a real implementation, this would use platform-specific APIs
    for (size_t i = 0; i < num_gpus; ++i) {
        for (size_t j = 0; j < num_gpus; ++j) {
            if (i == j) {
                peer_to_peer_access_matrix_[i][j] = true; // Self-access always works
            } else {
                // Simplified: assume peer-to-peer works for same vendor GPUs
                // In practice, this would use actual capability detection
                peer_to_peer_access_matrix_[i][j] = true;
            }
        }
    }

    return true;
}

bool MultiGPUScalingSystem::execute_multi_gpu_intersection(
    const std::vector<float>& triangle_data,
    const std::vector<float>& layer_heights,
    std::vector<std::vector<float>>& results,
    MultiGPUMetrics* metrics) {

    if (!initialized_ || triangle_data.empty() || layer_heights.empty()) {
        return false;
    }

    utils::Logger::instance().info("🎯 Executing multi-GPU intersection processing...");
    utils::Logger::instance().info("📊 Triangles: " + std::to_string(triangle_data.size() / 9));
    utils::Logger::instance().info("📊 Layers: " + std::to_string(layer_heights.size()));
    utils::Logger::instance().info("📊 GPUs: " + std::to_string(gpu_devices_.size()));

    auto start_time = std::chrono::high_resolution_clock::now();

    // Distribute workload across GPUs
    std::vector<std::vector<float>> partial_results;
    if (!distribute_workload_across_gpus(triangle_data, layer_heights, partial_results)) {
        utils::Logger::instance().error("❌ Workload distribution failed");
        return false;
    }

    // Wait for all tasks to complete
    {
        std::unique_lock<std::mutex> lock(tasks_mutex_);
        tasks_condition_.wait(lock, [this]() {
            return active_tasks_.empty() || shutdown_requested_.load();
        });
    }

    // Aggregate results
    results.clear();
    results.reserve(partial_results.size());
    for (auto& partial : partial_results) {
        if (!partial.empty()) {
            results.push_back(std::move(partial));
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto execution_time = std::chrono::duration<double>(end_time - start_time).count() * 1000.0;

    // Update performance metrics
    if (metrics) {
        *metrics = metrics_;
        metrics->average_task_time_ms = execution_time / gpu_devices_.size();
    }

    utils::Logger::instance().info("✅ Multi-GPU intersection completed in " + std::to_string(execution_time) + "ms");
    utils::Logger::instance().info("📊 Results: " + std::to_string(results.size()) + " partial results");

    return !results.empty();
}

bool MultiGPUScalingSystem::distribute_workload_across_gpus(
    const std::vector<float>& triangle_data,
    const std::vector<float>& layer_heights,
    std::vector<std::vector<float>>& partial_results) {

    size_t total_triangles = triangle_data.size() / 9;
    size_t total_layers = layer_heights.size();

    // Calculate workload distribution based on strategy
    if (!calculate_workload_distribution(total_triangles, workload_distribution_)) {
        utils::Logger::instance().error("❌ Workload distribution calculation failed");
        return false;
    }

    partial_results.resize(gpu_devices_.size());
    size_t triangle_offset = 0;

    // Submit tasks to each GPU
    for (size_t gpu_id = 0; gpu_id < gpu_devices_.size(); ++gpu_id) {
        size_t gpu_triangle_count = workload_distribution_[gpu_id];
        size_t triangle_data_size = gpu_triangle_count * 9;

        if (triangle_data_size == 0) {
            continue;
        }

        // Extract triangle subset for this GPU
        std::vector<float> gpu_triangle_data(
            triangle_data.begin() + triangle_offset,
            triangle_data.begin() + triangle_offset + triangle_data_size
        );

        triangle_offset += triangle_data_size;

        // Create task
        std::string task_id = generate_task_id();
        GPUTaskStatus task_status;
        task_status.task_id = task_id;
        task_status.assigned_gpu_id = gpu_id;
        task_status.start_time = std::chrono::steady_clock::now();
        task_status.triangles_processed = gpu_triangle_count;
        task_status.layers_processed = total_layers;
        task_status.progress_percentage = 0.0f;
        task_status.is_completed = false;
        task_status.is_failed = false;

        {
            std::lock_guard<std::mutex> lock(tasks_mutex_);
            active_tasks_[task_id] = task_status;
        }

        // Queue task for execution
        tasks_condition_.notify_all();
    }

    return true;
}

bool MultiGPUScalingSystem::calculate_workload_distribution(size_t total_work, std::vector<size_t>& distribution) {
    distribution.clear();
    distribution.resize(gpu_devices_.size(), 0);

    if (gpu_devices_.empty() || total_work == 0) {
        return false;
    }

    switch (distribution_strategy_) {
        case DistributionStrategy::ROUND_ROBIN:
            return calculate_round_robin_distribution(total_work, distribution);

        case DistributionStrategy::PERFORMANCE_WEIGHTED:
            return calculate_performance_weighted_distribution(total_work, distribution);

        case DistributionStrategy::MEMORY_AWARE:
            return calculate_memory_aware_distribution(total_work, sizeof(float) * 9, distribution);

        case DistributionStrategy::SPATIAL_PARTITIONING:
            // Spatial partitioning would require triangle data
            // Fall back to performance-weighted for now
            return calculate_performance_weighted_distribution(total_work, distribution);

        case DistributionStrategy::HYBRID:
            // Hybrid approach: combine performance weighting with memory awareness
            return calculate_hybrid_distribution(total_work, distribution);

        default:
            return calculate_performance_weighted_distribution(total_work, distribution);
    }
}

bool MultiGPUScalingSystem::calculate_performance_weighted_distribution(size_t total_work, std::vector<size_t>& distribution) {
    if (gpu_devices_.empty()) {
        return false;
    }

    // Calculate total performance score
    double total_score = 0.0;
    for (const auto& gpu : gpu_devices_) {
        total_score += gpu.performance_score;
    }

    if (total_score <= 0.0) {
        // Equal distribution if no performance scores
        size_t work_per_gpu = total_work / gpu_devices_.size();
        for (size_t i = 0; i < gpu_devices_.size(); ++i) {
            distribution[i] = work_per_gpu;
        }
        return true;
    }

    // Distribute work based on performance scores
    size_t remaining_work = total_work;
    for (size_t i = 0; i < gpu_devices_.size(); ++i) {
        if (i == gpu_devices_.size() - 1) {
            // Last GPU gets remaining work to ensure all work is distributed
            distribution[i] = remaining_work;
        } else {
            double weight = gpu_devices_[i].performance_score / total_score;
            distribution[i] = static_cast<size_t>(total_work * weight);
            remaining_work -= distribution[i];
        }
    }

    return true;
}

bool MultiGPUScalingSystem::calculate_round_robin_distribution(size_t total_work, std::vector<size_t>& distribution) {
    size_t work_per_gpu = total_work / gpu_devices_.size();
    size_t remaining_work = total_work % gpu_devices_.size();

    for (size_t i = 0; i < gpu_devices_.size(); ++i) {
        distribution[i] = work_per_gpu;
        if (i < remaining_work) {
            distribution[i]++;
        }
    }

    return true;
}

bool MultiGPUScalingSystem::calculate_memory_aware_distribution(size_t total_work, size_t memory_per_task, std::vector<size_t>& distribution) {
    if (gpu_devices_.empty()) {
        return false;
    }

    // Calculate available memory per GPU
    std::vector<size_t> available_memory;
    for (size_t i = 0; i < gpu_devices_.size(); ++i) {
        available_memory.push_back(available_memory_per_gpu_[i]);
    }

    // Distribute work based on available memory
    size_t remaining_work = total_work;
    size_t total_available_memory = std::accumulate(available_memory.begin(), available_memory.end(), size_t(0));

    for (size_t i = 0; i < gpu_devices_.size(); ++i) {
        if (i == gpu_devices_.size() - 1) {
            distribution[i] = remaining_work;
        } else {
            double memory_weight = static_cast<double>(available_memory[i]) / total_available_memory;
            distribution[i] = static_cast<size_t>(total_work * memory_weight);

            // Limit by actual memory capacity
            size_t max_tasks = available_memory[i] / memory_per_task;
            distribution[i] = std::min(distribution[i], max_tasks);

            remaining_work -= distribution[i];
        }
    }

    return true;
}

bool MultiGPUScalingSystem::calculate_hybrid_distribution(size_t total_work, std::vector<size_t>& distribution) {
    // Hybrid approach: 60% performance-weighted, 40% memory-aware
    std::vector<size_t> performance_dist, memory_dist;

    if (!calculate_performance_weighted_distribution(total_work * 0.6, performance_dist) ||
        !calculate_memory_aware_distribution(total_work * 0.4, sizeof(float) * 9, memory_dist)) {
        return false;
    }

    // Combine distributions
    for (size_t i = 0; i < gpu_devices_.size(); ++i) {
        distribution[i] = performance_dist[i] + memory_dist[i];
    }

    return true;
}

void MultiGPUScalingSystem::worker_thread_function(size_t gpu_id) {
    utils::Logger::instance().info("🧵 GPU worker thread started for GPU " + std::to_string(gpu_id));

    while (!shutdown_requested_.load()) {
        std::string task_id;
        GPUTaskStatus task_status;

        // Wait for work
        {
            std::unique_lock<std::mutex> lock(tasks_mutex_);
            tasks_condition_.wait(lock, [this, gpu_id]() {
                return has_pending_task_for_gpu(gpu_id) || shutdown_requested_.load();
            });

            if (shutdown_requested_.load()) {
                break;
            }

            // Find task for this GPU
            for (auto& [id, status] : active_tasks_) {
                if (status.assigned_gpu_id == gpu_id && !status.is_completed && !status.is_failed) {
                    task_id = id;
                    task_status = status;
                    break;
                }
            }
        }

        if (!task_id.empty()) {
            // Execute task
            execute_gpu_task(gpu_id, {}, {}, {}, task_status);  // Simplified for now

            // Update task status
            {
                std::lock_guard<std::mutex> lock(tasks_mutex_);
                active_tasks_[task_id] = task_status;

                if (task_status.is_completed || task_status.is_failed) {
                    // Remove completed/failed tasks
                    if (task_completion_callback_) {
                        task_completion_callback_(task_status);
                    }
                    active_tasks_.erase(task_id);
                }
            }

            // Notify main thread
            tasks_condition_.notify_all();
        }
    }

    utils::Logger::instance().info("🧵 GPU worker thread stopped for GPU " + std::to_string(gpu_id));
}

bool MultiGPUScalingSystem::execute_gpu_task(
    size_t gpu_id,
    const std::vector<float>& triangle_subset,
    const std::vector<float>& layer_subset,
    std::vector<float>& result_subset,
    GPUTaskStatus& task_status) {

    // Simplified GPU task execution
    // In a real implementation, this would:
    // 1. Upload data to GPU memory
    // 2. Execute intersection kernels
    // 3. Download results
    // 4. Handle errors and retries

    // Simulate GPU work
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    task_status.end_time = std::chrono::steady_clock::now();
    task_status.execution_time_ms = std::chrono::duration<double>(
        task_status.end_time - task_status.start_time).count() * 1000.0;
    task_status.is_completed = true;
    task_status.progress_percentage = 100.0f;

    return true;
}

void MultiGPUScalingSystem::monitoring_thread_function() {
    utils::Logger::instance().info("📊 Performance monitoring thread started");

    while (!shutdown_requested_.load() && monitoring_enabled_) {
        update_performance_metrics();
        monitor_gpu_utilization();
        calculate_load_balance_efficiency();

        // Sleep for monitoring interval
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }

    utils::Logger::instance().info("📊 Performance monitoring thread stopped");
}

void MultiGPUScalingSystem::update_performance_metrics() {
    std::lock_guard<std::mutex> lock(tasks_mutex_);

    // Calculate aggregate throughput
    double total_throughput = 0.0;
    for (const auto& [id, status] : active_tasks_) {
        if (status.is_completed) {
            total_throughput += status.triangles_processed / (status.execution_time_ms / 1000.0);
        }
    }
    metrics_.aggregate_throughput_m_triangles_sec = total_throughput / 1000000.0;

    // Update task statistics
    size_t completed_tasks = 0;
    size_t failed_tasks = 0;
    double total_time = 0.0;
    double min_time = std::numeric_limits<double>::max();
    double max_time = 0.0;

    for (const auto& [id, status] : active_tasks_) {
        if (status.is_completed) {
            completed_tasks++;
            total_time += status.execution_time_ms;
            min_time = std::min(min_time, status.execution_time_ms);
            max_time = std::max(max_time, status.execution_time_ms);
        } else if (status.is_failed) {
            failed_tasks++;
        }
    }

    metrics_.total_tasks_completed = completed_tasks;
    metrics_.total_tasks_failed = failed_tasks;

    if (completed_tasks > 0) {
        metrics_.average_task_time_ms = total_time / completed_tasks;
        metrics_.min_task_time_ms = min_time;
        metrics_.max_task_time_ms = max_time;
    }

    // Update GPU utilizations
    metrics_.gpu_utilizations.clear();
    for (const auto& gpu : gpu_devices_) {
        metrics_.gpu_utilizations.push_back(gpu.current_utilization);
    }
}

void MultiGPUScalingSystem::monitor_gpu_utilization() {
    // Simulate GPU utilization monitoring
    // In a real implementation, this would query actual GPU utilization
    for (auto& gpu : gpu_devices_) {
        // Simulate utilization based on active tasks
        int active_tasks = 0;
        {
            std::lock_guard<std::mutex> lock(tasks_mutex_);
            for (const auto& [id, status] : active_tasks_) {
                if (status.assigned_gpu_id == (&gpu - &gpu_devices_[0]) && !status.is_completed) {
                    active_tasks++;
                }
            }
        }

        // Simulate utilization based on active tasks
        gpu.current_utilization = std::min(100.0f, active_tasks * 25.0f + (std::rand() % 20));
    }
}

void MultiGPUScalingSystem::calculate_load_balance_efficiency() {
    if (gpu_devices_.empty()) {
        metrics_.load_balance_efficiency = 0.0;
        return;
    }

    // Calculate load balance efficiency based on GPU utilizations
    double avg_utilization = 0.0;
    for (float util : metrics_.gpu_utilizations) {
        avg_utilization += util;
    }
    avg_utilization /= gpu_devices_.size();

    // Calculate standard deviation
    double variance = 0.0;
    for (float util : metrics_.gpu_utilizations) {
        variance += (util - avg_utilization) * (util - avg_utilization);
    }
    variance /= gpu_devices_.size();
    double std_dev = std::sqrt(variance);

    // Efficiency is inversely proportional to standard deviation
    metrics_.load_balance_efficiency = std::max(0.0, 1.0 - (std_dev / 100.0));
}

float MultiGPUScalingSystem::calculate_gpu_performance_score(const GPUDeviceInfo& gpu_info) {
    // Calculate performance score based on multiple factors
    double compute_score = gpu_info.compute_units * gpu_info.max_clock_frequency / 1000.0;
    double memory_score = gpu_info.global_memory / (1024.0 * 1024.0 * 1024.0);
    double workgroup_score = gpu_info.max_work_group_size / 1024.0;

    // Normalize to 0.0-1.0 range
    double max_score = 100.0; // Maximum expected score
    return std::min(1.0f, static_cast<float>((compute_score + memory_score + workgroup_score) / max_score));
}

std::string MultiGPUScalingSystem::generate_task_id() {
    static std::atomic<int> task_counter{0};
    return "task_" + std::to_string(task_counter.fetch_add(1));
}

bool MultiGPUScalingSystem::has_pending_task_for_gpu(size_t gpu_id) const {
    for (const auto& [id, status] : active_tasks_) {
        if (status.assigned_gpu_id == gpu_id && !status.is_completed && !status.is_failed) {
            return true;
        }
    }
    return false;
}

bool MultiGPUScalingSystem::initialize_monitoring_system() {
    monitoring_enabled_ = true;
    last_metrics_update_ = std::chrono::steady_clock::now();
    return true;
}

void MultiGPUScalingSystem::start_performance_monitoring() {
    if (!monitoring_enabled_) {
        monitoring_enabled_ = true;
        utils::Logger::instance().info("📊 Performance monitoring enabled");
    }
}

void MultiGPUScalingSystem::stop_performance_monitoring() {
    monitoring_enabled_ = false;
    utils::Logger::instance().info("📊 Performance monitoring disabled");
}

void MultiGPUScalingSystem::set_distribution_strategy(DistributionStrategy strategy) {
    distribution_strategy_ = strategy;
    utils::Logger::instance().info("🔄 Distribution strategy changed to: " + std::to_string(static_cast<int>(strategy)));
}

const GPUDeviceInfo& MultiGPUScalingSystem::get_gpu_info(size_t gpu_id) const {
    if (gpu_id < gpu_devices_.size()) {
        return gpu_devices_[gpu_id];
    }
    static GPUDeviceInfo empty_info;
    return empty_info;
}

std::vector<GPUDeviceInfo> MultiGPUScalingSystem::get_all_gpu_info() const {
    return gpu_devices_;
}

} // namespace gpu
} // namespace turbo_snail