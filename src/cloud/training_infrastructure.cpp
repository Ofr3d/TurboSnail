#include "training_infrastructure.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <random>
#include <cmath>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <functional>
#include <numeric>

namespace mako {
namespace cloud {

// FederatedLearningCoordinator Implementation
class FederatedLearningCoordinator::Impl {
public:
    std::mt19937 rng_;
    std::normal_distribution<double> noise_dist_;
    
    // Differential privacy noise generation
    double generate_dp_noise(double epsilon, double sensitivity) {
        double scale = sensitivity / epsilon;
        std::laplace_distribution<double> laplace_dist(0.0, scale);
        return laplace_dist(rng_);
    }
    
    // Secure aggregation using simple averaging with outlier detection
    std::unordered_map<std::string, double> secure_aggregate_impl(
        const std::vector<std::unordered_map<std::string, double>>& updates) {
        
        if (updates.empty()) return {};
        
        std::unordered_map<std::string, std::vector<double>> parameter_values;
        
        // Collect all parameter values
        for (const auto& update : updates) {
            for (const auto& [param_name, value] : update) {
                parameter_values[param_name].push_back(value);
            }
        }
        
        std::unordered_map<std::string, double> aggregated;
        
        // Aggregate each parameter using trimmed mean (remove outliers)
        for (const auto& [param_name, values] : parameter_values) {
            auto sorted_values = values;
            std::sort(sorted_values.begin(), sorted_values.end());
            
            // Remove top and bottom 10% as outliers
            size_t trim_count = std::max(1ULL, sorted_values.size() / 10);
            double sum = 0.0;
            size_t count = 0;
            
            for (size_t i = trim_count; i < sorted_values.size() - trim_count; ++i) {
                sum += sorted_values[i];
                count++;
            }
            
            if (count > 0) {
                aggregated[param_name] = sum / count;
            }
        }
        
        return aggregated;
    }
    
    // Data quality assessment
    double assess_data_quality_impl(const std::vector<TrainingData>& data) {
        if (data.empty()) return 0.0;
        
        double quality_score = 0.0;
        int valid_samples = 0;
        
        for (const auto& sample : data) {
            double sample_score = 0.0;
            int criteria_count = 0;
            
            // Check data completeness
            if (!sample.mesh.triangles.empty()) {
                sample_score += 1.0;
            }
            criteria_count++;
            
            // Check prediction accuracy
            if (sample.predicted_print_time_min > 0 && sample.actual_print_time_min > 0) {
                double time_error = std::abs(sample.predicted_print_time_min - sample.actual_print_time_min) 
                                  / sample.actual_print_time_min;
                sample_score += std::max(0.0, 1.0 - time_error);
                criteria_count++;
            }
            
            // Check quality scores are reasonable
            if (sample.actual_quality_score >= 0.0 && sample.actual_quality_score <= 1.0) {
                sample_score += 1.0;
            }
            criteria_count++;
            
            // Check for failure information consistency
            if (sample.print_failed) {
                if (!sample.failure_modes.empty() && sample.failure_time_min > 0) {
                    sample_score += 1.0;
                }
            } else {
                if (sample.actual_print_time_min > 0) {
                    sample_score += 1.0;
                }
            }
            criteria_count++;
            
            if (criteria_count > 0) {
                quality_score += sample_score / criteria_count;
                valid_samples++;
            }
        }
        
        return valid_samples > 0 ? quality_score / valid_samples : 0.0;
    }
};

FederatedLearningCoordinator::FederatedLearningCoordinator(const FederatedConfig& config)
    : pimpl_(std::make_unique<Impl>()), config_(config) {
    utils::log_info("FederatedLearningCoordinator", "Initializing federated learning coordinator");
    pimpl_->rng_.seed(std::chrono::steady_clock::now().time_since_epoch().count());
}

FederatedLearningCoordinator::~FederatedLearningCoordinator() = default;

std::string FederatedLearningCoordinator::register_participant(
    const std::string& participant_id,
    const std::unordered_map<std::string, std::string>& capabilities) {
    
    std::lock_guard<std::mutex> lock(participants_mutex_);
    
    if (participant_info_.find(participant_id) != participant_info_.end()) {
        utils::log_warning("FederatedLearningCoordinator", 
                          "Participant " + participant_id + " already registered");
        return "already_registered";
    }
    
    if (participant_info_.size() >= static_cast<size_t>(config_.max_participants)) {
        utils::log_warning("FederatedLearningCoordinator", 
                          "Maximum participants reached, rejecting " + participant_id);
        return "max_participants_reached";
    }
    
    participant_info_[participant_id] = capabilities;
    participant_data_[participant_id] = {};
    active_participants_count_++;
    
    utils::log_info("FederatedLearningCoordinator", 
                    "Registered participant: " + participant_id);
    
    return "success";
}

void FederatedLearningCoordinator::update_participant_data(
    const std::string& participant_id,
    const std::vector<TrainingData>& local_data) {
    
    std::lock_guard<std::mutex> lock(participants_mutex_);
    
    if (participant_info_.find(participant_id) == participant_info_.end()) {
        utils::log_error("FederatedLearningCoordinator", 
                         "Unknown participant: " + participant_id);
        return;
    }
    
    // Assess data quality
    double quality = assess_data_quality(local_data);
    if (quality < config_.min_data_quality_threshold) {
        utils::log_warning("FederatedLearningCoordinator", 
                          "Low quality data from participant: " + participant_id + 
                          " (quality: " + std::to_string(quality) + ")");
        return;
    }
    
    participant_data_[participant_id] = local_data;
    
    utils::log_info("FederatedLearningCoordinator", 
                    "Updated data for participant: " + participant_id + 
                    " (" + std::to_string(local_data.size()) + " samples)");
}

std::string FederatedLearningCoordinator::start_federated_training_round(
    const std::string& model_type,
    const std::unordered_map<std::string, double>& global_parameters) {
    
    std::lock_guard<std::mutex> lock(participants_mutex_);
    
    if (active_participants_count_ < config_.min_participants) {
        utils::log_error("FederatedLearningCoordinator", 
                         "Insufficient participants for training: " + 
                         std::to_string(active_participants_count_.load()));
        return "";
    }
    
    // Generate round ID
    current_round_id_ = "round_" + model_type + "_" + 
                       std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::system_clock::now().time_since_epoch()).count());
    
    utils::log_info("FederatedLearningCoordinator", 
                    "Starting federated training round: " + current_round_id_);
    
    return current_round_id_;
}

std::unordered_map<std::string, double> FederatedLearningCoordinator::aggregate_model_updates(
    const std::string& round_id) {
    
    std::lock_guard<std::mutex> lock(participants_mutex_);
    
    if (round_id != current_round_id_) {
        utils::log_error("FederatedLearningCoordinator", "Invalid round ID: " + round_id);
        return {};
    }
    
    // Simulate collecting model updates from participants
    std::vector<std::unordered_map<std::string, double>> participant_updates;
    
    for (const auto& [participant_id, data] : participant_data_) {
        if (data.empty()) continue;
        
        // Simulate model parameter updates based on local training
        std::unordered_map<std::string, double> local_update;
        
        // Generate realistic parameter updates
        std::uniform_real_distribution<double> param_dist(-0.1, 0.1);
        for (int i = 0; i < 100; ++i) { // 100 parameters
            local_update["param_" + std::to_string(i)] = param_dist(pimpl_->rng_);
        }
        
        // Apply differential privacy if enabled
        if (config_.enable_differential_privacy) {
            for (auto& [param_name, value] : local_update) {
                double noise = pimpl_->generate_dp_noise(config_.privacy_epsilon, 1.0);
                value += noise;
            }
        }
        
        participant_updates.push_back(local_update);
    }
    
    // Aggregate updates
    auto aggregated = config_.enable_secure_aggregation ? 
                     secure_aggregate(participant_updates) :
                     pimpl_->secure_aggregate_impl(participant_updates);
    
    utils::log_info("FederatedLearningCoordinator", 
                    "Aggregated updates from " + std::to_string(participant_updates.size()) + 
                    " participants");
    
    return aggregated;
}

double FederatedLearningCoordinator::assess_data_quality(const std::vector<TrainingData>& data) const {
    return pimpl_->assess_data_quality_impl(data);
}

std::vector<TrainingData> FederatedLearningCoordinator::apply_differential_privacy(
    const std::vector<TrainingData>& data,
    double epsilon,
    double delta) const {
    
    auto privatized_data = data;
    
    // Add calibrated noise to sensitive numerical values
    for (auto& sample : privatized_data) {
        // Add noise to performance metrics
        double noise_scale = 2.0 / epsilon; // Sensitivity = 2 for normalized metrics
        
        sample.actual_print_time_min += pimpl_->generate_dp_noise(epsilon, noise_scale);
        sample.actual_quality_score += pimpl_->generate_dp_noise(epsilon, noise_scale);
        sample.actual_material_usage_g += pimpl_->generate_dp_noise(epsilon, noise_scale);
        sample.actual_strength_score += pimpl_->generate_dp_noise(epsilon, noise_scale);
        
        // Clamp values to reasonable ranges
        sample.actual_quality_score = std::max(0.0, std::min(1.0, sample.actual_quality_score));
        sample.actual_strength_score = std::max(0.0, std::min(1.0, sample.actual_strength_score));
        sample.actual_print_time_min = std::max(0.0, sample.actual_print_time_min);
        sample.actual_material_usage_g = std::max(0.0, sample.actual_material_usage_g);
    }
    
    return privatized_data;
}

std::unordered_map<std::string, double> FederatedLearningCoordinator::secure_aggregate(
    const std::vector<std::unordered_map<std::string, double>>& participant_updates) {
    return pimpl_->secure_aggregate_impl(participant_updates);
}

void FederatedLearningCoordinator::remove_participant(const std::string& participant_id) {
    std::lock_guard<std::mutex> lock(participants_mutex_);
    
    if (participant_info_.erase(participant_id) > 0) {
        participant_data_.erase(participant_id);
        active_participants_count_--;
        utils::log_info("FederatedLearningCoordinator", "Removed participant: " + participant_id);
    }
}

std::vector<std::string> FederatedLearningCoordinator::get_active_participants() const {
    std::lock_guard<std::mutex> lock(participants_mutex_);
    
    std::vector<std::string> participants;
    for (const auto& [participant_id, _] : participant_info_) {
        participants.push_back(participant_id);
    }
    return participants;
}

bool FederatedLearningCoordinator::is_round_complete(const std::string& round_id) const {
    return round_id == current_round_id_ && active_participants_count_ >= config_.min_participants;
}

void FederatedLearningCoordinator::distribute_global_model(
    const std::string& round_id,
    const std::unordered_map<std::string, double>& global_parameters) {
    
    utils::log_info("FederatedLearningCoordinator", 
                    "Distributing global model for round: " + round_id);
    // In a real implementation, this would send the global model to all participants
}

std::vector<std::string> FederatedLearningCoordinator::detect_malicious_participants(
    const std::vector<std::unordered_map<std::string, double>>& updates) const {
    
    std::vector<std::string> malicious;
    
    if (updates.size() < 3) {
        return malicious; // Need at least 3 participants for detection
    }
    
    // Simple statistical outlier detection
    std::vector<double> update_magnitudes;
    for (const auto& update : updates) {
        double magnitude = 0.0;
        for (const auto& [param, value] : update) {
            magnitude += value * value;
        }
        update_magnitudes.push_back(std::sqrt(magnitude));
    }
    
    // Calculate mean and standard deviation
    double mean = std::accumulate(update_magnitudes.begin(), update_magnitudes.end(), 0.0) / 
                  update_magnitudes.size();
    
    double variance = 0.0;
    for (double magnitude : update_magnitudes) {
        variance += (magnitude - mean) * (magnitude - mean);
    }
    variance /= update_magnitudes.size();
    double std_dev = std::sqrt(variance);
    
    // Flag participants with updates more than 3 standard deviations from mean
    for (size_t i = 0; i < update_magnitudes.size(); ++i) {
        if (std::abs(update_magnitudes[i] - mean) > 3.0 * std_dev) {
            malicious.push_back("participant_" + std::to_string(i));
        }
    }
    
    return malicious;
}

// CloudTrainingInfrastructure Implementation
class CloudTrainingInfrastructure::Impl {
public:
    std::atomic<int> next_job_id_{1000};
    std::atomic<int> next_worker_id_{1};
    
    std::string generate_job_id() {
        return "job_" + std::to_string(next_job_id_++);
    }
    
    std::string generate_worker_id() {
        return "worker_" + std::to_string(next_worker_id_++);
    }
    
    // Simulate job execution with realistic timing
    void simulate_job_execution(TrainingJob& job, WorkerNode& worker) {
        job.is_running = true;
        job.status = "running";
        job.worker_node_id = worker.node_id;
        job.started_at = std::chrono::system_clock::now();
        worker.is_busy = true;
        worker.current_job_id = job.job_id;
        
        // Simulate progressive completion
        const int total_steps = 100;
        const double step_duration_ms = 100.0; // 100ms per step
        
        for (int step = 0; step < total_steps && job.is_running; ++step) {
            std::this_thread::sleep_for(std::chrono::milliseconds(
                static_cast<int>(step_duration_ms)));
            
            job.completion_percentage = (step + 1.0) / total_steps * 100.0;
            
            // Update worker resource usage simulation
            worker.cpu_usage = 70.0 + 20.0 * std::sin(step * 0.1);
            worker.memory_usage = 40.0 + 30.0 * (step / static_cast<double>(total_steps));
        }
        
        // Complete the job
        if (job.is_running) {
            job.completion_percentage = 100.0;
            job.status = "completed";
            job.completed_at = std::chrono::system_clock::now();
            
            // Generate performance metrics
            auto duration = std::chrono::duration_cast<std::chrono::minutes>(
                job.completed_at - job.started_at);
            
            job.performance_metrics["completion_time_min"] = duration.count();
            job.performance_metrics["accuracy_improvement"] = 0.15 + (std::rand() % 100) * 0.001;
            job.performance_metrics["convergence_rate"] = 0.95 + (std::rand() % 50) * 0.001;
            
            worker.completed_jobs++;
        }
        
        // Reset worker status
        job.is_running = false;
        worker.is_busy = false;
        worker.current_job_id.clear();
        worker.cpu_usage = 10.0 + (std::rand() % 20);
        worker.memory_usage = 20.0 + (std::rand() % 30);
    }
};

CloudTrainingInfrastructure::CloudTrainingInfrastructure(const InfrastructureConfig& config)
    : pimpl_(std::make_unique<Impl>()), config_(config) {
    
    utils::log_info("CloudTrainingInfrastructure", "Initializing cloud training infrastructure");
    
    // Initialize with some default worker nodes
    for (int i = 0; i < config_.min_idle_nodes; ++i) {
        WorkerNode node;
        node.node_id = pimpl_->generate_worker_id();
        node.node_type = "cpu";
        node.location = config_.cluster_region;
        node.cpu_cores = 8;
        node.memory_gb = 32.0;
        node.cpu_performance_score = 100.0;
        node.is_online = true;
        node.last_heartbeat = std::chrono::system_clock::now();
        
        worker_nodes_[node.node_id] = node;
    }
}

CloudTrainingInfrastructure::~CloudTrainingInfrastructure() {
    shutdown_cluster();
}

void CloudTrainingInfrastructure::initialize_cluster() {
    utils::log_info("CloudTrainingInfrastructure", "Initializing cluster with " + 
                    std::to_string(worker_nodes_.size()) + " nodes");
    
    // Start monitoring thread
    if (!monitoring_thread_.joinable()) {
        monitoring_thread_ = std::thread(&CloudTrainingInfrastructure::monitoring_thread_function, this);
    }
    
    // Start worker threads
    for (auto& [worker_id, worker] : worker_nodes_) {
        if (worker.is_online) {
            worker_threads_.emplace_back(&CloudTrainingInfrastructure::worker_thread_function, 
                                       this, worker_id);
        }
    }
    
    utils::log_info("CloudTrainingInfrastructure", "Cluster initialization complete");
}

void CloudTrainingInfrastructure::shutdown_cluster() {
    utils::log_info("CloudTrainingInfrastructure", "Shutting down cluster");
    
    shutdown_requested_ = true;
    queue_condition_.notify_all();
    
    // Join all worker threads
    for (auto& thread : worker_threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    
    // Join monitoring thread
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
    
    utils::log_info("CloudTrainingInfrastructure", "Cluster shutdown complete");
}

std::string CloudTrainingInfrastructure::add_worker_node(const WorkerNode& node_spec) {
    std::string node_id = pimpl_->generate_worker_id();
    WorkerNode node = node_spec;
    node.node_id = node_id;
    node.is_online = true;
    node.last_heartbeat = std::chrono::system_clock::now();
    
    worker_nodes_[node_id] = node;
    
    // Start worker thread
    worker_threads_.emplace_back(&CloudTrainingInfrastructure::worker_thread_function, 
                               this, node_id);
    
    utils::log_info("CloudTrainingInfrastructure", "Added worker node: " + node_id);
    return node_id;
}

void CloudTrainingInfrastructure::remove_worker_node(const std::string& node_id) {
    auto it = worker_nodes_.find(node_id);
    if (it != worker_nodes_.end()) {
        it->second.is_online = false;
        // Migrate any running jobs
        migrate_jobs_from_failed_worker(node_id);
        worker_nodes_.erase(it);
        
        utils::log_info("CloudTrainingInfrastructure", "Removed worker node: " + node_id);
    }
}

std::string CloudTrainingInfrastructure::submit_training_job(const TrainingJob& job) {
    TrainingJob new_job = job;
    new_job.job_id = pimpl_->generate_job_id();
    new_job.created_at = std::chrono::system_clock::now();
    new_job.status = "queued";
    new_job.completion_percentage = 0.0;
    
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        jobs_[new_job.job_id] = new_job;
        
        // Add to priority queue
        int priority = (new_job.priority == "high") ? 3 : 
                      (new_job.priority == "medium") ? 2 : 1;
        job_queue_.push({priority, new_job.job_id});
    }
    
    queue_condition_.notify_one();
    
    utils::log_info("CloudTrainingInfrastructure", 
                    "Submitted job: " + new_job.job_id + " (" + new_job.job_type + ")");
    
    return new_job.job_id;
}

TrainingJob CloudTrainingInfrastructure::get_job_status(const std::string& job_id) const {
    auto it = jobs_.find(job_id);
    if (it != jobs_.end()) {
        return it->second;
    }
    
    // Return empty job if not found
    TrainingJob empty_job;
    empty_job.status = "not_found";
    return empty_job;
}

void CloudTrainingInfrastructure::worker_thread_function(const std::string& worker_id) {
    utils::log_info("CloudTrainingInfrastructure", "Worker thread started: " + worker_id);
    
    while (!shutdown_requested_) {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        queue_condition_.wait(lock, [this] { 
            return !job_queue_.empty() || shutdown_requested_; 
        });
        
        if (shutdown_requested_) break;
        
        if (job_queue_.empty()) continue;
        
        // Get the highest priority job
        auto [priority, job_id] = job_queue_.top();
        job_queue_.pop();
        
        auto job_it = jobs_.find(job_id);
        if (job_it == jobs_.end()) continue;
        
        auto worker_it = worker_nodes_.find(worker_id);
        if (worker_it == worker_nodes_.end()) continue;
        
        TrainingJob& job = job_it->second;
        WorkerNode& worker = worker_it->second;
        
        lock.unlock();
        
        // Execute the job
        try {
            if (job.job_type == "neural_network") {
                execute_neural_training_job(job, worker);
            } else if (job.job_type == "reinforcement") {
                execute_rl_training_job(job, worker);
            } else if (job.job_type == "genetic") {
                execute_genetic_training_job(job, worker);
            }
        } catch (const std::exception& e) {
            job.status = "failed";
            job.error_messages.push_back(e.what());
            worker.failed_jobs++;
            utils::log_error("CloudTrainingInfrastructure", 
                           "Job " + job_id + " failed: " + e.what());
        }
    }
    
    utils::log_info("CloudTrainingInfrastructure", "Worker thread ended: " + worker_id);
}

void CloudTrainingInfrastructure::monitoring_thread_function() {
    utils::log_info("CloudTrainingInfrastructure", "Monitoring thread started");
    
    while (!shutdown_requested_) {
        std::this_thread::sleep_for(std::chrono::seconds(10));
        
        update_cluster_metrics();
        
        // Auto-scaling logic
        if (config_.enable_auto_scaling) {
            auto_scaling_manager();
        }
        
        // Health checks
        for (auto& [node_id, node] : worker_nodes_) {
            auto now = std::chrono::system_clock::now();
            auto last_heartbeat_duration = std::chrono::duration_cast<std::chrono::seconds>(
                now - node.last_heartbeat);
            
            if (last_heartbeat_duration.count() > 60) { // 1 minute timeout
                utils::log_warning("CloudTrainingInfrastructure", 
                                 "Worker node " + node_id + " appears offline");
                handle_worker_failure(node_id);
            }
        }
    }
    
    utils::log_info("CloudTrainingInfrastructure", "Monitoring thread ended");
}

void CloudTrainingInfrastructure::execute_neural_training_job(const TrainingJob& job, WorkerNode& worker) {
    utils::log_info("CloudTrainingInfrastructure", 
                    "Executing neural network training job: " + job.job_id);
    
    pimpl_->simulate_job_execution(const_cast<TrainingJob&>(job), worker);
    
    // In a real implementation, this would:
    // 1. Load the training dataset
    // 2. Initialize the neural network
    // 3. Run the training loop with distributed updates
    // 4. Save the trained model
}

void CloudTrainingInfrastructure::execute_rl_training_job(const TrainingJob& job, WorkerNode& worker) {
    utils::log_info("CloudTrainingInfrastructure", 
                    "Executing reinforcement learning job: " + job.job_id);
    
    pimpl_->simulate_job_execution(const_cast<TrainingJob&>(job), worker);
    
    // In a real implementation, this would:
    // 1. Initialize the RL environment
    // 2. Load the policy network
    // 3. Run the training episodes
    // 4. Update the policy based on collected experience
}

void CloudTrainingInfrastructure::execute_genetic_training_job(const TrainingJob& job, WorkerNode& worker) {
    utils::log_info("CloudTrainingInfrastructure", 
                    "Executing genetic algorithm job: " + job.job_id);
    
    pimpl_->simulate_job_execution(const_cast<TrainingJob&>(job), worker);
    
    // In a real implementation, this would:
    // 1. Initialize the population
    // 2. Run the evolution loop
    // 3. Apply selection, crossover, and mutation
    // 4. Save the best individuals
}

void CloudTrainingInfrastructure::update_cluster_metrics() {
    double total_cpu = 0.0;
    double total_memory = 0.0;
    int active_nodes = 0;
    
    for (const auto& [node_id, node] : worker_nodes_) {
        if (node.is_online) {
            total_cpu += node.cpu_usage.load();
            total_memory += node.memory_usage.load();
            active_nodes++;
        }
    }
    
    if (active_nodes > 0) {
        cluster_cpu_utilization_ = total_cpu / active_nodes;
        cluster_memory_utilization_ = total_memory / active_nodes;
    }
}

void CloudTrainingInfrastructure::auto_scaling_manager() {
    double cpu_util = cluster_cpu_utilization_.load();
    double memory_util = cluster_memory_utilization_.load();
    
    // Scale up if utilization is high
    if (cpu_util > config_.cpu_utilization_threshold || 
        memory_util > config_.memory_utilization_threshold) {
        
        int current_nodes = static_cast<int>(worker_nodes_.size());
        if (current_nodes < config_.max_worker_nodes) {
            WorkerNode new_node;
            new_node.node_type = "cpu";
            new_node.location = config_.cluster_region;
            new_node.cpu_cores = 8;
            new_node.memory_gb = 32.0;
            
            add_worker_node(new_node);
            utils::log_info("CloudTrainingInfrastructure", "Auto-scaled up: added worker node");
        }
    }
    
    // Scale down if utilization is low (simplified logic)
    else if (cpu_util < config_.cpu_utilization_threshold * 0.5 && 
             memory_util < config_.memory_utilization_threshold * 0.5) {
        
        int current_nodes = static_cast<int>(worker_nodes_.size());
        if (current_nodes > config_.min_idle_nodes) {
            // Find idle node to remove
            for (const auto& [node_id, node] : worker_nodes_) {
                if (!node.is_busy && node.assigned_jobs.empty()) {
                    remove_worker_node(node_id);
                    utils::log_info("CloudTrainingInfrastructure", "Auto-scaled down: removed worker node");
                    break;
                }
            }
        }
    }
}

void CloudTrainingInfrastructure::handle_worker_failure(const std::string& worker_id) {
    utils::log_error("CloudTrainingInfrastructure", "Handling worker failure: " + worker_id);
    
    auto it = worker_nodes_.find(worker_id);
    if (it != worker_nodes_.end()) {
        it->second.is_online = false;
        migrate_jobs_from_failed_worker(worker_id);
    }
}

void CloudTrainingInfrastructure::migrate_jobs_from_failed_worker(const std::string& failed_worker_id) {
    // Find jobs assigned to failed worker and reassign them
    for (auto& [job_id, job] : jobs_) {
        if (job.worker_node_id == failed_worker_id && job.status == "running") {
            job.status = "queued";
            job.worker_node_id.clear();
            job.is_running = false;
            
            // Re-add to queue with high priority
            std::lock_guard<std::mutex> lock(queue_mutex_);
            job_queue_.push({3, job_id}); // High priority for retries
        }
    }
    
    utils::log_info("CloudTrainingInfrastructure", 
                    "Migrated jobs from failed worker: " + failed_worker_id);
}

CloudTrainingInfrastructure::ClusterMetrics CloudTrainingInfrastructure::get_cluster_metrics() const {
    ClusterMetrics metrics;
    
    int active_nodes = 0;
    int idle_nodes = 0;
    
    for (const auto& [node_id, node] : worker_nodes_) {
        if (node.is_online) {
            active_nodes++;
            if (!node.is_busy) {
                idle_nodes++;
            }
        }
    }
    
    metrics.total_nodes = static_cast<int>(worker_nodes_.size());
    metrics.active_nodes = active_nodes;
    metrics.idle_nodes = idle_nodes;
    metrics.average_cpu_utilization = cluster_cpu_utilization_.load();
    metrics.average_memory_utilization = cluster_memory_utilization_.load();
    
    // Count jobs by status
    int queued = 0, running = 0, completed = 0;
    for (const auto& [job_id, job] : jobs_) {
        if (job.status == "queued") queued++;
        else if (job.status == "running") running++;
        else if (job.status == "completed") completed++;
    }
    
    metrics.queued_jobs = queued;
    metrics.running_jobs = running;
    metrics.completed_jobs_last_24h = completed;
    
    return metrics;
}

std::vector<WorkerNode> CloudTrainingInfrastructure::get_worker_nodes() const {
    std::vector<WorkerNode> nodes;
    for (const auto& [node_id, node] : worker_nodes_) {
        nodes.push_back(node);
    }
    return nodes;
}

WorkerNode CloudTrainingInfrastructure::get_worker_status(const std::string& node_id) const {
    auto it = worker_nodes_.find(node_id);
    if (it != worker_nodes_.end()) {
        return it->second;
    }
    
    WorkerNode empty_node;
    empty_node.node_id = "not_found";
    return empty_node;
}

std::vector<TrainingJob> CloudTrainingInfrastructure::get_queued_jobs() const {
    std::vector<TrainingJob> queued;
    for (const auto& [job_id, job] : jobs_) {
        if (job.status == "queued") {
            queued.push_back(job);
        }
    }
    return queued;
}

std::vector<TrainingJob> CloudTrainingInfrastructure::get_running_jobs() const {
    std::vector<TrainingJob> running;
    for (const auto& [job_id, job] : jobs_) {
        if (job.status == "running") {
            running.push_back(job);
        }
    }
    return running;
}

std::vector<TrainingJob> CloudTrainingInfrastructure::get_completed_jobs() const {
    std::vector<TrainingJob> completed;
    for (const auto& [job_id, job] : jobs_) {
        if (job.status == "completed") {
            completed.push_back(job);
        }
    }
    return completed;
}

void CloudTrainingInfrastructure::cancel_job(const std::string& job_id) {
    auto it = jobs_.find(job_id);
    if (it != jobs_.end()) {
        it->second.status = "cancelled";
        it->second.is_running = false;
        utils::log_info("CloudTrainingInfrastructure", "Cancelled job: " + job_id);
    }
}

// Cloud utility functions implementation
namespace cloud_utils {

std::vector<std::vector<TrainingData>> split_dataset_for_distribution(
    const std::vector<TrainingData>& dataset,
    int num_workers,
    const std::string& strategy) {
    
    std::vector<std::vector<TrainingData>> splits(num_workers);
    
    if (strategy == "balanced") {
        // Distribute evenly
        for (size_t i = 0; i < dataset.size(); ++i) {
            splits[i % num_workers].push_back(dataset[i]);
        }
    } else if (strategy == "stratified") {
        // Group by material type first, then distribute
        std::unordered_map<std::string, std::vector<TrainingData>> by_material;
        for (const auto& sample : dataset) {
            by_material[sample.material_type].push_back(sample);
        }
        
        int split_idx = 0;
        for (const auto& [material, samples] : by_material) {
            for (const auto& sample : samples) {
                splits[split_idx % num_workers].push_back(sample);
                split_idx++;
            }
        }
    } else { // "random"
        auto shuffled = dataset;
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(shuffled.begin(), shuffled.end(), g);
        
        for (size_t i = 0; i < shuffled.size(); ++i) {
            splits[i % num_workers].push_back(shuffled[i]);
        }
    }
    
    return splits;
}

std::unordered_map<std::string, double> average_model_parameters(
    const std::vector<std::unordered_map<std::string, double>>& parameter_sets,
    const std::vector<double>& weights) {
    
    if (parameter_sets.empty()) return {};
    
    std::unordered_map<std::string, double> averaged;
    bool use_weights = !weights.empty() && weights.size() == parameter_sets.size();
    
    // Initialize with first parameter set
    for (const auto& [param_name, value] : parameter_sets[0]) {
        averaged[param_name] = 0.0;
    }
    
    // Sum weighted parameters
    double total_weight = 0.0;
    for (size_t i = 0; i < parameter_sets.size(); ++i) {
        double weight = use_weights ? weights[i] : 1.0;
        total_weight += weight;
        
        for (const auto& [param_name, value] : parameter_sets[i]) {
            averaged[param_name] += value * weight;
        }
    }
    
    // Normalize by total weight
    for (auto& [param_name, value] : averaged) {
        value /= total_weight;
    }
    
    return averaged;
}

double estimate_training_time(const TrainingJob& job, const WorkerNode& worker) {
    double base_time = 10.0; // 10 minutes base time
    
    // Scale based on dataset size
    double dataset_factor = std::sqrt(job.training_dataset.size()) * 0.5;
    
    // Scale based on worker performance
    double performance_factor = 100.0 / worker.cpu_performance_score;
    
    // Scale based on job type
    double complexity_factor = 1.0;
    if (job.job_type == "neural_network") complexity_factor = 2.0;
    else if (job.job_type == "reinforcement") complexity_factor = 3.0;
    else if (job.job_type == "genetic") complexity_factor = 1.5;
    
    return base_time * dataset_factor * performance_factor * complexity_factor;
}

double estimate_resource_requirements(
    const std::string& job_type,
    int dataset_size,
    const std::unordered_map<std::string, double>& hyperparameters) {
    
    double base_memory = 1.0; // 1 GB base
    double size_factor = std::sqrt(dataset_size) * 0.1;
    
    double complexity_factor = 1.0;
    if (job_type == "neural_network") complexity_factor = 4.0;
    else if (job_type == "reinforcement") complexity_factor = 2.0;
    else if (job_type == "genetic") complexity_factor = 1.5;
    
    return base_memory + size_factor * complexity_factor;
}

std::string encrypt_training_data(const std::string& data, const std::string& encryption_key) {
    // Simple XOR encryption for demonstration
    std::string encrypted = data;
    for (size_t i = 0; i < encrypted.size(); ++i) {
        encrypted[i] ^= encryption_key[i % encryption_key.size()];
    }
    return encrypted;
}

std::string decrypt_training_data(const std::string& encrypted_data, const std::string& encryption_key) {
    // XOR decryption (same as encryption for XOR)
    return encrypt_training_data(encrypted_data, encryption_key);
}

bool verify_data_integrity(const std::vector<TrainingData>& data, const std::string& expected_checksum) {
    // Simple checksum verification
    std::hash<std::string> hasher;
    std::string combined;
    
    for (const auto& sample : data) {
        combined += sample.session_id + sample.material_type;
    }
    
    size_t actual_checksum = hasher(combined);
    return std::to_string(actual_checksum) == expected_checksum;
}

std::vector<TrainingData> compress_training_data(
    const std::vector<TrainingData>& data,
    double compression_ratio) {
    
    // Simple compression: keep only a fraction of the data
    size_t keep_count = static_cast<size_t>(data.size() * compression_ratio);
    
    std::vector<TrainingData> compressed;
    compressed.reserve(keep_count);
    
    // Keep evenly spaced samples
    if (keep_count > 0) {
        double step = static_cast<double>(data.size()) / keep_count;
        for (size_t i = 0; i < keep_count; ++i) {
            size_t index = static_cast<size_t>(i * step);
            if (index < data.size()) {
                compressed.push_back(data[index]);
            }
        }
    }
    
    return compressed;
}

std::vector<TrainingData> decompress_training_data(const std::vector<TrainingData>& compressed_data) {
    // For this simple compression, decompression just returns the data as-is
    return compressed_data;
}

} // namespace cloud_utils

} // namespace cloud
} // namespace mako