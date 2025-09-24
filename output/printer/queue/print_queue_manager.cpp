#include "print_queue_manager.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/config.hpp"

#include <algorithm>
#include <numeric>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>
#include <filesystem>

namespace turbo_snail::printer::queue {

// Singleton instance
PrintQueueManager& PrintQueueManager::instance() {
    static PrintQueueManager instance;
    return instance;
}

// Initialize the queue manager
void PrintQueueManager::initialize(const QueueConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    // Start background threads
    start_background_threads();

    // Load saved queue if persistence is enabled
    if (config_.enable_persistence) {
        std::string default_file = config_.backup_file_path.empty() ? "./print_queue.json" : config_.backup_file_path;
        if (std::filesystem::exists(default_file)) {
            load_from_file(default_file);
        }
    }

    // Initialize statistics
    stats_.queue_created_at = std::chrono::system_clock::now();

    Logging::get().info("Print queue manager initialized with {} jobs", jobs_.size());
}

// Shutdown the queue manager
void PrintQueueManager::shutdown() {
    running_ = false;

    // Stop background threads
    stop_background_threads();

    // Save queue if persistence is enabled
    if (config_.enable_persistence) {
        std::string default_file = config_.backup_file_path.empty() ? "./print_queue.json" : config_.backup_file_path;
        save_to_file(default_file);
    }

    Logging::get().info("Print queue manager shutdown complete");
}

// Add a job to the queue
std::string PrintQueueManager::add_job(const PrintJob& job) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    // Validate the job
    if (!validate_job(job)) {
        Logging::get().error("Job validation failed for {}", job.name);
        return "";
    }

    // Create a copy and assign ID
    PrintJob new_job = job;
    new_job.job_id = generate_job_id();
    new_job.created_at = std::chrono::system_clock::now();
    new_job.updated_at = new_job.created_at;
    new_job.last_status_change = new_job.created_at;

    // Add to jobs storage
    jobs_[new_job.job_id] = new_job;

    // Add to queue if not dependent on other jobs
    if (new_job.prerequisite_jobs.empty()) {
        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        job_queue_.push_back(new_job.job_id);
        reorder_queue();
    }

    // Update statistics
    {
        std::lock_guard<std::mutex> stats_lock(stats_mutex_);
        stats_.total_jobs++;
        stats_.status_counts[new_job.status]++;
        stats_.priority_counts[new_job.priority]++;
        stats_.user_job_counts[new_job.user_id]++;
    }

    Logging::get().info("Added job {} to queue: {}", new_job.job_id, new_job.name);

    // Notify callbacks
    if (job_added_callback_) {
        job_added_callback_(new_job);
    }
    notify_queue_changed();

    return new_job.job_id;
}

// Update a job
bool PrintQueueManager::update_job(const std::string& job_id, const PrintJob& updated_job) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        Logging::get().warning("Job {} not found for update", job_id);
        return false;
    }

    JobStatus old_status = it->second.status;
    it->second = updated_job;
    it->second.updated_at = std::chrono::system_clock::now();

    // Update statistics if status changed
    if (old_status != updated_job.status) {
        update_statistics(updated_job, old_status);
        if (job_status_changed_callback_) {
            job_status_changed_callback_(updated_job, old_status);
        }
    }

    notify_queue_changed();
    return true;
}

// Remove a job from the queue
bool PrintQueueManager::remove_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    // Check if job can be removed (not printing)
    if (it->second.status == JobStatus::PRINTING) {
        Logging::get().warning("Cannot remove printing job {}", job_id);
        return false;
    }

    // Remove from queue
    {
        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        auto queue_it = std::find(job_queue_.begin(), job_queue_.end(), job_id);
        if (queue_it != job_queue_.end()) {
            job_queue_.erase(queue_it);
        }
    }

    // Remove from jobs
    JobStatus old_status = it->second.status;
    jobs_.erase(it);

    // Update statistics
    {
        std::lock_guard<std::mutex> stats_lock(stats_mutex_);
        stats_.status_counts[old_status]--;
    }

    Logging::get().info("Removed job {} from queue", job_id);
    notify_queue_changed();

    return true;
}

// Get a job by ID
PrintJob PrintQueueManager::get_job(const std::string& job_id) const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    auto it = jobs_.find(job_id);
    return it != jobs_.end() ? it->second : PrintJob{};
}

// Get all jobs
std::vector<PrintJob> PrintQueueManager::get_all_jobs() const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    std::vector<PrintJob> result;
    result.reserve(jobs_.size());

    for (const auto& [job_id, job] : jobs_) {
        result.push_back(job);
    }

    return result;
}

// Get jobs by status
std::vector<PrintJob> PrintQueueManager::get_jobs_by_status(JobStatus status) const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    std::vector<PrintJob> result;

    for (const auto& [job_id, job] : jobs_) {
        if (job.status == status) {
            result.push_back(job);
        }
    }

    return result;
}

// Get jobs by priority
std::vector<PrintJob> PrintQueueManager::get_jobs_by_priority(JobPriority priority) const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    std::vector<PrintJob> result;

    for (const auto& [job_id, job] : jobs_) {
        if (job.priority == priority) {
            result.push_back(job);
        }
    }

    return result;
}

// Get jobs by user
std::vector<PrintJob> PrintQueueManager::get_jobs_by_user(const std::string& user_id) const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    std::vector<PrintJob> result;

    for (const auto& [job_id, job] : jobs_) {
        if (job.user_id == user_id) {
            result.push_back(job);
        }
    }

    return result;
}

// Get jobs by printer
std::vector<PrintJob> PrintQueueManager::get_jobs_by_printer(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    std::vector<PrintJob> result;

    for (const auto& [job_id, job] : jobs_) {
        if (job.assigned_printer_id == printer_id) {
            result.push_back(job);
        }
    }

    return result;
}

// Get queue position
int PrintQueueManager::get_queue_position(const std::string& job_id) const {
    std::lock_guard<std::mutex> lock(queue_mutex_);
    auto it = std::find(job_queue_.begin(), job_queue_.end(), job_id);
    return it != job_queue_.end() ? std::distance(job_queue_.begin(), it) + 1 : -1;
}

// Get ordered queue
std::vector<PrintJob> PrintQueueManager::get_ordered_queue() const {
    std::lock_guard<std::mutex> jobs_lock(jobs_mutex_);
    std::lock_guard<std::mutex> queue_lock(queue_mutex_);

    std::vector<PrintJob> result;
    result.reserve(job_queue_.size());

    for (const auto& job_id : job_queue_) {
        auto it = jobs_.find(job_id);
        if (it != jobs_.end()) {
            result.push_back(it->second);
        }
    }

    return result;
}

// Get next jobs
std::vector<std::string> PrintQueueManager::get_next_jobs(int count) const {
    std::lock_guard<std::mutex> lock(queue_mutex_);

    std::vector<std::string> result;
    count = std::min(count, static_cast<int>(job_queue_.size()));

    for (int i = 0; i < count; ++i) {
        if (i < job_queue_.size()) {
            result.push_back(job_queue_[i]);
        }
    }

    return result;
}

// Start a job
bool PrintQueueManager::start_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        Logging::get().warning("Job {} not found", job_id);
        return false;
    }

    if (it->second.status != JobStatus::READY && it->second.status != JobStatus::QUEUED) {
        Logging::get().warning("Job {} is not ready to start (status: {})",
                              job_id, static_cast<int>(it->second.status));
        return false;
    }

    // Check if job is assigned to a printer
    if (it->second.assigned_printer_id.empty()) {
        Logging::get().warning("Job {} is not assigned to a printer", job_id);
        return false;
    }

    update_job_status(job_id, JobStatus::PRINTING, "Job started");
    it->second.started_at = std::chrono::system_clock::now();

    // Execute the job
    execute_job(job_id, it->second.assigned_printer_id);

    return true;
}

// Pause a job
bool PrintQueueManager::pause_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end() || it->second.status != JobStatus::PRINTING) {
        return false;
    }

    update_job_status(job_id, JobStatus::PAUSED, "Job paused by user");
    it->second.times_paused++;

    // Send pause command to printer via remote control
    auto& remote_control = control::RemoteControlSystem::instance();
    remote_control.pause_print(it->second.assigned_printer_id);

    return true;
}

// Resume a job
bool PrintQueueManager::resume_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end() || it->second.status != JobStatus::PAUSED) {
        return false;
    }

    update_job_status(job_id, JobStatus::PRINTING, "Job resumed");

    // Send resume command to printer via remote control
    auto& remote_control = control::RemoteControlSystem::instance();
    remote_control.resume_print(it->second.assigned_printer_id);

    return true;
}

// Cancel a job
bool PrintQueueManager::cancel_job(const std::string& job_id, const std::string& reason) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    JobStatus old_status = it->second.status;
    update_job_status(job_id, JobStatus::CANCELLED, reason.empty() ? "Job cancelled" : reason);

    // Send stop command if currently printing
    if (old_status == JobStatus::PRINTING) {
        auto& remote_control = control::RemoteControlSystem::instance();
        remote_control.stop_print(it->second.assigned_printer_id);
    }

    // Remove from queue
    {
        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        auto queue_it = std::find(job_queue_.begin(), job_queue_.end(), job_id);
        if (queue_it != job_queue_.end()) {
            job_queue_.erase(queue_it);
        }
    }

    return true;
}

// Retry a job
bool PrintQueueManager::retry_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end() || (it->second.status != JobStatus::FAILED && it->second.status != JobStatus::CANCELLED)) {
        return false;
    }

    if (it->second.current_retry_count >= it->second.max_retries) {
        Logging::get().warning("Job {} has reached maximum retry count", job_id);
        return false;
    }

    it->second.current_retry_count++;
    it->second.retry_count++;
    it->second.status = JobStatus::QUEUED;
    it->second.status_message = "Job queued for retry";
    it->second.updated_at = std::chrono::system_clock::now();

    // Add back to queue
    {
        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        auto queue_it = std::find(job_queue_.begin(), job_queue_.end(), job_id);
        if (queue_it == job_queue_.end()) {
            job_queue_.push_back(job_id);
            reorder_queue();
        }
    }

    Logging::get().info("Retrying job {} (attempt {}/{})", job_id,
                       it->second.current_retry_count, it->second.max_retries);

    return true;
}

// Hold a job
bool PrintQueueManager::hold_job(const std::string& job_id, const std::string& reason) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return false;
    }

    if (it->second.status == JobStatus::PRINTING) {
        Logging::get().warning("Cannot hold printing job {}", job_id);
        return false;
    }

    update_job_status(job_id, JobStatus::HELD, reason);

    // Remove from queue
    {
        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        auto queue_it = std::find(job_queue_.begin(), job_queue_.end(), job_id);
        if (queue_it != job_queue_.end()) {
            job_queue_.erase(queue_it);
        }
    }

    return true;
}

// Release a held job
bool PrintQueueManager::release_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end() || it->second.status != JobStatus::HELD) {
        return false;
    }

    update_job_status(job_id, JobStatus::QUEUED, "Job released from hold");

    // Add back to queue
    {
        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        job_queue_.push_back(job_id);
        reorder_queue();
    }

    return true;
}

// Assign job to printer
JobAssignment PrintQueueManager::assign_job_to_printer(const std::string& job_id, const std::string& printer_id) {
    std::lock_guard<std::mutex> jobs_lock(jobs_mutex_);
    std::lock_guard<std::mutex> printers_lock(printers_mutex_);

    JobAssignment assignment;
    assignment.job_id = job_id;
    assignment.printer_id = printer_id;
    assignment.assigned_at = std::chrono::system_clock::now();

    auto job_it = jobs_.find(job_id);
    auto printer_it = printers_.find(printer_id);

    if (job_it == jobs_.end()) {
        assignment.message = "Job not found";
        return assignment;
    }

    if (printer_it == printers_.end()) {
        assignment.message = "Printer not found";
        return assignment;
    }

    // Check compatibility
    if (!check_job_compatibility(job_it->second, printer_it->second)) {
        assignment.message = "Job not compatible with printer";
        return assignment;
    }

    // Assign the job
    job_it->second.assigned_printer_id = printer_id;
    job_it->second.status = JobStatus::READY;
    job_it->second.updated_at = std::chrono::system_clock::now();

    // Update printer load
    printer_it->second.current_job_count++;
    printer_it->second.queue_load_hours += job_it->second.estimated_print_time_hours;
    printer_it->second.next_available_time = std::chrono::system_clock::now() +
        std::chrono::hours(static_cast<int>(job_it->second.estimated_print_time_hours));

    assignment.success = true;
    assignment.message = "Job assigned successfully";
    assignment.confidence_score = calculate_printer_suitability_score(job_it->second, printer_it->second);

    Logging::get().info("Assigned job {} to printer {} (score: {:.2f})",
                       job_id, printer_id, assignment.confidence_score);

    if (job_assigned_callback_) {
        job_assigned_callback_(job_it->second, printer_id);
    }

    return assignment;
}

// Assign best available jobs
std::vector<JobAssignment> PrintQueueManager::assign_best_available_jobs() {
    std::vector<JobAssignment> assignments;

    std::lock_guard<std::mutex> jobs_lock(jobs_mutex_);
    std::lock_guard<std::mutex> printers_lock(printers_mutex_);

    // Get ready jobs
    std::vector<PrintJob*> ready_jobs;
    for (auto& [job_id, job] : jobs_) {
        if (job.status == JobStatus::QUEUED && job.assigned_printer_id.empty() && is_job_ready(job)) {
            ready_jobs.push_back(&job);
        }
    }

    // Sort by priority
    std::sort(ready_jobs.begin(), ready_jobs.end(),
        [](const PrintJob* a, const PrintJob* b) {
            return a->get_priority_score() > b->get_priority_score();
        });

    // Get available printers
    std::vector<PrinterLoad*> available_printers;
    for (auto& [printer_id, printer] : printers_) {
        if (printer.status == "idle" && printer.current_job_count < config_.max_concurrent_jobs_per_printer) {
            available_printers.push_back(&printer);
        }
    }

    // Assign jobs to best printers
    for (auto* job : ready_jobs) {
        if (available_printers.empty()) break;

        // Find best printer for this job
        std::string best_printer_id = find_best_printer_for_job(*job);
        if (!best_printer_id.empty()) {
            auto assignment = assign_job_to_printer(job->job_id, best_printer_id);
            if (assignment.success) {
                assignments.push_back(assignment);

                // Update printer availability
                auto printer_it = std::find_if(available_printers.begin(), available_printers.end(),
                    [&best_printer_id](const PrinterLoad* p) {
                        return p->printer_id == best_printer_id;
                    });

                if (printer_it != available_printers.end()) {
                    (*printer_it)->current_job_count++;
                    if ((*printer_it)->current_job_count >= config_.max_concurrent_jobs_per_printer) {
                        available_printers.erase(printer_it);
                    }
                }
            }
        }
    }

    return assignments;
}

// Find best printer for job
std::string PrintQueueManager::find_best_printer_for_job(const PrintJob& job) const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    std::vector<std::string> compatible_printers = get_compatible_printers(job);
    if (compatible_printers.empty()) {
        return "";
    }

    return find_least_loaded_printer(compatible_printers);
}

// Add printer
bool PrintQueueManager::add_printer(const PrinterLoad& printer) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    printers_[printer.printer_id] = printer;
    Logging::get().info("Added printer {} to queue manager", printer.printer_id);

    return true;
}

// Update printer load
bool PrintQueueManager::update_printer_load(const std::string& printer_id, const PrinterLoad& load) {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = printers_.find(printer_id);
    if (it == printers_.end()) {
        return false;
    }

    it->second = load;
    it->second.last_activity = std::chrono::system_clock::now();

    return true;
}

// Get printer load
PrinterLoad PrintQueueManager::get_printer_load(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    auto it = printers_.find(printer_id);
    return it != printers_.end() ? it->second : PrinterLoad{};
}

// Get all printers
std::vector<PrinterLoad> PrintQueueManager::get_all_printers() const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    std::vector<PrinterLoad> result;
    result.reserve(printers_.size());

    for (const auto& [printer_id, printer] : printers_) {
        result.push_back(printer);
    }

    return result;
}

// Get available printers
std::vector<PrinterLoad> PrintQueueManager::get_available_printers() const {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    std::vector<PrinterLoad> result;
    for (const auto& [printer_id, printer] : printers_) {
        if (printer.status == "idle") {
            result.push_back(printer);
        }
    }

    return result;
}

// Prioritize job
void PrintQueueManager::prioritize_job(const std::string& job_id, JobPriority priority) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it != jobs_.end()) {
        it->second.priority = priority;
        it->second.updated_at = std::chrono::system_clock::now();

        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        reorder_queue();

        Logging::get().info("Prioritized job {} to {}", job_id, static_cast<int>(priority));
    }
}

// Move job to position
void PrintQueueManager::move_job_to_position(const std::string& job_id, int position) {
    std::lock_guard<std::mutex> queue_lock(queue_mutex_);

    auto it = std::find(job_queue_.begin(), job_queue_.end(), job_id);
    if (it != job_queue_.end()) {
        job_queue_.erase(it);
        position = std::max(0, std::min(position, static_cast<int>(job_queue_.size())));
        job_queue_.insert(job_queue_.begin() + position, job_id);

        Logging::get().info("Moved job {} to position {}", job_id, position);
    }
}

// Clear completed jobs
void PrintQueueManager::clear_completed_jobs(std::chrono::hours older_than) {
    auto cutoff_time = std::chrono::system_clock::now() - older_than;

    std::lock_guard<std::mutex> lock(jobs_mutex_);
    std::vector<std::string> jobs_to_remove;

    for (const auto& [job_id, job] : jobs_) {
        if (job.status == JobStatus::COMPLETED && job.completed_at < cutoff_time) {
            jobs_to_remove.push_back(job_id);
        }
    }

    for (const auto& job_id : jobs_to_remove) {
        jobs_.erase(job_id);
    }

    if (!jobs_to_remove.empty()) {
        Logging::get().info("Cleared {} completed jobs older than {} hours",
                           jobs_to_remove.size(), older_than.count());
    }
}

// Get statistics
QueueStatistics PrintQueueManager::get_statistics() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_;
}

// Estimate queue time
double PrintQueueManager::estimate_queue_time(const std::string& job_id) const {
    std::lock_guard<std::mutex> jobs_lock(jobs_mutex_);
    std::lock_guard<std::mutex> queue_lock(queue_mutex_);

    auto job_it = jobs_.find(job_id);
    if (job_it == jobs_.end()) {
        return 0.0;
    }

    double total_time = 0.0;
    for (const auto& queued_job_id : job_queue_) {
        if (queued_job_id == job_id) {
            break;
        }

        auto queued_job_it = jobs_.find(queued_job_id);
        if (queued_job_it != jobs_.end()) {
            total_time += queued_job_it->second.estimated_print_time_hours;
        }
    }

    return total_time;
}

// Estimate completion time
std::chrono::system_clock::time_point PrintQueueManager::estimate_completion_time(const std::string& job_id) const {
    double queue_time = estimate_queue_time(job_id);
    auto job = get_job(job_id);
    if (job.job_id.empty()) {
        return std::chrono::system_clock::time_point{};
    }

    return std::chrono::system_clock::now() +
           std::chrono::hours(static_cast<int>(queue_time + job.estimated_print_time_hours));
}

// Get configuration
const QueueConfig& PrintQueueManager::get_config() const {
    std::lock_guard<std::mutex> lock(config_mutex_);
    return config_;
}

// Set configuration
void PrintQueueManager::set_config(const QueueConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;
}

// Save queue
bool PrintQueueManager::save_queue(const std::string& filename) const {
    return save_to_file(filename);
}

// Load queue
bool PrintQueueManager::load_queue(const std::string& filename) {
    return load_from_file(filename);
}

// Create backup
bool PrintQueueManager::create_backup() const {
    if (config_.backup_file_path.empty()) {
        return false;
    }

    std::string timestamp = std::to_string(
        std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());

    std::string backup_file = config_.backup_file_path + ".backup_" + timestamp;
    return save_to_file(backup_file);
}

// Start background threads
void PrintQueueManager::start_background_threads() {
    running_ = true;

    assignment_thread_ = std::thread(&PrintQueueManager::assignment_loop, this);
    monitoring_thread_ = std::thread(&PrintQueueManager::monitoring_loop, this);
    cleanup_thread_ = std::thread(&PrintQueueManager::cleanup_loop, this);

    Logging::get().info("Started queue management background threads");
}

// Stop background threads
void PrintQueueManager::stop_background_threads() {
    running_ = false;

    if (assignment_thread_.joinable()) {
        assignment_thread_.join();
    }
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
    if (cleanup_thread_.joinable()) {
        cleanup_thread_.join();
    }
}

// Assignment loop
void PrintQueueManager::assignment_loop() {
    while (running_) {
        try {
            // Auto-assign jobs
            auto assignments = assign_best_available_jobs();

            // Process recurring jobs
            process_recurring_jobs();

            // Update printer loads
            update_printer_loads();

            std::this_thread::sleep_for(config_.job_assignment_interval);
        } catch (const std::exception& e) {
            Logging::get().error("Assignment loop error: {}", e.what());
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
}

// Monitoring loop
void PrintQueueManager::monitoring_loop() {
    while (running_) {
        try {
            // Monitor job execution
            std::vector<std::string> printing_jobs;
            {
                std::lock_guard<std::mutex> lock(jobs_mutex_);
                for (const auto& [job_id, job] : jobs_) {
                    if (job.status == JobStatus::PRINTING) {
                        printing_jobs.push_back(job_id);
                    }
                }
            }

            for (const auto& job_id : printing_jobs) {
                monitor_job_execution(job_id);
            }

            std::this_thread::sleep_for(config_.queue_check_interval);
        } catch (const std::exception& e) {
            Logging::get().error("Monitoring loop error: {}", e.what());
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }
}

// Cleanup loop
void PrintQueueManager::cleanup_loop() {
    while (running_) {
        try {
            // Auto-save if enabled
            if (config_.enable_persistence) {
                auto_save_queue();
            }

            // Clean up old jobs
            clear_completed_jobs(std::chrono::hours{24});
            clear_failed_jobs(std::chrono::hours{24});

            std::this_thread::sleep_for(config_.auto_save_interval);
        } catch (const std::exception& e) {
            Logging::get().error("Cleanup loop error: {}", e.what());
            std::this_thread::sleep_for(std::chrono::minutes(1));
        }
    }
}

// Validate job
bool PrintQueueManager::validate_job(const PrintJob& job) const {
    if (job.name.empty()) {
        Logging::get().error("Job name is required");
        return false;
    }

    if (job.gcode_file_path.empty()) {
        Logging::get().error("G-code file path is required");
        return false;
    }

    if (job.estimated_print_time_hours <= 0.0) {
        Logging::get().error("Invalid print time estimate");
        return false;
    }

    if (!std::filesystem::exists(job.gcode_file_path)) {
        Logging::get().error("G-code file does not exist: {}", job.gcode_file_path);
        return false;
    }

    return true;
}

// Check job compatibility
bool PrintQueueManager::check_job_compatibility(const PrintJob& job, const PrinterLoad& printer) const {
    // Check printer model compatibility
    if (!job.required_printer_model.empty() && job.required_printer_model != printer.printer_model) {
        return false;
    }

    // Check build volume
    if (job.required_build_volume_x > printer.build_volume_x ||
        job.required_build_volume_y > printer.build_volume_y ||
        job.required_build_volume_z > printer.build_volume_z) {
        return false;
    }

    // Check multi-material requirements
    if (job.requires_multi_material && !printer.supports_multi_material) {
        return false;
    }

    // Check extruder requirements
    if (job.required_extruders > printer.available_extruders) {
        return false;
    }

    // Check material compatibility
    if (!job.required_material_type.empty()) {
        auto material_it = printer.material_compatibility.find(job.required_material_type);
        if (material_it == printer.material_compatibility.end() || !material_it->second) {
            return false;
        }
    }

    return true;
}

// Calculate job priority score
double PrintQueueManager::calculate_job_priority_score(const PrintJob& job) const {
    double score = 0.0;

    // Base priority
    switch (job.priority) {
        case JobPriority::CRITICAL: score += 100.0; break;
        case JobPriority::URGENT: score += 80.0; break;
        case JobPriority::HIGH: score += 60.0; break;
        case JobPriority::NORMAL: score += 40.0; break;
        case JobPriority::LOW: score += 20.0; break;
    }

    // Deadline urgency
    if (job.deadline != std::chrono::system_clock::time_point{}) {
        auto now = std::chrono::system_clock::now();
        auto hours_to_deadline = std::chrono::duration_cast<std::chrono::hours>(job.deadline - now).count();
        if (hours_to_deadline <= 24) {
            score += 50.0; // Very urgent
        } else if (hours_to_deadline <= 72) {
            score += 30.0; // Urgent
        }
    }

    // Retry penalty
    score -= job.retry_count * 5.0;

    // Age bonus (older jobs get slight priority)
    auto age_hours = std::chrono::duration_cast<std::chrono::hours>(
        std::chrono::system_clock::now() - job.created_at).count();
    score += std::min(age_hours * 0.1, 10.0);

    return score;
}

// Calculate printer suitability score
double PrintQueueManager::calculate_printer_suitability_score(const PrintJob& job, const PrinterLoad& printer) const {
    double score = 0.0;

    // Base compatibility score
    if (check_job_compatibility(job, printer)) {
        score += 50.0;
    } else {
        return 0.0;
    }

    // Load factor (prefer less loaded printers)
    double load_factor = 1.0 - (printer.queue_load_hours / config_.max_queue_hours_per_printer);
    score += load_factor * 30.0;

    // Reliability score
    score += printer.reliability_score * 0.2;

    // Success rate
    double success_rate = printer.total_jobs_completed > 0 ?
        static_cast<double>(printer.total_jobs_completed) / (printer.total_jobs_completed + printer.total_jobs_failed) : 1.0;
    score += success_rate * 20.0;

    return std::max(0.0, std::min(100.0, score));
}

// Execute job
void PrintQueueManager::execute_job(const std::string& job_id, const std::string& printer_id) {
    try {
        auto& remote_control = control::RemoteControlSystem::instance();
        auto job = get_job(job_id);

        // Start the print
        std::string result = remote_control.start_print(printer_id, job.gcode_filename);

        if (!result.empty()) {
            Logging::get().info("Started execution of job {} on printer {}", job_id, printer_id);
        } else {
            Logging::get().error("Failed to start job {} on printer {}", job_id, printer_id);
            update_job_status(job_id, JobStatus::FAILED, "Failed to start print");
        }

    } catch (const std::exception& e) {
        Logging::get().error("Job execution error: {}", e.what());
        update_job_status(job_id, JobStatus::FAILED, e.what());
    }
}

// Monitor job execution
void PrintQueueManager::monitor_job_execution(const std::string& job_id) {
    auto job = get_job(job_id);
    if (job.status != JobStatus::PRINTING) {
        return;
    }

    // Check if job is still printing (simplified)
    // In a real implementation, this would check the printer status
    auto& monitoring = monitoring::LiveMonitoringSystem::instance();
    if (monitoring.is_monitoring(job.assigned_printer_id)) {
        auto progress = monitoring.get_print_progress(job.assigned_printer_id);

        // Update job progress
        {
            std::lock_guard<std::mutex> lock(jobs_mutex_);
            auto it = jobs_.find(job_id);
            if (it != jobs_.end()) {
                it->second.progress_percent = progress.completion_percent;
                it->second.updated_at = std::chrono::system_clock::now();
            }
        }

        // Check if job is complete
        if (progress.completion_percent >= 99.9) {
            handle_job_completion(job_id, true);
        }
    }
}

// Handle job completion
void PrintQueueManager::handle_job_completion(const std::string& job_id, bool success, const std::string& message) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) {
        return;
    }

    if (success) {
        update_job_status(job_id, JobStatus::COMPLETED, "Job completed successfully");
        it->second.completed_at = std::chrono::system_clock::now();

        // Calculate actual print time
        if (it->second.started_at != std::chrono::system_clock::time_point{}) {
            auto duration = std::chrono::duration_cast<std::chrono::hours>(
                it->second.completed_at - it->second.started_at);
            it->second.total_print_time_hours = duration.count();
        }

        if (job_completed_callback_) {
            job_completed_callback_(it->second);
        }

        Logging::get().info("Job {} completed successfully", job_id);
    } else {
        update_job_status(job_id, JobStatus::FAILED, message);
        if (job_failed_callback_) {
            job_failed_callback_(it->second, message);
        }

        Logging::get().error("Job {} failed: {}", job_id, message);
    }

    // Remove from queue
    {
        std::lock_guard<std::mutex> queue_lock(queue_mutex_);
        auto queue_it = std::find(job_queue_.begin(), job_queue_.end(), job_id);
        if (queue_it != job_queue_.end()) {
            job_queue_.erase(queue_it);
        }
    }

    // Update printer load
    if (!it->second.assigned_printer_id.empty()) {
        std::lock_guard<std::mutex> printers_lock(printers_mutex_);
        auto printer_it = printers_.find(it->second.assigned_printer_id);
        if (printer_it != printers_.end()) {
            printer_it->second.current_job_count = std::max(0, printer_it->second.current_job_count - 1);
            printer_it->second.queue_load_hours = std::max(0.0, printer_it->second.queue_load_hours - it->second.estimated_print_time_hours);

            if (success) {
                printer_it->second.total_jobs_completed++;
            } else {
                printer_it->second.total_jobs_failed++;
            }
        }
    }

    notify_queue_changed();
}

// Update job status
void PrintQueueManager::update_job_status(const std::string& job_id, JobStatus new_status, const std::string& message) {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    auto it = jobs_.find(job_id);
    if (it != jobs_.end()) {
        JobStatus old_status = it->second.status;
        it->second.status = new_status;
        it->second.status_message = message;
        it->second.last_status_change = std::chrono::system_clock::now();
        it->second.updated_at = std::chrono::system_clock::now();

        update_statistics(it->second, old_status);

        if (job_status_changed_callback_) {
            job_status_changed_callback_(it->second, old_status);
        }
    }
}

// Update statistics
void PrintQueueManager::update_statistics(const PrintJob& job, JobStatus old_status) {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    // Update old status count
    stats_.status_counts[old_status]--;

    // Update new status count
    stats_.status_counts[job.status]++;

    // Update specific counters
    if (job.status == JobStatus::COMPLETED) {
        stats_.completed_jobs++;
        stats_.last_job_completed = std::chrono::system_clock::now();

        // Update success rate
        if (stats_.completed_jobs + stats_.failed_jobs > 0) {
            stats_.success_rate_percent = (static_cast<double>(stats_.completed_jobs) /
                                         (stats_.completed_jobs + stats_.failed_jobs)) * 100.0;
        }
    } else if (job.status == JobStatus::FAILED) {
        stats_.failed_jobs++;
    }
}

// Notify queue changed
void PrintQueueManager::notify_queue_changed() {
    if (queue_changed_callback_) {
        queue_changed_callback_();
    }
}

// Generate job ID
std::string PrintQueueManager::generate_job_id() const {
    static std::atomic<uint32_t> counter{0};
    std::ostringstream oss;
    oss << "job_" << std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count()
        << "_" << counter++;

    return oss.str();
}

// Check if job is ready
bool PrintQueueManager::is_job_ready(const PrintJob& job) const {
    // Check if all prerequisites are met
    for (const auto& prereq_id : job.prerequisite_jobs) {
        auto prereq_job = get_job(prereq_id);
        if (prereq_job.job_id.empty() || prereq_job.status != JobStatus::COMPLETED) {
            return false;
        }
    }

    // Check if scheduled time has arrived
    if (job.scheduled_time != std::chrono::system_clock::time_point{} &&
        job.scheduled_time > std::chrono::system_clock::now()) {
        return false;
    }

    // Check if job requires approval
    if (job.requires_approval) {
        // In a real implementation, check approval status
        return false;
    }

    return true;
}

// Process recurring jobs
void PrintQueueManager::process_recurring_jobs() {
    std::lock_guard<std::mutex> lock(jobs_mutex_);

    for (auto& [job_id, job] : jobs_) {
        if (job.is_recurring && job.status == JobStatus::COMPLETED) {
            // Check if it's time to create a new instance
            auto next_time = job.completed_at + job.recurrence_interval;
            if (next_time <= std::chrono::system_clock::now() &&
                (job.max_retries == 0 || job.current_retry_count < job.max_retries)) {

                // Create new job instance
                PrintJob new_job = job;
                new_job.job_id = generate_job_id();
                new_job.status = JobStatus::QUEUED;
                new_job.created_at = std::chrono::system_clock::now();
                new_job.updated_at = new_job.created_at;
                new_job.current_retry_count = 0;
                new_job.assigned_printer_id = "";
                new_job.completed_at = std::chrono::system_clock::time_point{};

                jobs_[new_job.job_id] = new_job;

                // Add to queue
                {
                    std::lock_guard<std::mutex> queue_lock(queue_mutex_);
                    job_queue_.push_back(new_job.job_id);
                    reorder_queue();
                }

                Logging::get().info("Created recurring job instance: {}", new_job.job_id);
            }
        }
    }
}

// Update printer loads
void PrintQueueManager::update_printer_loads() {
    std::lock_guard<std::mutex> lock(printers_mutex_);

    for (auto& [printer_id, printer] : printers_) {
        // Calculate current utilization
        if (printer.status == "printing") {
            printer.utilization_percent = 100.0;
        } else {
            // Calculate based on queue load
            printer.utilization_percent = std::min(100.0, (printer.queue_load_hours / config_.max_queue_hours_per_printer) * 100.0);
        }

        // Update next available time
        if (printer.current_job_count == 0) {
            printer.next_available_time = std::chrono::system_clock::now();
        }
    }
}

// Find least loaded printer
std::string PrintQueueManager::find_least_loaded_printer(const std::vector<std::string>& candidate_printers) const {
    if (candidate_printers.empty()) {
        return "";
    }

    std::string best_printer = candidate_printers[0];
    double best_score = calculate_printer_load_score(get_printer_load(best_printer));

    for (size_t i = 1; i < candidate_printers.size(); ++i) {
        double score = calculate_printer_load_score(get_printer_load(candidate_printers[i]));
        if (score > best_score) {
            best_score = score;
            best_printer = candidate_printers[i];
        }
    }

    return best_printer;
}

// Calculate printer load score
double PrintQueueManager::calculate_printer_load_score(const PrinterLoad& printer) const {
    double score = 100.0;

    // Deduct points for current load
    score -= printer.queue_load_hours * 10.0;
    score -= printer.current_job_count * 20.0;

    // Add points for reliability
    score += printer.reliability_score * 0.5;

    return std::max(0.0, score);
}

// Get compatible printers
std::vector<std::string> PrintQueueManager::get_compatible_printers(const PrintJob& job) const {
    std::vector<std::string> compatible;

    std::lock_guard<std::mutex> lock(printers_mutex_);
    for (const auto& [printer_id, printer] : printers_) {
        if (check_job_compatibility(job, printer)) {
            compatible.push_back(printer_id);
        }
    }

    return compatible;
}

// Reorder queue
void PrintQueueManager::reorder_queue() {
    if (!config_.enable_priority_scheduling) {
        return;
    }

    std::sort(job_queue_.begin(), job_queue_.end(),
        [this](const std::string& a, const std::string& b) {
            auto job_a = jobs_.find(a);
            auto job_b = jobs_.find(b);

            if (job_a == jobs_.end() || job_b == jobs_.end()) {
                return false;
            }

            double score_a = job_a->second.get_priority_score();
            double score_b = job_b->second.get_priority_score();

            if (std::abs(score_a - score_b) > 0.1) {
                return score_a > score_b;
            }

            // If scores are close, prefer older jobs
            return job_a->second.created_at < job_b->second.created_at;
        });
}

// Auto save queue
void PrintQueueManager::auto_save_queue() {
    if (config_.backup_file_path.empty()) {
        return;
    }

    if (!save_to_file(config_.backup_file_path)) {
        Logging::get().error("Failed to auto-save queue");
    }
}

// Save to file
bool PrintQueueManager::save_to_file(const std::string& filename) const {
    try {
        nlohmann::json json_data;

        // Save jobs
        nlohmann::json jobs_array = nlohmann::json::array();
        for (const auto& [job_id, job] : jobs_) {
            jobs_array.push_back(job_to_json(job));
        }
        json_data["jobs"] = jobs_array;

        // Save queue order
        json_data["queue_order"] = job_queue_;

        // Save printers
        nlohmann::json printers_array = nlohmann::json::array();
        for (const auto& [printer_id, printer] : printers_) {
            nlohmann::json printer_json;
            printer_json["printer_id"] = printer.printer_id;
            printer_json["printer_name"] = printer.printer_name;
            printer_json["printer_model"] = printer.printer_model;
            printer_json["status"] = printer.status;
            printer_json["current_job_count"] = printer.current_job_count;
            printer_json["queue_load_hours"] = printer.queue_load_hours;
            printers_array.push_back(printer_json);
        }
        json_data["printers"] = printers_array;

        // Save statistics
        json_data["statistics"] = {
            {"total_jobs", stats_.total_jobs},
            {"completed_jobs", stats_.completed_jobs},
            {"failed_jobs", stats_.failed_jobs},
            {"success_rate_percent", stats_.success_rate_percent}
        };

        // Write to file
        std::ofstream file(filename);
        file << json_data.dump(4);
        file.close();

        Logging::get().debug("Saved queue to {}", filename);
        return true;

    } catch (const std::exception& e) {
        Logging::get().error("Failed to save queue to {}: {}", filename, e.what());
        return false;
    }
}

// Load from file
bool PrintQueueManager::load_from_file(const std::string& filename) {
    try {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        nlohmann::json json_data;
        file >> json_data;
        file.close();

        // Clear existing data
        jobs_.clear();
        job_queue_.clear();
        printers_.clear();

        // Load jobs
        if (json_data.contains("jobs")) {
            for (const auto& job_json : json_data["jobs"]) {
                PrintJob job = job_from_json(job_json);
                jobs_[job.job_id] = job;
            }
        }

        // Load queue order
        if (json_data.contains("queue_order")) {
            job_queue_ = json_data["queue_order"].get<std::vector<std::string>>();
        }

        // Load printers
        if (json_data.contains("printers")) {
            for (const auto& printer_json : json_data["printers"]) {
                PrinterLoad printer;
                printer.printer_id = printer_json["printer_id"];
                printer.printer_name = printer_json["printer_name"];
                printer.printer_model = printer_json["printer_model"];
                printer.status = printer_json["status"];
                printer.current_job_count = printer_json["current_job_count"];
                printer.queue_load_hours = printer_json["queue_load_hours"];
                printers_[printer.printer_id] = printer;
            }
        }

        // Load statistics
        if (json_data.contains("statistics")) {
            const auto& stats_json = json_data["statistics"];
            stats_.total_jobs = stats_json["total_jobs"];
            stats_.completed_jobs = stats_json["completed_jobs"];
            stats_.failed_jobs = stats_json["failed_jobs"];
            stats_.success_rate_percent = stats_json["success_rate_percent"];
        }

        Logging::get().info("Loaded queue from {} with {} jobs", filename, jobs_.size());
        return true;

    } catch (const std::exception& e) {
        Logging::get().error("Failed to load queue from {}: {}", filename, e.what());
        return false;
    }
}

// Convert job to JSON
nlohmann::json PrintQueueManager::job_to_json(const PrintJob& job) const {
    nlohmann::json json;

    json["job_id"] = job.job_id;
    json["name"] = job.name;
    json["description"] = job.description;
    json["user_id"] = job.user_id;
    json["gcode_file_path"] = job.gcode_file_path;
    json["gcode_filename"] = job.gcode_filename;
    json["material_type"] = job.material_type;
    json["layer_height_mm"] = job.layer_height_mm;
    json["estimated_print_time_hours"] = job.estimated_print_time_hours;
    json["estimated_filament_usage_grams"] = job.estimated_filament_usage_grams;
    json["priority"] = static_cast<int>(job.priority);
    json["status"] = static_cast<int>(job.status);
    json["assigned_printer_id"] = job.assigned_printer_id;
    json["progress_percent"] = job.progress_percent;
    json["status_message"] = job.status_message;
    json["created_at"] = std::chrono::system_clock::to_time_t(job.created_at);
    json["updated_at"] = std::chrono::system_clock::to_time_t(job.updated_at);

    return json;
}

// Convert job from JSON
PrintJob PrintQueueManager::job_from_json(const nlohmann::json& json) const {
    PrintJob job;

    job.job_id = json["job_id"];
    job.name = json["name"];
    job.description = json.value("description", "");
    job.user_id = json["user_id"];
    job.gcode_file_path = json["gcode_file_path"];
    job.gcode_filename = json["gcode_filename"];
    job.material_type = json.value("material_type", "");
    job.layer_height_mm = json.value("layer_height_mm", 0.0);
    job.estimated_print_time_hours = json["estimated_print_time_hours"];
    job.estimated_filament_usage_grams = json.value("estimated_filament_usage_grams", 0.0);
    job.priority = static_cast<JobPriority>(json.value("priority", 1));
    job.status = static_cast<JobStatus>(json.value("status", 0));
    job.assigned_printer_id = json.value("assigned_printer_id", "");
    job.progress_percent = json.value("progress_percent", 0.0);
    job.status_message = json.value("status_message", "");

    // Convert timestamps
    if (json.contains("created_at")) {
        job.created_at = std::chrono::system_clock::from_time_t(json["created_at"]);
    }
    if (json.contains("updated_at")) {
        job.updated_at = std::chrono::system_clock::from_time_t(json["updated_at"]);
    }

    return job;
}

// PrintJob method implementations
bool PrintJob::is_ready_to_print() const {
    return status == JobStatus::READY || status == JobStatus::QUEUED;
}

bool PrintJob::can_be_assigned_to_printer(const std::string& printer_id) const {
    // In a real implementation, this would check compatibility
    return assigned_printer_id.empty() || assigned_printer_id == printer_id;
}

bool PrintJob::meets_prerequisites(const std::vector<PrintJob>& all_jobs) const {
    for (const auto& prereq_id : prerequisite_jobs) {
        auto it = std::find_if(all_jobs.begin(), all_jobs.end(),
            [&prereq_id](const PrintJob& job) {
                return job.job_id == prereq_id;
            });

        if (it == all_jobs.end() || it->status != JobStatus::COMPLETED) {
            return false;
        }
    }
    return true;
}

bool PrintJob::is_overdue() const {
    if (deadline == std::chrono::system_clock::time_point{}) {
        return false;
    }
    return deadline < std::chrono::system_clock::now();
}

double PrintJob::get_priority_score() const {
    double score = 0.0;

    // Base priority
    switch (priority) {
        case JobPriority::CRITICAL: score += 100.0; break;
        case JobPriority::URGENT: score += 80.0; break;
        case JobPriority::HIGH: score += 60.0; break;
        case JobPriority::NORMAL: score += 40.0; break;
        case JobPriority::LOW: score += 20.0; break;
    }

    // Deadline urgency
    if (deadline != std::chrono::system_clock::time_point{}) {
        auto now = std::chrono::system_clock::now();
        auto hours_to_deadline = std::chrono::duration_cast<std::chrono::hours>(deadline - now).count();
        if (hours_to_deadline <= 24) {
            score += 50.0;
        } else if (hours_to_deadline <= 72) {
            score += 30.0;
        }
    }

    // Retry penalty
    score -= retry_count * 5.0;

    return score;
}

// AdvancedScheduler implementation
std::vector<AdvancedScheduler::SchedulingDecision> AdvancedScheduler::optimize_schedule(
    const std::vector<PrintJob>& jobs,
    const std::vector<PrinterLoad>& printers,
    const QueueConfig& config) {

    std::vector<SchedulingDecision> decisions;

    // This is a simplified scheduling algorithm
    // In a real implementation, this would use more sophisticated optimization

    std::vector<PrintJob> sorted_jobs = jobs;
    std::sort(sorted_jobs.begin(), sorted_jobs.end(),
        [](const PrintJob& a, const PrintJob& b) {
            return a.get_priority_score() > b.get_priority_score();
        });

    std::vector<PrinterLoad> available_printers = printers;
    std::sort(available_printers.begin(), available_printers.end(),
        [](const PrinterLoad& a, const PrinterLoad& b) {
            return a.queue_load_hours < b.queue_load_hours;
        });

    // Assign jobs to printers
    for (const auto& job : sorted_jobs) {
        if (job.status != JobStatus::QUEUED) continue;

        for (auto& printer : available_printers) {
            if (printer.current_job_count < config.max_concurrent_jobs_per_printer) {
                SchedulingDecision decision;
                decision.job_id = job.job_id;
                decision.printer_id = printer.printer_id;
                decision.score = calculate_efficiency_score(job, printer);
                decision.scheduled_time = std::chrono::system_clock::now();

                decisions.push_back(decision);

                printer.current_job_count++;
                printer.queue_load_hours += job.estimated_print_time_hours;

                break;
            }
        }
    }

    return decisions;
}

double AdvancedScheduler::calculate_total_utilization(const std::vector<PrinterLoad>& printers) {
    double total_load = 0.0;
    double total_capacity = 0.0;

    for (const auto& printer : printers) {
        total_load += printer.queue_load_hours;
        total_capacity += 24.0; // Assume 24-hour capacity
    }

    return total_capacity > 0 ? (total_load / total_capacity) * 100.0 : 0.0;
}

double AdvancedScheduler::calculate_average_wait_time(const std::vector<PrintJob>& jobs) {
    if (jobs.empty()) return 0.0;

    double total_wait_time = 0.0;
    int waiting_jobs = 0;

    for (const auto& job : jobs) {
        if (job.status == JobStatus::QUEUED || job.status == JobStatus::READY) {
            auto wait_time = std::chrono::duration_cast<std::chrono::hours>(
                std::chrono::system_clock::now() - job.created_at).count();
            total_wait_time += wait_time;
            waiting_jobs++;
        }
    }

    return waiting_jobs > 0 ? total_wait_time / waiting_jobs : 0.0;
}

double AdvancedScheduler::calculate_efficiency_score(const PrintJob& job, const PrinterLoad& printer) {
    // Simplified efficiency calculation
    double score = 50.0;

    // Time efficiency
    if (printer.queue_load_hours < 12.0) {
        score += 30.0;
    } else if (printer.queue_load_hours < 18.0) {
        score += 15.0;
    }

    // Resource utilization
    double volume_efficiency = (job.required_build_volume_x * job.required_build_volume_y * job.required_build_volume_z) /
                              (printer.build_volume_x * printer.build_volume_y * printer.build_volume_z);
    score += volume_efficiency * 20.0;

    return score;
}

} // namespace turbo_snail::printer::queue