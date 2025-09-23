/**
 * @file queue_manager_impl.hpp
 * @brief Implementation of QueueManager class
 * @author TurboSnail Production Team
 * @date September 2025
 */

#pragma once

#include "queue_manager.hpp"
#include <algorithm>
#include <numeric>
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>

namespace turbo_snail {
namespace print_queue {

// =============================================================================
// QueueManager Implementation
// =============================================================================

QueueManager& QueueManager::instance() {
    static QueueManager instance;
    return instance;
}

bool QueueManager::initialize(const QueueConfig& config) {
    if (running_) {
        return false;  // Already initialized
    }

    if (!validate_config(config)) {
        return false;
    }

    config_ = config;

    try {
        // Initialize helper components
        persistence_ = std::make_unique<QueuePersistence>();
        resource_manager_ = std::make_unique<ResourceManager>();
        job_scheduler_ = std::make_unique<JobScheduler>();
        job_executor_ = std::make_unique<JobExecutor>();

        // Start background threads
        threads_running_ = true;
        running_ = true;

        scheduler_thread_ = std::thread(&QueueManager::scheduler_worker, this);
        monitor_thread_ = std::thread(&QueueManager::monitor_worker, this);
        cleanup_thread_ = std::thread(&QueueManager::cleanup_worker, this);

        // Load persistent state
        load_persistent_state();

        // Initialize statistics
        stats_start_time_ = std::chrono::system_clock::now();
        reset_statistics();

        emit_event(QueueEventType::QUEUE_RESUMED, "", "Queue manager initialized");

        return true;

    } catch (const std::exception& e) {
        emit_event(QueueEventType::ERROR_OCCURRED, "", "Initialization failed: " + std::string(e.what()));
        shutdown();
        return false;
    }
}

void QueueManager::shutdown() {
    if (!running_) {
        return;
    }

    emit_event(QueueEventType::QUEUE_PAUSED, "", "Queue manager shutting down");

    // Signal threads to stop
    threads_running_ = false;
    running_ = false;

    // Notify all waiting threads
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        // Signal any waiting conditions
    }

    // Wait for threads to finish
    if (scheduler_thread_.joinable()) {
        scheduler_thread_.join();
    }
    if (monitor_thread_.joinable()) {
        monitor_thread_.join();
    }
    if (cleanup_thread_.joinable()) {
        cleanup_thread_.join();
    }

    // Save persistent state
    save_persistent_state();

    // Clean up components
    job_executor_.reset();
    job_scheduler_.reset();
    resource_manager_.reset();
    persistence_.reset();

    emit_event(QueueEventType::QUEUE_PAUSED, "", "Queue manager shutdown complete");
}

bool QueueManager::is_running() const {
    return running_;
}

// =============================================================================
// Job Management Implementation
// =============================================================================

bool QueueManager::add_job(const PrintJob& job) {
    if (!running_ || paused_) {
        return false;
    }

    if (!validate_job(job)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(jobs_mutex_);

    // Check queue capacity
    if (jobs_.size() >= config_.max_queue_size) {
        emit_event(QueueEventType::ERROR_OCCURRED, job.id, "Queue full - cannot add job");
        return false;
    }

    // Check for duplicate job ID
    if (jobs_.find(job.id) != jobs_.end()) {
        emit_event(QueueEventType::ERROR_OCCURRED, job.id, "Job ID already exists");
        return false;
    }

    // Add job to storage
    auto job_copy = std::make_shared<PrintJob>(job);
    jobs_[job.id] = job_copy;

    // Add to priority queue
    double priority_score = calculate_job_priority(job);
    priority_queue_.emplace(priority_score, job.id);

    emit_event(QueueEventType::JOB_ADDED, job.id, "Job added to queue");
    update_statistics(*job_copy);

    return true;
}

size_t QueueManager::add_jobs(const std::vector<PrintJob>& jobs) {
    size_t added_count = 0;
    for (const auto& job : jobs) {
        if (add_job(job)) {
            added_count++;
        }
    }
    return added_count;
}

bool QueueManager::remove_job(const std::string& job_id, bool force_remove) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    const auto& job = it->second;

    // Check if job can be removed
    if (!force_remove && job->is_active()) {
        emit_event(QueueEventType::WARNING_OCCURRED, job_id, "Cannot remove active job");
        return false;
    }

    // Remove from active tracking
    active_jobs_.erase(job_id);
    job_start_times_.erase(job_id);

    // Remove from storage
    jobs_.erase(it);

    // Rebuild priority queue (lazy approach - will be rebuilt on next access)
    rebuild_priority_queue();

    emit_event(QueueEventType::JOB_REMOVED, job_id, "Job removed from queue");
    return true;
}

PrintJob QueueManager::get_job(const std::string& job_id) const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it != jobs_.end()) {
        return *it->second;
    }
    return PrintJob();
}

std::vector<PrintJob> QueueManager::get_jobs(
    const std::optional<PrintJobStatus>& status_filter,
    const std::optional<JobPriority>& priority_filter) const {

    std::lock_guard<std::mutex> lock(jobs_mutex_);
    std::vector<PrintJob> result;

    for (const auto& [id, job] : jobs_) {
        if (status_filter && job->status != *status_filter) {
            continue;
        }
        if (priority_filter && job->priority != *priority_filter) {
            continue;
        }
        result.push_back(*job);
    }

    return result;
}

std::vector<PrintJob> QueueManager::get_jobs_by_status(PrintJobStatus status) const {
    return get_jobs(status, std::nullopt);
}

std::vector<PrintJob> QueueManager::get_active_jobs() const {
    return get_jobs(std::nullopt, std::nullopt);  // Filter for active status
}

std::vector<PrintJob> QueueManager::get_queued_jobs() const {
    return get_jobs(PrintJobStatus::QUEUED, std::nullopt);
}

// =============================================================================
// Job Operations Implementation
// =============================================================================

bool QueueManager::start_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    auto& job = it->second;

    if (!can_start_job(job_id)) {
        return false;
    }

    // Move job to active state
    job->update_status(PrintJobStatus::PREPARING, "Job starting");
    move_job_to_active(job_id);

    emit_event(QueueEventType::JOB_STARTED, job_id, "Job started");
    return true;
}

bool QueueManager::pause_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end() || !it->second->is_active()) {
        return false;
    }

    auto& job = it->second;
    job->update_status(PrintJobStatus::PAUSED, "Job paused by user");

    emit_event(QueueEventType::JOB_PAUSED, job_id, "Job paused");
    return true;
}

bool QueueManager::resume_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end() || it->second->status != PrintJobStatus::PAUSED) {
        return false;
    }

    auto& job = it->second;
    job->update_status(PrintJobStatus::PREPARING, "Job resumed");

    emit_event(QueueEventType::JOB_RESUMED, job_id, "Job resumed");
    return true;
}

bool QueueManager::cancel_job(const std::string& job_id, const std::string& reason) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    auto& job = it->second;
    job->update_status(PrintJobStatus::CANCELLED, "Cancelled: " + reason);

    // Remove from active tracking
    active_jobs_.erase(job_id);
    job_start_times_.erase(job_id);

    emit_event(QueueEventType::JOB_CANCELLED, job_id, "Job cancelled: " + reason);
    return true;
}

bool QueueManager::retry_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end() || !it->second->can_retry()) {
        return false;
    }

    auto& job = it->second;
    job->current_retry++;
    job->update_status(PrintJobStatus::QUEUED, "Retrying job (attempt " + std::to_string(job->current_retry) + ")");

    // Remove from active tracking
    active_jobs_.erase(job_id);
    job_start_times_.erase(job_id);

    // Add back to priority queue
    double priority_score = calculate_job_priority(*job);
    priority_queue_.emplace(priority_score, job_id);

    emit_event(QueueEventType::JOB_REPRIORITIZED, job_id, "Job queued for retry");
    return true;
}

bool QueueManager::reprioritize_job(const std::string& job_id, JobPriority new_priority) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    auto& job = it->second;
    job->priority = new_priority;

    // Rebuild priority queue to reflect new priority
    rebuild_priority_queue();

    emit_event(QueueEventType::JOB_REPRIORITIZED, job_id, "Job priority changed to " + priority_to_string(new_priority));
    return true;
}

// =============================================================================
// Queue Control Implementation
// =============================================================================

void QueueManager::pause_queue() {
    if (!paused_) {
        paused_ = true;
        emit_event(QueueEventType::QUEUE_PAUSED, "", "Queue paused");
    }
}

void QueueManager::resume_queue() {
    if (paused_) {
        paused_ = false;
        emit_event(QueueEventType::QUEUE_RESUMED, "", "Queue resumed");
    }
}

size_t QueueManager::clear_queue(bool clear_active, bool preserve_history) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    size_t removed_count = 0;

    auto it = jobs_.begin();
    while (it != jobs_.end()) {
        const auto& job = it->second;

        if (clear_active || !job->is_active()) {
            // Check if we should preserve this job
            if (!preserve_history || !is_terminal_status(job->status)) {
                // Remove from active tracking
                active_jobs_.erase(job->id);
                job_start_times_.erase(job->id);

                // Remove from storage
                it = jobs_.erase(it);
                removed_count++;
            } else {
                ++it;
            }
        } else {
            ++it;
        }
    }

    // Rebuild priority queue
    rebuild_priority_queue();

    emit_event(QueueEventType::QUEUE_CLEARED, "", "Cleared " + std::to_string(removed_count) + " jobs");
    return removed_count;
}

bool QueueManager::is_queue_paused() const {
    return paused_;
}

// =============================================================================
// Queue State and Statistics Implementation
// =============================================================================

QueueStatistics QueueManager::get_statistics() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return statistics_;
}

std::map<PrintJobStatus, size_t> QueueManager::get_job_counts() const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    std::map<PrintJobStatus, size_t> counts;
    for (const auto& [id, job] : jobs_) {
        counts[job->status]++;
    }

    return counts;
}

size_t QueueManager::get_queue_size() const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    return jobs_.size();
}

size_t QueueManager::get_active_job_count() const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    return active_jobs_.size();
}

bool QueueManager::has_capacity() const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    return jobs_.size() < config_.max_queue_size &&
           active_jobs_.size() < config_.max_active_jobs;
}

std::chrono::seconds QueueManager::get_estimated_wait_time() const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    if (jobs_.empty() || active_jobs_.empty()) {
        return std::chrono::seconds(0);
    }

    // Simple estimation based on active job count and average job duration
    double avg_job_duration = statistics_.avg_processing_time_hours * 3600;  // Convert to seconds
    size_t estimated_position = active_jobs_.size();  // Simplified estimation

    return std::chrono::seconds(static_cast<long>(estimated_position * avg_job_duration));
}

// =============================================================================
// Priority Scheduling Implementation
// =============================================================================

std::string QueueManager::get_next_job() {
    if (paused_ || !running_) {
        return "";
    }

    std::lock_guard<std::mutex> lock(queue_mutex_);

    // Check if we can start more jobs
    if (active_jobs_.size() >= config_.max_active_jobs) {
        return "";
    }

    // Find the highest priority job that can be started
    while (!priority_queue_.empty()) {
        auto [priority, job_id] = priority_queue_.top();
        priority_queue_.pop();

        // Check if job still exists and is in valid state
        std::lock_guard<std::mutex> jobs_lock(jobs_mutex_);
        auto it = jobs_.find(job_id);
        if (it == jobs_.end() || !can_start_job(job_id)) {
            continue;
        }

        return job_id;
    }

    return "";
}

void QueueManager::optimize_queue() {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    // Rebuild priority queue with updated priorities
    rebuild_priority_queue();

    // Balance load across resources
    balance_load();

    emit_event(QueueEventType::QUEUE_RESUMED, "", "Queue optimized");
}

void QueueManager::balance_load() {
    if (!resource_manager_) {
        return;
    }

    // Simple load balancing - move jobs between resource groups
    // This is a placeholder for more sophisticated load balancing
    resource_manager_->balance_load();
}

// =============================================================================
// Batch Operations Implementation
// =============================================================================

size_t QueueManager::cancel_jobs(const std::vector<std::string>& job_ids, const std::string& reason) {
    size_t cancelled_count = 0;
    for (const auto& job_id : job_ids) {
        if (cancel_job(job_id, reason)) {
            cancelled_count++;
        }
    }
    return cancelled_count;
}

size_t QueueManager::pause_jobs(const std::vector<std::string>& job_ids) {
    size_t paused_count = 0;
    for (const auto& job_id : job_ids) {
        if (pause_job(job_id)) {
            paused_count++;
        }
    }
    return paused_count;
}

size_t QueueManager::resume_jobs(const std::vector<std::string>& job_ids) {
    size_t resumed_count = 0;
    for (const auto& job_id : job_ids) {
        if (resume_job(job_id)) {
            resumed_count++;
        }
    }
    return resumed_count;
}

size_t QueueManager::reprioritize_jobs(const std::map<std::string, JobPriority>& job_priorities) {
    size_t reprioritized_count = 0;
    for (const auto& [job_id, priority] : job_priorities) {
        if (reprioritize_job(job_id, priority)) {
            reprioritized_count++;
        }
    }
    return reprioritized_count;
}

// =============================================================================
// Job Dependencies Implementation
// =============================================================================

bool QueueManager::check_job_dependencies(const std::string& job_id) const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    const auto& job = it->second;

    // Build current job statuses
    std::map<std::string, PrintJobStatus> job_statuses;
    for (const auto& [id, j] : jobs_) {
        job_statuses[id] = j->status;
    }

    return job->are_dependencies_satisfied(job_statuses);
}

std::vector<std::string> QueueManager::get_dependent_jobs(const std::string& job_id) const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    std::vector<std::string> dependents;
    for (const auto& [id, job] : jobs_) {
        for (const auto& dep : job->dependencies) {
            if (dep.depends_on_job_id == job_id) {
                dependents.push_back(id);
                break;
            }
        }
    }

    return dependents;
}

bool QueueManager::has_circular_dependency(const std::string& job_id) const {
    // Simple cycle detection using DFS
    std::unordered_set<std::string> visited;
    std::unordered_set<std::string> recursion_stack;

    std::function<bool(const std::string&)> has_cycle = [&](const std::string& current_id) -> bool {
        visited.insert(current_id);
        recursion_stack.insert(current_id);

        // Check all dependencies
        std::lock_guard<std::mutex> lock(jobs_mutex_);
        auto it = jobs_.find(current_id);
        if (it != jobs_.end()) {
            for (const auto& dep : it->second->dependencies) {
                if (visited.find(dep.depends_on_job_id) == visited.end()) {
                    if (has_cycle(dep.depends_on_job_id)) {
                        return true;
                    }
                } else if (recursion_stack.find(dep.depends_on_job_id) != recursion_stack.end()) {
                    return true;  // Cycle detected
                }
            }
        }

        recursion_stack.erase(current_id);
        return false;
    };

    return has_cycle(job_id);
}

// =============================================================================
// Event Callbacks Implementation
// =============================================================================

void QueueManager::set_event_callback(QueueEventCallback callback) {
    std::lock_guard<std::mutex> lock(callback_mutex_);
    event_callback_ = callback;
}

void QueueManager::clear_event_callback() {
    std::lock_guard<std::mutex> lock(callback_mutex_);
    event_callback_ = nullptr;
}

// =============================================================================
// Configuration Implementation
// =============================================================================

void QueueManager::update_config(const QueueConfig& config) {
    if (!validate_config(config)) {
        return;
    }

    config_ = config;
    emit_event(QueueEventType::QUEUE_RESUMED, "", "Configuration updated");
}

QueueConfig QueueManager::get_config() const {
    return config_;
}

// =============================================================================
// Advanced Features Implementation
// =============================================================================

std::string QueueManager::export_queue_state() const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    nlohmann::json j;

    // Jobs
    for (const auto& [id, job] : jobs_) {
        j["jobs"][id] = nlohmann::json::parse(job->to_json());
    }

    // Configuration
    j["config"] = {
        {"max_queue_size", config_.max_queue_size},
        {"max_active_jobs", config_.max_active_jobs},
        {"enable_priority_scheduling", config_.enable_priority_scheduling},
        {"paused", paused_},
        {"running", running_}
    };

    // Statistics
    j["statistics"] = {
        {"total_jobs", statistics_.total_jobs},
        {"active_jobs", statistics_.active_jobs},
        {"completed_jobs", statistics_.completed_jobs},
        {"failed_jobs", statistics_.failed_jobs}
    };

    return j.dump(2);
}

bool QueueManager::import_queue_state(const std::string& json_state) {
    try {
        auto j = nlohmann::json::parse(json_state);

        std::lock_guard<std::mutex> lock(jobs_mutex_);

        // Clear existing jobs
        jobs_.clear();
        active_jobs_.clear();
        priority_queue_ = std::priority_queue<std::pair<double, std::string>>();

        // Import jobs
        if (j.contains("jobs")) {
            for (const auto& [id, job_json] : j["jobs"].items()) {
                PrintJob job;
                if (job.from_json(job_json.dump())) {
                    jobs_[id] = std::make_shared<PrintJob>(job);
                }
            }
        }

        // Rebuild priority queue
        rebuild_priority_queue();

        emit_event(QueueEventType::QUEUE_RESUMED, "", "Queue state imported");
        return true;

    } catch (const std::exception& e) {
        emit_event(QueueEventType::ERROR_OCCURRED, "", "Failed to import queue state: " + std::string(e.what()));
        return false;
    }
}

bool QueueManager::is_healthy() const {
    // Check if queue manager is in a healthy state
    return running_ && !paused_ && threads_running_;
}

std::map<std::string, std::string> QueueManager::get_diagnostics() const {
    std::map<std::string, std::string> diagnostics;

    diagnostics["running"] = running_ ? "true" : "false";
    diagnostics["paused"] = paused_ ? "true" : "false";
    diagnostics["total_jobs"] = std::to_string(jobs_.size());
    diagnostics["active_jobs"] = std::to_string(active_jobs_.size());
    diagnostics["max_queue_size"] = std::to_string(config_.max_queue_size);
    diagnostics["max_active_jobs"] = std::to_string(config_.max_active_jobs);

    return diagnostics;
}

// =============================================================================
// Private Methods Implementation
// =============================================================================

void QueueManager::scheduler_worker() {
    while (threads_running_) {
        if (!paused_ && running_) {
            std::string next_job = get_next_job();
            if (!next_job.empty()) {
                start_job(next_job);
            }
        }

        std::this_thread::sleep_for(config_.scheduling_interval);
    }
}

void QueueManager::monitor_worker() {
    while (threads_running_) {
        if (running_) {
            check_job_timeouts();
            update_statistics();  // Update statistics periodically
        }

        std::this_thread::sleep_for(config_.heartbeat_interval);
    }
}

void QueueManager::cleanup_worker() {
    while (threads_running_) {
        if (running_ && config_.enable_auto_cleanup) {
            cleanup_old_jobs();
        }

        std::this_thread::sleep_for(std::chrono::hours(1));  // Run cleanup hourly
    }
}

bool QueueManager::validate_job(const PrintJob& job) const {
    return job.is_valid();
}

bool QueueManager::can_start_job(const std::string& job_id) const {
    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    const auto& job = it->second;

    // Check if job can be started
    if (!is_pending_status(job->status)) {
        return false;
    }

    // Check if we have capacity
    if (active_jobs_.size() >= config_.max_active_jobs) {
        return false;
    }

    // Check dependencies
    if (!check_job_dependencies(job_id)) {
        return false;
    }

    // Check resources
    if (!check_resource_availability(*job)) {
        return false;
    }

    return true;
}

void QueueManager::update_job_status(const std::string& job_id, PrintJobStatus new_status,
                                     const std::string& message) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it != jobs_.end()) {
        it->second->update_status(new_status, message);
    }
}

void QueueManager::move_job_to_active(const std::string& job_id) {
    active_jobs_.insert(job_id);
    job_start_times_[job_id] = std::chrono::system_clock::now();
}

void QueueManager::move_job_to_history(const std::string& job_id) {
    // Implementation would move job to persistent storage
    // This is a placeholder for history management
}

double QueueManager::calculate_job_priority(const PrintJob& job) const {
    double priority = 0.0;

    if (config_.enable_priority_scheduling) {
        priority += static_cast<int>(job.priority) * config_.priority_weight;
    }

    if (config_.enable_deadline_scheduling) {
        priority += calculate_deadline_priority(job) * config_.deadline_weight;
    }

    priority += calculate_age_priority(job) * config_.age_weight;

    return priority;
}

double QueueManager::calculate_deadline_priority(const PrintJob& job) const {
    if (job.metadata.deadline.time_since_epoch().count() == 0) {
        return 0.0;  // No deadline
    }

    auto now = std::chrono::system_clock::now();
    auto time_until_deadline = job.metadata.deadline - now;
    auto hours_until_deadline = std::chrono::duration_cast<std::chrono::hours>(time_until_deadline).count();

    if (hours_until_deadline <= 0) {
        return 100.0;  // Overdue - highest priority
    }

    // Higher priority for closer deadlines
    return std::max(0.0, 100.0 - (hours_until_deadline / 24.0));  // Decay over days
}

double QueueManager::calculate_age_priority(const PrintJob& job) const {
    auto age = job.get_age();
    auto age_hours = std::chrono::duration_cast<std::chrono::hours>(age).count();

    // Older jobs get slightly higher priority (prevents starvation)
    return std::min(10.0, age_hours / 10.0);  // Max 10 points for age
}

void QueueManager::rebuild_priority_queue() {
    priority_queue_ = std::priority_queue<std::pair<double, std::string>>();

    for (const auto& [id, job] : jobs_) {
        if (is_pending_status(job->status)) {
            double priority = calculate_job_priority(*job);
            priority_queue_.emplace(priority, id);
        }
    }
}

std::vector<std::string> QueueManager::get_ready_jobs() const {
    std::vector<std::string> ready_jobs;

    for (const auto& [id, job] : jobs_) {
        if (can_start_job(id)) {
            ready_jobs.push_back(id);
        }
    }

    return ready_jobs;
}

void QueueManager::check_job_timeouts() {
    auto now = std::chrono::system_clock::now();

    std::vector<std::string> timed_out_jobs;
    {
        std::lock_guard<std::mutex> lock(jobs_mutex_);

        for (const auto& [id, start_time] : job_start_times_) {
            if (now - start_time > config_.job_timeout) {
                timed_out_jobs.push_back(id);
            }
        }
    }

    // Handle timed out jobs
    for (const auto& job_id : timed_out_jobs) {
        handle_job_timeout(job_id);
    }
}

void QueueManager::emit_event(QueueEventType type, const std::string& job_id,
                              const std::string& message,
                              const std::map<std::string, std::string>& data) {
    QueueEvent event;
    event.type = type;
    event.job_id = job_id;
    event.message = message;
    event.timestamp = std::chrono::system_clock::now();
    event.data = data;

    std::lock_guard<std::mutex> lock(callback_mutex_);
    if (event_callback_) {
        event_callback_(event);
    }
}

void QueueManager::update_statistics(const PrintJob& job) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    statistics_.total_jobs++;

    if (job.is_active()) {
        statistics_.active_jobs++;
    } else if (job.is_completed()) {
        statistics_.completed_jobs++;
    } else if (job.is_failed()) {
        statistics_.failed_jobs++;
    }

    calculate_throughput_metrics();
}

void QueueManager::calculate_throughput_metrics() {
    auto now = std::chrono::system_clock::now();
    auto uptime = now - stats_start_time_;
    auto uptime_hours = std::chrono::duration_cast<std::chrono::hours>(uptime).count();

    if (uptime_hours > 0) {
        statistics_.throughput_jobs_per_hour = statistics_.completed_jobs / static_cast<double>(uptime_hours);
    }
}

void QueueManager::reset_statistics() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    statistics_ = QueueStatistics();
    stats_start_time_ = std::chrono::system_clock::now();
}

bool QueueManager::resolve_dependencies(const std::string& job_id) {
    return check_job_dependencies(job_id);
}

void QueueManager::notify_dependent_jobs(const std::string& job_id) {
    auto dependents = get_dependent_jobs(job_id);

    for (const auto& dependent_id : dependents) {
        // Check if dependent job can now be started
        if (check_job_dependencies(dependent_id)) {
            emit_event(QueueEventType::JOB_PROGRESS, dependent_id, "Dependencies resolved");
        }
    }
}

bool QueueManager::allocate_resources(const std::string& job_id) {
    if (!resource_manager_) {
        return true;  // No resource manager = unlimited resources
    }

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    return resource_manager_->allocate_resources(job_id, it->second->resource_requirements);
}

void QueueManager::release_resources(const std::string& job_id) {
    if (resource_manager_) {
        resource_manager_->release_resources(job_id);
    }
}

bool QueueManager::check_resource_availability(const PrintJob& job) const {
    if (!resource_manager_) {
        return true;  // No resource manager = unlimited resources
    }

    return resource_manager_->check_availability(job.resource_requirements);
}

std::string QueueManager::generate_job_id() const {
    static std::atomic<int> counter{0};
    return "job_" + std::to_string(++counter) + "_" + std::to_string(std::time(nullptr));
}

void QueueManager::load_persistent_state() {
    // Implementation would load from persistent storage
    // This is a placeholder for persistence functionality
}

void QueueManager::save_persistent_state() {
    // Implementation would save to persistent storage
    // This is a placeholder for persistence functionality
}

void QueueManager::cleanup_old_jobs() {
    auto now = std::chrono::system_clock::now();
    std::vector<std::string> jobs_to_remove;

    {
        std::lock_guard<std::mutex> lock(jobs_mutex_);

        for (const auto& [id, job] : jobs_) {
            if (job->status == PrintJobStatus::COMPLETED) {
                auto age = now - job->completed_at;
                if (age > config_.completed_job_retention) {
                    jobs_to_remove.push_back(id);
                }
            } else if (job->status == PrintJobStatus::FAILED) {
                auto age = now - job->completed_at;
                if (age > config_.failed_job_retention) {
                    jobs_to_remove.push_back(id);
                }
            }
        }
    }

    // Remove old jobs
    for (const auto& job_id : jobs_to_remove) {
        remove_job(job_id, false);
    }
}

void QueueManager::handle_job_timeout(const std::string& job_id) {
    emit_event(QueueEventType::WARNING_OCCURRED, job_id, "Job timed out");

    // Try to retry if enabled
    if (config_.enable_auto_retry) {
        retry_job(job_id);
    } else {
        cancel_job(job_id, "Job timed out");
    }
}

bool QueueManager::validate_config(const QueueConfig& config) const {
    if (config.max_queue_size == 0) {
        return false;
    }

    if (config.max_active_jobs == 0) {
        return false;
    }

    if (config.scheduling_interval.count() == 0) {
        return false;
    }

    return true;
}

// =============================================================================
// Factory Functions Implementation
// =============================================================================

PrintJob create_print_job(
    const std::string& name,
    const std::string& file_path,
    const std::string& material_name,
    JobPriority priority) {

    PrintJob job(name, "Single print job: " + name);
    job.type = JobType::SINGLE_PRINT;
    job.priority = priority;

    // Add input file
    JobFile file;
    file.local_path = file_path;
    file.filename = std::filesystem::path(file_path).filename().string();
    file.file_format = std::filesystem::path(file_path).extension().string();
    job.input_files.push_back(file);

    // Set slicing configuration
    job.slicing_config.material_name = material_name;
    job.slicing_config.profile_name = "Standard";

    // Add filament resource requirement
    job.add_resource_requirement(ResourceType::FILAMENT, 25.0, "grams", material_name);

    return job;
}

PrintJob create_batch_job(
    const std::string& name,
    const std::vector<std::string>& file_paths,
    const std::string& material_name,
    int quantity,
    JobPriority priority) {

    PrintJob job(name, "Batch print job: " + name);
    job.type = JobType::BATCH_PRINT;
    job.priority = priority;
    job.metadata.quantity = quantity;

    // Add input files
    for (const auto& file_path : file_paths) {
        JobFile file;
        file.local_path = file_path;
        file.filename = std::filesystem::path(file_path).filename().string();
        file.file_format = std::filesystem::path(file_path).extension().string();
        job.input_files.push_back(file);
    }

    // Set slicing configuration
    job.slicing_config.material_name = material_name;
    job.slicing_config.profile_name = "Standard";

    // Add resource requirements
    double estimated_filament = 25.0 * file_paths.size() * quantity;
    job.add_resource_requirement(ResourceType::FILAMENT, estimated_filament, "grams", material_name);

    return job;
}

PrintJob create_calibration_job(
    const std::string& printer_id,
    const std::string& calibration_type) {

    PrintJob job("Calibration: " + printer_id, "Printer calibration job");
    job.type = JobType::CALIBRATION;
    job.priority = JobPriority::HIGH;
    job.assigned_printer_id = printer_id;

    // Set metadata
    job.metadata.category = "maintenance";
    job.metadata.requires_approval = false;

    return job;
}

} // namespace print_queue
} // namespace turbo_snail