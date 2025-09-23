/**
 * @file job_scheduler_executor.hpp
 * @brief JobScheduler and JobExecutor for workflow management
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include "print_queue_types.hpp"
#include <memory>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <functional>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// Forward Declarations
// =============================================================================

class QueueManager;
class ResourceManager;

// =============================================================================
// Scheduler Configuration
// =============================================================================

/**
 * @brief Scheduler configuration
 */
struct SchedulerConfig {
    // Timing
    std::chrono::seconds check_interval{5};
    std::chrono::seconds job_timeout{3600};  // 1 hour
    std::chrono::seconds max_wait_time{86400};  // 24 hours

    // Scheduling strategy
    enum class Strategy {
        FIFO,           // First In, First Out
        PRIORITY,       // Priority-based
        DEADLINE,       // Deadline-aware
        SHORTEST_JOB,   // Shortest job first
        ROUND_ROBIN,    // Round robin
        CUSTOM          // Custom algorithm
    };

    Strategy strategy = Strategy::PRIORITY;
    bool enable_preemption = false;
    bool enable_load_balancing = true;

    // Resource allocation
    bool enable_resource_reservation = true;
    double resource_threshold = 0.8;  // 80% utilization threshold

    // Dependencies
    bool enable_dependency_resolution = true;
    bool enable_parallel_execution = true;
    int max_parallel_jobs = 4;

    // Retry and recovery
    bool enable_auto_retry = true;
    int max_retries = 3;
    std::chrono::seconds retry_delay{300};
};

// =============================================================================
// Job Scheduler Class
// =============================================================================

/**
 * @brief Job scheduling system with advanced workflow management
 *
 * Features:
 * - Multiple scheduling strategies (FIFO, Priority, Deadline, etc.)
 * - Resource-aware scheduling with load balancing
 * - Dependency resolution and parallel execution
 * - Automatic retry and failure recovery
 * - Performance optimization and throughput maximization
 */
class JobScheduler {
public:
    JobScheduler(QueueManager& queue_manager, ResourceManager& resource_manager);
    ~JobScheduler();

    // =============================================================================
    // Lifecycle Management
    // =============================================================================

    bool initialize(const SchedulerConfig& config = SchedulerConfig());
    void shutdown();
    bool is_running() const;

    // =============================================================================
    // Scheduling Control
    // =============================================================================

    void start_scheduling();
    void stop_scheduling();
    void schedule_now();  // Force immediate scheduling

    // =============================================================================
    // Job Scheduling
    // =============================================================================

    /**
     * @brief Schedule a job for immediate execution
     * @param job_id Job to schedule
     * @return True if job was scheduled
     */
    bool schedule_job(const std::string& job_id);

    /**
     * @brief Schedule a job for specific time
     * @param job_id Job to schedule
     * @param scheduled_time When to run the job
     * @return True if job was scheduled
     */
    bool schedule_job_at(const std::string& job_id,
                        const std::chrono::system_clock::time_point& scheduled_time);

    /**
     * @brief Schedule job with dependencies
     * @param job_id Job to schedule
     * @param dependencies List of dependency job IDs
     * @return True if job was scheduled
     */
    bool schedule_job_with_dependencies(const std::string& job_id,
                                       const std::vector<std::string>& dependencies);

    /**
     * @brief Cancel scheduled job
     * @param job_id Job to cancel
     * @param reason Cancellation reason
     * @return True if job was cancelled
     */
    bool cancel_scheduled_job(const std::string& job_id, const std::string& reason = "");

    // =============================================================================
    // Scheduling Strategy
    // =============================================================================

    /**
     * @brief Set scheduling strategy
     */
    void set_strategy(SchedulerConfig::Strategy strategy);

    /**
     * @brief Get current strategy
     */
    SchedulerConfig::Strategy get_strategy() const;

    /**
     * @brief Get next job to execute based on current strategy
     * @return Next job ID (empty if no job available)
     */
    std::string get_next_job();

    // =============================================================================
    // Resource Management
    =============================================================================

    /**
     * @brief Check if job can be executed with current resources
     * @param job_id Job to check
     * @return True if resources are available
     */
    bool can_execute_job(const std::string& job_id) const;

    /**
     * @brief Reserve resources for a job
     * @param job_id Job to reserve resources for
     * @return True if resources were reserved
     */
    bool reserve_resources(const std::string& job_id);

    /**
     * @brief Release resources for a job
     * @param job_id Job to release resources for
     */
    void release_resources(const std::string& job_id);

    // =============================================================================
    // Dependency Management
    // =============================================================================

    /**
     * @brief Check if job dependencies are satisfied
     * @param job_id Job to check
     * @return True if dependencies are satisfied
     */
    bool check_dependencies(const std::string& job_id) const;

    /**
     * @brief Get jobs blocked by dependencies
     * @return List of blocked job IDs
     */
    std::vector<std::string> get_blocked_jobs() const;

    // =============================================================================
    // Configuration
    // =============================================================================

    void update_config(const SchedulerConfig& config);
    SchedulerConfig get_config() const;

    // =============================================================================
    // Statistics and Monitoring
    // =============================================================================

    struct SchedulerStats {
        size_t jobs_scheduled = 0;
        size_t jobs_executed = 0;
        size_t jobs_failed = 0;
        size_t jobs_retried = 0;
        double avg_wait_time_seconds = 0.0;
        double scheduler_load_percent = 0.0;
        std::chrono::system_clock::time_point last_activity;
    };

    SchedulerStats get_statistics() const;
    std::map<std::string, std::string> get_diagnostics() const;

private:
    QueueManager& queue_manager_;
    ResourceManager& resource_manager_;
    SchedulerConfig config_;

    // Thread management
    std::atomic<bool> running_{false};
    std::thread scheduler_thread_;
    mutable std::mutex scheduler_mutex_;

    // Statistics
    SchedulerStats stats_;
    mutable std::mutex stats_mutex_;

    // Scheduled jobs
    std::map<std::string, std::chrono::system_clock::time_point> scheduled_jobs_;
    std::map<std::string, std::vector<std::string>> job_dependencies_;

    // Resource reservations
    std::map<std::string, std::vector<ResourceRequirement>> reserved_resources_;

    // Private methods
    void scheduler_worker();
    bool execute_scheduling_cycle();
    std::vector<std::string> get_ready_jobs() const;
    bool execute_job(const std::string& job_id);
    void update_job_status(const std::string& job_id, PrintJobStatus status,
                           const std::string& message = "");
    void handle_job_completion(const std::string& job_id, bool success);
    void update_statistics(const std::string& job_id, bool success);
};

// =============================================================================
// Job Executor Class
// =============================================================================

/**
 * @brief Job execution system with comprehensive error handling
 *
 * Features:
 * - Multi-threaded job execution with resource management
 * - Progress tracking and real-time monitoring
 * - Automatic retry and failure recovery
 * - Comprehensive error handling and logging
 * - Integration with external systems (slicer, printer)
 */
class JobExecutor {
public:
    JobExecutor(QueueManager& queue_manager, ResourceManager& resource_manager);
    ~JobExecutor();

    // =============================================================================
    // Lifecycle Management
    // =============================================================================

    bool initialize(size_t max_workers = 4);
    void shutdown();
    bool is_running() const;

    // =============================================================================
    // Job Execution
    // =============================================================================

    /**
     * @brief Execute a job
     * @param job_id Job to execute
     * @return True if job was accepted for execution
     */
    bool execute_job(const std::string& job_id);

    /**
     * @brief Cancel an executing job
     * @param job_id Job to cancel
     * @param reason Cancellation reason
     * @return True if job was cancelled
     */
    bool cancel_job(const std::string& job_id, const std::string& reason = "");

    /**
     * @brief Pause an executing job
     * @param job_id Job to pause
     * @return True if job was paused
     */
    bool pause_job(const std::string& job_id);

    /**
     * @brief Resume a paused job
     * @param job_id Job to resume
     * @return True if job was resumed
     */
    bool resume_job(const std::string& job_id);

    // =============================================================================
    // Execution Control
    // =============================================================================

    void pause_execution();
    void resume_execution();
    bool is_execution_paused() const;

    // =============================================================================
    // Progress Tracking
    // =============================================================================

    using ProgressCallback = std::function<void(const std::string&, double, const std::string&)>;
    using StatusCallback = std::function<void(const std::string&, PrintJobStatus, const std::string&)>;

    /**
     * @brief Set progress callback for job monitoring
     */
    void set_progress_callback(ProgressCallback callback);

    /**
     * @brief Set status callback for job monitoring
     */
    void set_status_callback(StatusCallback callback);

    // =============================================================================
    // Configuration
    // =============================================================================

    struct ExecutorConfig {
        size_t max_workers = 4;
        std::chrono::seconds job_timeout{3600};
        bool enable_auto_retry = true;
        int max_retries = 3;
        std::chrono::seconds retry_delay{300};
        bool enable_progress_tracking = true;
        std::chrono::seconds progress_interval{5};
    };

    void update_config(const ExecutorConfig& config);
    ExecutorConfig get_config() const;

    // =============================================================================
    // Statistics and Monitoring
    // =============================================================================

    struct ExecutorStats {
        size_t active_workers = 0;
        size_t total_jobs_executed = 0;
        size_t jobs_completed = 0;
        size_t jobs_failed = 0;
        size_t jobs_cancelled = 0;
        size_t jobs_retried = 0;
        double avg_execution_time_seconds = 0.0;
        double worker_utilization_percent = 0.0;
        std::chrono::system_clock::time_point last_activity;
    };

    ExecutorStats get_statistics() const;
    std::map<std::string, std::string> get_diagnostics() const;

    // =============================================================================
    // Job Status Queries
    // =============================================================================

    /**
     * @brief Get execution status of a job
     * @param job_id Job ID
     * @return Current execution status
     */
    PrintJobStatus get_job_status(const std::string& job_id) const;

    /**
     * @brief Get active jobs (currently executing)
     */
    std::vector<std::string> get_active_jobs() const;

private:
    QueueManager& queue_manager_;
    ResourceManager& resource_manager_;
    ExecutorConfig config_;

    // Thread management
    std::atomic<bool> running_{false};
    std::atomic<bool> paused_{false};
    std::vector<std::thread> worker_threads_;
    mutable std::mutex workers_mutex_;

    // Job execution tracking
    std::map<std::string, std::thread> executing_jobs_;
    std::map<std::string, std::chrono::system_clock::time_point> job_start_times_;
    mutable std::mutex jobs_mutex_;

    // Callbacks
    ProgressCallback progress_callback_;
    StatusCallback status_callback_;
    mutable std::mutex callback_mutex_;

    // Statistics
    ExecutorStats stats_;
    mutable std::mutex stats_mutex_;

    // Private methods
    void worker_thread_loop();
    void execute_job_internal(const std::string& job_id);
    bool process_job_phase(const std::string& job_id, const std::string& phase);
    void update_job_progress(const std::string& job_id, double progress,
                            const std::string& message = "");
    void handle_job_error(const std::string& job_id, const std::string& error,
                          bool is_recoverable = false);
    void handle_job_completion(const std::string& job_id, bool success);
    void update_statistics(const std::string& job_id, bool success);
    bool should_retry_job(const std::string& job_id) const;
    void cleanup_completed_jobs();
};

// =============================================================================
// Integration Helpers
// =============================================================================

/**
 * @brief Job execution phases
 */
enum class ExecutionPhase {
    VALIDATION,
    SLICING,
    RESOURCE_ALLOCATION,
    PRINTER_PREPARATION,
    FILE_UPLOAD,
    PRINTING,
    POST_PROCESSING,
    CLEANUP
};

/**
 * @brief Job execution context
 */
struct ExecutionContext {
    std::string job_id;
    ExecutionPhase current_phase = ExecutionPhase::VALIDATION;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point phase_start_time;
    std::map<std::string, std::string> context_data;
    bool should_cancel = false;
    bool should_pause = false;
};

/**
 * @brief Job execution interface for external systems
 */
class IJobExecutionHandler {
public:
    virtual ~IJobExecutionHandler() = default;

    virtual bool validate_job(const ExecutionContext& context) = 0;
    virtual bool execute_phase(const ExecutionContext& context, ExecutionPhase phase) = 0;
    virtual bool handle_error(const ExecutionContext& context, const std::string& error) = 0;
    virtual void cleanup_job(const ExecutionContext& context) = 0;
};

/**
 * @brief Default job execution handler
 */
class DefaultJobExecutionHandler : public IJobExecutionHandler {
public:
    DefaultJobExecutionHandler(QueueManager& queue_manager);
    ~DefaultJobExecutionHandler() = default;

    bool validate_job(const ExecutionContext& context) override;
    bool execute_phase(const ExecutionContext& context, ExecutionPhase phase) override;
    bool handle_error(const ExecutionContext& context, const std::string& error) override;
    void cleanup_job(const ExecutionContext& context) override;

private:
    QueueManager& queue_manager_;

    bool validate_input_files(const ExecutionContext& context);
    bool execute_slicing_phase(const ExecutionContext& context);
    bool execute_upload_phase(const ExecutionContext& context);
    bool execute_printing_phase(const ExecutionContext& context);
    bool execute_post_processing_phase(const ExecutionContext& context);
};

} // namespace print_queue
} // namespace turbo_snail