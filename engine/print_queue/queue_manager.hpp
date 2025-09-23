/**
 * @file queue_manager.hpp
 * @brief QueueManager class with priority handling and scheduling
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include "print_queue_types.hpp"
#include "print_job_impl.hpp"
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <functional>
#include <unordered_set>
#include <algorithm>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// Forward Declarations
// =============================================================================

class QueuePersistence;
class ResourceManager;
class JobScheduler;
class JobExecutor;

// =============================================================================
// Queue Configuration
// =============================================================================

/**
 * @brief Queue manager configuration
 */
struct QueueConfig {
    // Size limits
    size_t max_queue_size = 1000;
    size_t max_active_jobs = 4;
    size_t max_history_size = 10000;

    // Priority settings
    bool enable_priority_scheduling = true;
    bool enable_deadline_scheduling = true;
    bool enable_fair_sharing = true;
    double priority_weight = 0.6;
    double deadline_weight = 0.3;
    double age_weight = 0.1;

    // Scheduling settings
    std::chrono::seconds scheduling_interval{5};
    std::chrono::seconds job_timeout{3600};  // 1 hour
    std::chrono::seconds heartbeat_interval{30};

    // Retry settings
    bool enable_auto_retry = true;
    int max_global_retries = 3;
    std::chrono::seconds retry_delay{300};  // 5 minutes

    // Cleanup settings
    bool enable_auto_cleanup = true;
    std::chrono::hours completed_job_retention{168};  // 7 days
    std::chrono::hours failed_job_retention{72};      // 3 days

    // Performance settings
    bool enable_parallel_processing = true;
    size_t max_concurrent_operations = 8;
    bool enable_load_balancing = true;
};

// =============================================================================
// Queue Events and Callbacks
// =============================================================================

/**
 * @brief Queue event types
 */
enum class QueueEventType {
    JOB_ADDED,
    JOB_REMOVED,
    JOB_STARTED,
    JOB_PROGRESS,
    JOB_COMPLETED,
    JOB_FAILED,
    JOB_CANCELLED,
    JOB_PAUSED,
    JOB_RESUMED,
    JOB_REPRIORITIZED,
    QUEUE_CLEARED,
    QUEUE_PAUSED,
    QUEUE_RESUMED,
    ERROR_OCCURRED,
    WARNING_OCCURRED
};

/**
 * @brief Queue event data
 */
struct QueueEvent {
    QueueEventType type;
    std::string job_id;
    std::string message;
    std::chrono::system_clock::time_point timestamp;
    std::map<std::string, std::string> data;
};

// =============================================================================
// Queue Manager Class
// =============================================================================

/**
 * @brief Main queue management system
 *
 * Features:
 * - Priority-based job scheduling with deadline awareness
 * - Resource management and load balancing
 * - Automatic retry and failure recovery
 * - Comprehensive monitoring and statistics
 * - Thread-safe operations with minimal locking
 * - Event-driven architecture with callbacks
 */
class QueueManager {
public:
    static QueueManager& instance();

    // =============================================================================
    // Lifecycle Management
    // =============================================================================

    /**
     * @brief Initialize the queue manager
     * @param config Configuration settings
     * @return True if initialization successful
     */
    bool initialize(const QueueConfig& config = QueueConfig());

    /**
     * @brief Shutdown the queue manager
     */
    void shutdown();

    /**
     * @brief Check if queue manager is running
     */
    bool is_running() const;

    // =============================================================================
    // Job Management
    // =============================================================================

    /**
     * @brief Add a job to the queue
     * @param job Job to add
     * @return True if job was added successfully
     */
    bool add_job(const PrintJob& job);

    /**
     * @brief Add multiple jobs to the queue
     * @param jobs List of jobs to add
     * @return Number of jobs successfully added
     */
    size_t add_jobs(const std::vector<PrintJob>& jobs);

    /**
     * @brief Remove a job from the queue
     * @param job_id ID of job to remove
     * @param force_remove Remove even if job is active
     * @return True if job was removed
     */
    bool remove_job(const std::string& job_id, bool force_remove = false);

    /**
     * @brief Get a job by ID
     * @param job_id Job ID
     * @return Job copy (empty if not found)
     */
    PrintJob get_job(const std::string& job_id) const;

    /**
     * @brief Get all jobs with optional filtering
     * @param status_filter Optional status filter
     * @param priority_filter Optional priority filter
     * @return List of matching jobs
     */
    std::vector<PrintJob> get_jobs(
        const std::optional<PrintJobStatus>& status_filter = std::nullopt,
        const std::optional<JobPriority>& priority_filter = std::nullopt) const;

    /**
     * @brief Get jobs in a specific state
     * @param status Status to filter by
     * @return List of jobs with specified status
     */
    std::vector<PrintJob> get_jobs_by_status(PrintJobStatus status) const;

    /**
     * @brief Get active jobs (currently processing)
     */
    std::vector<PrintJob> get_active_jobs() const;

    /**
     * @brief Get queued jobs (waiting to start)
     */
    std::vector<PrintJob> get_queued_jobs() const;

    // =============================================================================
    // Job Operations
    // =============================================================================

    /**
     * @brief Start processing a specific job
     * @param job_id Job ID to start
     * @return True if job was started
     */
    bool start_job(const std::string& job_id);

    /**
     * @brief Pause a running job
     * @param job_id Job ID to pause
     * @return True if job was paused
     */
    bool pause_job(const std::string& job_id);

    /**
     * @brief Resume a paused job
     * @param job_id Job ID to resume
     * @return True if job was resumed
     */
    bool resume_job(const std::string& job_id);

    /**
     * @brief Cancel a job
     * @param job_id Job ID to cancel
     * @param reason Cancellation reason
     * @return True if job was cancelled
     */
    bool cancel_job(const std::string& job_id, const std::string& reason = "");

    /**
     * @brief Retry a failed job
     * @param job_id Job ID to retry
     * @return True if job was queued for retry
     */
    bool retry_job(const std::string& job_id);

    /**
     * @brief Change job priority
     * @param job_id Job ID
     * @param new_priority New priority level
     * @return True if priority was changed
     */
    bool reprioritize_job(const std::string& job_id, JobPriority new_priority);

    // =============================================================================
    // Queue Control
    // =============================================================================

    /**
     * @brief Pause the entire queue
     */
    void pause_queue();

    /**
     * @brief Resume the entire queue
     */
    void resume_queue();

    /**
     * @brief Clear all jobs from queue
     * @param clear_active Also clear active jobs
     * @param preserve_history Keep job history
     * @return Number of jobs removed
     */
    size_t clear_queue(bool clear_active = false, bool preserve_history = true);

    /**
     * @brief Check if queue is paused
     */
    bool is_queue_paused() const;

    // =============================================================================
    // Queue State and Statistics
    // =============================================================================

    /**
     * @brief Get queue statistics
     */
    QueueStatistics get_statistics() const;

    /**
     * @brief Get job count by status
     */
    std::map<PrintJobStatus, size_t> get_job_counts() const;

    /**
     * @brief Get queue size
     */
    size_t get_queue_size() const;

    /**
     * @brief Get active job count
     */
    size_t get_active_job_count() const;

    /**
     * @brief Check if queue has capacity for more jobs
     */
    bool has_capacity() const;

    /**
     * @brief Get estimated wait time for new jobs
     */
    std::chrono::seconds get_estimated_wait_time() const;

    // =============================================================================
    // Priority Scheduling
    // =============================================================================

    /**
     * @brief Get next job to process based on priority and scheduling
     * @return Next job ID (empty if no job available)
     */
    std::string get_next_job();

    /**
     * @brief Optimize queue for better throughput
     */
    void optimize_queue();

    /**
     * @brief Balance load across available resources
     */
    void balance_load();

    // =============================================================================
    // Batch Operations
    // =============================================================================

    /**
     * @brief Cancel multiple jobs
     * @param job_ids List of job IDs to cancel
     * @param reason Cancellation reason
     * @return Number of jobs cancelled
     */
    size_t cancel_jobs(const std::vector<std::string>& job_ids, const std::string& reason = "");

    /**
     * @brief Pause multiple jobs
     * @param job_ids List of job IDs to pause
     * @return Number of jobs paused
     */
    size_t pause_jobs(const std::vector<std::string>& job_ids);

    /**
     * @brief Resume multiple jobs
     * @param job_ids List of job IDs to resume
     * @return Number of jobs resumed
     */
    size_t resume_jobs(const std::vector<std::string>& job_ids);

    /**
     * @brief Reprioritize multiple jobs
     * @param job_priorities Map of job_id -> new_priority
     * @return Number of jobs reprioritized
     */
    size_t reprioritize_jobs(const std::map<std::string, JobPriority>& job_priorities);

    // =============================================================================
    // Job Dependencies
    // =============================================================================

    /**
     * @brief Check job dependencies
     * @param job_id Job ID to check
     * @return True if all dependencies are satisfied
     */
    bool check_job_dependencies(const std::string& job_id) const;

    /**
     * @brief Get jobs that depend on a specific job
     * @param job_id Job ID
     * @return List of dependent job IDs
     */
    std::vector<std::string> get_dependent_jobs(const std::string& job_id) const;

    /**
     * @brief Check for circular dependencies
     * @param job_id Starting job ID
     * @return True if circular dependency detected
     */
    bool has_circular_dependency(const std::string& job_id) const;

    // =============================================================================
    // Event Callbacks
    // =============================================================================

    using QueueEventCallback = std::function<void(const QueueEvent&)>;

    /**
     * @brief Set queue event callback
     */
    void set_event_callback(QueueEventCallback callback);

    /**
     * @brief Remove event callback
     */
    void clear_event_callback();

    // =============================================================================
    // Configuration
    // =============================================================================

    /**
     * @brief Update queue configuration
     * @param config New configuration
     */
    void update_config(const QueueConfig& config);

    /**
     * @brief Get current configuration
     */
    QueueConfig get_config() const;

    // =============================================================================
    // Advanced Features
    // =============================================================================

    /**
     * @brief Export queue state to JSON
     */
    std::string export_queue_state() const;

    /**
     * @brief Import queue state from JSON
     */
    bool import_queue_state(const std::string& json_state);

    /**
     * @brief Get queue health status
     */
    bool is_healthy() const;

    /**
     * @brief Get queue diagnostics
     */
    std::map<std::string, std::string> get_diagnostics() const;

private:
    QueueManager() = default;
    ~QueueManager();

    // =============================================================================
    // Internal State
    // =============================================================================

    // Job storage
    PrintJobMap jobs_;
    mutable std::mutex jobs_mutex_;

    // Priority queue for scheduling
    std::priority_queue<std::pair<double, std::string>> priority_queue_;
    mutable std::mutex queue_mutex_;

    // Active job tracking
    std::unordered_set<std::string> active_jobs_;
    std::unordered_map<std::string, std::chrono::system_clock::time_point> job_start_times_;

    // Queue state
    std::atomic<bool> running_{false};
    std::atomic<bool> paused_{false};
    QueueConfig config_;

    // Statistics
    mutable std::mutex stats_mutex_;
    QueueStatistics statistics_;
    std::chrono::system_clock::time_point stats_start_time_;

    // Event system
    QueueEventCallback event_callback_;
    mutable std::mutex callback_mutex_;

    // Background threads
    std::thread scheduler_thread_;
    std::thread monitor_thread_;
    std::thread cleanup_thread_;
    std::atomic<bool> threads_running_{false};

    // Helper components
    std::unique_ptr<QueuePersistence> persistence_;
    std::unique_ptr<ResourceManager> resource_manager_;
    std::unique_ptr<JobScheduler> job_scheduler_;
    std::unique_ptr<JobExecutor> job_executor_;

    // =============================================================================
    // Private Methods
    // =============================================================================

    // Thread workers
    void scheduler_worker();
    void monitor_worker();
    void cleanup_worker();

    // Job management helpers
    bool validate_job(const PrintJob& job) const;
    bool can_start_job(const std::string& job_id) const;
    void update_job_status(const std::string& job_id, PrintJobStatus new_status,
                          const std::string& message = "");
    void move_job_to_active(const std::string& job_id);
    void move_job_to_history(const std::string& job_id);

    // Priority calculation
    double calculate_job_priority(const PrintJob& job) const;
    double calculate_deadline_priority(const PrintJob& job) const;
    double calculate_age_priority(const PrintJob& job) const;

    // Queue operations
    void rebuild_priority_queue();
    std::vector<std::string> get_ready_jobs() const;
    void check_job_timeouts();

    // Event system
    void emit_event(QueueEventType type, const std::string& job_id = "",
                   const std::string& message = "",
                   const std::map<std::string, std::string>& data = {});

    // Statistics management
    void update_statistics(const PrintJob& job);
    void calculate_throughput_metrics();
    void reset_statistics();

    // Dependency management
    bool resolve_dependencies(const std::string& job_id);
    void notify_dependent_jobs(const std::string& job_id);

    // Resource management
    bool allocate_resources(const std::string& job_id);
    void release_resources(const std::string& job_id);
    bool check_resource_availability(const PrintJob& job) const;

    // Utility methods
    std::string generate_job_id() const;
    void load_persistent_state();
    void save_persistent_state();
    void cleanup_old_jobs();
    void handle_job_timeout(const std::string& job_id);

    // Configuration validation
    bool validate_config(const QueueConfig& config) const;

    // Friends for testing
    friend class QueueManagerTest;
};

// =============================================================================
// Queue Management Factory Functions
// =============================================================================

/**
 * @brief Create a standard print job
 */
PrintJob create_print_job(
    const std::string& name,
    const std::string& file_path,
    const std::string& material_name = "PLA Standard",
    JobPriority priority = JobPriority::NORMAL);

/**
 * @brief Create a batch print job
 */
PrintJob create_batch_job(
    const std::string& name,
    const std::vector<std::string>& file_paths,
    const std::string& material_name = "PLA Standard",
    int quantity = 1,
    JobPriority priority = JobPriority::NORMAL);

/**
 * @brief Create a calibration job
 */
PrintJob create_calibration_job(
    const std::string& printer_id,
    const std::string& calibration_type = "auto_bed_leveling");

} // namespace print_queue
} // namespace turbo_snail