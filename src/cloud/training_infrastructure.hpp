#pragma once

#include "../ai/learning/neural_network_optimizer.hpp"
#include "../ai/learning/reinforcement_optimizer.hpp"
#include "../ai/evolution/genetic_optimizer.hpp"
#include "../core/geometry/geometry_types.hpp"
#include "../core/config/print_config.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <future>
#include <thread>
#include <atomic>
#include <chrono>
#include <queue>
#include <mutex>
#include <condition_variable>

namespace mako {
namespace cloud {

// Training data structure for distributed learning
struct TrainingData {
    std::string session_id;
    std::string printer_model;
    std::string material_type;
    geometry::TriangleMesh mesh;
    core::MakoSlicingConfig config;
    
    // Performance metrics
    double actual_print_time_min = 0.0;
    double actual_quality_score = 0.0;
    double actual_material_usage_g = 0.0;
    double actual_strength_score = 0.0;
    
    // Predicted vs actual comparison
    double predicted_print_time_min = 0.0;
    double predicted_quality_score = 0.0;
    double predicted_material_usage_g = 0.0;
    double predicted_strength_score = 0.0;
    
    // Environmental conditions
    double ambient_temperature = 22.0;
    double ambient_humidity = 45.0;
    
    // Failure information (if applicable)
    bool print_failed = false;
    std::vector<std::string> failure_modes;
    double failure_time_min = 0.0;
    
    // User feedback
    int user_quality_rating = 5; // 1-10 scale
    std::string user_comments;
    
    std::string timestamp;
    std::string location; // Geographic region for localized models
};

// Distributed training job
struct TrainingJob {
    std::string job_id;
    std::string job_type; // "neural_network", "reinforcement", "genetic"
    std::string priority; // "high", "medium", "low"
    
    // Training parameters
    std::vector<TrainingData> training_dataset;
    std::unordered_map<std::string, double> hyperparameters;
    
    // Resource requirements
    int required_cpu_cores = 4;
    double required_memory_gb = 8.0;
    bool requires_gpu = false;
    std::string gpu_requirements; // "nvidia-rtx", "nvidia-tesla", etc.
    
    // Progress tracking
    std::atomic<double> completion_percentage{0.0};
    std::atomic<bool> is_running{false};
    std::string status; // "queued", "running", "completed", "failed"
    std::string worker_node_id;
    
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point started_at;
    std::chrono::system_clock::time_point completed_at;
    
    // Results
    std::string model_data; // Serialized trained model
    std::unordered_map<std::string, double> performance_metrics;
    std::vector<std::string> error_messages;
};

// Cloud worker node information
struct WorkerNode {
    std::string node_id;
    std::string node_type; // "cpu", "gpu", "hybrid"
    std::string location; // Geographic region
    
    // Hardware specifications
    int cpu_cores = 0;
    double memory_gb = 0.0;
    std::string gpu_info;
    bool has_gpu = false;
    
    // Performance characteristics
    double cpu_performance_score = 100.0; // Relative to baseline
    double memory_bandwidth_gbps = 25.0;
    double network_latency_ms = 50.0;
    double network_bandwidth_mbps = 100.0;
    
    // Current status
    std::atomic<bool> is_online{true};
    std::atomic<bool> is_busy{false};
    std::atomic<double> cpu_usage{0.0}; // 0-100%
    std::atomic<double> memory_usage{0.0}; // 0-100%
    
    // Job queue
    std::queue<std::string> assigned_jobs;
    std::string current_job_id;
    
    // Performance tracking
    int completed_jobs = 0;
    int failed_jobs = 0;
    double average_job_completion_time_min = 0.0;
    
    std::chrono::system_clock::time_point last_heartbeat;
    std::string status_message;
};

// Federated learning coordinator
class FederatedLearningCoordinator {
public:
    struct FederatedConfig {
        int min_participants = 3;
        int max_participants = 100;
        double min_data_quality_threshold = 0.7;
        
        // Privacy settings
        bool enable_differential_privacy = true;
        double privacy_epsilon = 1.0; // DP parameter
        double privacy_delta = 1e-5;   // DP parameter
        
        // Aggregation settings
        std::string aggregation_method = "federated_averaging"; // "weighted_average", "median"
        int communication_rounds = 10;
        double convergence_threshold = 0.001;
        
        // Security settings
        bool enable_secure_aggregation = true;
        bool verify_participant_identity = true;
        std::string encryption_method = "homomorphic"; // "differential", "secure_multiparty"
    };
    
    explicit FederatedLearningCoordinator(const FederatedConfig& config = FederatedConfig{});
    ~FederatedLearningCoordinator();
    
    // Participant management
    std::string register_participant(
        const std::string& participant_id,
        const std::unordered_map<std::string, std::string>& capabilities);
    
    void update_participant_data(
        const std::string& participant_id,
        const std::vector<TrainingData>& local_data);
    
    void remove_participant(const std::string& participant_id);
    std::vector<std::string> get_active_participants() const;
    
    // Federated training coordination
    std::string start_federated_training_round(
        const std::string& model_type, // "neural_network", "reinforcement"
        const std::unordered_map<std::string, double>& global_parameters);
    
    bool is_round_complete(const std::string& round_id) const;
    std::unordered_map<std::string, double> aggregate_model_updates(const std::string& round_id);
    
    void distribute_global_model(
        const std::string& round_id,
        const std::unordered_map<std::string, double>& global_parameters);
    
    // Privacy-preserving methods
    std::vector<TrainingData> apply_differential_privacy(
        const std::vector<TrainingData>& data,
        double epsilon,
        double delta) const;
    
    std::unordered_map<std::string, double> secure_aggregate(
        const std::vector<std::unordered_map<std::string, double>>& participant_updates);
    
    // Quality assessment
    double assess_data_quality(const std::vector<TrainingData>& data) const;
    std::vector<std::string> detect_malicious_participants(
        const std::vector<std::unordered_map<std::string, double>>& updates) const;
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    FederatedConfig config_;
    std::unordered_map<std::string, std::vector<TrainingData>> participant_data_;
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> participant_info_;
    
    std::mutex participants_mutex_;
    std::string current_round_id_;
    std::atomic<int> active_participants_count_{0};
};

// Main cloud training infrastructure
class CloudTrainingInfrastructure {
public:
    struct InfrastructureConfig {
        // Cluster configuration
        int max_worker_nodes = 50;
        int max_concurrent_jobs = 100;
        std::string cluster_region = "us-west-2";
        
        // Auto-scaling
        bool enable_auto_scaling = true;
        double cpu_utilization_threshold = 80.0; // Scale up when exceeded
        double memory_utilization_threshold = 85.0;
        int min_idle_nodes = 2;
        int max_idle_nodes = 5;
        
        // Load balancing
        std::string load_balancing_strategy = "least_loaded"; // "round_robin", "weighted"
        bool enable_job_preemption = true;
        int max_job_retry_attempts = 3;
        
        // Storage and caching
        std::string storage_backend = "s3"; // "gcs", "azure_blob"
        bool enable_model_caching = true;
        int model_cache_size_gb = 100;
        
        // Security
        bool enable_tls_encryption = true;
        std::string authentication_method = "oauth2"; // "api_key", "jwt"
        bool enable_audit_logging = true;
        
        // Performance optimization
        bool enable_model_compression = true;
        bool enable_gradient_compression = true;
        double compression_ratio = 0.1; // 10% of original size
    };
    
    explicit CloudTrainingInfrastructure(const InfrastructureConfig& config = InfrastructureConfig{});
    ~CloudTrainingInfrastructure();
    
    // Cluster management
    void initialize_cluster();
    void shutdown_cluster();
    
    std::string add_worker_node(const WorkerNode& node_spec);
    void remove_worker_node(const std::string& node_id);
    void scale_cluster(int target_node_count);
    
    std::vector<WorkerNode> get_worker_nodes() const;
    WorkerNode get_worker_status(const std::string& node_id) const;
    
    // Job management
    std::string submit_training_job(const TrainingJob& job);
    TrainingJob get_job_status(const std::string& job_id) const;
    void cancel_job(const std::string& job_id);
    
    std::vector<TrainingJob> get_queued_jobs() const;
    std::vector<TrainingJob> get_running_jobs() const;
    std::vector<TrainingJob> get_completed_jobs() const;
    
    // Load balancing and scheduling
    std::string find_optimal_worker(const TrainingJob& job) const;
    void redistribute_jobs(); // Rebalance load across workers
    
    struct JobSchedulingResult {
        std::string assigned_worker_id;
        double estimated_completion_time_min;
        double estimated_queue_wait_time_min;
        std::string scheduling_reason;
    };
    
    JobSchedulingResult schedule_job(const TrainingJob& job);
    
    // Data management
    void upload_training_data(
        const std::string& dataset_id,
        const std::vector<TrainingData>& data);
    
    std::vector<TrainingData> download_training_data(const std::string& dataset_id) const;
    void delete_training_data(const std::string& dataset_id);
    
    std::vector<std::string> get_available_datasets() const;
    
    // Model management
    void save_trained_model(
        const std::string& model_id,
        const std::string& model_type,
        const std::string& model_data);
    
    std::string load_trained_model(const std::string& model_id) const;
    void delete_trained_model(const std::string& model_id);
    
    struct ModelInfo {
        std::string model_id;
        std::string model_type;
        double model_size_mb;
        std::unordered_map<std::string, double> performance_metrics;
        std::string creation_timestamp;
        std::string creator_id;
        int usage_count;
    };
    
    std::vector<ModelInfo> get_available_models() const;
    ModelInfo get_model_info(const std::string& model_id) const;
    
    // Distributed training coordination
    std::string start_distributed_neural_training(
        const std::vector<TrainingData>& dataset,
        const std::unordered_map<std::string, double>& hyperparameters);
    
    std::string start_distributed_rl_training(
        const std::vector<TrainingData>& dataset,
        const ai::learning::ReinforcementOptimizer::Config& rl_config);
    
    std::string start_distributed_genetic_optimization(
        const std::vector<TrainingData>& dataset,
        const ai::evolution::GeneticOptimizer::Config& ga_config);
    
    // Federated learning integration
    void enable_federated_learning(const FederatedLearningCoordinator::FederatedConfig& config);
    std::string start_federated_training(
        const std::string& model_type,
        const std::vector<std::string>& participant_ids);
    
    // Performance monitoring
    struct ClusterMetrics {
        int total_nodes;
        int active_nodes;
        int idle_nodes;
        double average_cpu_utilization;
        double average_memory_utilization;
        double total_processing_capacity; // jobs/hour
        
        int queued_jobs;
        int running_jobs;
        int completed_jobs_last_24h;
        double average_job_completion_time_min;
        
        double total_training_data_gb;
        int total_trained_models;
        double cluster_uptime_hours;
    };
    
    ClusterMetrics get_cluster_metrics() const;
    
    struct PerformanceReport {
        std::string report_period; // "last_hour", "last_day", "last_week"
        ClusterMetrics metrics;
        
        std::vector<std::string> performance_insights;
        std::vector<std::string> optimization_recommendations;
        std::unordered_map<std::string, double> cost_analysis; // USD
        
        // AI system performance comparison
        double neural_network_accuracy_improvement = 0.0;
        double rl_convergence_speed_improvement = 0.0;
        double genetic_algorithm_efficiency_improvement = 0.0;
    };
    
    PerformanceReport generate_performance_report(const std::string& period = "last_day") const;
    
    // Cost optimization
    struct CostOptimization {
        double current_hourly_cost_usd;
        double optimized_hourly_cost_usd;
        double potential_savings_percent;
        
        std::vector<std::string> cost_reduction_strategies;
        std::unordered_map<std::string, double> resource_utilization_efficiency;
    };
    
    CostOptimization analyze_cost_optimization() const;
    void apply_cost_optimizations(const std::vector<std::string>& strategies);
    
    // Real-time adaptation
    void enable_adaptive_scaling(bool enabled);
    void set_performance_targets(
        double target_job_completion_time_min,
        double target_accuracy_improvement,
        double max_cost_per_job_usd);
    
    // Integration with existing AI systems
    void integrate_neural_optimizer(std::shared_ptr<ai::learning::NeuralNetworkOptimizer> optimizer);
    void integrate_rl_optimizer(std::shared_ptr<ai::learning::ReinforcementOptimizer> optimizer);
    void integrate_genetic_optimizer(std::shared_ptr<ai::evolution::GeneticOptimizer> optimizer);
    
    // Export trained models for production use
    bool export_production_model(
        const std::string& model_id,
        const std::string& target_format, // "onnx", "tensorrt", "native"
        const std::string& output_path) const;
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    
    InfrastructureConfig config_;
    std::unordered_map<std::string, WorkerNode> worker_nodes_;
    std::unordered_map<std::string, TrainingJob> jobs_;
    std::unique_ptr<FederatedLearningCoordinator> federated_coordinator_;
    
    // Thread management
    std::vector<std::thread> worker_threads_;
    std::atomic<bool> shutdown_requested_{false};
    
    // Job queue management
    std::priority_queue<std::pair<int, std::string>> job_queue_; // priority, job_id
    std::mutex queue_mutex_;
    std::condition_variable queue_condition_;
    
    // Monitoring
    std::thread monitoring_thread_;
    std::atomic<double> cluster_cpu_utilization_{0.0};
    std::atomic<double> cluster_memory_utilization_{0.0};
    
    // Internal methods
    void worker_thread_function(const std::string& worker_id);
    void monitoring_thread_function();
    void auto_scaling_manager();
    
    void execute_neural_training_job(const TrainingJob& job, WorkerNode& worker);
    void execute_rl_training_job(const TrainingJob& job, WorkerNode& worker);
    void execute_genetic_training_job(const TrainingJob& job, WorkerNode& worker);
    
    std::string serialize_training_data(const std::vector<TrainingData>& data) const;
    std::vector<TrainingData> deserialize_training_data(const std::string& data) const;
    
    void update_cluster_metrics();
    void handle_worker_failure(const std::string& worker_id);
    void migrate_jobs_from_failed_worker(const std::string& failed_worker_id);
};

// Utility functions for cloud infrastructure
namespace cloud_utils {
    // Data preprocessing for distributed training
    std::vector<std::vector<TrainingData>> split_dataset_for_distribution(
        const std::vector<TrainingData>& dataset,
        int num_workers,
        const std::string& strategy = "balanced"); // "random", "stratified"
    
    // Model synchronization
    std::unordered_map<std::string, double> average_model_parameters(
        const std::vector<std::unordered_map<std::string, double>>& parameter_sets,
        const std::vector<double>& weights = {});
    
    // Resource estimation
    double estimate_training_time(
        const TrainingJob& job,
        const WorkerNode& worker);
    
    double estimate_resource_requirements(
        const std::string& job_type,
        int dataset_size,
        const std::unordered_map<std::string, double>& hyperparameters);
    
    // Security utilities
    std::string encrypt_training_data(
        const std::string& data,
        const std::string& encryption_key);
    
    std::string decrypt_training_data(
        const std::string& encrypted_data,
        const std::string& encryption_key);
    
    bool verify_data_integrity(
        const std::vector<TrainingData>& data,
        const std::string& expected_checksum);
    
    // Performance optimization
    std::vector<TrainingData> compress_training_data(
        const std::vector<TrainingData>& data,
        double compression_ratio = 0.5);
    
    std::vector<TrainingData> decompress_training_data(
        const std::vector<TrainingData>& compressed_data);
}

} // namespace cloud
} // namespace mako