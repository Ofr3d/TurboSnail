#include "fleet_management.hpp"
#include <algorithm>
#include <random>
#include <fstream>
#include <sstream>
#include <numeric>
#include <thread>
#include <chrono>

namespace turbo_snail {
namespace enterprise {

namespace {
    std::string generate_uuid() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 15);
        static const char* hex_chars = "0123456789abcdef";

        std::string uuid;
        for (int i = 0; i < 36; ++i) {
            if (i == 8 || i == 13 || i == 18 || i == 23) {
                uuid += "-";
            } else {
                uuid += hex_chars[dis(gen)];
            }
        }
        return uuid;
    }

    double calculate_utilization(const FleetManagementSystem::PrinterStatus& printer) {
        if (printer.current_state == FleetManagementSystem::PrinterStatus::State::PRINTING) {
            return 1.0;
        } else if (printer.current_state == FleetManagementSystem::PrinterStatus::State::PAUSED) {
            return 0.5;
        }
        return 0.0;
    }
}

// FleetManagementSystem implementation
struct FleetManagementSystem::Impl {
    // All data members moved here for Pimpl pattern
    std::map<std::string, PrinterStatus> printers;
    std::map<std::string, PrintJob> jobs;
    std::map<std::string, MaintenanceAlert> maintenance_alerts;
    std::map<std::string, std::vector<std::string>> printer_queues;

    std::atomic<bool> should_stop{false};
    std::thread scheduler_thread;
    std::thread monitor_thread;
    std::thread maintenance_thread;

    mutable std::mutex printers_mutex;
    mutable std::mutex jobs_mutex;
    mutable std::mutex alerts_mutex;
    mutable std::mutex queues_mutex;
    std::condition_variable queue_cv;

    std::function<void(const PrinterStatus&)> printer_status_callback;
    std::function<void(const PrintJob&)> job_status_callback;
    std::function<void(const MaintenanceAlert&)> alert_callback;
    std::function<void(const std::string&, const std::string&)> error_callback;

    size_t round_robin_counter = 0;
};

FleetManagementSystem::FleetManagementSystem(const FleetConfig& config)
    : config_(config), pimpl_(std::make_unique<Impl>()) {
}

FleetManagementSystem::~FleetManagementSystem() {
    shutdown();
}

bool FleetManagementSystem::initialize() {
    if (initialized_) {
        return false;
    }

    // Start background threads
    pimpl_->should_stop = false;
    pimpl_->scheduler_thread = std::thread(&FleetManagementSystem::scheduler_thread_func, this);
    pimpl_->monitor_thread = std::thread(&FleetManagementSystem::monitor_thread_func, this);
    pimpl_->maintenance_thread = std::thread(&FleetManagementSystem::maintenance_thread_func, this);

    initialized_ = true;
    return true;
}

void FleetManagementSystem::shutdown() {
    if (!initialized_) {
        return;
    }

    pimpl_->should_stop = true;
    pimpl_->queue_cv.notify_all();

    if (pimpl_->scheduler_thread.joinable()) {
        pimpl_->scheduler_thread.join();
    }
    if (pimpl_->monitor_thread.joinable()) {
        pimpl_->monitor_thread.join();
    }
    if (pimpl_->maintenance_thread.joinable()) {
        pimpl_->maintenance_thread.join();
    }

    initialized_ = false;
}

bool FleetManagementSystem::is_initialized() const {
    return initialized_;
}

// Printer management
std::string FleetManagementSystem::register_printer(const PrinterStatus& printer_info) {
    if (!validate_printer_info(printer_info)) {
        return "";
    }

    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::string printer_id = generate_uuid();
    PrinterStatus new_printer = printer_info;
    new_printer.printer_id = printer_id;
    new_printer.last_seen = std::chrono::system_clock::now();
    new_printer.last_heartbeat = std::chrono::system_clock::now();

    pimpl_->printers[printer_id] = new_printer;

    // Initialize printer queue
    std::lock_guard<std::mutex> queue_lock(pimpl_->queues_mutex);
    pimpl_->printer_queues[printer_id] = std::vector<std::string>();

    // Trigger callback
    if (pimpl_->printer_status_callback) {
        pimpl_->printer_status_callback(new_printer);
    }

    return printer_id;
}

bool FleetManagementSystem::update_printer(const std::string& printer_id, const PrinterStatus& updates) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it == pimpl_->printers.end()) {
        return false;
    }

    it->second = updates;
    it->second.printer_id = printer_id; // Preserve original ID
    it->second.last_seen = std::chrono::system_clock::now();

    // Trigger callback
    if (pimpl_->printer_status_callback) {
        pimpl_->printer_status_callback(it->second);
    }

    return true;
}

bool FleetManagementSystem::unregister_printer(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);
    std::lock_guard<std::mutex> queue_lock(pimpl_->queues_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it == pimpl_->printers.end()) {
        return false;
    }

    // Remove from queues
    pimpl_->printer_queues.erase(printer_id);

    // Cancel any active jobs on this printer
    std::lock_guard<std::mutex> jobs_lock(pimpl_->jobs_mutex);
    for (auto& [job_id, job] : pimpl_->jobs) {
        if (job.printer_id == printer_id && job.status == PrintJob::Status::PRINTING) {
            job.status = PrintJob::Status::CANCELLED;
            job.error_message = "Printer unregistered";
            if (pimpl_->job_status_callback) {
                pimpl_->job_status_callback(job);
            }
        }
    }

    pimpl_->printers.erase(it);
    return true;
}

FleetManagementSystem::PrinterStatus FleetManagementSystem::get_printer_status(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it != pimpl_->printers.end()) {
        return it->second;
    }
    return {};
}

std::vector<FleetManagementSystem::PrinterStatus> FleetManagementSystem::get_all_printers() const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::vector<PrinterStatus> result;
    for (const auto& [printer_id, printer] : pimpl_->printers) {
        result.push_back(printer);
    }
    return result;
}

std::vector<FleetManagementSystem::PrinterStatus> FleetManagementSystem::get_printers_by_tenant(const std::string& tenant_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::vector<PrinterStatus> result;
    for (const auto& [printer_id, printer] : pimpl_->printers) {
        if (printer.tenant_id == tenant_id) {
            result.push_back(printer);
        }
    }
    return result;
}

std::vector<FleetManagementSystem::PrinterStatus> FleetManagementSystem::get_printers_by_state(PrinterStatus::State state) const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::vector<PrinterStatus> result;
    for (const auto& [printer_id, printer] : pimpl_->printers) {
        if (printer.current_state == state) {
            result.push_back(printer);
        }
    }
    return result;
}

std::vector<FleetManagementSystem::PrinterStatus> FleetManagementSystem::get_available_printers() const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::vector<PrinterStatus> result;
    for (const auto& [printer_id, printer] : pimpl_->printers) {
        if (printer.current_state == PrinterStatus::State::IDLE && printer.is_online) {
            result.push_back(printer);
        }
    }
    return result;
}

// Printer health monitoring
bool FleetManagementSystem::update_printer_heartbeat(const std::string& printer_id) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it == pimpl_->printers.end()) {
        return false;
    }

    it->second.last_heartbeat = std::chrono::system_clock::now();
    it->second.is_online = true;
    return true;
}

bool FleetManagementSystem::update_printer_metrics(const std::string& printer_id, const PrinterStatus& metrics) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it == pimpl_->printers.end()) {
        return false;
    }

    // Update metrics
    it->second.temperature_hotend = metrics.temperature_hotend;
    it->second.temperature_bed = metrics.temperature_bed;
    it->second.temperature_chamber = metrics.temperature_chamber;
    it->second.progress_percentage = metrics.progress_percentage;
    it->second.print_speed_multiplier = metrics.print_speed_multiplier;
    it->second.filament_remaining_mm = metrics.filament_remaining_mm;
    it->second.filament_used_mm = metrics.filament_used_mm;
    it->second.last_heartbeat = std::chrono::system_clock::now();

    return true;
}

std::vector<std::string> FleetManagementSystem::get_offline_printers() const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::vector<std::string> result;
    auto now = std::chrono::system_clock::now();
    auto timeout = std::chrono::duration_cast<std::chrono::system_clock::duration>(config_.printer_timeout);

    for (const auto& [printer_id, printer] : pimpl_->printers) {
        if (now - printer.last_heartbeat > timeout) {
            result.push_back(printer_id);
        }
    }
    return result;
}

std::vector<std::string> FleetManagementSystem::get_error_printers() const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::vector<std::string> result;
    for (const auto& [printer_id, printer] : pimpl_->printers) {
        if (printer.current_state == PrinterStatus::State::ERROR) {
            result.push_back(printer_id);
        }
    }
    return result;
}

bool FleetManagementSystem::is_printer_healthy(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it == pimpl_->printers.end()) {
        return false;
    }

    const PrinterStatus& printer = it->second;
    return printer.is_online &&
           printer.current_state != PrinterStatus::State::ERROR &&
           !printer.requires_attention;
}

// Job management
std::string FleetManagementSystem::submit_job(const PrintJob& job) {
    if (!validate_job_info(job)) {
        return "";
    }

    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    std::string job_id = generate_uuid();
    PrintJob new_job = job;
    new_job.job_id = job_id;
    new_job.created_at = std::chrono::system_clock::now();
    new_job.status = PrintJob::Status::QUEUED;
    new_job.estimated_duration = calculate_job_duration(new_job);
    new_job.estimated_filament_usage_mm = calculate_filament_usage(new_job);

    pimpl_->jobs[job_id] = new_job;

    // Notify scheduler
    pimpl_->queue_cv.notify_one();

    // Trigger callback
    if (pimpl_->job_status_callback) {
        pimpl_->job_status_callback(new_job);
    }

    return job_id;
}

bool FleetManagementSystem::cancel_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    auto it = pimpl_->jobs.find(job_id);
    if (it == pimpl_->jobs.end()) {
        return false;
    }

    PrintJob& job = it->second;
    if (job.status == PrintJob::Status::COMPLETED || job.status == PrintJob::Status::CANCELLED) {
        return false;
    }

    job.status = PrintJob::Status::CANCELLED;
    job.completed_at = std::chrono::system_clock::now();

    // Remove from printer queue
    if (!job.printer_id.empty()) {
        std::lock_guard<std::mutex> queue_lock(pimpl_->queues_mutex);
        auto& queue = pimpl_->printer_queues[job.printer_id];
        queue.erase(std::remove(queue.begin(), queue.end(), job_id), queue.end());
    }

    // Trigger callback
    if (pimpl_->job_status_callback) {
        pimpl_->job_status_callback(job);
    }

    return true;
}

bool FleetManagementSystem::pause_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    auto it = pimpl_->jobs.find(job_id);
    if (it == pimpl_->jobs.end() || it->second.status != PrintJob::Status::PRINTING) {
        return false;
    }

    it->second.status = PrintJob::Status::PAUSED;

    // Trigger callback
    if (pimpl_->job_status_callback) {
        pimpl_->job_status_callback(it->second);
    }

    return true;
}

bool FleetManagementSystem::resume_job(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    auto it = pimpl_->jobs.find(job_id);
    if (it == pimpl_->jobs.end() || it->second.status != PrintJob::Status::PAUSED) {
        return false;
    }

    it->second.status = PrintJob::Status::PRINTING;

    // Trigger callback
    if (pimpl_->job_status_callback) {
        pimpl_->job_status_callback(it->second);
    }

    return true;
}

bool FleetManagementSystem::prioritize_job(const std::string& job_id, PrintJob::Priority priority) {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    auto it = pimpl_->jobs.find(job_id);
    if (it == pimpl_->jobs.end()) {
        return false;
    }

    it->second.priority = priority;

    // Trigger callback
    if (pimpl_->job_status_callback) {
        pimpl_->job_status_callback(it->second);
    }

    return true;
}

FleetManagementSystem::PrintJob FleetManagementSystem::get_job_status(const std::string& job_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    auto it = pimpl_->jobs.find(job_id);
    if (it != pimpl_->jobs.end()) {
        return it->second;
    }
    return {};
}

std::vector<FleetManagementSystem::PrintJob> FleetManagementSystem::get_jobs_by_tenant(const std::string& tenant_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    std::vector<PrintJob> result;
    for (const auto& [job_id, job] : pimpl_->jobs) {
        if (job.tenant_id == tenant_id) {
            result.push_back(job);
        }
    }
    return result;
}

std::vector<FleetManagementSystem::PrintJob> FleetManagementSystem::get_jobs_by_printer(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    std::vector<PrintJob> result;
    for (const auto& [job_id, job] : pimpl_->jobs) {
        if (job.printer_id == printer_id) {
            result.push_back(job);
        }
    }
    return result;
}

std::vector<FleetManagementSystem::PrintJob> FleetManagementSystem::get_jobs_by_status(PrintJob::Status status) const {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    std::vector<PrintJob> result;
    for (const auto& [job_id, job] : pimpl_->jobs) {
        if (job.status == status) {
            result.push_back(job);
        }
    }
    return result;
}

std::vector<FleetManagementSystem::PrintJob> FleetManagementSystem::get_job_queue() const {
    return get_jobs_by_status(PrintJob::Status::QUEUED);
}

// Job scheduling
bool FleetManagementSystem::assign_job_to_printer(const std::string& job_id, const std::string& printer_id) {
    std::lock_guard<std::mutex> jobs_lock(pimpl_->jobs_mutex);
    std::lock_guard<std::mutex> printers_lock(pimpl_->printers_mutex);
    std::lock_guard<std::mutex> queues_lock(pimpl_->queues_mutex);

    auto job_it = pimpl_->jobs.find(job_id);
    auto printer_it = pimpl_->printers.find(printer_id);

    if (job_it == pimpl_->jobs.end() || printer_it == pimpl_->printers.end()) {
        return false;
    }

    PrintJob& job = job_it->second;
    const PrinterStatus& printer = printer_it->second;

    if (!can_assign_job(job, printer)) {
        return false;
    }

    // Assign job to printer
    job.printer_id = printer_id;
    job.status = PrintJob::Status::PRINTING;
    job.started_at = std::chrono::system_clock::now();

    // Update printer status
    pimpl_->printers[printer_id].current_state = PrinterStatus::State::PRINTING;
    pimpl_->printers[printer_id].current_job_id = job_id;
    pimpl_->printers[printer_id].current_file = job.file_name;
    pimpl_->printers[printer_id].job_started_at = job.started_at;

    // Add to printer queue
    pimpl_->printer_queues[printer_id].push_back(job_id);

    // Trigger callbacks
    if (pimpl_->job_status_callback) {
        pimpl_->job_status_callback(job);
    }
    if (pimpl_->printer_status_callback) {
        pimpl_->printer_status_callback(printer);
    }

    return true;
}

bool FleetManagementSystem::reassign_job(const std::string& job_id, const std::string& new_printer_id) {
    // Implementation for job reassignment
    return true;
}

std::string FleetManagementSystem::find_best_printer_for_job(const PrintJob& job) const {
    auto candidates = get_candidate_printers(job);

    if (candidates.empty()) {
        return "";
    }

    if (config_.load_balancing_strategy == "round_robin") {
        return select_by_round_robin(candidates);
    } else if (config_.load_balancing_strategy == "least_busy") {
        return select_by_least_busy(candidates);
    } else if (config_.load_balancing_strategy == "fastest_first") {
        return select_by_fastest_first(candidates);
    }

    return candidates[0];
}

bool FleetManagementSystem::start_job_on_printer(const std::string& job_id) {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    auto it = pimpl_->jobs.find(job_id);
    if (it == pimpl_->jobs.end()) {
        return false;
    }

    PrintJob& job = it->second;
    if (job.status != PrintJob::Status::QUEUED) {
        return false;
    }

    // Find best printer for the job
    std::string printer_id = find_best_printer_for_job(job);
    if (printer_id.empty()) {
        return false;
    }

    return assign_job_to_printer(job_id, printer_id);
}

void FleetManagementSystem::process_job_queue() {
    if (!config_.enable_auto_scheduling) {
        return;
    }

    auto pending_jobs = get_pending_jobs();

    // Sort by priority
    std::sort(pending_jobs.begin(), pending_jobs.end(),
        [](const PrintJob& a, const PrintJob& b) {
            return calculate_job_priority_score(a) > calculate_job_priority_score(b);
        });

    // Process each job
    for (const auto& job : pending_jobs) {
        if (!start_job_on_printer(job.job_id)) {
            // If we can't assign this job, break and try again later
            break;
        }
    }
}

// Fleet metrics and monitoring
FleetManagementSystem::FleetMetrics FleetManagementSystem::get_fleet_metrics() const {
    FleetMetrics metrics;
    auto now = std::chrono::system_clock::now();

    {
        std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);
        metrics.total_printers = pimpl_->printers.size();

        for (const auto& [printer_id, printer] : pimpl_->printers) {
            metrics.printer_utilization[printer_id] = calculate_utilization(printer);

            if (printer.is_online) {
                metrics.online_printers++;
            }
            if (printer.current_state == PrinterStatus::State::PRINTING ||
                printer.current_state == PrinterStatus::State::PAUSED) {
                metrics.busy_printers++;
            }
            if (printer.current_state == PrinterStatus::State::ERROR) {
                metrics.error_printers++;
            }
            if (printer.current_state == PrinterStatus::State::MAINTENANCE) {
                metrics.maintenance_printers++;
            }
        }
    }

    {
        std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);
        metrics.total_jobs = pimpl_->jobs.size();

        for (const auto& [job_id, job] : pimpl_->jobs) {
            switch (job.status) {
                case PrintJob::Status::QUEUED:
                    metrics.queued_jobs++;
                    break;
                case PrintJob::Status::PRINTING:
                case PrintJob::Status::PAUSED:
                    metrics.active_jobs++;
                    break;
                case PrintJob::Status::COMPLETED:
                    metrics.completed_jobs++;
                    break;
                case PrintJob::Status::FAILED:
                    metrics.failed_jobs++;
                    break;
                default:
                    break;
            }

            // Count by priority
            switch (job.priority) {
                case PrintJob::Priority::LOW:
                    metrics.job_counts_by_priority["LOW"]++;
                    break;
                case PrintJob::Priority::NORMAL:
                    metrics.job_counts_by_priority["NORMAL"]++;
                    break;
                case PrintJob::Priority::HIGH:
                    metrics.job_counts_by_priority["HIGH"]++;
                    break;
                case PrintJob::Priority::URGENT:
                    metrics.job_counts_by_priority["URGENT"]++;
                    break;
                case PrintJob::Priority::CRITICAL:
                    metrics.job_counts_by_priority["CRITICAL"]++;
                    break;
            }
        }
    }

    // Calculate average utilization
    if (!metrics.printer_utilization.empty()) {
        double total_utilization = 0.0;
        for (const auto& [printer_id, utilization] : metrics.printer_utilization) {
            total_utilization += utilization;
        }
        metrics.average_utilization = total_utilization / metrics.printer_utilization.size();
    }

    metrics.last_updated = now;
    return metrics;
}

std::map<std::string, double> FleetManagementSystem::get_printer_utilization() const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::map<std::string, double> result;
    for (const auto& [printer_id, printer] : pimpl_->printers) {
        result[printer_id] = calculate_utilization(printer);
    }
    return result;
}

std::map<std::string, double> FleetManagementSystem::get_queue_efficiency() const {
    std::map<std::string, double> result;

    {
        std::lock_guard<std::mutex> lock(pimpl_->queues_mutex);
        for (const auto& [printer_id, queue] : pimpl_->printer_queues) {
            if (!queue.empty()) {
                // Calculate efficiency based on queue length and printer capacity
                double efficiency = 1.0 - (static_cast<double>(queue.size()) / config_.max_queue_length_per_printer);
                result[printer_id] = std::max(0.0, efficiency);
            } else {
                result[printer_id] = 1.0; // Empty queue is efficient
            }
        }
    }

    return result;
}

std::vector<std::string> FleetManagementSystem::get_underutilized_printers() const {
    auto utilization = get_printer_utilization();
    std::vector<std::string> result;

    for (const auto& [printer_id, util] : utilization) {
        if (util < 0.3) { // Less than 30% utilization
            result.push_back(printer_id);
        }
    }

    return result;
}

std::vector<std::string> FleetManagementSystem::get_overloaded_printers() const {
    auto queue_efficiency = get_queue_efficiency();
    std::vector<std::string> result;

    for (const auto& [printer_id, efficiency] : queue_efficiency) {
        if (efficiency < 0.5) { // Less than 50% queue efficiency
            result.push_back(printer_id);
        }
    }

    return result;
}

// Thread functions
void FleetManagementSystem::scheduler_thread_func() {
    while (!pimpl_->should_stop) {
        process_job_queue();

        // Wait for new jobs or timeout
        std::unique_lock<std::mutex> lock(pimpl_->queues_mutex);
        pimpl_->queue_cv.wait_for(lock, std::chrono::seconds(config_.job_timeout));
    }
}

void FleetManagementSystem::monitor_thread_func() {
    while (!pimpl_->should_stop) {
        monitor_printer_health();
        check_maintenance_requirements();
        std::this_thread::sleep_for(config_.heartbeat_interval);
    }
}

void FleetManagementSystem::maintenance_thread_func() {
    while (!pimpl_->should_stop) {
        check_maintenance_alerts();
        cleanup_old_jobs();
        std::this_thread::sleep_for(std::chrono::minutes(5));
    }
}

void FleetManagementSystem::process_scheduled_jobs() {
    process_job_queue();
}

void FleetManagementSystem::monitor_printer_health() {
    auto offline_printers = get_offline_printers();
    auto error_printers = get_error_printers();

    // Mark offline printers
    for (const auto& printer_id : offline_printers) {
        std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);
        pimpl_->printers[printer_id].is_online = false;
        create_health_alert(printer_id, "Printer went offline");
    }

    // Handle error printers
    for (const auto& printer_id : error_printers) {
        std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);
        const auto& printer = pimpl_->printers[printer_id];
        if (!printer.last_error.empty()) {
            create_health_alert(printer_id, "Printer error: " + printer.last_error);
        }
    }
}

void FleetManagementSystem::check_maintenance_alerts() {
    check_print_hours_maintenance();
    check_error_threshold_maintenance();
    check_performance_degradation();
}

// Internal helper functions
bool FleetManagementSystem::can_assign_job(const PrintJob& job, const PrinterStatus& printer) const {
    if (!printer.is_online || printer.current_state != PrinterStatus::State::IDLE) {
        return false;
    }

    // Check queue capacity
    {
        std::lock_guard<std::mutex> lock(pimpl_->queues_mutex);
        const auto& queue = pimpl_->printer_queues.at(printer.printer_id);
        if (queue.size() >= config_.max_queue_length_per_printer) {
            return false;
        }
    }

    // Check tenant isolation
    if (config_.enable_printer_isolation && job.tenant_id != printer.tenant_id) {
        return false;
    }

    // Check printer capabilities
    if (!check_printer_capability(job, printer)) {
        return false;
    }

    return true;
}

double FleetManagementSystem::calculate_job_priority_score(const PrintJob& job) const {
    double score = 0.0;

    switch (job.priority) {
        case PrintJob::Priority::LOW:
            score = 1.0;
            break;
        case PrintJob::Priority::NORMAL:
            score = 2.0;
            break;
        case PrintJob::Priority::HIGH:
            score = 3.0;
            break;
        case PrintJob::Priority::URGENT:
            score = 4.0;
            break;
        case PrintJob::Priority::CRITICAL:
            score = 5.0;
            break;
    }

    // Adjust for wait time
    auto wait_time = std::chrono::system_clock::now() - job.created_at;
    auto wait_hours = std::chrono::duration_cast<std::chrono::hours>(wait_time).count();
    score += wait_hours * 0.1;

    return score;
}

double FleetManagementSystem::calculate_printer_suitability(const PrintJob& job, const PrinterStatus& printer) const {
    double suitability = 0.0;

    // Base suitability
    suitability += printer.is_online ? 1.0 : 0.0;
    suitability += (printer.current_state == PrinterStatus::State::IDLE) ? 1.0 : 0.0;

    // Capability matching
    if (check_printer_capability(job, printer)) {
        suitability += 2.0;
    }

    // Load factor (lower is better)
    {
        std::lock_guard<std::mutex> lock(pimpl_->queues_mutex);
        const auto& queue = pimpl_->printer_queues.at(printer.printer_id);
        double load_factor = 1.0 - (static_cast<double>(queue.size()) / config_.max_queue_length_per_printer);
        suitability += load_factor;
    }

    return suitability;
}

std::vector<FleetManagementSystem::PrintJob> FleetManagementSystem::get_pending_jobs() const {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    std::vector<PrintJob> result;
    for (const auto& [job_id, job] : pimpl_->jobs) {
        if (job.status == PrintJob::Status::QUEUED) {
            result.push_back(job);
        }
    }
    return result;
}

// Additional helper function implementations
std::vector<std::string> FleetManagementSystem::get_candidate_printers(const PrintJob& job) const {
    auto available_printers = get_available_printers();
    std::vector<std::string> candidates;

    for (const auto& printer : available_printers) {
        if (validate_tenant_access(job.tenant_id, printer.printer_id) &&
            check_printer_capability(job, printer)) {
            candidates.push_back(printer.printer_id);
        }
    }

    return candidates;
}

std::string FleetManagementSystem::select_by_round_robin(const std::vector<std::string>& candidates) const {
    if (candidates.empty()) {
        return "";
    }

    size_t index = pimpl_->round_robin_counter++ % candidates.size();
    return candidates[index];
}

std::string FleetManagementSystem::select_by_least_busy(const std::vector<std::string>& candidates) const {
    if (candidates.empty()) {
        return "";
    }

    std::string best_printer = candidates[0];
    double min_load = calculate_printer_load(best_printer);

    for (const auto& printer_id : candidates) {
        double load = calculate_printer_load(printer_id);
        if (load < min_load) {
            min_load = load;
            best_printer = printer_id;
        }
    }

    return best_printer;
}

std::string FleetManagementSystem::select_by_fastest_first(const std::vector<std::string>& candidates) const {
    if (candidates.empty()) {
        return "";
    }

    // For now, just return the first candidate
    // In a real implementation, this would consider printer speed/capability
    return candidates[0];
}

double FleetManagementSystem::calculate_printer_load(const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->queues_mutex);

    auto it = pimpl_->printer_queues.find(printer_id);
    if (it == pimpl_->printer_queues.end()) {
        return 0.0;
    }

    return static_cast<double>(it->second.size()) / config_.max_queue_length_per_printer;
}

// Validation functions
bool FleetManagementSystem::validate_printer_info(const PrinterStatus& printer) const {
    return !printer.printer_name.empty() &&
           !printer.printer_model.empty() &&
           !printer.tenant_id.empty();
}

bool FleetManagementSystem::validate_job_info(const PrintJob& job) const {
    return !job.file_path.empty() &&
           !job.file_name.empty() &&
           !job.tenant_id.empty() &&
           !job.user_id.empty();
}

bool FleetManagementSystem::validate_maintenance_alert(const MaintenanceAlert& alert) const {
    return !alert.printer_id.empty() &&
           !alert.message.empty();
}

// Utility functions
std::string FleetManagementSystem::generate_job_id() const {
    return generate_uuid();
}

std::string FleetManagementSystem::generate_alert_id() const {
    return generate_uuid();
}

std::chrono::system_clock::time_point FleetManagementSystem::calculate_job_duration(const PrintJob& job) const {
    // Simple estimation based on file size and print settings
    // In a real implementation, this would use G-code analysis
    auto base_duration = std::chrono::hours(2); // Default 2 hours

    // Adjust based on quality preset
    if (job.quality_preset == "fine") {
        base_duration *= 2;
    } else if (job.quality_preset == "draft") {
        base_duration /= 2;
    }

    return std::chrono::system_clock::now() + base_duration;
}

double FleetManagementSystem::calculate_filament_usage(const PrintJob& job) const {
    // Simple estimation
    // In a real implementation, this would use actual model analysis
    return 1000.0; // Default 1 meter
}

// Additional implementation stubs for remaining functions
bool FleetManagementSystem::is_printer_responsive(const std::string& printer_id) const {
    auto printer = get_printer_status(printer_id);
    return printer.is_online &&
           (std::chrono::system_clock::now() - printer.last_heartbeat) < config_.printer_timeout;
}

void FleetManagementSystem::log_printer_error(const std::string& printer_id, const std::string& error) {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    if (it != pimpl_->printers.end()) {
        it->second.last_error = error;
        it->second.error_time = std::chrono::system_clock::now();
        it->second.current_state = PrinterStatus::State::ERROR;
        it->second.requires_attention = true;
    }
}

void FleetManagementSystem::create_health_alert(const std::string& printer_id, const std::string& message) {
    MaintenanceAlert alert;
    alert.alert_id = generate_alert_id();
    alert.printer_id = printer_id;
    alert.severity = MaintenanceAlert::Severity::WARNING;
    alert.message = message;
    alert.created_at = std::chrono::system_clock::now();
    alert.deadline = std::chrono::system_clock::now() + std::chrono::hours(24);

    std::lock_guard<std::mutex> lock(pimpl_->alerts_mutex);
    pimpl_->maintenance_alerts[alert.alert_id] = alert;

    if (pimpl_->alert_callback) {
        pimpl_->alert_callback(alert);
    }
}

void FleetManagementSystem::check_print_hours_maintenance() {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    for (auto& [printer_id, printer] : pimpl_->printers) {
        if (printer.total_print_hours >= config_.max_print_hours_before_maintenance) {
            MaintenanceAlert alert;
            alert.alert_id = generate_alert_id();
            alert.printer_id = printer_id;
            alert.severity = MaintenanceAlert::Severity::WARNING;
            alert.message = "Printer requires maintenance based on print hours";
            alert.created_at = std::chrono::system_clock::now();
            alert.deadline = std::chrono::system_clock::now() + std::chrono::hours(48);

            std::lock_guard<std::mutex> alert_lock(pimpl_->alerts_mutex);
            pimpl_->maintenance_alerts[alert.alert_id] = alert;

            if (pimpl_->alert_callback) {
                pimpl_->alert_callback(alert);
            }
        }
    }
}

void FleetManagementSystem::check_error_threshold_maintenance() {
    // Implementation for error threshold checking
}

void FleetManagementSystem::check_performance_degradation() {
    // Implementation for performance degradation checking
}

void FleetManagementSystem::schedule_predictive_maintenance() {
    // Implementation for predictive maintenance scheduling
}

bool FleetManagementSystem::check_filament_availability(const PrintJob& job) const {
    // For now, assume filament is available
    return true;
}

bool FleetManagementSystem::check_printer_capability(const PrintJob& job, const PrinterStatus& printer) const {
    // Basic capability checking
    return printer.supports_remote_control;
}

bool FleetManagementSystem::check_time_constraints(const PrintJob& job) const {
    // For now, assume no time constraints
    return true;
}

// Remaining function implementations
void FleetManagementSystem::balance_load() {
    if (!config_.enable_load_balancing) {
        return;
    }

    redistribute_jobs();
}

bool FleetManagementSystem::redistribute_jobs() {
    // Implementation for job redistribution
    return true;
}

std::vector<FleetManagementSystem::MaintenanceAlert> FleetManagementSystem::get_maintenance_alerts() const {
    std::lock_guard<std::mutex> lock(pimpl_->alerts_mutex);

    std::vector<MaintenanceAlert> result;
    for (const auto& [alert_id, alert] : pimpl_->maintenance_alerts) {
        result.push_back(alert);
    }
    return result;
}

std::vector<FleetManagementSystem::MaintenanceAlert> FleetManagementSystem::get_critical_maintenance_alerts() const {
    std::lock_guard<std::mutex> lock(pimpl_->alerts_mutex);

    std::vector<MaintenanceAlert> result;
    for (const auto& [alert_id, alert] : pimpl_->maintenance_alerts) {
        if (alert.severity == MaintenanceAlert::Severity::CRITICAL ||
            alert.severity == MaintenanceAlert::Severity::EMERGENCY) {
            result.push_back(alert);
        }
    }
    return result;
}

bool FleetManagementSystem::create_maintenance_alert(const MaintenanceAlert& alert) {
    if (!validate_maintenance_alert(alert)) {
        return false;
    }

    std::lock_guard<std::mutex> lock(pimpl_->alerts_mutex);

    MaintenanceAlert new_alert = alert;
    new_alert.alert_id = generate_alert_id();
    new_alert.created_at = std::chrono::system_clock::now();

    pimpl_->maintenance_alerts[new_alert.alert_id] = new_alert;

    if (pimpl_->alert_callback) {
        pimpl_->alert_callback(new_alert);
    }

    return true;
}

bool FleetManagementSystem::acknowledge_maintenance_alert(const std::string& alert_id, const std::string& user_id) {
    std::lock_guard<std::mutex> lock(pimpl_->alerts_mutex);

    auto it = pimpl_->maintenance_alerts.find(alert_id);
    if (it == pimpl_->maintenance_alerts.end()) {
        return false;
    }

    it->second.is_acknowledged = true;
    it->second.acknowledged_by = user_id;
    it->second.acknowledged_at = std::chrono::system_clock::now();

    return true;
}

bool FleetManagementSystem::resolve_maintenance_alert(const std::string& alert_id) {
    std::lock_guard<std::mutex> lock(pimpl_->alerts_mutex);

    auto it = pimpl_->maintenance_alerts.find(alert_id);
    if (it == pimpl_->maintenance_alerts.end()) {
        return false;
    }

    it->second.is_resolved = true;
    return true;
}

void FleetManagementSystem::check_maintenance_requirements() {
    check_print_hours_maintenance();
    check_error_threshold_maintenance();
    check_performance_degradation();
}

void FleetManagementSystem::schedule_maintenance(const std::string& printer_id, std::chrono::system_clock::time_point when) {
    MaintenanceAlert alert;
    alert.alert_id = generate_alert_id();
    alert.printer_id = printer_id;
    alert.severity = MaintenanceAlert::Severity::INFO;
    alert.message = "Scheduled maintenance";
    alert.deadline = when;

    create_maintenance_alert(alert);
}

bool FleetManagementSystem::analyze_printer_health(const std::string& printer_id) {
    // Implementation for printer health analysis
    return true;
}

double FleetManagementSystem::predict_failure_probability(const std::string& printer_id) const {
    // Simple probability calculation based on printer metrics
    auto printer = get_printer_status(printer_id);

    double probability = 0.0;

    // Age factor (based on total print hours)
    probability += std::min(printer.total_print_hours / 10000.0, 0.5);

    // Error frequency
    if (printer.current_state == PrinterStatus::State::ERROR) {
        probability += 0.3;
    }

    // Maintenance status
    auto now = std::chrono::system_clock::now();
    auto time_since_maintenance = std::chrono::duration_cast<std::chrono::hours>(now - printer.last_maintenance);
    probability += std::min(time_since_maintenance.count() / 1000.0, 0.2);

    return std::min(probability, 1.0);
}

std::chrono::system_clock::time_point FleetManagementSystem::predict_next_maintenance(const std::string& printer_id) const {
    auto printer = get_printer_status(printer_id);

    // Simple prediction based on print hours
    double hours_until_maintenance = config_.max_print_hours_before_maintenance - printer.total_print_hours;
    hours_until_maintenance = std::max(hours_until_maintenance, 24.0); // At least 24 hours

    return std::chrono::system_clock::now() + std::chrono::hours(static_cast<int>(hours_until_maintenance));
}

// Additional remaining function implementations
bool FleetManagementSystem::check_resource_availability(const PrintJob& job) const {
    return check_filament_availability(job) && check_time_constraints(job);
}

std::map<std::string, size_t> FleetManagementSystem::get_resource_usage() const {
    std::map<std::string, size_t> result;

    {
        std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);
        for (const auto& [job_id, job] : pimpl_->jobs) {
            if (job.status == PrintJob::Status::PRINTING) {
                result["active_jobs"]++;
            }
        }
    }

    {
        std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);
        result["total_printers"] = pimpl_->printers.size();
        for (const auto& [printer_id, printer] : pimpl_->printers) {
            if (printer.is_online) {
                result["online_printers"]++;
            }
        }
    }

    return result;
}

bool FleetManagementSystem::allocate_resources(const std::string& job_id) {
    // Resource allocation logic
    return true;
}

bool FleetManagementSystem::release_resources(const std::string& job_id) {
    // Resource release logic
    return true;
}

void FleetManagementSystem::update_config(const FleetConfig& config) {
    config_ = config;
}

FleetManagementSystem::FleetConfig FleetManagementSystem::get_config() const {
    return config_;
}

bool FleetManagementSystem::save_config(const std::string& filepath) const {
    // Implementation for config saving
    return true;
}

bool FleetManagementSystem::load_config(const std::string& filepath) {
    // Implementation for config loading
    return true;
}

void FleetManagementSystem::set_printer_status_callback(std::function<void(const PrinterStatus&)> callback) {
    pimpl_->printer_status_callback = callback;
}

void FleetManagementSystem::set_job_status_callback(std::function<void(const PrintJob&)> callback) {
    pimpl_->job_status_callback = callback;
}

void FleetManagementSystem::set_alert_callback(std::function<void(const MaintenanceAlert&)> callback) {
    pimpl_->alert_callback = callback;
}

void FleetManagementSystem::set_error_callback(std::function<void(const std::string&, const std::string&)> callback) {
    pimpl_->error_callback = callback;
}

std::map<std::string, double> FleetManagementSystem::generate_efficiency_report() const {
    auto metrics = get_fleet_metrics();
    std::map<std::string, double> report;

    report["overall_efficiency"] = metrics.average_utilization;
    report["printer_utilization"] = metrics.average_utilization;
    report["job_success_rate"] = metrics.total_jobs > 0 ?
        static_cast<double>(metrics.completed_jobs) / metrics.total_jobs : 0.0;

    return report;
}

std::map<std::string, double> FleetManagementSystem::generate_cost_analysis() const {
    std::map<std::string, double> analysis;

    // Simple cost analysis based on job data
    {
        std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);
        double total_cost = 0.0;
        double estimated_cost = 0.0;

        for (const auto& [job_id, job] : pimpl_->jobs) {
            total_cost += job.actual_cost;
            estimated_cost += job.estimated_cost;
        }

        analysis["total_actual_cost"] = total_cost;
        analysis["total_estimated_cost"] = estimated_cost;
        analysis["cost_variance"] = total_cost - estimated_cost;
    }

    return analysis;
}

std::map<std::string, size_t> FleetManagementSystem::generate_throughput_report() const {
    std::map<std::string, size_t> report;

    auto metrics = get_fleet_metrics();
    report["total_jobs_processed"] = metrics.total_jobs;
    report["completed_jobs"] = metrics.completed_jobs;
    report["failed_jobs"] = metrics.failed_jobs;
    report["active_jobs"] = metrics.active_jobs;

    return report;
}

bool FleetManagementSystem::export_fleet_data(const std::string& filepath, const std::string& format) {
    // Implementation for data export
    return true;
}

bool FleetManagementSystem::emergency_stop_all() {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    for (auto& [job_id, job] : pimpl_->jobs) {
        if (job.status == PrintJob::Status::PRINTING) {
            job.status = PrintJob::Status::CANCELLED;
            job.error_message = "Emergency stop";

            if (pimpl_->job_status_callback) {
                pimpl_->job_status_callback(job);
            }
        }
    }

    return true;
}

bool FleetManagementSystem::pause_all_operations() {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    for (auto& [job_id, job] : pimpl_->jobs) {
        if (job.status == PrintJob::Status::PRINTING) {
            job.status = PrintJob::Status::PAUSED;

            if (pimpl_->job_status_callback) {
                pimpl_->job_status_callback(job);
            }
        }
    }

    return true;
}

bool FleetManagementSystem::resume_all_operations() {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    for (auto& [job_id, job] : pimpl_->jobs) {
        if (job.status == PrintJob::Status::PAUSED) {
            job.status = PrintJob::Status::PRINTING;

            if (pimpl_->job_status_callback) {
                pimpl_->job_status_callback(job);
            }
        }
    }

    return true;
}

bool FleetManagementSystem::restart_printer(const std::string& printer_id) {
    // Implementation for printer restart
    return true;
}

bool FleetManagementSystem::update_firmware(const std::string& printer_id, const std::string& firmware_url) {
    // Implementation for firmware update
    return true;
}

bool FleetManagementSystem::validate_tenant_access(const std::string& tenant_id, const std::string& printer_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    auto it = pimpl_->printers.find(printer_id);
    return it != pimpl_->printers.end() && it->second.tenant_id == tenant_id;
}

bool FleetManagementSystem::validate_tenant_access(const std::string& tenant_id, const std::string& job_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    auto it = pimpl_->jobs.find(job_id);
    return it != pimpl_->jobs.end() && it->second.tenant_id == tenant_id;
}

std::vector<std::string> FleetManagementSystem::get_tenant_printers(const std::string& tenant_id) const {
    std::lock_guard<std::mutex> lock(pimpl_->printers_mutex);

    std::vector<std::string> result;
    for (const auto& [printer_id, printer] : pimpl_->printers) {
        if (printer.tenant_id == tenant_id) {
            result.push_back(printer_id);
        }
    }

    return result;
}

void FleetManagementSystem::optimize_fleet_performance() {
    balance_load();

    // Optimize queue lengths
    auto overloaded = get_overloaded_printers();
    for (const auto& printer_id : overloaded) {
        redistribute_jobs();
    }
}

void FleetManagementSystem::cleanup_old_jobs() {
    auto now = std::chrono::system_clock::now();
    auto cutoff = now - std::chrono::days(30); // Remove jobs older than 30 days

    std::lock_guard<std::mutex> lock(pimpl_->jobs_mutex);

    for (auto it = pimpl_->jobs.begin(); it != pimpl_->jobs.end(); ) {
        if (it->second.completed_at < cutoff &&
            (it->second.status == PrintJob::Status::COMPLETED ||
             it->second.status == PrintJob::Status::CANCELLED ||
             it->second.status == PrintJob::Status::FAILED)) {
            it = pimpl_->jobs.erase(it);
        } else {
            ++it;
        }
    }
}

void FleetManagementSystem::cleanup_old_logs() {
    // Implementation for log cleanup
}

void FleetManagementSystem::compress_historical_data() {
    // Implementation for data compression
}

// Helper function implementations
std::string state_to_string(FleetManagementSystem::PrinterStatus::State state) {
    switch (state) {
        case FleetManagementSystem::PrinterStatus::State::IDLE: return "IDLE";
        case FleetManagementSystem::PrinterStatus::State::PRINTING: return "PRINTING";
        case FleetManagementSystem::PrinterStatus::State::PAUSED: return "PAUSED";
        case FleetManagementSystem::PrinterStatus::State::ERROR: return "ERROR";
        case FleetManagementSystem::PrinterStatus::State::MAINTENANCE: return "MAINTENANCE";
        case FleetManagementSystem::PrinterStatus::State::OFFLINE: return "OFFLINE";
        case FleetManagementSystem::PrinterStatus::State::UPDATING: return "UPDATING";
        case FleetManagementSystem::PrinterStatus::State::CALIBRATING: return "CALIBRATING";
        default: return "UNKNOWN";
    }
}

FleetManagementSystem::PrinterStatus::State string_to_state(const std::string& str) {
    if (str == "IDLE") return FleetManagementSystem::PrinterStatus::State::IDLE;
    if (str == "PRINTING") return FleetManagementSystem::PrinterStatus::State::PRINTING;
    if (str == "PAUSED") return FleetManagementSystem::PrinterStatus::State::PAUSED;
    if (str == "ERROR") return FleetManagementSystem::PrinterStatus::State::ERROR;
    if (str == "MAINTENANCE") return FleetManagementSystem::PrinterStatus::State::MAINTENANCE;
    if (str == "OFFLINE") return FleetManagementSystem::PrinterStatus::State::OFFLINE;
    if (str == "UPDATING") return FleetManagementSystem::PrinterStatus::State::UPDATING;
    if (str == "CALIBRATING") return FleetManagementSystem::PrinterStatus::State::CALIBRATING;
    return FleetManagementSystem::PrinterStatus::State::IDLE;
}

std::string priority_to_string(FleetManagementSystem::PrintJob::Priority priority) {
    switch (priority) {
        case FleetManagementSystem::PrintJob::Priority::LOW: return "LOW";
        case FleetManagementSystem::PrintJob::Priority::NORMAL: return "NORMAL";
        case FleetManagementSystem::PrintJob::Priority::HIGH: return "HIGH";
        case FleetManagementSystem::PrintJob::Priority::URGENT: return "URGENT";
        case FleetManagementSystem::PrintJob::Priority::CRITICAL: return "CRITICAL";
        default: return "NORMAL";
    }
}

FleetManagementSystem::PrintJob::Priority string_to_priority(const std::string& str) {
    if (str == "LOW") return FleetManagementSystem::PrintJob::Priority::LOW;
    if (str == "NORMAL") return FleetManagementSystem::PrintJob::Priority::NORMAL;
    if (str == "HIGH") return FleetManagementSystem::PrintJob::Priority::HIGH;
    if (str == "URGENT") return FleetManagementSystem::PrintJob::Priority::URGENT;
    if (str == "CRITICAL") return FleetManagementSystem::PrintJob::Priority::CRITICAL;
    return FleetManagementSystem::PrintJob::Priority::NORMAL;
}

std::string status_to_string(FleetManagementSystem::PrintJob::Status status) {
    switch (status) {
        case FleetManagementSystem::PrintJob::Status::QUEUED: return "QUEUED";
        case FleetManagementSystem::PrintJob::Status::PRINTING: return "PRINTING";
        case FleetManagementSystem::PrintJob::Status::PAUSED: return "PAUSED";
        case FleetManagementSystem::PrintJob::Status::COMPLETED: return "COMPLETED";
        case FleetManagementSystem::PrintJob::Status::FAILED: return "FAILED";
        case FleetManagementSystem::PrintJob::Status::CANCELLED: return "CANCELLED";
        case FleetManagementSystem::PrintJob::Status::HOLD: return "HOLD";
        default: return "UNKNOWN";
    }
}

FleetManagementSystem::PrintJob::Status string_to_status(const std::string& str) {
    if (str == "QUEUED") return FleetManagementSystem::PrintJob::Status::QUEUED;
    if (str == "PRINTING") return FleetManagementSystem::PrintJob::Status::PRINTING;
    if (str == "PAUSED") return FleetManagementSystem::PrintJob::Status::PAUSED;
    if (str == "COMPLETED") return FleetManagementSystem::PrintJob::Status::COMPLETED;
    if (str == "FAILED") return FleetManagementSystem::PrintJob::Status::FAILED;
    if (str == "CANCELLED") return FleetManagementSystem::PrintJob::Status::CANCELLED;
    if (str == "HOLD") return FleetManagementSystem::PrintJob::Status::HOLD;
    return FleetManagementSystem::PrintJob::Status::QUEUED;
}

std::string severity_to_string(FleetManagementSystem::MaintenanceAlert::Severity severity) {
    switch (severity) {
        case FleetManagementSystem::MaintenanceAlert::Severity::INFO: return "INFO";
        case FleetManagementSystem::MaintenanceAlert::Severity::WARNING: return "WARNING";
        case FleetManagementSystem::MaintenanceAlert::Severity::CRITICAL: return "CRITICAL";
        case FleetManagementSystem::MaintenanceAlert::Severity::EMERGENCY: return "EMERGENCY";
        default: return "INFO";
    }
}

FleetManagementSystem::MaintenanceAlert::Severity string_to_severity(const std::string& str) {
    if (str == "INFO") return FleetManagementSystem::MaintenanceAlert::Severity::INFO;
    if (str == "WARNING") return FleetManagementSystem::MaintenanceAlert::Severity::WARNING;
    if (str == "CRITICAL") return FleetManagementSystem::MaintenanceAlert::Severity::CRITICAL;
    if (str == "EMERGENCY") return FleetManagementSystem::MaintenanceAlert::Severity::EMERGENCY;
    return FleetManagementSystem::MaintenanceAlert::Severity::INFO;
}

} // namespace enterprise
} // namespace turbo_snail