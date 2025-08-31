#pragma once

#include "../core/geometry/geometry_types.hpp"
#include "../core/config/print_config.hpp"
#include "../ai/learning/neural_network_optimizer.hpp"
#include "../ai/learning/reinforcement_optimizer.hpp"
#include "../cloud/training_infrastructure.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <thread>
#include <atomic>
#include <chrono>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>

namespace mako {
namespace distributed {

// Distributed task definition
struct ProcessingTask {
    std::string task_id;
    std::string task_type;                    // "slicing", "optimization", "analysis", "simulation"
    std::string priority;                     // "low", "medium", "high", "critical"
    
    // Input data
    geometry::TriangleMesh mesh;
    core::MakoSlicingConfig config;
    std::unordered_map<std::string, std::string> parameters;
    
    // Task metadata
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point deadline;
    std::string submitter_id;
    std::string session_id;
    
    // Resource requirements
    int required_cpu_cores = 2;
    double required_memory_gb = 4.0;
    bool requires_gpu = false;
    std::string gpu_requirements;             // "nvidia", "amd", "intel"
    
    // Processing constraints
    double max_processing_time_minutes = 30.0;
    bool allow_partial_results = false;
    bool requires_deterministic_output = true;
    
    // Distributed processing options
    bool can_be_subdivided = true;           // Can task be split into subtasks
    bool requires_sequential_processing = false;
    int max_parallel_workers = 8;
    std::vector<std::string> dependencies;   // Task IDs this depends on
    
    // Progress tracking
    std::atomic<double> completion_percentage{0.0};
    std::atomic<bool> is_running{false};
    std::atomic<bool> is_cancelled{false};
    
    enum class Status {
        PENDING,
        QUEUED,
        DISTRIBUTED,
        RUNNING,
        MERGING_RESULTS,
        COMPLETED,
        FAILED,
        CANCELLED,
        TIMEOUT
    } status = Status::PENDING;
    
    // Results and output
    std::string result_data;                 // Serialized results
    std::string output_path;
    std::vector<std::string> error_messages;
    std::unordered_map<std::string, double> performance_metrics;
    
    // Cost and resource tracking
    double estimated_cost_usd = 0.0;
    double actual_cost_usd = 0.0;
    std::chrono::minutes estimated_duration{0};
    std::chrono::minutes actual_duration{0};
    
    // Callback functions
    std::function<void(const ProcessingTask&)> progress_callback;
    std::function<void(const ProcessingTask&)> completion_callback;
    std::function<void(const ProcessingTask&)> error_callback;
};

// Distributed worker node specification
struct WorkerNode {
    std::string node_id;
    std::string node_type;                   // "local", "cloud", "hybrid"
    std::string location;                    // Geographic location or "local"
    
    // Hardware capabilities
    int total_cpu_cores = 8;
    int available_cpu_cores = 8;
    double total_memory_gb = 32.0;
    double available_memory_gb = 32.0;
    
    bool has_gpu = false;
    std::string gpu_type;                    // "nvidia-rtx4090", "nvidia-tesla", etc.
    int gpu_memory_gb = 0;
    double gpu_utilization = 0.0;           // 0-100%
    
    // Performance characteristics
    double cpu_performance_score = 100.0;   // Relative to baseline
    double memory_bandwidth_gbps = 50.0;
    double network_bandwidth_mbps = 1000.0;
    double network_latency_ms = 10.0;
    
    // Current status
    std::atomic<bool> is_online{true};
    std::atomic<bool> is_available{true};
    std::atomic<double> cpu_utilization{0.0}; // 0-100%
    std::atomic<double> memory_utilization{0.0}; // 0-100%
    
    // Task management
    std::vector<std::string> assigned_tasks;
    std::string current_primary_task;
    int max_concurrent_tasks = 4;
    
    // Reliability and performance tracking
    int completed_tasks = 0;
    int failed_tasks = 0;
    double average_task_completion_time_min = 0.0;
    double reliability_score = 1.0;          // 0-1, based on task success rate
    
    // Specializations
    std::vector<std::string> specialized_capabilities; // "gpu_acceleration", "large_memory", etc.
    std::vector<std::string> supported_task_types;
    
    // Cost and billing
    double cost_per_hour_usd = 0.0;         // 0 for local nodes
    double cost_per_gb_transfer_usd = 0.0;
    std::string billing_model;              // "pay_per_use", "reserved", "spot"
    
    // Connection information
    std::string connection_endpoint;
    std::string authentication_token;
    std::chrono::system_clock::time_point last_heartbeat;
    
    // Node-specific configuration
    std::unordered_map<std::string, std::string> node_config;
};

// Task subdivision and merge strategies
class TaskSubdivisionStrategy {
public:
    virtual ~TaskSubdivisionStrategy() = default;
    
    virtual std::vector<ProcessingTask> subdivide_task(const ProcessingTask& original_task) const = 0;
    virtual ProcessingTask merge_results(const std::vector<ProcessingTask>& subtasks) const = 0;
    
    virtual bool can_subdivide(const ProcessingTask& task) const = 0;
    virtual int estimate_optimal_subdivision_count(const ProcessingTask& task, 
                                                  const std::vector<WorkerNode>& available_nodes) const = 0;
};

// Geometry-based task subdivision
class GeometrySubdivisionStrategy : public TaskSubdivisionStrategy {
public:
    std::vector<ProcessingTask> subdivide_task(const ProcessingTask& original_task) const override;
    ProcessingTask merge_results(const std::vector<ProcessingTask>& subtasks) const override;
    bool can_subdivide(const ProcessingTask& task) const override;
    int estimate_optimal_subdivision_count(const ProcessingTask& task, 
                                         const std::vector<WorkerNode>& available_nodes) const override;
    
private:
    std::vector<geometry::TriangleMesh> subdivide_mesh_spatially(const geometry::TriangleMesh& mesh, int parts) const;
    geometry::TriangleMesh merge_mesh_results(const std::vector<geometry::TriangleMesh>& submeshes) const;
};

// Layer-based task subdivision for slicing
class LayerSubdivisionStrategy : public TaskSubdivisionStrategy {
public:
    std::vector<ProcessingTask> subdivide_task(const ProcessingTask& original_task) const override;
    ProcessingTask merge_results(const std::vector<ProcessingTask>& subtasks) const override;
    bool can_subdivide(const ProcessingTask& task) const override;
    int estimate_optimal_subdivision_count(const ProcessingTask& task, 
                                         const std::vector<WorkerNode>& available_nodes) const override;
    
private:
    std::vector<std::pair<double, double>> calculate_layer_ranges(
        const geometry::TriangleMesh& mesh, int subdivisions) const;
};

// Distributed processing cluster manager
class DistributedProcessingCluster {
public:
    struct ClusterConfig {
        // Cluster settings
        int max_worker_nodes = 100;
        int max_concurrent_tasks = 1000;
        std::string cluster_name = "MakoDistributed";
        
        // Load balancing
        std::string load_balancing_algorithm = "least_loaded"; // "round_robin", "capability_aware"
        bool enable_dynamic_scaling = true;
        bool enable_fault_tolerance = true;
        int max_task_retry_attempts = 3;
        
        // Task scheduling
        std::string scheduling_algorithm = "priority_fair"; // "fifo", "shortest_first", "deadline_aware"
        bool enable_task_preemption = true;
        double cpu_overcommit_ratio = 1.2;      // Allow 20% overcommit
        double memory_overcommit_ratio = 1.1;   // Allow 10% overcommit
        
        // Performance optimization
        bool enable_task_subdivision = true;
        bool enable_result_caching = true;
        bool enable_data_locality_optimization = true;
        int task_subdivision_threshold = 4;     // Min cores required before subdivision
        
        // Network and communication
        int max_network_retry_attempts = 5;
        std::chrono::seconds network_timeout{30};
        bool enable_compression = true;
        double compression_threshold_mb = 10.0;
        
        // Monitoring and logging
        bool enable_detailed_monitoring = true;
        bool enable_performance_profiling = true;
        std::chrono::seconds monitoring_interval{10};
        std::string log_level = "info";         // "debug", "info", "warning", "error"
        
        // Security
        bool enable_encryption = true;
        bool verify_node_certificates = true;
        std::string encryption_algorithm = "AES-256";
        
        // Cost optimization
        bool enable_cost_optimization = true;
        double max_cost_per_task_usd = 10.0;
        bool prefer_local_nodes = true;
        std::string cost_optimization_strategy = "minimize_total"; // "minimize_time", "balanced"
    };
    
    explicit DistributedProcessingCluster(const ClusterConfig& config = ClusterConfig{});
    ~DistributedProcessingCluster();
    
    // Cluster lifecycle
    void initialize_cluster();
    void shutdown_cluster();
    bool is_cluster_ready() const;
    
    // Node management
    std::string register_worker_node(const WorkerNode& node_spec);
    void unregister_worker_node(const std::string& node_id);
    void update_node_status(const std::string& node_id, const WorkerNode& updated_status);
    
    std::vector<WorkerNode> get_available_nodes() const;
    std::vector<WorkerNode> get_nodes_by_capability(const std::string& capability) const;
    WorkerNode get_node_status(const std::string& node_id) const;
    
    // Auto-discovery
    std::vector<WorkerNode> discover_local_nodes();
    std::vector<WorkerNode> discover_cloud_nodes();
    void enable_auto_node_discovery(bool enabled);
    
    // Task management
    std::string submit_task(const ProcessingTask& task);
    ProcessingTask get_task_status(const std::string& task_id) const;
    void cancel_task(const std::string& task_id);
    void set_task_priority(const std::string& task_id, const std::string& priority);
    
    std::vector<ProcessingTask> get_pending_tasks() const;
    std::vector<ProcessingTask> get_running_tasks() const;
    std::vector<ProcessingTask> get_completed_tasks() const;
    
    // Batch processing
    std::vector<std::string> submit_task_batch(const std::vector<ProcessingTask>& tasks);
    void wait_for_task_completion(const std::string& task_id, 
                                 std::chrono::milliseconds timeout = std::chrono::milliseconds{0});
    void wait_for_batch_completion(const std::vector<std::string>& task_ids);
    
    // Task subdivision and distributed processing
    void register_subdivision_strategy(const std::string& task_type, 
                                     std::unique_ptr<TaskSubdivisionStrategy> strategy);
    
    bool enable_task_subdivision_for_type(const std::string& task_type, bool enabled);
    
    // Scheduling and load balancing
    struct TaskSchedulingResult {
        std::vector<std::string> assigned_node_ids;
        std::vector<ProcessingTask> subtasks;
        double estimated_completion_time_minutes;
        double estimated_cost_usd;
        std::string scheduling_strategy_used;
    };
    
    TaskSchedulingResult schedule_task(const ProcessingTask& task);
    void rebalance_cluster_load();
    
    // Performance monitoring
    struct ClusterPerformanceMetrics {
        int total_nodes;
        int active_nodes;
        int idle_nodes;
        
        double average_cpu_utilization;
        double average_memory_utilization;
        double average_network_utilization;
        
        int pending_tasks;
        int running_tasks;
        int completed_tasks_last_hour;
        int failed_tasks_last_hour;
        
        double average_task_completion_time_min;
        double average_task_queue_time_min;
        double cluster_throughput_tasks_per_hour;
        
        double total_cost_last_hour_usd;
        double cost_per_completed_task_usd;
        
        std::unordered_map<std::string, int> task_types_processed;
        std::unordered_map<std::string, double> performance_by_task_type;
    };
    
    ClusterPerformanceMetrics get_cluster_metrics() const;
    
    struct DetailedPerformanceReport {
        ClusterPerformanceMetrics summary;
        
        // Node-level performance
        std::unordered_map<std::string, WorkerNode> node_performance;
        std::vector<std::string> top_performing_nodes;
        std::vector<std::string> underperforming_nodes;
        
        // Task analysis
        std::unordered_map<std::string, double> task_completion_times_by_type;
        std::unordered_map<std::string, double> task_success_rates_by_type;
        std::vector<std::string> bottleneck_analysis;
        
        // Resource utilization
        std::string resource_utilization_summary;
        std::vector<std::string> optimization_recommendations;
        
        // Cost analysis
        std::string cost_breakdown;
        std::vector<std::string> cost_optimization_suggestions;
        
        // Trends and predictions
        std::vector<std::string> performance_trends;
        std::string capacity_forecast;
    };
    
    DetailedPerformanceReport generate_performance_report() const;
    
    // Fault tolerance and recovery
    void enable_fault_tolerance(bool enabled);
    void handle_node_failure(const std::string& node_id);
    void migrate_tasks_from_failed_node(const std::string& failed_node_id);
    
    struct FailureRecoveryPlan {
        std::vector<std::string> failed_tasks;
        std::vector<std::string> recovery_actions;
        std::unordered_map<std::string, std::string> task_reassignments; // task_id -> new_node_id
        double estimated_recovery_time_minutes;
        bool requires_manual_intervention;
    };
    
    FailureRecoveryPlan create_failure_recovery_plan(const std::vector<std::string>& failed_node_ids);
    void execute_recovery_plan(const FailureRecoveryPlan& plan);
    
    // Integration with cloud infrastructure
    void integrate_cloud_infrastructure(std::shared_ptr<cloud::CloudTrainingInfrastructure> cloud_infra);
    void enable_cloud_bursting(bool enabled, double local_capacity_threshold = 0.8);
    
    // Advanced scheduling algorithms
    enum class SchedulingAlgorithm {
        FIFO,                    // First in, first out
        SHORTEST_JOB_FIRST,      // Prioritize shortest estimated jobs
        PRIORITY_FAIR,           // Fair scheduling with priority weighting
        DEADLINE_AWARE,          // Earliest deadline first
        CAPABILITY_AWARE,        // Match tasks to best-suited nodes
        COST_OPTIMIZED,          // Minimize cost while meeting deadlines
        LOCALITY_AWARE           // Optimize for data locality
    };
    
    void set_scheduling_algorithm(SchedulingAlgorithm algorithm);
    void configure_custom_scheduler(std::function<TaskSchedulingResult(const ProcessingTask&, 
                                                                      const std::vector<WorkerNode>&)> scheduler);
    
    // Resource prediction and planning
    struct ResourcePrediction {
        std::chrono::system_clock::time_point prediction_time;
        std::chrono::minutes forecast_horizon{60};
        
        int predicted_task_arrivals;
        double predicted_cpu_demand;
        double predicted_memory_demand;
        double predicted_network_demand;
        
        int recommended_node_count;
        std::vector<std::string> recommended_node_types;
        double predicted_cost_usd;
        
        std::vector<std::string> scaling_recommendations;
        bool requires_capacity_expansion;
        std::string capacity_expansion_timeline;
    };
    
    ResourcePrediction predict_resource_needs(std::chrono::minutes forecast_horizon = std::chrono::minutes{60}) const;
    void enable_predictive_scaling(bool enabled, std::chrono::minutes prediction_interval = std::chrono::minutes{15});
    
    // Configuration and utilities
    void update_config(const ClusterConfig& new_config);
    ClusterConfig get_config() const { return config_; }
    
    void save_cluster_state(const std::string& state_file) const;
    void load_cluster_state(const std::string& state_file);
    
    // Event handling
    enum class ClusterEvent {
        NODE_JOINED,
        NODE_LEFT,
        NODE_FAILED,
        TASK_STARTED,
        TASK_COMPLETED,
        TASK_FAILED,
        CLUSTER_OVERLOADED,
        CLUSTER_UNDERUTILIZED,
        COST_THRESHOLD_EXCEEDED
    };
    
    using EventCallback = std::function<void(ClusterEvent, const std::string&, const std::string&)>;
    void register_event_callback(ClusterEvent event, EventCallback callback);
    
    // Statistics and analytics
    struct TaskAnalytics {
        std::unordered_map<std::string, int> task_count_by_type;
        std::unordered_map<std::string, double> average_completion_time_by_type;
        std::unordered_map<std::string, double> success_rate_by_type;
        std::unordered_map<std::string, double> cost_per_task_by_type;
        
        double overall_cluster_efficiency;     // 0-1, higher = more efficient
        double resource_utilization_score;     // 0-1, higher = better utilization
        double cost_efficiency_score;          // 0-1, higher = more cost efficient
        
        std::vector<std::string> efficiency_insights;
        std::vector<std::string> improvement_recommendations;
    };
    
    TaskAnalytics analyze_cluster_performance(
        std::chrono::system_clock::time_point start_time,
        std::chrono::system_clock::time_point end_time) const;
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    ClusterConfig config_;
    std::unordered_map<std::string, WorkerNode> worker_nodes_;
    std::unordered_map<std::string, ProcessingTask> tasks_;
    std::unordered_map<std::string, std::unique_ptr<TaskSubdivisionStrategy>> subdivision_strategies_;
    
    // Thread management
    std::vector<std::thread> cluster_threads_;
    std::atomic<bool> shutdown_requested_{false};
    
    // Task scheduling
    std::priority_queue<std::pair<int, std::string>> task_queue_; // priority, task_id
    std::mutex queue_mutex_;
    std::condition_variable queue_condition_;
    
    // Monitoring and metrics
    std::thread monitoring_thread_;
    mutable std::mutex metrics_mutex_;
    ClusterPerformanceMetrics current_metrics_;
    
    // Cloud integration
    std::shared_ptr<cloud::CloudTrainingInfrastructure> cloud_infrastructure_;
    bool cloud_bursting_enabled_ = false;
    
    // Event system
    std::unordered_map<ClusterEvent, EventCallback> event_callbacks_;
    
    // Internal methods
    void cluster_management_thread();
    void task_scheduler_thread();
    void monitoring_thread_function();
    void health_check_thread();
    
    std::vector<std::string> find_suitable_nodes(const ProcessingTask& task) const;
    bool can_node_handle_task(const WorkerNode& node, const ProcessingTask& task) const;
    double calculate_node_suitability_score(const WorkerNode& node, const ProcessingTask& task) const;
    
    void execute_task_on_node(const ProcessingTask& task, const std::string& node_id);
    void handle_task_completion(const ProcessingTask& task);
    void handle_task_failure(const ProcessingTask& task, const std::string& error_message);
    
    void trigger_event(ClusterEvent event, const std::string& source_id, const std::string& data);
    
    std::string generate_task_id() const;
    void update_cluster_metrics();
    
    // Scheduling algorithm implementations
    TaskSchedulingResult schedule_fifo(const ProcessingTask& task);
    TaskSchedulingResult schedule_shortest_first(const ProcessingTask& task);
    TaskSchedulingResult schedule_priority_fair(const ProcessingTask& task);
    TaskSchedulingResult schedule_deadline_aware(const ProcessingTask& task);
    TaskSchedulingResult schedule_capability_aware(const ProcessingTask& task);
    TaskSchedulingResult schedule_cost_optimized(const ProcessingTask& task);
    
    // Utility methods
    double estimate_task_completion_time(const ProcessingTask& task, const WorkerNode& node) const;
    double estimate_data_transfer_time(const ProcessingTask& task, const WorkerNode& node) const;
    double calculate_task_cost(const ProcessingTask& task, const WorkerNode& node) const;
};

// Utility functions for distributed processing
namespace distributed_utils {
    // Task serialization and communication
    std::string serialize_task(const ProcessingTask& task);
    ProcessingTask deserialize_task(const std::string& serialized_data);
    
    std::string serialize_mesh(const geometry::TriangleMesh& mesh);
    geometry::TriangleMesh deserialize_mesh(const std::string& serialized_data);
    
    // Network utilities
    bool test_node_connectivity(const std::string& endpoint, int timeout_ms = 5000);
    double measure_network_latency(const std::string& endpoint);
    double measure_network_bandwidth(const std::string& endpoint);
    
    // Resource estimation
    double estimate_memory_usage(const ProcessingTask& task);
    double estimate_cpu_usage(const ProcessingTask& task);
    std::chrono::minutes estimate_processing_time(const ProcessingTask& task, 
                                                 const WorkerNode& node);
    
    // Load balancing utilities
    std::vector<std::string> select_nodes_round_robin(const std::vector<WorkerNode>& nodes, int count);
    std::vector<std::string> select_nodes_least_loaded(const std::vector<WorkerNode>& nodes, int count);
    std::vector<std::string> select_nodes_capability_aware(const std::vector<WorkerNode>& nodes, 
                                                          const ProcessingTask& task, int count);
    
    // Performance analysis
    double calculate_cluster_efficiency(const std::vector<WorkerNode>& nodes, 
                                       const std::vector<ProcessingTask>& completed_tasks);
    
    std::vector<std::string> identify_performance_bottlenecks(
        const std::vector<WorkerNode>& nodes,
        const DistributedProcessingCluster::ClusterPerformanceMetrics& metrics);
    
    // Cost optimization
    double calculate_optimal_node_mix(const std::vector<ProcessingTask>& expected_tasks,
                                     const std::vector<WorkerNode>& available_nodes);
    
    std::vector<std::string> recommend_cost_optimizations(
        const DistributedProcessingCluster::ClusterPerformanceMetrics& metrics);
}

} // namespace distributed
} // namespace mako