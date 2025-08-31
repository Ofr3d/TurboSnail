#include "processing_cluster.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <random>
#include <cmath>
#include <sstream>
#include <fstream>
#include <numeric>
#include <iomanip>

namespace mako {
namespace distributed {

// GeometrySubdivisionStrategy Implementation
std::vector<ProcessingTask> GeometrySubdivisionStrategy::subdivide_task(const ProcessingTask& original_task) const {
    std::vector<ProcessingTask> subtasks;
    
    if (!can_subdivide(original_task)) {
        subtasks.push_back(original_task);
        return subtasks;
    }
    
    int subdivision_count = std::min(8, static_cast<int>(original_task.mesh.triangles.size() / 100));
    subdivision_count = std::max(2, subdivision_count);
    
    auto submeshes = subdivide_mesh_spatially(original_task.mesh, subdivision_count);
    
    for (size_t i = 0; i < submeshes.size(); ++i) {
        ProcessingTask subtask = original_task;
        subtask.task_id = original_task.task_id + "_sub" + std::to_string(i);
        subtask.mesh = submeshes[i];
        subtask.status = ProcessingTask::Status::PENDING;
        subtask.completion_percentage = 0.0;
        subtask.is_running = false;
        
        // Adjust resource requirements for smaller tasks
        subtask.required_memory_gb = original_task.required_memory_gb / subdivision_count;
        subtask.max_processing_time_minutes = original_task.max_processing_time_minutes * 0.7; // Less overhead per subtask
        
        subtasks.push_back(subtask);
    }
    
    return subtasks;
}

ProcessingTask GeometrySubdivisionStrategy::merge_results(const std::vector<ProcessingTask>& subtasks) const {
    if (subtasks.empty()) {
        return ProcessingTask{};
    }
    
    ProcessingTask merged = subtasks[0];
    
    // Extract base task ID (remove _subX suffix)
    size_t sub_pos = merged.task_id.find("_sub");
    if (sub_pos != std::string::npos) {
        merged.task_id = merged.task_id.substr(0, sub_pos);
    }
    
    // Merge meshes and results
    std::vector<geometry::TriangleMesh> submeshes;
    for (const auto& subtask : subtasks) {
        submeshes.push_back(subtask.mesh);
    }
    merged.mesh = merge_mesh_results(submeshes);
    
    // Aggregate performance metrics
    merged.performance_metrics.clear();
    for (const auto& subtask : subtasks) {
        for (const auto& [metric, value] : subtask.performance_metrics) {
            merged.performance_metrics[metric] += value;
        }
    }
    
    // Average some metrics
    if (!subtasks.empty()) {
        for (auto& [metric, total_value] : merged.performance_metrics) {
            if (metric.find("average") != std::string::npos || 
                metric.find("rate") != std::string::npos) {
                total_value /= subtasks.size();
            }
        }
    }
    
    // Combine result data
    std::stringstream combined_results;
    for (const auto& subtask : subtasks) {
        combined_results << subtask.result_data << "\n";
    }
    merged.result_data = combined_results.str();
    
    // Set completion status
    merged.status = ProcessingTask::Status::COMPLETED;
    merged.completion_percentage = 100.0;
    merged.is_running = false;
    
    return merged;
}

bool GeometrySubdivisionStrategy::can_subdivide(const ProcessingTask& task) const {
    return task.can_be_subdivided && 
           task.mesh.triangles.size() > 200 && // Minimum triangles for subdivision
           task.task_type == "slicing" || task.task_type == "analysis";
}

int GeometrySubdivisionStrategy::estimate_optimal_subdivision_count(
    const ProcessingTask& task, const std::vector<WorkerNode>& available_nodes) const {
    
    if (!can_subdivide(task)) {
        return 1;
    }
    
    int available_cores = 0;
    for (const auto& node : available_nodes) {
        if (node.is_available) {
            available_cores += node.available_cpu_cores;
        }
    }
    
    int mesh_complexity = static_cast<int>(std::sqrt(task.mesh.triangles.size()));
    int optimal_count = std::min(available_cores, mesh_complexity / 10);
    
    return std::max(2, std::min(8, optimal_count));
}

std::vector<geometry::TriangleMesh> GeometrySubdivisionStrategy::subdivide_mesh_spatially(
    const geometry::TriangleMesh& mesh, int parts) const {
    
    std::vector<geometry::TriangleMesh> submeshes(parts);
    
    // Simple spatial subdivision - divide triangles by index for now
    // In a real implementation, this would use spatial partitioning (octree, etc.)
    int triangles_per_part = mesh.triangles.size() / parts;
    
    for (int i = 0; i < parts; ++i) {
        int start_idx = i * triangles_per_part;
        int end_idx = (i == parts - 1) ? mesh.triangles.size() : (i + 1) * triangles_per_part;
        
        for (int j = start_idx; j < end_idx && j < static_cast<int>(mesh.triangles.size()); ++j) {
            submeshes[i].triangles.push_back(mesh.triangles[j]);
        }
        
        // Copy relevant vertices (simplified approach)
        submeshes[i].vertices = mesh.vertices; // In real implementation, would copy only used vertices
    }
    
    return submeshes;
}

geometry::TriangleMesh GeometrySubdivisionStrategy::merge_mesh_results(
    const std::vector<geometry::TriangleMesh>& submeshes) const {
    
    geometry::TriangleMesh merged;
    
    for (const auto& submesh : submeshes) {
        // Merge triangles
        for (const auto& triangle : submesh.triangles) {
            merged.triangles.push_back(triangle);
        }
    }
    
    // Use vertices from first submesh (they should be the same for spatial subdivision)
    if (!submeshes.empty()) {
        merged.vertices = submeshes[0].vertices;
    }
    
    return merged;
}

// LayerSubdivisionStrategy Implementation
std::vector<ProcessingTask> LayerSubdivisionStrategy::subdivide_task(const ProcessingTask& original_task) const {
    std::vector<ProcessingTask> subtasks;
    
    if (!can_subdivide(original_task)) {
        subtasks.push_back(original_task);
        return subtasks;
    }
    
    int subdivision_count = 4; // Default layer-based subdivision
    auto layer_ranges = calculate_layer_ranges(original_task.mesh, subdivision_count);
    
    for (size_t i = 0; i < layer_ranges.size(); ++i) {
        ProcessingTask subtask = original_task;
        subtask.task_id = original_task.task_id + "_layer" + std::to_string(i);
        subtask.parameters["layer_start"] = std::to_string(layer_ranges[i].first);
        subtask.parameters["layer_end"] = std::to_string(layer_ranges[i].second);
        subtask.status = ProcessingTask::Status::PENDING;
        subtask.completion_percentage = 0.0;
        subtask.is_running = false;
        
        subtasks.push_back(subtask);
    }
    
    return subtasks;
}

ProcessingTask LayerSubdivisionStrategy::merge_results(const std::vector<ProcessingTask>& subtasks) const {
    ProcessingTask merged;
    
    if (subtasks.empty()) return merged;
    
    // Sort subtasks by layer range
    auto sorted_subtasks = subtasks;
    std::sort(sorted_subtasks.begin(), sorted_subtasks.end(),
              [](const ProcessingTask& a, const ProcessingTask& b) {
                  double a_start = std::stod(a.parameters.at("layer_start"));
                  double b_start = std::stod(b.parameters.at("layer_start"));
                  return a_start < b_start;
              });
    
    // Merge results in layer order
    merged = sorted_subtasks[0];
    merged.task_id = merged.task_id.substr(0, merged.task_id.find("_layer"));
    merged.result_data.clear();
    
    for (const auto& subtask : sorted_subtasks) {
        merged.result_data += subtask.result_data;
    }
    
    merged.status = ProcessingTask::Status::COMPLETED;
    merged.completion_percentage = 100.0;
    
    return merged;
}

bool LayerSubdivisionStrategy::can_subdivide(const ProcessingTask& task) const {
    return task.can_be_subdivided && task.task_type == "slicing";
}

int LayerSubdivisionStrategy::estimate_optimal_subdivision_count(
    const ProcessingTask& task, const std::vector<WorkerNode>& available_nodes) const {
    
    int available_nodes_count = 0;
    for (const auto& node : available_nodes) {
        if (node.is_available) available_nodes_count++;
    }
    
    return std::max(2, std::min(8, available_nodes_count));
}

std::vector<std::pair<double, double>> LayerSubdivisionStrategy::calculate_layer_ranges(
    const geometry::TriangleMesh& mesh, int subdivisions) const {
    
    // Find mesh Z bounds
    double min_z = std::numeric_limits<double>::max();
    double max_z = std::numeric_limits<double>::lowest();
    
    for (const auto& vertex : mesh.vertices) {
        min_z = std::min(min_z, vertex.z);
        max_z = std::max(max_z, vertex.z);
    }
    
    double layer_height = (max_z - min_z) / subdivisions;
    std::vector<std::pair<double, double>> ranges;
    
    for (int i = 0; i < subdivisions; ++i) {
        double start_z = min_z + i * layer_height;
        double end_z = (i == subdivisions - 1) ? max_z : min_z + (i + 1) * layer_height;
        ranges.emplace_back(start_z, end_z);
    }
    
    return ranges;
}

// DistributedProcessingCluster Implementation
class DistributedProcessingCluster::Impl {
public:
    std::atomic<int> next_task_id_{1000};
    thread_local static std::random_device rd_;
    thread_local static std::mt19937 rng_;
    
    std::string generate_task_id() {
        return "task_" + std::to_string(next_task_id_++);
    }
    
    // Simulate task execution
    void simulate_task_execution(ProcessingTask& task, const WorkerNode& node) {
        task.is_running = true;
        task.status = ProcessingTask::Status::RUNNING;
        
        // Simulate processing time based on task complexity and node performance
        double base_time_ms = task.mesh.triangles.size() * 0.01; // 0.01ms per triangle
        double performance_factor = 100.0 / node.cpu_performance_score;
        double actual_time_ms = base_time_ms * performance_factor;
        
        // Add some randomness
        std::normal_distribution<double> time_variation(1.0, 0.1);
        actual_time_ms *= time_variation(rng_);
        
        // Simulate progressive completion
        const int update_steps = 20;
        double step_time = actual_time_ms / update_steps;
        
        for (int step = 0; step < update_steps && task.is_running && !task.is_cancelled; ++step) {
            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(step_time)));
            task.completion_percentage = (step + 1.0) / update_steps * 100.0;
        }
        
        // Complete the task
        if (!task.is_cancelled && task.is_running) {
            task.completion_percentage = 100.0;
            task.status = ProcessingTask::Status::COMPLETED;
            
            // Generate mock results
            task.result_data = "Mock result for " + task.task_type + " task " + task.task_id;
            
            // Set performance metrics
            task.performance_metrics["processing_time_ms"] = actual_time_ms;
            task.performance_metrics["triangles_processed"] = static_cast<double>(task.mesh.triangles.size());
            task.performance_metrics["triangles_per_second"] = task.mesh.triangles.size() / (actual_time_ms / 1000.0);
            
            task.actual_duration = std::chrono::minutes(static_cast<int>(actual_time_ms / 60000));
        }
        
        task.is_running = false;
    }
    
    // Calculate suitability score for node-task matching
    double calculate_node_task_suitability(const WorkerNode& node, const ProcessingTask& task) {
        double score = 0.0;
        
        // Resource availability
        if (node.available_cpu_cores >= task.required_cpu_cores) {
            score += 0.3;
        }
        if (node.available_memory_gb >= task.required_memory_gb) {
            score += 0.3;
        }
        
        // Performance characteristics
        score += (node.cpu_performance_score / 100.0) * 0.2;
        
        // Task type specialization
        if (std::find(node.supported_task_types.begin(), node.supported_task_types.end(), 
                     task.task_type) != node.supported_task_types.end()) {
            score += 0.1;
        }
        
        // GPU requirements
        if (task.requires_gpu) {
            if (node.has_gpu) {
                score += 0.1;
            } else {
                score = 0.0; // Cannot handle task without GPU
            }
        }
        
        // Network latency penalty
        score -= (node.network_latency_ms / 1000.0) * 0.05;
        
        return std::max(0.0, std::min(1.0, score));
    }
    
    // Simulate node discovery
    std::vector<WorkerNode> discover_mock_nodes(int count) {
        std::vector<WorkerNode> nodes;
        
        for (int i = 0; i < count; ++i) {
            WorkerNode node;
            node.node_id = "node_" + std::to_string(i + 1);
            node.node_type = (i % 3 == 0) ? "local" : "cloud";
            node.location = (node.node_type == "local") ? "local" : "us-west-2";
            
            // Randomize specifications
            std::uniform_int_distribution<int> core_dist(4, 16);
            std::uniform_real_distribution<double> mem_dist(16.0, 64.0);
            std::uniform_real_distribution<double> perf_dist(80.0, 120.0);
            
            node.total_cpu_cores = core_dist(rng_);
            node.available_cpu_cores = node.total_cpu_cores;
            node.total_memory_gb = mem_dist(rng_);
            node.available_memory_gb = node.total_memory_gb;
            node.cpu_performance_score = perf_dist(rng_);
            
            // Some nodes have GPU
            if (i % 4 == 0) {
                node.has_gpu = true;
                node.gpu_type = "nvidia-rtx4090";
                node.gpu_memory_gb = 24;
            }
            
            node.network_latency_ms = (node.node_type == "local") ? 1.0 : 50.0;
            node.network_bandwidth_mbps = 1000.0;
            node.is_online = true;
            node.is_available = true;
            node.last_heartbeat = std::chrono::system_clock::now();
            
            node.supported_task_types = {"slicing", "optimization", "analysis"};
            
            nodes.push_back(node);
        }
        
        return nodes;
    }
};

DistributedProcessingCluster::DistributedProcessingCluster(const ClusterConfig& config)
    : pimpl_(std::make_unique<Impl>()), config_(config) {
    
    utils::log_info("DistributedProcessingCluster", "Initializing distributed processing cluster");
    
    // Register default subdivision strategies
    subdivision_strategies_["slicing"] = std::make_unique<LayerSubdivisionStrategy>();
    subdivision_strategies_["analysis"] = std::make_unique<GeometrySubdivisionStrategy>();
    subdivision_strategies_["optimization"] = std::make_unique<GeometrySubdivisionStrategy>();
}

DistributedProcessingCluster::~DistributedProcessingCluster() {
    shutdown_cluster();
}

void DistributedProcessingCluster::initialize_cluster() {
    utils::log_info("DistributedProcessingCluster", "Initializing cluster");
    
    // Start management threads
    cluster_threads_.emplace_back(&DistributedProcessingCluster::cluster_management_thread, this);
    cluster_threads_.emplace_back(&DistributedProcessingCluster::task_scheduler_thread, this);
    cluster_threads_.emplace_back(&DistributedProcessingCluster::monitoring_thread_function, this);
    cluster_threads_.emplace_back(&DistributedProcessingCluster::health_check_thread, this);
    
    // Auto-discover some nodes for demonstration
    auto discovered_nodes = discover_local_nodes();
    for (const auto& node : discovered_nodes) {
        register_worker_node(node);
    }
    
    utils::log_info("DistributedProcessingCluster", 
                    "Cluster initialized with " + std::to_string(worker_nodes_.size()) + " nodes");
}

void DistributedProcessingCluster::shutdown_cluster() {
    if (shutdown_requested_) return;
    
    utils::log_info("DistributedProcessingCluster", "Shutting down cluster");
    
    shutdown_requested_ = true;
    queue_condition_.notify_all();
    
    // Join all threads
    for (auto& thread : cluster_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    
    utils::log_info("DistributedProcessingCluster", "Cluster shutdown complete");
}

std::string DistributedProcessingCluster::register_worker_node(const WorkerNode& node_spec) {
    WorkerNode node = node_spec;
    if (node.node_id.empty()) {
        node.node_id = "node_" + std::to_string(worker_nodes_.size() + 1);
    }
    
    node.last_heartbeat = std::chrono::system_clock::now();
    worker_nodes_[node.node_id] = node;
    
    trigger_event(ClusterEvent::NODE_JOINED, node.node_id, "");
    
    utils::log_info("DistributedProcessingCluster", 
                    "Registered worker node: " + node.node_id + " (" + node.node_type + ")");
    
    return node.node_id;
}

void DistributedProcessingCluster::unregister_worker_node(const std::string& node_id) {
    auto it = worker_nodes_.find(node_id);
    if (it != worker_nodes_.end()) {
        // Migrate running tasks
        migrate_tasks_from_failed_node(node_id);
        
        worker_nodes_.erase(it);
        trigger_event(ClusterEvent::NODE_LEFT, node_id, "User requested");
        
        utils::log_info("DistributedProcessingCluster", "Unregistered worker node: " + node_id);
    }
}

std::string DistributedProcessingCluster::submit_task(const ProcessingTask& task) {
    ProcessingTask new_task = task;
    new_task.task_id = pimpl_->generate_task_id();
    new_task.created_at = std::chrono::system_clock::now();
    new_task.status = ProcessingTask::Status::QUEUED;
    
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        tasks_[new_task.task_id] = new_task;
        
        // Add to priority queue
        int priority = (new_task.priority == "critical") ? 4 :
                      (new_task.priority == "high") ? 3 :
                      (new_task.priority == "medium") ? 2 : 1;
        task_queue_.push({priority, new_task.task_id});
    }
    
    queue_condition_.notify_one();
    trigger_event(ClusterEvent::TASK_STARTED, new_task.task_id, new_task.task_type);
    
    utils::log_info("DistributedProcessingCluster", 
                    "Submitted task: " + new_task.task_id + " (" + new_task.task_type + ")");
    
    return new_task.task_id;
}

ProcessingTask DistributedProcessingCluster::get_task_status(const std::string& task_id) const {
    auto it = tasks_.find(task_id);
    if (it != tasks_.end()) {
        return it->second;
    }
    
    ProcessingTask not_found;
    not_found.status = ProcessingTask::Status::FAILED;
    not_found.error_messages.push_back("Task not found: " + task_id);
    return not_found;
}

void DistributedProcessingCluster::cancel_task(const std::string& task_id) {
    auto it = tasks_.find(task_id);
    if (it != tasks_.end()) {
        it->second.is_cancelled = true;
        it->second.status = ProcessingTask::Status::CANCELLED;
        utils::log_info("DistributedProcessingCluster", "Cancelled task: " + task_id);
    }
}

std::vector<WorkerNode> DistributedProcessingCluster::discover_local_nodes() {
    utils::log_info("DistributedProcessingCluster", "Discovering local worker nodes");
    
    // For demonstration, create mock local nodes
    return pimpl_->discover_mock_nodes(3);
}

std::vector<WorkerNode> DistributedProcessingCluster::discover_cloud_nodes() {
    utils::log_info("DistributedProcessingCluster", "Discovering cloud worker nodes");
    
    // For demonstration, create mock cloud nodes
    auto cloud_nodes = pimpl_->discover_mock_nodes(2);
    for (auto& node : cloud_nodes) {
        node.node_type = "cloud";
        node.cost_per_hour_usd = 0.1; // 10 cents per hour
        node.network_latency_ms = 100.0; // Higher latency for cloud
    }
    
    return cloud_nodes;
}

DistributedProcessingCluster::TaskSchedulingResult DistributedProcessingCluster::schedule_task(
    const ProcessingTask& task) {
    
    TaskSchedulingResult result;
    result.scheduling_strategy_used = config_.scheduling_algorithm;
    
    // Find suitable nodes
    auto suitable_nodes = find_suitable_nodes(task);
    if (suitable_nodes.empty()) {
        result.estimated_completion_time_minutes = -1; // Indicates scheduling failure
        return result;
    }
    
    // Check if task should be subdivided
    bool should_subdivide = config_.enable_task_subdivision &&
                           suitable_nodes.size() >= config_.task_subdivision_threshold;
    
    auto strategy_it = subdivision_strategies_.find(task.task_type);
    if (should_subdivide && strategy_it != subdivision_strategies_.end() &&
        strategy_it->second->can_subdivide(task)) {
        
        // Subdivide the task
        result.subtasks = strategy_it->second->subdivide_task(task);
        
        // Assign subtasks to different nodes
        for (size_t i = 0; i < result.subtasks.size() && i < suitable_nodes.size(); ++i) {
            result.assigned_node_ids.push_back(suitable_nodes[i]);
        }
        
        // Estimate completion time (parallel execution)
        double max_time = 0.0;
        for (size_t i = 0; i < result.subtasks.size(); ++i) {
            auto node_it = worker_nodes_.find(suitable_nodes[i % suitable_nodes.size()]);
            if (node_it != worker_nodes_.end()) {
                double time = estimate_task_completion_time(result.subtasks[i], node_it->second);
                max_time = std::max(max_time, time);
            }
        }
        result.estimated_completion_time_minutes = max_time;
        
    } else {
        // Single node execution
        result.subtasks.push_back(task);
        result.assigned_node_ids.push_back(suitable_nodes[0]);
        
        auto node_it = worker_nodes_.find(suitable_nodes[0]);
        if (node_it != worker_nodes_.end()) {
            result.estimated_completion_time_minutes = estimate_task_completion_time(task, node_it->second);
        }
    }
    
    // Calculate estimated cost
    result.estimated_cost_usd = 0.0;
    for (const auto& node_id : result.assigned_node_ids) {
        auto node_it = worker_nodes_.find(node_id);
        if (node_it != worker_nodes_.end()) {
            result.estimated_cost_usd += calculate_task_cost(task, node_it->second);
        }
    }
    
    return result;
}

void DistributedProcessingCluster::cluster_management_thread() {
    utils::log_info("DistributedProcessingCluster", "Cluster management thread started");
    
    while (!shutdown_requested_) {
        try {
            // Perform cluster management tasks
            update_cluster_metrics();
            
            // Auto-scaling logic
            if (config_.enable_dynamic_scaling) {
                // Simple auto-scaling based on queue size
                int queued_tasks = 0;
                for (const auto& [task_id, task] : tasks_) {
                    if (task.status == ProcessingTask::Status::QUEUED) {
                        queued_tasks++;
                    }
                }
                
                if (queued_tasks > static_cast<int>(worker_nodes_.size() * 2)) {
                    // Need more nodes
                    utils::log_info("DistributedProcessingCluster", 
                                   "High queue pressure, considering scaling up");
                }
            }
            
            std::this_thread::sleep_for(std::chrono::seconds(30));
            
        } catch (const std::exception& e) {
            utils::log_error("DistributedProcessingCluster", 
                           "Error in cluster management: " + std::string(e.what()));
        }
    }
    
    utils::log_info("DistributedProcessingCluster", "Cluster management thread ended");
}

void DistributedProcessingCluster::task_scheduler_thread() {
    utils::log_info("DistributedProcessingCluster", "Task scheduler thread started");
    
    while (!shutdown_requested_) {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        queue_condition_.wait(lock, [this] { 
            return !task_queue_.empty() || shutdown_requested_; 
        });
        
        if (shutdown_requested_) break;
        
        if (task_queue_.empty()) continue;
        
        // Get highest priority task
        auto [priority, task_id] = task_queue_.top();
        task_queue_.pop();
        
        auto task_it = tasks_.find(task_id);
        if (task_it == tasks_.end()) continue;
        
        ProcessingTask& task = task_it->second;
        lock.unlock();
        
        // Schedule the task
        auto scheduling_result = schedule_task(task);
        
        if (scheduling_result.assigned_node_ids.empty()) {
            // Scheduling failed
            task.status = ProcessingTask::Status::FAILED;
            task.error_messages.push_back("No suitable nodes available");
            trigger_event(ClusterEvent::TASK_FAILED, task_id, "Scheduling failed");
            continue;
        }
        
        // Execute the task(s)
        if (scheduling_result.subtasks.size() > 1) {
            // Distributed execution
            task.status = ProcessingTask::Status::DISTRIBUTED;
            
            std::vector<std::thread> subtask_threads;
            for (size_t i = 0; i < scheduling_result.subtasks.size(); ++i) {
                const auto& subtask = scheduling_result.subtasks[i];
                const auto& node_id = scheduling_result.assigned_node_ids[i % scheduling_result.assigned_node_ids.size()];
                
                subtask_threads.emplace_back([this, subtask, node_id]() mutable {
                    execute_task_on_node(subtask, node_id);
                });
            }
            
            // Wait for all subtasks to complete in a separate thread
            std::thread merge_thread([this, task_id, scheduling_result, subtask_threads = std::move(subtask_threads)]() mutable {
                for (auto& thread : subtask_threads) {
                    if (thread.joinable()) {
                        thread.join();
                    }
                }
                
                // Merge results
                auto task_it = tasks_.find(task_id);
                if (task_it != tasks_.end()) {
                    task_it->second.status = ProcessingTask::Status::MERGING_RESULTS;
                    
                    // Get subdivision strategy and merge results
                    auto strategy_it = subdivision_strategies_.find(task_it->second.task_type);
                    if (strategy_it != subdivision_strategies_.end()) {
                        auto merged_task = strategy_it->second->merge_results(scheduling_result.subtasks);
                        task_it->second.result_data = merged_task.result_data;
                        task_it->second.performance_metrics = merged_task.performance_metrics;
                    }
                    
                    handle_task_completion(task_it->second);
                }
            });
            merge_thread.detach();
            
        } else {
            // Single node execution
            execute_task_on_node(task, scheduling_result.assigned_node_ids[0]);
        }
    }
    
    utils::log_info("DistributedProcessingCluster", "Task scheduler thread ended");
}

void DistributedProcessingCluster::execute_task_on_node(const ProcessingTask& task, const std::string& node_id) {
    auto node_it = worker_nodes_.find(node_id);
    if (node_it == worker_nodes_.end()) {
        utils::log_error("DistributedProcessingCluster", "Node not found: " + node_id);
        return;
    }
    
    WorkerNode& node = node_it->second;
    
    // Update node status
    node.is_available = false;
    node.assigned_tasks.push_back(task.task_id);
    node.current_primary_task = task.task_id;
    
    utils::log_info("DistributedProcessingCluster", 
                    "Executing task " + task.task_id + " on node " + node_id);
    
    try {
        // Find the task in our task map and execute it
        auto task_it = tasks_.find(task.task_id);
        if (task_it != tasks_.end()) {
            pimpl_->simulate_task_execution(task_it->second, node);
            handle_task_completion(task_it->second);
        }
    } catch (const std::exception& e) {
        handle_task_failure(task, e.what());
    }
    
    // Update node status
    node.is_available = true;
    node.assigned_tasks.erase(
        std::remove(node.assigned_tasks.begin(), node.assigned_tasks.end(), task.task_id),
        node.assigned_tasks.end());
    node.current_primary_task.clear();
    node.completed_tasks++;
}

void DistributedProcessingCluster::handle_task_completion(const ProcessingTask& task) {
    trigger_event(ClusterEvent::TASK_COMPLETED, task.task_id, task.task_type);
    
    utils::log_info("DistributedProcessingCluster", 
                    "Task completed: " + task.task_id + 
                    " (duration: " + std::to_string(task.actual_duration.count()) + " min)");
    
    if (task.completion_callback) {
        task.completion_callback(task);
    }
}

void DistributedProcessingCluster::handle_task_failure(const ProcessingTask& task, const std::string& error_message) {
    auto task_it = tasks_.find(task.task_id);
    if (task_it != tasks_.end()) {
        task_it->second.status = ProcessingTask::Status::FAILED;
        task_it->second.error_messages.push_back(error_message);
    }
    
    trigger_event(ClusterEvent::TASK_FAILED, task.task_id, error_message);
    
    utils::log_error("DistributedProcessingCluster", 
                     "Task failed: " + task.task_id + " - " + error_message);
    
    if (task.error_callback) {
        task.error_callback(task);
    }
}

void DistributedProcessingCluster::monitoring_thread_function() {
    utils::log_info("DistributedProcessingCluster", "Monitoring thread started");
    
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(config_.monitoring_interval);
        
        try {
            update_cluster_metrics();
            
            // Check for overloaded cluster
            if (current_metrics_.average_cpu_utilization > 90.0) {
                trigger_event(ClusterEvent::CLUSTER_OVERLOADED, "", 
                             "CPU utilization: " + std::to_string(current_metrics_.average_cpu_utilization) + "%");
            }
            
            // Check for underutilized cluster
            if (current_metrics_.average_cpu_utilization < 20.0 && current_metrics_.idle_nodes > current_metrics_.active_nodes / 2) {
                trigger_event(ClusterEvent::CLUSTER_UNDERUTILIZED, "", 
                             "Consider scaling down");
            }
            
        } catch (const std::exception& e) {
            utils::log_error("DistributedProcessingCluster", 
                           "Error in monitoring: " + std::string(e.what()));
        }
    }
    
    utils::log_info("DistributedProcessingCluster", "Monitoring thread ended");
}

void DistributedProcessingCluster::health_check_thread() {
    utils::log_info("DistributedProcessingCluster", "Health check thread started");
    
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::seconds(60)); // Check every minute
        
        auto now = std::chrono::system_clock::now();
        
        for (auto& [node_id, node] : worker_nodes_) {
            auto time_since_heartbeat = std::chrono::duration_cast<std::chrono::seconds>(
                now - node.last_heartbeat);
            
            if (time_since_heartbeat.count() > 120) { // 2 minutes without heartbeat
                if (node.is_online) {
                    utils::log_warning("DistributedProcessingCluster", 
                                      "Node appears offline: " + node_id);
                    handle_node_failure(node_id);
                }
            }
        }
    }
    
    utils::log_info("DistributedProcessingCluster", "Health check thread ended");
}

std::vector<std::string> DistributedProcessingCluster::find_suitable_nodes(const ProcessingTask& task) const {
    std::vector<std::pair<std::string, double>> node_scores;
    
    for (const auto& [node_id, node] : worker_nodes_) {
        if (!node.is_online || !node.is_available) continue;
        
        if (can_node_handle_task(node, task)) {
            double score = calculate_node_suitability_score(node, task);
            node_scores.emplace_back(node_id, score);
        }
    }
    
    // Sort by suitability score (descending)
    std::sort(node_scores.begin(), node_scores.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    
    std::vector<std::string> suitable_nodes;
    for (const auto& [node_id, score] : node_scores) {
        suitable_nodes.push_back(node_id);
    }
    
    return suitable_nodes;
}

bool DistributedProcessingCluster::can_node_handle_task(const WorkerNode& node, const ProcessingTask& task) const {
    // Check resource requirements
    if (node.available_cpu_cores < task.required_cpu_cores) return false;
    if (node.available_memory_gb < task.required_memory_gb) return false;
    if (task.requires_gpu && !node.has_gpu) return false;
    
    // Check task type support
    if (!node.supported_task_types.empty()) {
        bool supports_type = std::find(node.supported_task_types.begin(),
                                     node.supported_task_types.end(),
                                     task.task_type) != node.supported_task_types.end();
        if (!supports_type) return false;
    }
    
    return true;
}

double DistributedProcessingCluster::calculate_node_suitability_score(const WorkerNode& node, const ProcessingTask& task) const {
    return pimpl_->calculate_node_task_suitability(node, task);
}

void DistributedProcessingCluster::update_cluster_metrics() {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    
    current_metrics_ = ClusterPerformanceMetrics{};
    current_metrics_.total_nodes = static_cast<int>(worker_nodes_.size());
    
    double total_cpu = 0.0, total_memory = 0.0;
    int active_nodes = 0, idle_nodes = 0;
    
    for (const auto& [node_id, node] : worker_nodes_) {
        if (node.is_online) {
            active_nodes++;
            if (node.is_available) {
                idle_nodes++;
            }
            total_cpu += node.cpu_utilization;
            total_memory += node.memory_utilization;
        }
    }
    
    current_metrics_.active_nodes = active_nodes;
    current_metrics_.idle_nodes = idle_nodes;
    
    if (active_nodes > 0) {
        current_metrics_.average_cpu_utilization = total_cpu / active_nodes;
        current_metrics_.average_memory_utilization = total_memory / active_nodes;
    }
    
    // Count tasks by status
    for (const auto& [task_id, task] : tasks_) {
        switch (task.status) {
            case ProcessingTask::Status::PENDING:
            case ProcessingTask::Status::QUEUED:
                current_metrics_.pending_tasks++;
                break;
            case ProcessingTask::Status::RUNNING:
            case ProcessingTask::Status::DISTRIBUTED:
            case ProcessingTask::Status::MERGING_RESULTS:
                current_metrics_.running_tasks++;
                break;
            case ProcessingTask::Status::COMPLETED:
                current_metrics_.completed_tasks_last_hour++;
                break;
            case ProcessingTask::Status::FAILED:
                current_metrics_.failed_tasks_last_hour++;
                break;
            default:
                break;
        }
    }
    
    // Calculate throughput
    if (current_metrics_.completed_tasks_last_hour > 0) {
        current_metrics_.cluster_throughput_tasks_per_hour = current_metrics_.completed_tasks_last_hour;
    }
}

void DistributedProcessingCluster::handle_node_failure(const std::string& node_id) {
    auto it = worker_nodes_.find(node_id);
    if (it != worker_nodes_.end()) {
        it->second.is_online = false;
        it->second.is_available = false;
        
        migrate_tasks_from_failed_node(node_id);
        trigger_event(ClusterEvent::NODE_FAILED, node_id, "Heartbeat timeout");
        
        utils::log_error("DistributedProcessingCluster", "Node failed: " + node_id);
    }
}

void DistributedProcessingCluster::migrate_tasks_from_failed_node(const std::string& failed_node_id) {
    std::vector<std::string> tasks_to_migrate;
    
    // Find tasks assigned to failed node
    for (auto& [task_id, task] : tasks_) {
        // Check if task is running on the failed node
        bool task_on_failed_node = false;
        auto node_it = worker_nodes_.find(failed_node_id);
        if (node_it != worker_nodes_.end()) {
            auto& node = node_it->second;
            if (std::find(node.assigned_tasks.begin(), node.assigned_tasks.end(), task_id) != 
                node.assigned_tasks.end()) {
                task_on_failed_node = true;
            }
        }
        
        if (task_on_failed_node && 
            (task.status == ProcessingTask::Status::RUNNING || 
             task.status == ProcessingTask::Status::DISTRIBUTED)) {
            
            task.status = ProcessingTask::Status::QUEUED;
            task.is_running = false;
            task.completion_percentage = 0.0;
            
            tasks_to_migrate.push_back(task_id);
        }
    }
    
    // Re-queue the migrated tasks
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        for (const auto& task_id : tasks_to_migrate) {
            task_queue_.push({2, task_id}); // Medium priority for retries
        }
    }
    
    if (!tasks_to_migrate.empty()) {
        queue_condition_.notify_all();
        utils::log_info("DistributedProcessingCluster", 
                        "Migrated " + std::to_string(tasks_to_migrate.size()) + 
                        " tasks from failed node: " + failed_node_id);
    }
}

void DistributedProcessingCluster::trigger_event(ClusterEvent event, const std::string& source_id, const std::string& data) {
    auto it = event_callbacks_.find(event);
    if (it != event_callbacks_.end() && it->second) {
        try {
            it->second(event, source_id, data);
        } catch (const std::exception& e) {
            utils::log_error("DistributedProcessingCluster", 
                           "Error in event callback: " + std::string(e.what()));
        }
    }
}

std::string DistributedProcessingCluster::generate_task_id() const {
    return pimpl_->generate_task_id();
}

double DistributedProcessingCluster::estimate_task_completion_time(const ProcessingTask& task, const WorkerNode& node) const {
    // Base time calculation based on task complexity
    double base_time_minutes = task.mesh.triangles.size() * 0.0001; // 0.1ms per triangle
    
    // Adjust for node performance
    double performance_factor = 100.0 / node.cpu_performance_score;
    double estimated_time = base_time_minutes * performance_factor;
    
    // Add overhead for data transfer
    double transfer_time = estimate_data_transfer_time(task, node);
    estimated_time += transfer_time;
    
    return estimated_time;
}

double DistributedProcessingCluster::estimate_data_transfer_time(const ProcessingTask& task, const WorkerNode& node) const {
    // Estimate mesh data size (simplified)
    double mesh_size_mb = task.mesh.triangles.size() * 0.001; // 1KB per triangle
    
    if (node.node_type == "local") {
        return 0.1; // Minimal transfer time for local nodes
    } else {
        // Network transfer time
        return mesh_size_mb / (node.network_bandwidth_mbps / 8.0) / 60.0; // Convert to minutes
    }
}

double DistributedProcessingCluster::calculate_task_cost(const ProcessingTask& task, const WorkerNode& node) const {
    if (node.cost_per_hour_usd == 0.0) {
        return 0.0; // Free local nodes
    }
    
    double estimated_time_hours = estimate_task_completion_time(task, node) / 60.0;
    return estimated_time_hours * node.cost_per_hour_usd;
}

DistributedProcessingCluster::ClusterPerformanceMetrics DistributedProcessingCluster::get_cluster_metrics() const {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    return current_metrics_;
}

bool DistributedProcessingCluster::is_cluster_ready() const {
    return !worker_nodes_.empty() && !shutdown_requested_;
}

std::vector<WorkerNode> DistributedProcessingCluster::get_available_nodes() const {
    std::vector<WorkerNode> available;
    for (const auto& [node_id, node] : worker_nodes_) {
        if (node.is_online && node.is_available) {
            available.push_back(node);
        }
    }
    return available;
}

void DistributedProcessingCluster::register_event_callback(ClusterEvent event, EventCallback callback) {
    event_callbacks_[event] = callback;
}

// Utility functions implementation
namespace distributed_utils {

std::string serialize_task(const ProcessingTask& task) {
    // Simplified serialization - in reality would use protobuf or similar
    std::stringstream ss;
    ss << "TASK:" << task.task_id << "|" << task.task_type << "|" 
       << task.mesh.triangles.size() << "|" << task.priority;
    return ss.str();
}

ProcessingTask deserialize_task(const std::string& serialized_data) {
    ProcessingTask task;
    
    // Simple parsing of our serialized format
    if (serialized_data.substr(0, 5) == "TASK:") {
        std::istringstream ss(serialized_data.substr(5));
        std::string token;
        
        if (std::getline(ss, token, '|')) task.task_id = token;
        if (std::getline(ss, token, '|')) task.task_type = token;
        if (std::getline(ss, token, '|')) {
            int triangle_count = std::stoi(token);
            task.mesh.triangles.resize(triangle_count);
        }
        if (std::getline(ss, token, '|')) task.priority = token;
    }
    
    return task;
}

bool test_node_connectivity(const std::string& endpoint, int timeout_ms) {
    // Simulate network connectivity test
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    // 95% success rate for simulation
    return (std::rand() % 100) < 95;
}

double measure_network_latency(const std::string& endpoint) {
    // Simulate latency measurement
    if (endpoint.find("local") != std::string::npos) {
        return 1.0; // 1ms for local
    } else {
        return 50.0 + (std::rand() % 100); // 50-150ms for network
    }
}

double estimate_memory_usage(const ProcessingTask& task) {
    // Estimate based on mesh complexity
    double base_memory = 1.0; // 1GB base
    double mesh_factor = task.mesh.triangles.size() * 0.00001; // 10KB per triangle
    return base_memory + mesh_factor;
}

std::chrono::minutes estimate_processing_time(const ProcessingTask& task, const WorkerNode& node) {
    double base_time = task.mesh.triangles.size() * 0.001; // 1ms per triangle
    double performance_factor = 100.0 / node.cpu_performance_score;
    double total_seconds = base_time * performance_factor;
    
    return std::chrono::minutes(static_cast<int>(total_seconds / 60.0));
}

double calculate_cluster_efficiency(const std::vector<WorkerNode>& nodes, 
                                   const std::vector<ProcessingTask>& completed_tasks) {
    if (nodes.empty() || completed_tasks.empty()) return 0.0;
    
    // Calculate average utilization
    double total_utilization = 0.0;
    for (const auto& node : nodes) {
        total_utilization += node.cpu_utilization;
    }
    
    double average_utilization = total_utilization / nodes.size();
    
    // Success rate
    int successful_tasks = 0;
    for (const auto& task : completed_tasks) {
        if (task.status == ProcessingTask::Status::COMPLETED) {
            successful_tasks++;
        }
    }
    
    double success_rate = static_cast<double>(successful_tasks) / completed_tasks.size();
    
    // Combine metrics
    return (average_utilization / 100.0 * 0.7) + (success_rate * 0.3);
}

std::vector<std::string> select_nodes_least_loaded(const std::vector<WorkerNode>& nodes, int count) {
    auto sorted_nodes = nodes;
    std::sort(sorted_nodes.begin(), sorted_nodes.end(),
              [](const WorkerNode& a, const WorkerNode& b) {
                  return a.cpu_utilization < b.cpu_utilization;
              });
    
    std::vector<std::string> selected;
    for (int i = 0; i < count && i < static_cast<int>(sorted_nodes.size()); ++i) {
        if (sorted_nodes[i].is_available) {
            selected.push_back(sorted_nodes[i].node_id);
        }
    }
    
    return selected;
}

} // namespace distributed_utils

} // namespace distributed
} // namespace mako