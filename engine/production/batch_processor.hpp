/**
 * @file batch_processor.hpp
 * @brief Industrial-grade batch processing system with queue management and priority scheduling
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <queue>
#include <map>
#include <unordered_map>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <chrono>
#include <functional>
#include <filesystem>

#include "core/geometry/geometry_types.hpp"
#include "engine/config/print_config.hpp"
#include "engine/production/time_estimator.hpp"
#include "engine/production/material_calculator.hpp"

namespace turbo_snail {
namespace production {

/**
 * @brief Batch job configuration
 */
struct BatchJob {
    std::string job_id;
    std::string name;
    std::string description;

    // Input files
    std::vector<std::string> input_files;
    std::string output_directory;

    // Print configuration
    config::PrintConfig print_config;
    std::string material_name;
    std::string printer_profile;

    // Batch settings
    int quantity = 1;
    int copies_per_job = 1;
    bool sequential_processing = false;

    // Priority and scheduling
    int priority = 5;  // 1-10, higher = higher priority
    std::chrono::system_clock::time_point scheduled_time;
    std::chrono::system_clock::time_point deadline;
    bool is_urgent = false;

    // Resource requirements
    double estimated_time_hours = 0.0;
    double estimated_material_g = 0.0;
    double estimated_cost_usd = 0.0;
    std::string required_printer_type;

    // Dependencies
    std::vector<std::string> dependencies;
    bool can_run_parallel = true;

    // Progress tracking
    int progress = 0;  // 0-100
    std::string status;  // "pending", "queued", "processing", "completed", "failed", "cancelled"
    std::string error_message;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;

    // Results
    std::vector<std::string> output_files;
    double actual_time_hours = 0.0;
    double actual_material_g = 0.0;
    double actual_cost_usd = 0.0;
    bool success = false;

    // Metadata
    std::string user;
    std::string project;
    std::map<std::string, std::string> custom_fields;

    // Constructor
    BatchJob(const std::string& id = "", const std::string& nm = "")
        : job_id(id), name(nm), priority(5), is_urgent(false),
          progress(0), status("pending"), can_run_parallel(true),
          success(false) {}
};

/**
 * @brief Batch processing configuration
 */
struct BatchConfig {
    // Queue settings
    size_t max_queue_size = 1000;
    size_t max_concurrent_jobs = 4;
    int default_priority = 5;

    // Resource management
    size_t max_memory_mb = 8192;  // 8GB
    size_t max_cpu_cores = 8;
    double max_disk_space_gb = 100.0;

    // Scheduling settings
    bool enable_priority_scheduling = true;
    bool enable_deadline_scheduling = true;
    bool enable_dependency_resolution = true;
    bool enable_load_balancing = true;

    // Retry and failure handling
    int max_retries = 3;
    int retry_delay_seconds = 300;  // 5 minutes
    bool auto_retry_on_failure = true;

    // Performance settings
    bool enable_parallel_processing = true;
    int chunk_size = 10;  // Process in chunks for large batches
    double progress_update_interval_seconds = 1.0;

    // Cleanup settings
    bool cleanup_temp_files = true;
    int temp_file_retention_days = 7;
    bool compress_completed_jobs = false;
};

/**
 * @brief Queue statistics and performance metrics
 */
struct QueueStats {
    // Job counts
    size_t total_jobs = 0;
    size_t pending_jobs = 0;
    size_t processing_jobs = 0;
    size_t completed_jobs = 0;
    size_t failed_jobs = 0;
    size_t cancelled_jobs = 0;

    // Performance metrics
    double avg_processing_time_hours = 0.0;
    double max_processing_time_hours = 0.0;
    double min_processing_time_hours = 0.0;
    double throughput_jobs_per_hour = 0.0;

    // Resource usage
    double current_memory_usage_mb = 0.0;
    double current_cpu_usage_percent = 0.0;
    double current_disk_usage_gb = 0.0;

    // Queue performance
    double avg_wait_time_hours = 0.0;
    double max_wait_time_hours = 0.0;
    double queue_efficiency_percent = 0.0;

    // Time-based statistics
    std::chrono::system_clock::time_point last_activity;
    std::chrono::system_clock::time_point start_time;
    size_t jobs_processed_today = 0;
    size_t jobs_processed_this_week = 0;
};

/**
 * @brief Batch processing result
 */
struct BatchResult {
    bool success = false;
    std::string job_id;
    std::string message;
    std::vector<std::string> output_files;
    double processing_time_hours = 0.0;
    std::string error_details;
    std::map<std::string, std::string> metadata;
};

/**
 * @brief Industrial-grade batch processing system
 *
 * Features:
 * - Priority-based job scheduling with deadline awareness
 * - Dependency resolution and parallel processing
 * - Resource management and load balancing
 * - Progress tracking and real-time monitoring
 * - Automatic retry and failure recovery
 * - Performance optimization and throughput maximization
 * - Comprehensive error handling and logging
 */
class BatchProcessor {
public:
    BatchProcessor(const BatchConfig& config = BatchConfig());
    ~BatchProcessor();

    /**
     * @brief Add a job to the batch queue
     * @param job Job configuration
     * @return True if job was added successfully
     */
    bool add_job(const BatchJob& job);

    /**
     * @brief Add multiple jobs to the batch queue
     * @param jobs List of jobs to add
     * @return Number of jobs successfully added
     */
    size_t add_jobs(const std::vector<BatchJob>& jobs);

    /**
     * @brief Process a batch of files with the same settings
     * @param input_files List of input files
     * @param output_directory Output directory
     * @param print_config Print configuration
     * @param material_name Material to use
     * @return Job ID for tracking
     */
    std::string process_batch(const std::vector<std::string>& input_files,
                             const std::string& output_directory,
                             const config::PrintConfig& print_config,
                             const std::string& material_name = "PLA Standard");

    /**
     * @brief Cancel a job by ID
     * @param job_id Job to cancel
     * @return True if job was cancelled
     */
    bool cancel_job(const std::string& job_id);

    /**
     * @brief Pause/resume processing
     */
    void pause_processing();
    void resume_processing();

    /**
     * @brief Get job status and progress
     * @param job_id Job ID
     * @return Current job state
     */
    BatchJob get_job_status(const std::string& job_id) const;

    /**
     * @brief Get all jobs in queue
     * @param filter_status Optional status filter
     * @return List of matching jobs
     */
    std::vector<BatchJob> get_jobs(const std::string& filter_status = "") const;

    /**
     * @brief Get queue statistics
     */
    QueueStats get_queue_stats() const;

    /**
     * @brief Set progress callback for real-time updates
     */
    void set_progress_callback(std::function<void(const std::string&, int, const std::string&)> callback);

    /**
     * @brief Set completion callback for job completion notifications
     */
    void set_completion_callback(std::function<void(const BatchResult&)> callback);

    /**
     * @brief Wait for specific job to complete
     * @param job_id Job to wait for
     * @param timeout_seconds Timeout (0 = infinite)
     * @return True if job completed
     */
    bool wait_for_job(const std::string& job_id, int timeout_seconds = 0);

    /**
     * @brief Wait for all jobs to complete
     * @param timeout_seconds Timeout (0 = infinite)
     * @return True if all jobs completed
     */
    bool wait_for_all_jobs(int timeout_seconds = 0);

    /**
     * @brief Optimize queue for maximum throughput
     */
    void optimize_queue();

    /**
     * @brief Export queue state for persistence
     */
    std::string export_queue_state() const;

    /**
     * @brief Import queue state
     */
    bool import_queue_state(const std::string& state);

    /**
     * @brief Clean up completed jobs older than specified days
     * @param days_older_than Age threshold in days
     * @return Number of jobs cleaned up
     */
    size_t cleanup_completed_jobs(int days_older_than = 7);

    /**
     * @brief Get job dependencies and blocking information
     */
    std::vector<std::string> get_job_dependencies(const std::string& job_id) const;
    std::vector<std::string> get_dependent_jobs(const std::string& job_id) const;

private:
    BatchConfig config_;
    mutable std::mutex queue_mutex_;
    mutable std::mutex stats_mutex_;

    // Job storage
    std::unordered_map<std::string, BatchJob> jobs_;
    std::priority_queue<std::pair<int, std::string>> priority_queue_;
    std::unordered_map<std::string, std::vector<std::string>> dependency_graph_;

    // Processing state
    std::atomic<bool> running_{false};
    std::atomic<bool> paused_{false};
    std::vector<std::thread> worker_threads_;
    std::unordered_map<std::string, std::thread> active_jobs_;

    // Callbacks
    std::function<void(const std::string&, int, const std::string&)> progress_callback_;
    std::function<void(const BatchResult&)> completion_callback_;

    // Statistics
    QueueStats stats_;
    std::chrono::system_clock::time_point stats_start_time_;

    // Core processing methods
    void worker_thread_loop();
    void process_job(BatchJob& job);
    BatchResult process_single_file(const std::string& input_file,
                                   const std::string& output_file,
                                   const config::PrintConfig& print_config,
                                   const std::string& material_name);

    // Queue management
    bool validate_job(const BatchJob& job, std::string& error) const;
    void enqueue_job(const std::string& job_id);
    std::string get_next_job();
    void update_job_status(const std::string& job_id, const std::string& status, int progress = -1);

    // Dependency resolution
    bool are_dependencies_satisfied(const std::string& job_id) const;
    void resolve_dependencies(const std::string& job_id);
    void notify_dependent_jobs(const std::string& job_id);

    // Priority scheduling
    int calculate_job_priority(const BatchJob& job) const;
    bool should_prioritize_job(const BatchJob& job) const;

    // Resource management
    bool has_sufficient_resources(const BatchJob& job) const;
    void allocate_resources(const std::string& job_id);
    void release_resources(const std::string& job_id);
    void update_resource_usage();

    // Performance optimization
    void balance_load();
    void update_statistics(const BatchJob& job);
    void calculate_throughput_metrics();

    // File management
    std::string generate_output_filename(const std::string& input_file,
                                       const std::string& output_directory,
                                       int copy_number = 0) const;
    bool ensure_output_directory(const std::string& path) const;

    // Utility methods
    void notify_progress(const std::string& job_id, int progress, const std::string& message);
    void notify_completion(const BatchResult& result);
    std::string generate_job_id() const;
    bool is_job_active(const std::string& job_id) const;

    // Cleanup and maintenance
    void cleanup_job_resources(const std::string& job_id);
    void retry_failed_jobs();
    void start_maintenance_thread();
};

/**
 * @brief Factory functions for common batch scenarios
 */
namespace batch_templates {
    BatchJob create_prototype_batch(const std::string& model_file,
                                   int quantity,
                                   const config::PrintConfig& config);

    BatchJob create_production_batch(const std::vector<std::string>& model_files,
                                   const std::string& project_name,
                                   int copies_each);

    BatchJob create_calibration_batch(const std::string& printer_profile);

    BatchJob create_material_test_batch(const std::vector<std::string>& materials,
                                       const std::string& test_model);
}

} // namespace production
} // namespace turbo_snail