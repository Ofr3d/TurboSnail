#pragma once

#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <algorithm>

#include <boost/asio.hpp>
#include <nlohmann/json.hpp>
#include "../communication/printer_interface.hpp"
#include "../monitoring/live_monitoring_system.hpp"
#include "../control/remote_control_system.hpp"

namespace turbo_snail::printer::queue {

// Job priority levels
enum class JobPriority {
    LOW,
    NORMAL,
    HIGH,
    URGENT,
    CRITICAL
};

// Job status
enum class JobStatus {
    QUEUED,
    PREPARING,
    READY,
    PRINTING,
    PAUSED,
    COMPLETED,
    FAILED,
    CANCELLED,
    RETRYING,
    HELD,
    VALIDATING,
    TRANSFERRING,
    WAITING_FOR_PRINTER,
    WAITING_FOR_MATERIAL
};

// Print job definition
struct PrintJob {
    // Job identification
    std::string job_id;
    std::string name;
    std::string description;
    std::string user_id;
    std::string project_id;  // For grouping related jobs

    // File information
    std::string gcode_file_path;
    std::string gcode_filename;
    std::string thumbnail_path;
    uint64_t file_size_bytes = 0;
    std::string file_hash;    // MD5/SHA256 for integrity checking

    // Print parameters
    std::string material_type;
    std::string color;
    double layer_height_mm = 0.0;
    double nozzle_diameter_mm = 0.4;
    std::string quality_profile;
    std::string printer_profile;
    std::map<std::string, std::string> settings; // Additional print settings

    // Time estimates
    double estimated_print_time_hours = 0.0;
    double estimated_filament_usage_grams = 0.0;
    double estimated_filament_usage_mm = 0.0;
    double estimated_material_cost_usd = 0.0;
    std::chrono::system_clock::time_point estimated_completion;

    // Scheduling
    JobPriority priority = JobPriority::NORMAL;
    std::chrono::system_clock::time_point scheduled_time;
    std::chrono::system_clock::time_point deadline;
    bool requires_approval = false;
    bool is_recurring = false;
    std::chrono::hours recurrence_interval{0};
    int max_retries = 3;
    int current_retry_count = 0;

    // Resource requirements
    std::string required_printer_model;
    std::string required_material_type;
    std::vector<std::string> compatible_printers;
    bool requires_multi_material = false;
    int required_extruders = 1;
    double required_build_volume_x = 0.0;
    double required_build_volume_y = 0.0;
    double required_build_volume_z = 0.0;

    // Dependencies
    std::vector<std::string> prerequisite_jobs;
    std::vector<std::string> dependent_jobs;

    // Tags and categorization
    std::vector<std::string> tags;
    std::string category;
    std::string department;  // For organizational use

    // Current state
    JobStatus status = JobStatus::QUEUED;
    std::string assigned_printer_id;
    double progress_percent = 0.0;
    std::string status_message;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;

    // Timestamps
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point updated_at;
    std::chrono::system_clock::time_point started_at;
    std::chrono::system_clock::time_point completed_at;
    std::chrono::system_clock::time_point last_status_change;

    // Metadata
    std::map<std::string, std::string> metadata;
    std::map<std::string, double> custom_metrics;
    int retry_count = 0;
    int times_paused = 0;
    double total_print_time_hours = 0.0;
    double actual_filament_used_grams = 0.0;

    // Methods
    bool is_ready_to_print() const;
    bool can_be_assigned_to_printer(const std::string& printer_id) const;
    bool meets_prerequisites(const std::vector<PrintJob>& all_jobs) const;
    bool is_overdue() const;
    double get_priority_score() const; // For scheduling decisions
};

// Printer load information
struct PrinterLoad {
    std::string printer_id;
    std::string printer_name;
    std::string printer_model;
    std::string status; // "idle", "printing", "offline", "error"
    int current_job_count = 0;
    double queue_load_hours = 0.0; // Total time in current queue
    double utilization_percent = 0.0;
    std::chrono::system_clock::time_point next_available_time;
    std::vector<std::string> capabilities;
    std::map<std::string, bool> material_compatibility;
    double build_volume_x = 0.0;
    double build_volume_y = 0.0;
    double build_volume_z = 0.0;
    int available_extruders = 1;
    std::string current_material_type;
    bool supports_multi_material = false;
    double reliability_score = 100.0; // 0-100 based on historical performance
    int total_jobs_completed = 0;
    int total_jobs_failed = 0;
    std::chrono::system_clock::time_point last_activity;
};

// Queue statistics
struct QueueStatistics {
    size_t total_jobs = 0;
    size_t queued_jobs = 0;
    size_t printing_jobs = 0;
    size_t completed_jobs = 0;
    size_t failed_jobs = 0;
    size_t cancelled_jobs = 0;
    double average_queue_time_hours = 0.0;
    double average_print_time_hours = 0.0;
    double success_rate_percent = 0.0;
    double throughput_jobs_per_hour = 0.0;
    std::chrono::system_clock::time_point last_job_completed;
    std::chrono::system_clock::time_point queue_created_at;
    std::map<JobStatus, size_t> status_counts;
    std::map<JobPriority, size_t> priority_counts;
    std::map<std::string, size_t> user_job_counts;
    std::map<std::string, size_t> printer_job_counts;
};

// Queue configuration
struct QueueConfig {
    // Scheduling
    bool enable_priority_scheduling = true;
    bool enable_deadline_scheduling = true;
    bool enable_load_balancing = true;
    bool enable_resource_optimization = true;
    std::chrono::seconds job_assignment_interval{30};
    std::chrono::seconds queue_check_interval{10};

    // Resource management
    int max_concurrent_jobs_per_printer = 1;
    int max_total_concurrent_jobs = 10;
    double max_queue_hours_per_printer = 24.0; // Maximum queue load per printer
    bool enable_printer_affinity = true;
    bool enable_material_affinity = true;

    // Retry and failure handling
    bool enable_auto_retry = true;
    int max_retries_per_job = 3;
    std::chrono::minutes retry_delay{5};
    bool enable_failure_analysis = true;

    // Validation and preparation
    bool enable_job_validation = true;
    bool enable_file_verification = true;
    bool enable_compatibility_check = true;
    std::chrono::seconds preparation_timeout{300};

    // Notifications
    bool enable_job_notifications = true;
    bool enable_completion_alerts = true;
    bool enable_failure_alerts = true;
    bool enable_queue_position_updates = true;
    std::vector<std::string> notification_channels;

    // Persistence and backup
    bool enable_persistence = true;
    std::chrono::minutes auto_save_interval{5};
    std::string backup_file_path;
    int max_backup_count = 10;

    // Performance optimization
    bool enable_prediction = true;
    bool enable_dynamic_scheduling = true;
    bool enable_queue_optimization = true;
    std::chrono::hours prediction_window{24};
};

// Job assignment result
struct JobAssignment {
    std::string job_id;
    std::string printer_id;
    bool success = false;
    std::string message;
    std::chrono::system_clock::time_point assigned_at;
    double confidence_score = 0.0; // How good this assignment is
};

// Print queue manager
class PrintQueueManager {
public:
    static PrintQueueManager& instance();

    // Initialization
    void initialize(const QueueConfig& config = QueueConfig{});
    void shutdown();

    // Job management
    std::string add_job(const PrintJob& job);
    bool update_job(const std::string& job_id, const PrintJob& updated_job);
    bool remove_job(const std::string& job_id);
    PrintJob get_job(const std::string& job_id) const;
    std::vector<PrintJob> get_all_jobs() const;

    // Job filtering and searching
    std::vector<PrintJob> get_jobs_by_status(JobStatus status) const;
    std::vector<PrintJob> get_jobs_by_priority(JobPriority priority) const;
    std::vector<PrintJob> get_jobs_by_user(const std::string& user_id) const;
    std::vector<PrintJob> get_jobs_by_printer(const std::string& printer_id) const;
    std::vector<PrintJob> get_jobs_by_tag(const std::string& tag) const;
    std::vector<PrintJob> get_jobs_by_deadline(std::chrono::system_clock::time_point before) const;
    std::vector<PrintJob> search_jobs(const std::string& query) const;

    // Queue position and ordering
    int get_queue_position(const std::string& job_id) const;
    std::vector<PrintJob> get_ordered_queue() const; // Jobs in execution order
    std::vector<std::string> get_next_jobs(int count = 1) const; // Next jobs to be printed

    // Job control
    bool start_job(const std::string& job_id);
    bool pause_job(const std::string& job_id);
    bool resume_job(const std::string& job_id);
    bool cancel_job(const std::string& job_id, const std::string& reason = "");
    bool retry_job(const std::string& job_id);
    bool hold_job(const std::string& job_id, const std::string& reason = "");
    bool release_job(const std::string& job_id);

    // Job assignment and scheduling
    JobAssignment assign_job_to_printer(const std::string& job_id, const std::string& printer_id);
    std::vector<JobAssignment> assign_best_available_jobs(); // Auto-assignment
    bool reassign_job(const std::string& job_id, const std::string& new_printer_id);
    std::string find_best_printer_for_job(const PrintJob& job) const;

    // Printer management
    bool add_printer(const PrinterLoad& printer);
    bool update_printer_load(const std::string& printer_id, const PrinterLoad& load);
    bool remove_printer(const std::string& printer_id);
    PrinterLoad get_printer_load(const std::string& printer_id) const;
    std::vector<PrinterLoad> get_all_printers() const;
    std::vector<PrinterLoad> get_available_printers() const;

    // Queue operations
    void prioritize_job(const std::string& job_id, JobPriority priority);
    void move_job_to_position(const std::string& job_id, int position);
    void clear_completed_jobs(std::chrono::hours older_than = std::chrono::hours{24});
    void clear_failed_jobs(std::chrono::hours older_than = std::chrono::hours{24});
    void cancel_all_jobs(const std::string& reason = "");

    // Dependencies and workflows
    bool add_job_dependency(const std::string& job_id, const std::string& prerequisite_job_id);
    bool remove_job_dependency(const std::string& job_id, const std::string& prerequisite_job_id);
    std::vector<PrintJob> get_ready_jobs() const; // Jobs with all prerequisites met
    std::vector<std::string> get_job_dependencies(const std::string& job_id) const;
    std::vector<std::string> get_dependent_jobs(const std::string& job_id) const;

    // Statistics and reporting
    QueueStatistics get_statistics() const;
    std::map<std::string, double> get_printer_utilization() const;
    std::map<std::string, double> get_user_productivity() const;
    std::vector<PrintJob> get_job_history(std::chrono::system_clock::time_point start,
                                         std::chrono::system_clock::time_point end) const;
    std::map<JobStatus, size_t> get_status_breakdown() const;

    // Analytics and prediction
    double estimate_queue_time(const std::string& job_id) const;
    std::chrono::system_clock::time_point estimate_completion_time(const std::string& job_id) const;
    double calculate_throughput(std::chrono::hours window = std::chrono::hours{24}) const;
    std::vector<std::string> predict_bottlenecks() const;

    // Configuration
    const QueueConfig& get_config() const;
    void set_config(const QueueConfig& config);

    // Persistence
    bool save_queue(const std::string& filename) const;
    bool load_queue(const std::string& filename);
    bool create_backup() const;
    bool restore_from_backup(const std::string& backup_file);

    // Event callbacks
    using JobAddedCallback = std::function<void(const PrintJob&)>;
    using JobStatusChangedCallback = std::function<void(const PrintJob&, JobStatus)>;
    using JobCompletedCallback = std::function<void(const PrintJob&)>;
    using JobFailedCallback = std::function<void(const PrintJob&, const std::string&)>;
    using JobAssignedCallback = std::function<void(const PrintJob&, const std::string&)>;
    using QueueChangedCallback = std::function<void()>;

    void set_job_added_callback(JobAddedCallback callback);
    void set_job_status_changed_callback(JobStatusChangedCallback callback);
    void set_job_completed_callback(JobCompletedCallback callback);
    void set_job_failed_callback(JobFailedCallback callback);
    void set_job_assigned_callback(JobAssignedCallback callback);
    void set_queue_changed_callback(QueueChangedCallback callback);

private:
    PrintQueueManager() = default;
    ~PrintQueueManager();

    // Configuration
    QueueConfig config_;
    mutable std::mutex config_mutex_;

    // Job storage
    std::map<std::string, PrintJob> jobs_;
    mutable std::mutex jobs_mutex_;

    // Printer load information
    std::map<std::string, PrinterLoad> printers_;
    mutable std::mutex printers_mutex_;

    // Queue ordering
    std::vector<std::string> job_queue_; // Jobs in priority order
    mutable std::mutex queue_mutex_;

    // Background threads
    std::thread assignment_thread_;
    std::thread monitoring_thread_;
    std::thread cleanup_thread_;
    std::atomic<bool> running_{false};

    // Statistics
    mutable QueueStatistics stats_;
    mutable std::mutex stats_mutex_;

    // Event callbacks
    JobAddedCallback job_added_callback_;
    JobStatusChangedCallback job_status_changed_callback_;
    JobCompletedCallback job_completed_callback_;
    JobFailedCallback job_failed_callback_;
    JobAssignedCallback job_assigned_callback_;
    QueueChangedCallback queue_changed_callback_;

    // Private methods
    void start_background_threads();
    void stop_background_threads();

    // Background thread functions
    void assignment_loop();
    void monitoring_loop();
    void cleanup_loop();

    // Job processing
    bool validate_job(const PrintJob& job) const;
    bool check_job_compatibility(const PrintJob& job, const PrinterLoad& printer) const;
    double calculate_job_priority_score(const PrintJob& job) const;
    double calculate_printer_suitability_score(const PrintJob& job, const PrinterLoad& printer) const;

    // Queue management
    void reorder_queue();
    void update_queue_order();
    std::vector<std::string> get_ordered_job_ids() const;

    // Job execution
    void execute_job(const std::string& job_id, const std::string& printer_id);
    void monitor_job_execution(const std::string& job_id);
    void handle_job_completion(const std::string& job_id, bool success, const std::string& message = "");

    // Utility methods
    void update_job_status(const std::string& job_id, JobStatus new_status, const std::string& message = "");
    void update_statistics(const PrintJob& job, JobStatus old_status);
    void notify_queue_changed();
    std::string generate_job_id() const;
    bool is_job_ready(const PrintJob& job) const;
    void process_recurring_jobs();
    void update_printer_loads();

    // Load balancing
    std::string find_least_loaded_printer(const std::vector<std::string>& candidate_printers) const;
    double calculate_printer_load_score(const PrinterLoad& printer) const;
    std::vector<std::string> get_compatible_printers(const PrintJob& job) const;

    // Failure analysis
    void analyze_job_failure(const PrintJob& job);
    bool should_retry_job(const PrintJob& job) const;
    std::chrono::system_clock::time_point schedule_retry(const PrintJob& job) const;

    // Persistence
    void auto_save_queue();
    bool save_to_file(const std::string& filename) const;
    bool load_from_file(const std::string& filename);
    nlohmann::json job_to_json(const PrintJob& job) const;
    PrintJob job_from_json(const nlohmann::json& json) const;
};

// Advanced scheduling algorithms
class AdvancedScheduler {
public:
    struct SchedulingDecision {
        std::string job_id;
        std::string printer_id;
        double score = 0.0;
        std::string reasoning;
        std::chrono::system_clock::time_point scheduled_time;
    };

    static std::vector<SchedulingDecision> optimize_schedule(
        const std::vector<PrintJob>& jobs,
        const std::vector<PrinterLoad>& printers,
        const QueueConfig& config);

    static double calculate_total_utilization(const std::vector<PrinterLoad>& printers);
    static double calculate_average_wait_time(const std::vector<PrintJob>& jobs);
    static std::map<std::string, double> predict_printer_loads(
        const std::vector<PrinterLoad>& current_loads,
        const std::vector<PrintJob>& pending_jobs);

private:
    static double calculate_efficiency_score(const PrintJob& job, const PrinterLoad& printer);
    static double calculate_deadline_score(const PrintJob& job, const PrinterLoad& printer);
    static double calculate_resource_utilization_score(const std::vector<PrintJob>& assigned_jobs, const PrinterLoad& printer);
};

// Queue optimization
class QueueOptimizer {
public:
    struct OptimizationResult {
        bool improved = false;
        double improvement_percent = 0.0;
        std::vector<std::string> recommended_changes;
        std::map<std::string, double> predicted_improvements;
    };

    static OptimizationResult optimize_queue(
        const std::vector<PrintJob>& current_queue,
        const std::vector<PrinterLoad>& printers,
        const QueueConfig& config);

    static std::vector<std::string> identify_bottlenecks(
        const std::vector<PrinterLoad>& printers,
        const std::vector<PrintJob>& queue);

    static std::map<std::string, std::string> generate_optimization_recommendations(
        const std::vector<PrintJob>& jobs,
        const std::vector<PrinterLoad>& printers);
};

} // namespace turbo_snail::printer::queue