/**
 * @file print_queue_types.hpp
 * @brief Core data structures and enums for print queue management system
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <memory>
#include <variant>
#include <optional>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// Core Enums and Status Types
// =============================================================================

/**
 * @brief Print job status states
 */
enum class PrintJobStatus {
    // Initial states
    CREATED,            // Job created but not queued
    QUEUED,             // Job added to queue, waiting
    READY,              // Job ready to start

    // Active states
    PREPARING,          // Preprocessing and validation
    SLICING,            // Slicing in progress
    UPLOADING,          // Uploading to printer
    PRINTING,           // Currently printing
    PAUSED,             // Paused by user or system

    // Completion states
    COMPLETED,          // Successfully completed
    FAILED,             // Failed with error
    CANCELLED,          // Cancelled by user
    TIMED_OUT,          // Timed out

    // Special states
    RETRYING,           // Retrying after failure
    DEPENDENCY_WAIT,    // Waiting for dependencies
    RESOURCE_WAIT,      // Waiting for resources
    MAINTENANCE_WAIT,   // Waiting for printer maintenance

    // System states
    UNKNOWN,            // Unknown status
    DELETED             // Job deleted but preserved in history
};

/**
 * @brief Job priority levels (higher number = higher priority)
 */
enum class JobPriority {
    LOW = 1,            // Background jobs, test prints
    NORMAL = 5,         // Standard priority
    HIGH = 8,           // Important jobs
    URGENT = 10,        // Emergency/critical jobs
    SYSTEM = 15         // System maintenance, highest priority
};

/**
 * @brief Job types
 */
enum class JobType {
    SINGLE_PRINT,       // Single file print
    BATCH_PRINT,        // Multiple files with same settings
    CALIBRATION,        // Printer calibration
    MAINTENANCE,        // Printer maintenance
    SYSTEM_TASK,        // System operation
    CUSTOM_SCRIPT       // Custom G-code script
};

/**
 * @brief Resource types
 */
enum class ResourceType {
    FILAMENT,           // Filament material
    PRINTER_TIME,       // Printer availability
    DISK_SPACE,         // Local disk space
    NETWORK_BANDWIDTH,  // Network capacity
    POWER,              // Power consumption
    COOLING,            // Cooling capacity
    MEMORY              // System memory
};

/**
 * @brief Notification types
 */
enum class NotificationType {
    EMAIL,              // Email notification
    SMS,                // SMS notification
    PUSH,               // Push notification
    WEBHOOK,            // Webhook callback
    SYSTEM_TRAY,        // System tray notification
    LOG_ENTRY           // Log file entry
};

/**
 * @brief Job dependency types
 */
enum class DependencyType {
    SEQUENTIAL,         // Must complete before dependent starts
    PARALLEL_OK,        // Can run in parallel
    RESOURCE_SHARE,     // Share limited resources
    EXCLUSIVE,          // Cannot run simultaneously
    CONDITIONAL         // Conditional based on job result
};

// =============================================================================
// Core Data Structures
// =============================================================================

/**
 * @brief Job resource requirement
 */
struct ResourceRequirement {
    ResourceType type;
    double amount;              // Amount required (grams, hours, MB, etc.)
    std::string unit;           // Unit of measurement
    std::string resource_id;    // Specific resource (e.g., filament type)
    bool is_critical = false;   // Job cannot start without this resource
    std::string description;    // Human-readable description
};

/**
 * @brief Job dependency specification
 */
struct JobDependency {
    std::string depends_on_job_id;
    DependencyType type = DependencyType::SEQUENTIAL;
    std::string condition;      // Conditional expression
    bool optional = false;      // Can be skipped if dependency fails
    std::string description;    // Description of dependency
};

/**
 * @brief Notification configuration
 */
struct NotificationConfig {
    NotificationType type;
    std::string recipient;      // Email, phone number, webhook URL
    std::string template_name;  // Message template
    bool enabled = true;

    // Triggers
    bool on_queued = false;
    bool on_started = true;
    bool on_progress = false;   // Progress updates (every 10%)
    bool on_completed = true;
    bool on_failed = true;
    bool on_cancelled = true;

    // Conditions
    double progress_threshold = 10.0;  // Progress update interval (%)
    int time_threshold_hours = 1;       // Time threshold for notifications
    std::string condition;              // Custom condition expression
};

/**
 * @brief Print job metadata
 */
struct PrintJobMetadata {
    std::string user_id;
    std::string user_name;
    std::string project_id;
    std::string project_name;
    std::string department;
    std::string cost_center;

    // Classification
    std::string category;        // Prototype, production, test, etc.
    std::vector<std::string> tags;
    std::map<std::string, std::string> custom_fields;

    // Business context
    std::string order_id;
    std::string customer_id;
    std::string part_number;
    int quantity = 1;
    double estimated_cost = 0.0;

    // Timestamps
    std::chrono::system_clock::time_point requested_at;
    std::chrono::system_clock::time_point deadline;
    std::chrono::system_clock::time_point expires_at;

    // Approval workflow
    bool requires_approval = false;
    std::string approver_id;
    std::string approval_status;  // pending, approved, rejected
    std::string approval_notes;
};

/**
 * @brief Slicing configuration
 */
struct SlicingConfig {
    std::string profile_name;
    std::string material_name;
    std::string printer_profile;

    // Override settings
    std::map<std::string, std::variant<double, int, bool, std::string>> overrides;

    // Advanced settings
    bool use_ai_optimization = false;
    bool enable_supports = true;
    bool enable_infill = true;
    bool post_process = false;
    std::string post_process_script;
};

/**
 * @brief Print job file information
 */
struct JobFile {
    std::string local_path;
    std::string filename;
    std::string display_name;
    size_t file_size_bytes = 0;
    std::string file_hash;           // MD5/SHA256 hash
    std::string file_format;         // STL, OBJ, 3MF, etc.

    // Remote storage
    std::string remote_path;
    std::string storage_location;    // local, cloud, network

    // Validation
    bool is_valid = true;
    std::string validation_message;
    std::chrono::system_clock::time_point last_validated;
};

/**
 * @brief Print job progress information
 */
struct JobProgress {
    double overall_progress = 0.0;      // 0.0 - 100.0
    double slicing_progress = 0.0;      // If applicable
    double upload_progress = 0.0;       // If applicable
    double printing_progress = 0.0;      // If applicable

    // Detailed breakdown
    std::map<std::string, double> phase_progress;
    std::string current_phase;
    std::string current_step;

    // Time information
    std::chrono::system_clock::time_point started_at;
    std::chrono::system_clock::time_point estimated_completion;
    std::chrono::seconds elapsed_time{0};
    std::chrono::seconds remaining_time{0};

    // Layer information (for printing jobs)
    int current_layer = 0;
    int total_layers = 0;
    double layer_height = 0.0;

    // Status messages
    std::string status_message;
    std::string detailed_message;
    std::vector<std::string> warnings;
};

/**
 * @brief Job error information
 */
struct JobError {
    std::string error_code;
    std::string error_message;
    std::string error_category;         // slicing, upload, printer, system
    bool is_recoverable = false;
    int retry_count = 0;
    int max_retries = 3;

    // Recovery information
    std::string recovery_suggestion;
    std::vector<std::string> recovery_actions;

    // Context
    std::string failed_phase;
    std::string failed_step;
    std::chrono::system_clock::time_point error_time;

    // Stack trace/debug info
    std::string stack_trace;
    std::map<std::string, std::string> context;
};

/**
 * @brief Print result information
 */
struct PrintResult {
    bool success = false;
    std::string result_message;

    // Output files
    std::vector<std::string> gcode_files;
    std::vector<std::string> log_files;
    std::vector<std::string> thumbnail_files;

    // Resource usage
    double actual_filament_used = 0.0;      // grams
    double actual_print_time = 0.0;         // hours
    double actual_cost = 0.0;               // USD
    std::chrono::system_clock::time_point completed_at;

    // Quality metrics
    std::map<std::string, double> quality_metrics;
    std::string quality_grade;              // A, B, C, F

    // Verification
    bool is_verified = false;
    std::string verification_status;
    std::vector<std::string> verification_notes;
};

/**
 * @brief Job statistics and analytics
 */
struct JobStatistics {
    // Time metrics
    std::chrono::seconds queue_wait_time{0};
    std::chrono::seconds processing_time{0};
    std::chrono::seconds print_time{0};
    std::chrono::seconds total_time{0};

    // Resource metrics
    double filament_used = 0.0;
    double power_consumed = 0.0;            // kWh
    double disk_space_used = 0.0;           // MB

    // Performance metrics
    double success_rate = 100.0;            // %
    int retry_count = 0;
    std::vector<std::string> errors_encountered;

    // Cost analysis
    double material_cost = 0.0;
    double labor_cost = 0.0;
    double overhead_cost = 0.0;
    double total_cost = 0.0;
};

// =============================================================================
// Core Print Job Class
// =============================================================================

/**
 * @brief Comprehensive print job class
 */
class PrintJob {
public:
    // Core identity
    std::string id;
    std::string name;
    std::string description;

    // Job configuration
    JobType type = JobType::SINGLE_PRINT;
    JobPriority priority = JobPriority::NORMAL;
    PrintJobStatus status = PrintJobStatus::CREATED;

    // Files and configuration
    std::vector<JobFile> input_files;
    SlicingConfig slicing_config;

    // Resource and dependency management
    std::vector<ResourceRequirement> resource_requirements;
    std::vector<JobDependency> dependencies;

    // Metadata and business context
    PrintJobMetadata metadata;

    // Progress and results
    JobProgress progress;
    JobError error_info;
    PrintResult result;
    JobStatistics statistics;

    // Scheduling
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point scheduled_start;
    std::chrono::system_clock::time_point started_at;
    std::chrono::system_clock::time_point completed_at;

    // Assignment
    std::string assigned_printer_id;
    std::string processing_node_id;     // For distributed processing

    // Notifications
    std::vector<NotificationConfig> notifications;

    // Retry and recovery
    int max_retries = 3;
    int current_retry = 0;
    bool auto_retry = true;
    std::chrono::seconds retry_delay{300};  // 5 minutes

    // Flags
    bool is_enabled = true;
    bool is_archived = false;
    bool preserve_history = true;
    bool allow_concurrent = false;

    // Methods
    PrintJob();
    PrintJob(const std::string& name, const std::string& description = "");

    // Status management
    void update_status(PrintJobStatus new_status, const std::string& message = "");
    std::string get_status_string() const;
    bool is_active() const;
    bool is_completed() const;
    bool is_failed() const;
    bool can_retry() const;

    // Progress management
    void update_progress(double overall, const std::string& phase = "", const std::string& message = "");
    void set_error(const std::string& error_code, const std::string& message, bool is_recoverable = false);
    void clear_error();

    // Resource management
    void add_resource_requirement(ResourceType type, double amount, const std::string& unit,
                                 const std::string& resource_id = "", bool is_critical = false);
    bool has_sufficient_resources(const std::map<std::string, double>& available_resources) const;

    // Dependency management
    void add_dependency(const std::string& job_id, DependencyType type = DependencyType::SEQUENTIAL);
    bool are_dependencies_satisfied(const std::map<std::string, PrintJobStatus>& job_statuses) const;

    // Time calculations
    std::chrono::system_clock::time_point get_estimated_completion() const;
    std::chrono::seconds get_estimated_duration() const;

    // Serialization
    std::string to_json() const;
    bool from_json(const std::string& json_string);

    // Validation
    bool is_valid() const;
    std::vector<std::string> get_validation_errors() const;

    // Utility methods
    std::string get_priority_string() const;
    std::string get_type_string() const;
    std::chrono::seconds get_age() const;
    double get_progress_percentage() const;

private:
    // Internal state
    std::vector<std::string> validation_errors_;
    std::chrono::system_clock::time_point last_updated_;

    // Private methods
    void validate();
    void update_timestamps();
    std::string generate_id() const;
};

// =============================================================================
// Type Aliases and Collections
// =============================================================================

using PrintJobPtr = std::shared_ptr<PrintJob>;
using PrintJobList = std::vector<PrintJobPtr>;
using PrintJobMap = std::map<std::string, PrintJobPtr>;

// Queue statistics
struct QueueStatistics {
    size_t total_jobs = 0;
    size_t active_jobs = 0;
    size_t queued_jobs = 0;
    size_t completed_jobs = 0;
    size_t failed_jobs = 0;

    // Performance metrics
    double avg_wait_time_hours = 0.0;
    double avg_processing_time_hours = 0.0;
    double throughput_jobs_per_hour = 0.0;

    // Resource utilization
    double printer_utilization = 0.0;     // Percentage
    double filament_utilization = 0.0;    // Percentage
    std::map<ResourceType, double> resource_usage;

    // Time-based stats
    std::chrono::system_clock::time_point last_activity;
    size_t jobs_completed_today = 0;
    size_t jobs_completed_this_week = 0;
};

// =============================================================================
// Utility Functions
// =============================================================================

/**
 * @brief Convert enum to string
 */
std::string status_to_string(PrintJobStatus status);
std::string priority_to_string(JobPriority priority);
std::string job_type_to_string(JobType type);
std::string resource_type_to_string(ResourceType type);
std::string dependency_type_to_string(DependencyType type);

/**
 * @brief Convert string to enum
 */
PrintJobStatus string_to_status(const std::string& str);
JobPriority string_to_priority(const std::string& str);
JobType string_to_job_type(const std::string& str);
ResourceType string_to_resource_type(const std::string& str);
DependencyType string_to_dependency_type(const std::string& str);

/**
 * @brief Status category checks
 */
bool is_terminal_status(PrintJobStatus status);
bool is_active_status(PrintJobStatus status);
bool is_pending_status(PrintJobStatus status);
bool can_resume_status(PrintJobStatus status);

/**
 * @brief Time utilities
 */
std::chrono::system_clock::time_point calculate_eta(
    const std::chrono::system_clock::time_point& start_time,
    double progress_percentage,
    const std::chrono::system_clock::time_point& current_time = std::chrono::system_clock::now());

std::string format_duration(const std::chrono::seconds& duration);
std::string format_timestamp(const std::chrono::system_clock::time_point& timestamp);

} // namespace print_queue
} // namespace turbo_snail