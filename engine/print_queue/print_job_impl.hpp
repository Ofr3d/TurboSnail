/**
 * @file print_job_impl.hpp
 * @brief Implementation of PrintJob class with metadata and status tracking
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include "print_queue_types.hpp"
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm>
#include <nlohmann/json.hpp>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// PrintJob Implementation
// =============================================================================

PrintJob::PrintJob() {
    id = generate_id();
    created_at = std::chrono::system_clock::now();
    last_updated_ = created_at;
    validate();
}

PrintJob::PrintJob(const std::string& name, const std::string& description)
    : name(name), description(description) {
    id = generate_id();
    created_at = std::chrono::system_clock::now();
    last_updated_ = created_at;
    validate();
}

// =============================================================================
// Status Management
// =============================================================================

void PrintJob::update_status(PrintJobStatus new_status, const std::string& message) {
    if (status != new_status) {
        PrintJobStatus old_status = status;
        status = new_status;

        // Update timestamps based on status
        auto now = std::chrono::system_clock::now();
        switch (new_status) {
            case PrintJobStatus::PREPARING:
            case PrintJobStatus::SLICING:
            case PrintJobStatus::PRINTING:
                if (!started_at.time_since_epoch().count()) {
                    started_at = now;
                }
                break;
            case PrintJobStatus::COMPLETED:
            case PrintJobStatus::FAILED:
            case PrintJobStatus::CANCELLED:
                completed_at = now;
                break;
            default:
                break;
        }

        // Update progress message
        if (!message.empty()) {
            progress.status_message = message;
        }

        update_timestamps();

        // Clear error if moving to active state
        if (is_active_status(new_status)) {
            clear_error();
        }
    }
}

std::string PrintJob::get_status_string() const {
    return status_to_string(status);
}

bool PrintJob::is_active() const {
    return is_active_status(status);
}

bool PrintJob::is_completed() const {
    return is_terminal_status(status) && status != PrintJobStatus::FAILED && status != PrintJobStatus::CANCELLED;
}

bool PrintJob::is_failed() const {
    return status == PrintJobStatus::FAILED;
}

bool PrintJob::can_retry() const {
    return is_failed() && auto_retry && current_retry < max_retries && error_info.is_recoverable;
}

// =============================================================================
// Progress Management
// =============================================================================

void PrintJob::update_progress(double overall, const std::string& phase, const std::string& message) {
    progress.overall_progress = std::clamp(overall, 0.0, 100.0);

    if (!phase.empty()) {
        progress.current_phase = phase;
        progress.phase_progress[phase] = overall;
    }

    if (!message.empty()) {
        progress.current_step = message;
        progress.detailed_message = message;
    }

    // Calculate estimated completion
    if (progress.started_at.time_since_epoch().count() && overall > 0.0) {
        auto now = std::chrono::system_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - progress.started_at);
        progress.elapsed_time = elapsed;

        if (overall < 100.0) {
            double time_ratio = (100.0 - overall) / overall;
            progress.remaining_time = std::chrono::duration_cast<std::chrono::seconds>(
                elapsed * time_ratio);
            progress.estimated_completion = now + progress.remaining_time;
        }
    }

    update_timestamps();
}

void PrintJob::set_error(const std::string& error_code, const std::string& message, bool is_recoverable) {
    error_info.error_code = error_code;
    error_info.error_message = message;
    error_info.is_recoverable = is_recoverable;
    error_info.error_time = std::chrono::system_clock::now();
    error_info.failed_phase = progress.current_phase;
    error_info.failed_step = progress.current_step;

    progress.status_message = "Error: " + message;
    update_timestamps();
}

void PrintJob::clear_error() {
    error_info = JobError();
    if (progress.status_message.find("Error:") == 0) {
        progress.status_message = "";
    }
    update_timestamps();
}

// =============================================================================
// Resource Management
// =============================================================================

void PrintJob::add_resource_requirement(ResourceType type, double amount, const std::string& unit,
                                      const std::string& resource_id, bool is_critical) {
    ResourceRequirement req;
    req.type = type;
    req.amount = amount;
    req.unit = unit;
    req.resource_id = resource_id;
    req.is_critical = is_critical;
    req.description = resource_type_to_string(type) + (is_critical ? " (critical)" : "");

    resource_requirements.push_back(req);
    update_timestamps();
}

bool PrintJob::has_sufficient_resources(const std::map<std::string, double>& available_resources) const {
    for (const auto& req : resource_requirements) {
        auto it = available_resources.find(req.resource_id);
        if (it == available_resources.end() || it->second < req.amount) {
            return false;
        }
    }
    return true;
}

// =============================================================================
// Dependency Management
// =============================================================================

void PrintJob::add_dependency(const std::string& job_id, DependencyType type) {
    JobDependency dep;
    dep.depends_on_job_id = job_id;
    dep.type = type;
    dep.description = "Depends on job: " + job_id;

    dependencies.push_back(dep);
    update_timestamps();
}

bool PrintJob::are_dependencies_satisfied(const std::map<std::string, PrintJobStatus>& job_statuses) const {
    for (const auto& dep : dependencies) {
        auto it = job_statuses.find(dep.depends_on_job_id);
        if (it == job_statuses.end()) {
            // Dependency job not found
            if (!dep.optional) {
                return false;
            }
            continue;
        }

        const auto& dep_status = it->second;
        switch (dep.type) {
            case DependencyType::SEQUENTIAL:
                if (!is_terminal_status(dep_status)) {
                    return false;
                }
                break;
            case DependencyType::EXCLUSIVE:
                if (is_active_status(dep_status)) {
                    return false;
                }
                break;
            case DependencyType::PARALLEL_OK:
            case DependencyType::RESOURCE_SHARE:
                // No specific restrictions
                break;
            case DependencyType::CONDITIONAL:
                // Simple implementation: just check if completed successfully
                if (dep_status != PrintJobStatus::COMPLETED) {
                    return false;
                }
                break;
        }
    }
    return true;
}

// =============================================================================
// Time Calculations
// =============================================================================

std::chrono::system_clock::time_point PrintJob::get_estimated_completion() const {
    if (progress.estimated_completion.time_since_epoch().count()) {
        return progress.estimated_completion;
    }

    if (scheduled_start.time_since_epoch().count()) {
        return scheduled_start + get_estimated_duration();
    }

    return created_at + get_estimated_duration();
}

std::chrono::seconds PrintJob::get_estimated_duration() const {
    // Simple estimation based on job type and files
    double total_hours = 0.0;

    for (const auto& file : input_files) {
        // Basic estimation: larger files take longer
        double file_hours = file.file_size_bytes / (100.0 * 1024.0 * 1024.0); // 100MB per hour baseline
        total_hours += file_hours;
    }

    // Add slicing time estimate
    if (!input_files.empty()) {
        total_hours += 0.5; // 30 minutes for slicing per job
    }

    // Multiply by quantity
    total_hours *= metadata.quantity;

    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::duration<double>(total_hours));
}

// =============================================================================
// Serialization
// =============================================================================

std::string PrintJob::to_json() const {
    nlohmann::json j;

    // Basic info
    j["id"] = id;
    j["name"] = name;
    j["description"] = description;
    j["type"] = job_type_to_string(type);
    j["priority"] = static_cast<int>(priority);
    j["status"] = status_to_string(status);

    // Files
    for (const auto& file : input_files) {
        j["input_files"].push_back({
            {"local_path", file.local_path},
            {"filename", file.filename},
            {"file_size_bytes", file.file_size_bytes},
            {"file_format", file.file_format}
        });
    }

    // Slicing config
    j["slicing_config"] = {
        {"profile_name", slicing_config.profile_name},
        {"material_name", slicing_config.material_name},
        {"printer_profile", slicing_config.printer_profile}
    };

    // Metadata
    j["metadata"] = {
        {"user_id", metadata.user_id},
        {"project_name", metadata.project_name},
        {"quantity", metadata.quantity},
        {"estimated_cost", metadata.estimated_cost}
    };

    // Progress
    j["progress"] = {
        {"overall_progress", progress.overall_progress},
        {"current_phase", progress.current_phase},
        {"status_message", progress.status_message}
    };

    // Timestamps
    j["created_at"] = std::chrono::system_clock::to_time_t(created_at);
    j["started_at"] = std::chrono::system_clock::to_time_t(started_at);
    j["completed_at"] = std::chrono::system_clock::to_time_t(completed_at);

    // Configuration
    j["max_retries"] = max_retries;
    j["current_retry"] = current_retry;
    j["auto_retry"] = auto_retry;
    j["assigned_printer_id"] = assigned_printer_id;

    return j.dump(2);
}

bool PrintJob::from_json(const std::string& json_string) {
    try {
        auto j = nlohmann::json::parse(json_string);

        // Basic info
        id = j["id"].get<std::string>();
        name = j["name"].get<std::string>();
        description = j.value("description", "");
        type = string_to_job_type(j["type"].get<std::string>());
        priority = static_cast<JobPriority>(j["priority"].get<int>());
        status = string_to_status(j["status"].get<std::string>());

        // Files
        input_files.clear();
        if (j.contains("input_files")) {
            for (const auto& file_j : j["input_files"]) {
                JobFile file;
                file.local_path = file_j["local_path"].get<std::string>();
                file.filename = file_j["filename"].get<std::string>();
                file.file_size_bytes = file_j.value("file_size_bytes", 0);
                file.file_format = file_j.value("file_format", "");
                input_files.push_back(file);
            }
        }

        // Slicing config
        if (j.contains("slicing_config")) {
            const auto& config_j = j["slicing_config"];
            slicing_config.profile_name = config_j.value("profile_name", "");
            slicing_config.material_name = config_j.value("material_name", "");
            slicing_config.printer_profile = config_j.value("printer_profile", "");
        }

        // Metadata
        if (j.contains("metadata")) {
            const auto& meta_j = j["metadata"];
            metadata.user_id = meta_j.value("user_id", "");
            metadata.project_name = meta_j.value("project_name", "");
            metadata.quantity = meta_j.value("quantity", 1);
            metadata.estimated_cost = meta_j.value("estimated_cost", 0.0);
        }

        // Progress
        if (j.contains("progress")) {
            const auto& prog_j = j["progress"];
            progress.overall_progress = prog_j.value("overall_progress", 0.0);
            progress.current_phase = prog_j.value("current_phase", "");
            progress.status_message = prog_j.value("status_message", "");
        }

        // Timestamps
        created_at = std::chrono::system_clock::from_time_t(j["created_at"].get<time_t>());
        if (j.contains("started_at") && !j["started_at"].is_null()) {
            started_at = std::chrono::system_clock::from_time_t(j["started_at"].get<time_t>());
        }
        if (j.contains("completed_at") && !j["completed_at"].is_null()) {
            completed_at = std::chrono::system_clock::from_time_t(j["completed_at"].get<time_t>());
        }

        // Configuration
        max_retries = j.value("max_retries", 3);
        current_retry = j.value("current_retry", 0);
        auto_retry = j.value("auto_retry", true);
        assigned_printer_id = j.value("assigned_printer_id", "");

        update_timestamps();
        validate();
        return true;

    } catch (const std::exception& e) {
        set_error("JSON_PARSE_ERROR", "Failed to parse JSON: " + std::string(e.what()));
        return false;
    }
}

// =============================================================================
// Validation
// =============================================================================

bool PrintJob::is_valid() const {
    return validation_errors_.empty();
}

std::vector<std::string> PrintJob::get_validation_errors() const {
    return validation_errors_;
}

void PrintJob::validate() {
    validation_errors_.clear();

    // Required fields
    if (name.empty()) {
        validation_errors_.push_back("Job name cannot be empty");
    }

    if (id.empty()) {
        validation_errors_.push_back("Job ID cannot be empty");
    }

    // Files validation
    if (input_files.empty()) {
        validation_errors_.push_back("At least one input file is required");
    }

    for (const auto& file : input_files) {
        if (file.local_path.empty()) {
            validation_errors_.push_back("File path cannot be empty");
        }
        if (!std::filesystem::exists(file.local_path)) {
            validation_errors_.push_back("File does not exist: " + file.local_path);
        }
    }

    // Priority validation
    if (priority < JobPriority::LOW || priority > JobPriority::SYSTEM) {
        validation_errors_.push_back("Invalid priority level");
    }

    // Quantity validation
    if (metadata.quantity <= 0) {
        validation_errors_.push_back("Quantity must be positive");
    }

    // Retry configuration
    if (max_retries < 0) {
        validation_errors_.push_back("Max retries cannot be negative");
    }

    if (current_retry < 0 || current_retry > max_retries) {
        validation_errors_.push_back("Current retry count is invalid");
    }

    // Notification configuration
    for (const auto& notif : notifications) {
        if (notif.recipient.empty()) {
            validation_errors_.push_back("Notification recipient cannot be empty");
        }
    }
}

// =============================================================================
// Utility Methods
// =============================================================================

std::string PrintJob::get_priority_string() const {
    return priority_to_string(priority);
}

std::string PrintJob::get_type_string() const {
    return job_type_to_string(type);
}

std::chrono::seconds PrintJob::get_age() const {
    auto now = std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(now - created_at);
}

double PrintJob::get_progress_percentage() const {
    return progress.overall_progress;
}

// =============================================================================
// Private Methods
// =============================================================================

void PrintJob::update_timestamps() {
    last_updated_ = std::chrono::system_clock::now();
}

std::string PrintJob::generate_id() const {
    // Generate UUID-like identifier
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static const char* hex = "0123456789abcdef";

    std::string id;
    id.reserve(36);

    for (int i = 0; i < 36; ++i) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            id += '-';
        } else {
            id += hex[dis(gen)];
        }
    }

    // Add prefix for job identification
    return "job_" + id;
}

// =============================================================================
// Utility Function Implementations
// =============================================================================

std::string status_to_string(PrintJobStatus status) {
    switch (status) {
        case PrintJobStatus::CREATED: return "Created";
        case PrintJobStatus::QUEUED: return "Queued";
        case PrintJobStatus::READY: return "Ready";
        case PrintJobStatus::PREPARING: return "Preparing";
        case PrintJobStatus::SLICING: return "Slicing";
        case PrintJobStatus::UPLOADING: return "Uploading";
        case PrintJobStatus::PRINTING: return "Printing";
        case PrintJobStatus::PAUSED: return "Paused";
        case PrintJobStatus::COMPLETED: return "Completed";
        case PrintJobStatus::FAILED: return "Failed";
        case PrintJobStatus::CANCELLED: return "Cancelled";
        case PrintJobStatus::TIMED_OUT: return "Timed Out";
        case PrintJobStatus::RETRYING: return "Retrying";
        case PrintJobStatus::DEPENDENCY_WAIT: return "Dependency Wait";
        case PrintJobStatus::RESOURCE_WAIT: return "Resource Wait";
        case PrintJobStatus::MAINTENANCE_WAIT: return "Maintenance Wait";
        case PrintJobStatus::UNKNOWN: return "Unknown";
        case PrintJobStatus::DELETED: return "Deleted";
        default: return "Invalid";
    }
}

std::string priority_to_string(JobPriority priority) {
    switch (priority) {
        case JobPriority::LOW: return "Low";
        case JobPriority::NORMAL: return "Normal";
        case JobPriority::HIGH: return "High";
        case JobPriority::URGENT: return "Urgent";
        case JobPriority::SYSTEM: return "System";
        default: return "Invalid";
    }
}

std::string job_type_to_string(JobType type) {
    switch (type) {
        case JobType::SINGLE_PRINT: return "Single Print";
        case JobType::BATCH_PRINT: return "Batch Print";
        case JobType::CALIBRATION: return "Calibration";
        case JobType::MAINTENANCE: return "Maintenance";
        case JobType::SYSTEM_TASK: return "System Task";
        case JobType::CUSTOM_SCRIPT: return "Custom Script";
        default: return "Invalid";
    }
}

std::string resource_type_to_string(ResourceType type) {
    switch (type) {
        case ResourceType::FILAMENT: return "Filament";
        case ResourceType::PRINTER_TIME: return "Printer Time";
        case ResourceType::DISK_SPACE: return "Disk Space";
        case ResourceType::NETWORK_BANDWIDTH: return "Network Bandwidth";
        case ResourceType::POWER: return "Power";
        case ResourceType::COOLING: return "Cooling";
        case ResourceType::MEMORY: return "Memory";
        default: return "Invalid";
    }
}

std::string dependency_type_to_string(DependencyType type) {
    switch (type) {
        case DependencyType::SEQUENTIAL: return "Sequential";
        case DependencyType::PARALLEL_OK: return "Parallel OK";
        case DependencyType::RESOURCE_SHARE: return "Resource Share";
        case DependencyType::EXCLUSIVE: return "Exclusive";
        case DependencyType::CONDITIONAL: return "Conditional";
        default: return "Invalid";
    }
}

PrintJobStatus string_to_status(const std::string& str) {
    if (str == "Created") return PrintJobStatus::CREATED;
    if (str == "Queued") return PrintJobStatus::QUEUED;
    if (str == "Ready") return PrintJobStatus::READY;
    if (str == "Preparing") return PrintJobStatus::PREPARING;
    if (str == "Slicing") return PrintJobStatus::SLICING;
    if (str == "Uploading") return PrintJobStatus::UPLOADING;
    if (str == "Printing") return PrintJobStatus::PRINTING;
    if (str == "Paused") return PrintJobStatus::PAUSED;
    if (str == "Completed") return PrintJobStatus::COMPLETED;
    if (str == "Failed") return PrintJobStatus::FAILED;
    if (str == "Cancelled") return PrintJobStatus::CANCELLED;
    if (str == "Timed Out") return PrintJobStatus::TIMED_OUT;
    if (str == "Retrying") return PrintJobStatus::RETRYING;
    if (str == "Dependency Wait") return PrintJobStatus::DEPENDENCY_WAIT;
    if (str == "Resource Wait") return PrintJobStatus::RESOURCE_WAIT;
    if (str == "Maintenance Wait") return PrintJobStatus::MAINTENANCE_WAIT;
    if (str == "Unknown") return PrintJobStatus::UNKNOWN;
    if (str == "Deleted") return PrintJobStatus::DELETED;
    return PrintJobStatus::UNKNOWN;
}

JobPriority string_to_priority(const std::string& str) {
    if (str == "Low") return JobPriority::LOW;
    if (str == "Normal") return JobPriority::NORMAL;
    if (str == "High") return JobPriority::HIGH;
    if (str == "Urgent") return JobPriority::URGENT;
    if (str == "System") return JobPriority::SYSTEM;
    return JobPriority::NORMAL;
}

JobType string_to_job_type(const std::string& str) {
    if (str == "Single Print") return JobType::SINGLE_PRINT;
    if (str == "Batch Print") return JobType::BATCH_PRINT;
    if (str == "Calibration") return JobType::CALIBRATION;
    if (str == "Maintenance") return JobType::MAINTENANCE;
    if (str == "System Task") return JobType::SYSTEM_TASK;
    if (str == "Custom Script") return JobType::CUSTOM_SCRIPT;
    return JobType::SINGLE_PRINT;
}

ResourceType string_to_resource_type(const std::string& str) {
    if (str == "Filament") return ResourceType::FILAMENT;
    if (str == "Printer Time") return ResourceType::PRINTER_TIME;
    if (str == "Disk Space") return ResourceType::DISK_SPACE;
    if (str == "Network Bandwidth") return ResourceType::NETWORK_BANDWIDTH;
    if (str == "Power") return ResourceType::POWER;
    if (str == "Cooling") return ResourceType::COOLING;
    if (str == "Memory") return ResourceType::MEMORY;
    return ResourceType::FILAMENT;
}

DependencyType string_to_dependency_type(const std::string& str) {
    if (str == "Sequential") return DependencyType::SEQUENTIAL;
    if (str == "Parallel OK") return DependencyType::PARALLEL_OK;
    if (str == "Resource Share") return DependencyType::RESOURCE_SHARE;
    if (str == "Exclusive") return DependencyType::EXCLUSIVE;
    if (str == "Conditional") return DependencyType::CONDITIONAL;
    return DependencyType::SEQUENTIAL;
}

bool is_terminal_status(PrintJobStatus status) {
    return status == PrintJobStatus::COMPLETED ||
           status == PrintJobStatus::FAILED ||
           status == PrintJobStatus::CANCELLED ||
           status == PrintJobStatus::DELETED;
}

bool is_active_status(PrintJobStatus status) {
    return status == PrintJobStatus::PREPARING ||
           status == PrintJobStatus::SLICING ||
           status == PrintJobStatus::UPLOADING ||
           status == PrintJobStatus::PRINTING;
}

bool is_pending_status(PrintJobStatus status) {
    return status == PrintJobStatus::CREATED ||
           status == PrintJobStatus::QUEUED ||
           status == PrintJobStatus::READY ||
           status == PrintJobStatus::DEPENDENCY_WAIT ||
           status == PrintJobStatus::RESOURCE_WAIT ||
           status == PrintJobStatus::MAINTENANCE_WAIT;
}

bool can_resume_status(PrintJobStatus status) {
    return status == PrintJobStatus::PAUSED;
}

std::chrono::system_clock::time_point calculate_eta(
    const std::chrono::system_clock::time_point& start_time,
    double progress_percentage,
    const std::chrono::system_clock::time_point& current_time) {

    if (progress_percentage <= 0.0 || progress_percentage >= 100.0) {
        return current_time;
    }

    auto elapsed = current_time - start_time;
    auto remaining = elapsed * (100.0 - progress_percentage) / progress_percentage;
    return current_time + remaining;
}

std::string format_duration(const std::chrono::seconds& duration) {
    auto hours = std::chrono::duration_cast<std::chrono::hours>(duration);
    auto minutes = std::chrono::duration_cast<std::chrono::minutes>(duration - hours);
    auto seconds = duration - hours - minutes;

    std::ostringstream oss;
    if (hours.count() > 0) {
        oss << hours.count() << "h ";
    }
    if (minutes.count() > 0 || hours.count() > 0) {
        oss << minutes.count() << "m ";
    }
    oss << seconds.count() << "s";

    return oss.str();
}

std::string format_timestamp(const std::chrono::system_clock::time_point& timestamp) {
    auto time_t = std::chrono::system_clock::to_time_t(timestamp);
    std::tm tm = *std::localtime(&time_t);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

} // namespace print_queue
} // namespace turbo_snail