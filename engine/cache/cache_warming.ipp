/**
 * @file cache_warming.ipp
 * @brief Implementation of cache warming and preloading system
 */

#pragma once

#include "cache_warming.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <thread>
#include <chrono>
#include <filesystem>
#include <fstream>

namespace turbo_snail {
namespace cache {

// TaskQueue implementation
void CacheWarmer::TaskQueue::push(const WarmUpTask& task) {
    std::lock_guard<std::mutex> lock(mutex_);
    queue_.push(task);
    task_map_[task.task_id] = task;
}

WarmUpTask CacheWarmer::TaskQueue::pop() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (queue_.empty()) {
        throw std::runtime_error("Task queue is empty");
    }
    WarmUpTask task = queue_.top();
    queue_.pop();
    task_map_.erase(task.task_id);
    return task;
}

bool CacheWarmer::TaskQueue::empty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.empty();
}

size_t CacheWarmer::TaskQueue::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size();
}

void CacheWarmer::TaskQueue::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    queue_ = std::priority_queue<WarmUpTask>();
    task_map_.clear();
}

std::vector<WarmUpTask> CacheWarmer::TaskQueue::get_tasks() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<WarmUpTask> tasks;
    for (const auto& [task_id, task] : task_map_) {
        tasks.push_back(task);
    }
    return tasks;
}

void CacheWarmer::TaskQueue::remove_task(const std::string& task_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    task_map_.erase(task_id);

    // Rebuild queue without the removed task
    std::priority_queue<WarmUpTask> new_queue;
    while (!queue_.empty()) {
        WarmUpTask task = queue_.top();
        queue_.pop();
        if (task.task_id != task_id) {
            new_queue.push(task);
        }
    }
    queue_ = std::move(new_queue);
}

// PatternAnalyzer implementation
void CacheWarmer::PatternAnalyzer::record_access(const CacheKey& key, CacheContentType content_type, double access_time_ms) {
    std::lock_guard<std::mutex> lock(mutex_);

    AccessRecord record{
        key, content_type, std::chrono::system_clock::now(), access_time_ms
    };

    access_history_.push_back(record);
    access_counts_[key]++;

    // Calculate temporal score based on recent access patterns
    auto now = std::chrono::system_clock::now();
    double recency_factor = std::chrono::duration<double>(now - record.access_time).count();
    temporal_scores_[key] += 1.0 / (1.0 + recency_factor);

    // Keep only recent history (last 1000 accesses)
    if (access_history_.size() > 1000) {
        access_history_.erase(access_history_.begin());
    }
}

std::vector<CacheKey> CacheWarmer::PatternAnalyzer::predict_frequent_accesses(size_t limit) const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<std::pair<CacheKey, size_t>> frequent_items;
    for (const auto& [key, count] : access_counts_) {
        frequent_items.emplace_back(key, count);
    }

    std::sort(frequent_items.begin(), frequent_items.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    std::vector<CacheKey> result;
    for (size_t i = 0; i < std::min(limit, frequent_items.size()); ++i) {
        result.push_back(frequent_items[i].first);
    }

    return result;
}

std::vector<CacheKey> CacheWarmer::PatternAnalyzer::predict_temporal_accesses(size_t limit) const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<std::pair<CacheKey, double>> temporal_items;
    for (const auto& [key, score] : temporal_scores_) {
        temporal_items.emplace_back(key, score);
    }

    std::sort(temporal_items.begin(), temporal_items.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    std::vector<CacheKey> result;
    for (size_t i = 0; i < std::min(limit, temporal_items.size()); ++i) {
        result.push_back(temporal_items[i].first);
    }

    return result;
}

double CacheWarmer::PatternAnalyzer::get_access_frequency(const CacheKey& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = access_counts_.find(key);
    return it != access_counts_.end() ? static_cast<double>(it->second) : 0.0;
}

double CacheWarmer::PatternAnalyzer::get_temporal_score(const CacheKey& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = temporal_scores_.find(key);
    return it != temporal_scores_.end() ? it->second : 0.0;
}

void CacheWarmer::PatternAnalyzer::cleanup_old_patterns() {
    std::lock_guard<std::mutex> lock(mutex_);

    auto now = std::chrono::system_clock::now();
    auto cutoff = now - std::chrono::hours(24); // Remove patterns older than 24 hours

    access_history_.erase(
        std::remove_if(access_history_.begin(), access_history_.end(),
                      [cutoff](const AccessRecord& record) {
                          return record.access_time < cutoff;
                      }),
        access_history_.end()
    );

    // Recalculate counts and scores
    access_counts_.clear();
    temporal_scores_.clear();

    for (const auto& record : access_history_) {
        access_counts_[record.key]++;
        double recency_factor = std::chrono::duration<double>(now - record.access_time).count();
        temporal_scores_[record.key] += 1.0 / (1.0 + recency_factor);
    }
}

// ResourceMonitor implementation
bool CacheWarmer::ResourceMonitor::is_system_idle() const {
    double cpu_usage = get_cpu_usage();
    double memory_usage = get_memory_usage();

    return cpu_usage < 30.0 && memory_usage < 70.0; // System is idle if CPU < 30% and memory < 70%
}

double CacheWarmer::ResourceMonitor::get_cpu_usage() const {
    // This is a simplified implementation
    // In a real implementation, you'd use platform-specific APIs
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration<double>(now - last_check_).count() < 1.0) {
        return cached_cpu_usage_;
    }

    // Simulate CPU usage measurement
    std::lock_guard<std::mutex> lock(mutex_);
    cached_cpu_usage_ = 20.0 + (rand() % 30); // Random value between 20-50%
    last_check_ = now;
    return cached_cpu_usage_;
}

double CacheWarmer::ResourceMonitor::get_memory_usage() const {
    // This is a simplified implementation
    // In a real implementation, you'd use platform-specific APIs
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration<double>(now - last_check_).count() < 1.0) {
        return cached_memory_usage_;
    }

    // Simulate memory usage measurement
    std::lock_guard<std::mutex> lock(mutex_);
    cached_memory_usage_ = 40.0 + (rand() % 20); // Random value between 40-60%
    last_check_ = now;
    return cached_memory_usage_;
}

double CacheWarmer::ResourceMonitor::get_disk_usage(const std::filesystem::path& path) const {
    try {
        auto space_info = std::filesystem::space(path);
        double used_percent = (1.0 - static_cast<double>(space_info.available) / space_info.capacity) * 100.0;
        return used_percent;
    } catch (const std::exception&) {
        return 50.0; // Default value if we can't check
    }
}

bool CacheWarmer::ResourceMonitor::can_start_warming_task() const {
    return is_system_idle() && get_memory_usage() < 80.0;
}

// CacheWarmer implementation
CacheWarmer::CacheWarmer(const WarmUpConfig& config)
    : config_(config),
      pattern_analyzer_(std::make_unique<PatternAnalyzer>()),
      resource_monitor_(std::make_unique<ResourceMonitor>()) {

    utils::Logger::instance().info("CacheWarmer initialized with strategy: {}",
                                   static_cast<int>(config_.strategy));
}

CacheWarmer::~CacheWarmer() {
    stop_warming();
}

void CacheWarmer::start_warming() {
    if (!warming_running_) {
        warming_running_ = true;
        warming_paused_ = false;

        // Start worker threads
        for (size_t i = 0; i < config_.max_concurrent_tasks; ++i) {
            worker_threads_.emplace_back(&CacheWarmer::worker_function, this, i);
        }

        // Start monitoring thread
        monitoring_thread_ = std::thread(&CacheWarmer::monitoring_function, this);

        // Start idle detection thread if enabled
        if (config_.enable_idle_warming) {
            idle_detection_thread_ = std::thread(&CacheWarmer::idle_detection_function, this);
        }

        // Perform startup warming if enabled
        if (config_.enable_startup_warming) {
            warm_up_cache_startup();
        }

        utils::Logger::instance().info("Cache warming started with {} worker threads",
                                       config_.max_concurrent_tasks);
    }
}

void CacheWarmer::stop_warming() {
    if (warming_running_) {
        warming_running_ = false;
        warming_paused_ = false;

        // Notify all threads
        task_condition_.notify_all();

        // Join worker threads
        for (auto& thread : worker_threads_) {
            if (thread.joinable()) {
                thread.join();
            }
        }

        // Join monitoring thread
        if (monitoring_thread_.joinable()) {
            monitoring_thread_.join();
        }

        // Join idle detection thread
        if (idle_detection_thread_.joinable()) {
            idle_detection_thread_.join();
        }

        utils::Logger::instance().info("Cache warming stopped");
    }
}

void CacheWarmer::schedule_warm_up_task(const WarmUpTask& task) {
    if (!warming_running_) {
        utils::Logger::instance().warn("Attempted to schedule task when warming is not running");
        return;
    }

    {
        std::lock_guard<std::mutex> lock(warming_mutex_);
        statistics_.total_tasks_created++;
        statistics_.tasks_by_priority[task.priority]++;
        statistics_.tasks_by_content_type[task.metadata.content_type]++;
    }

    task_queue_.push(task);
    task_condition_.notify_one();

    utils::Logger::instance().debug("Scheduled warm-up task: {}", task.description);
}

void CacheWarmer::cancel_warm_up_task(const std::string& task_id) {
    task_queue_.remove_task(task_id);
    utils::Logger::instance().debug("Cancelled warm-up task: {}", task_id);
}

void CacheWarmer::warm_up_cache_startup() {
    utils::Logger::instance().info("Starting startup cache warming");

    std::vector<WarmUpTask> startup_tasks;

    // Generate tasks based on strategy
    switch (config_.strategy) {
        case WarmingStrategy::PRELOAD_FREQUENT:
            startup_tasks = generate_frequent_access_tasks();
            break;
        case WarmingStrategy::PRELOAD_PREDICTIVE:
            startup_tasks = generate_predicted_access_tasks();
            break;
        case WarmingStrategy::PRELOAD_ADAPTIVE:
            startup_tasks = generate_frequent_access_tasks();
            auto predicted_tasks = generate_predicted_access_tasks();
            startup_tasks.insert(startup_tasks.end(), predicted_tasks.begin(), predicted_tasks.end());
            break;
        default:
            startup_tasks = generate_frequent_access_tasks();
            break;
    }

    // Schedule all startup tasks
    for (auto& task : startup_tasks) {
        task.priority = WarmingPriority::HIGH; // Startup tasks get high priority
        schedule_warm_up_task(task);
    }

    utils::Logger::instance().info("Scheduled {} startup warming tasks", startup_tasks.size());
}

void CacheWarmer::warm_up_frequent_items() {
    auto tasks = generate_frequent_access_tasks();
    for (const auto& task : tasks) {
        schedule_warm_up_task(task);
    }
}

void CacheWarmer::warm_up_predicted_items() {
    auto tasks = generate_predicted_access_tasks();
    for (const auto& task : tasks) {
        schedule_warm_up_task(task);
    }
}

void CacheWarmer::warm_up_content_type(CacheContentType content_type, size_t limit) {
    auto tasks = generate_content_type_tasks(content_type);
    for (size_t i = 0; i < std::min(limit, tasks.size()); ++i) {
        schedule_warm_up_task(tasks[i]);
    }
}

void CacheWarmer::set_config(const WarmUpConfig& config) {
    std::lock_guard<std::mutex> lock(warming_mutex_);
    config_ = config;
    utils::Logger::instance().info("Cache warming configuration updated");
}

WarmUpConfig CacheWarmer::get_config() const {
    std::lock_guard<std::mutex> lock(warming_mutex_);
    return config_;
}

void CacheWarmer::set_cache_manager(std::weak_ptr<CacheManager<std::vector<char>>> cache_manager) {
    cache_manager_ = cache_manager;
}

WarmUpStatistics CacheWarmer::get_statistics() const {
    std::lock_guard<std::mutex> lock(warming_mutex_);
    return statistics_;
}

void CacheWarmer::reset_statistics() {
    std::lock_guard<std::mutex> lock(warming_mutex_);
    statistics_ = WarmUpStatistics{};
    utils::Logger::instance().info("Cache warming statistics reset");
}

std::vector<WarmUpTask> CacheWarmer::get_pending_tasks() const {
    return task_queue_.get_tasks();
}

std::vector<WarmUpTask> CacheWarmer::get_completed_tasks() const {
    std::lock_guard<std::mutex> lock(warming_mutex_);
    std::vector<WarmUpTask> tasks;
    for (const auto& [task_id, task] : completed_tasks_) {
        tasks.push_back(task);
    }
    return tasks;
}

void CacheWarmer::optimize_warming_strategy() {
    auto stats = get_statistics();

    if (stats.success_rate() < 0.7) {
        // Low success rate, reduce concurrent tasks
        config_.max_concurrent_tasks = std::max(size_t(1), config_.max_concurrent_tasks / 2);
        utils::Logger::instance().info("Reduced concurrent tasks to {} due to low success rate",
                                       config_.max_concurrent_tasks);
    }

    if (stats.completion_rate() > 0.9 && stats.average_warming_time_ms < 1000.0) {
        // High success rate and fast execution, can be more aggressive
        config_.max_concurrent_tasks = std::min(size_t(8), config_.max_concurrent_tasks * 2);
        utils::Logger::instance().info("Increased concurrent tasks to {} due to good performance",
                                       config_.max_concurrent_tasks);
    }
}

void CacheWarmer::analyze_warming_effectiveness() {
    auto stats = get_statistics();

    double effectiveness = stats.completion_rate() * stats.success_rate();

    if (effectiveness > 0.8) {
        utils::Logger::instance().info("Cache warming is highly effective: {:.1f}%", effectiveness * 100);
    } else if (effectiveness > 0.5) {
        utils::Logger::instance().info("Cache warming is moderately effective: {:.1f}%", effectiveness * 100);
    } else {
        utils::Logger::instance().warn("Cache warming effectiveness is low: {:.1f}%", effectiveness * 100);
    }
}

void CacheWarmer::adjust_priorities_dynamically() {
    // This would implement dynamic priority adjustment based on recent access patterns
    // For now, we'll just log that it's being called
    utils::Logger::instance().debug("Adjusting task priorities dynamically");
}

void CacheWarmer::pause_warming() {
    warming_paused_ = true;
    utils::Logger::instance().info("Cache warming paused");
}

void CacheWarmer::resume_warming() {
    warming_paused_ = false;
    task_condition_.notify_all();
    utils::Logger::instance().info("Cache warming resumed");
}

void CacheWarmer::force_warm_up_task(const WarmUpTask& task) {
    // Execute task immediately in current thread
    execute_task(task);
}

void CacheWarmer::clear_pending_tasks() {
    task_queue_.clear();
    utils::Logger::instance().info("Cleared all pending warm-up tasks");
}

void CacheWarmer::worker_function(size_t worker_id) {
    utils::Logger::instance().info("Cache warming worker {} started", worker_id);

    while (warming_running_) {
        WarmUpTask task;

        {
            std::unique_lock<std::mutex> lock(warming_mutex_);

            // Wait for tasks or shutdown signal
            task_condition_.wait(lock, [this]() {
                return !warming_running_ || !task_queue_.empty() || warming_paused_;
            });

            if (!warming_running_ || warming_paused_) {
                continue;
            }

            if (!task_queue_.empty()) {
                task = task_queue_.pop();
                statistics_.tasks_in_progress++;
            }
        }

        if (task.task_id.empty()) {
            continue;
        }

        // Execute the task
        execute_task(task);
    }

    utils::Logger::instance().info("Cache warming worker {} stopped", worker_id);
}

void CacheWarmer::monitoring_function() {
    utils::Logger::instance().info("Cache warming monitoring started");

    while (warming_running_) {
        try {
            // Log current status
            auto stats = get_statistics();
            utils::Logger::instance().debug("Warming status: {}/{}/{} tasks completed/failed/pending",
                                           stats.tasks_completed, stats.tasks_failed, stats.tasks_pending);

            // Optimize strategy periodically
            static int optimization_counter = 0;
            if (++optimization_counter >= 10) { // Every 10 iterations
                optimize_warming_strategy();
                analyze_warming_effectiveness();
                optimization_counter = 0;
            }

            // Sleep for monitoring interval
            std::this_thread::sleep_for(config_.warming_interval);

        } catch (const std::exception& e) {
            utils::Logger::instance().error("Cache warming monitoring error: {}", e.what());
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    utils::Logger::instance().info("Cache warming monitoring stopped");
}

void CacheWarmer::idle_detection_function() {
    utils::Logger::instance().info("Cache warming idle detection started");

    while (warming_running_) {
        try {
            if (resource_monitor_->is_system_idle() && !warming_paused_) {
                // System is idle, schedule some background tasks
                auto background_tasks = generate_predicted_access_tasks();

                for (const auto& task : background_tasks) {
                    if (task.is_background && should_execute_task(task)) {
                        schedule_warm_up_task(task);
                        break; // Only schedule one background task at a time
                    }
                }
            }

            // Sleep for idle check interval
            std::this_thread::sleep_for(config_.idle_threshold);

        } catch (const std::exception& e) {
            utils::Logger::instance().error("Cache warming idle detection error: {}", e.what());
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    utils::Logger::instance().info("Cache warming idle detection stopped");
}

void CacheWarmer::execute_task(const WarmUpTask& task) {
    utils::PerformanceTimer timer("warm_up_task");
    timer.start();

    bool success = false;
    std::string error_message;

    try {
        if (!should_execute_task(task)) {
            utils::Logger::instance().debug("Skipping task {}: resource constraints", task.description);
            return;
        }

        wait_for_resources();

        utils::Logger::instance().info("Executing warm-up task: {}", task.description);

        // Execute the data generator
        auto result = task.data_generator();

        if (result.first == CacheResult::INSERTED || result.first == CacheResult::UPDATED) {
            success = true;
            utils::Logger::instance().info("Warm-up task completed successfully: {}", task.description);
        } else {
            error_message = "Data generation failed";
            utils::Logger::instance().warn("Warm-up task failed: {} - {}", task.description, error_message);
        }

    } catch (const std::exception& e) {
        success = false;
        error_message = e.what();
        utils::Logger::instance().error("Warm-up task exception: {} - {}", task.description, error_message);
    }

    timer.stop();
    handle_task_completion(task, success);
}

void CacheWarmer::handle_task_completion(const WarmUpTask& task, bool success) {
    std::lock_guard<std::mutex> lock(warming_mutex_);

    statistics_.tasks_in_progress--;

    if (success) {
        statistics_.tasks_completed++;
        completed_tasks_[task.task_id] = task;
    } else {
        statistics_.tasks_failed++;
        failed_tasks_[task.task_id] = task;
    }

    // Record the completion in pattern analyzer
    if (success) {
        pattern_analyzer_->record_access(task.key, task.metadata.content_type, task.estimated_time_ms);
    }

    utils::Logger::instance().debug("Warm-up task {} completed: {}", task.task_id, success ? "SUCCESS" : "FAILED");
}

void CacheWarmer::schedule_next_tasks() {
    // This would implement intelligent scheduling of next tasks based on current system state
    // For now, we'll keep it simple
}

double CacheWarmer::calculate_task_priority(const WarmUpTask& task) const {
    double priority_score = 0.0;

    // Base priority
    switch (task.priority) {
        case WarmingPriority::CRITICAL: priority_score += 100.0; break;
        case WarmingPriority::HIGH: priority_score += 75.0; break;
        case WarmingPriority::MEDIUM: priority_score += 50.0; break;
        case WarmingPriority::LOW: priority_score += 25.0; break;
    }

    // Content type priority
    auto content_it = config_.content_type_priorities.find(task.metadata.content_type);
    if (content_it != config_.content_type_priorities.end()) {
        priority_score += content_it->second * 30.0;
    }

    // Access frequency
    double frequency = pattern_analyzer_->get_access_frequency(task.key);
    priority_score += frequency * 10.0;

    // Temporal score
    double temporal_score = pattern_analyzer_->get_temporal_score(task.key);
    priority_score += temporal_score * 20.0;

    // Size penalty (smaller items get priority)
    priority_score += (100.0 - std::min(task.estimated_size_mb, 100.0)) * 0.1;

    return priority_score;
}

bool CacheWarmer::should_execute_task(const WarmUpTask& task) const {
    // Check if system resources are available
    if (!resource_monitor_->can_start_warming_task()) {
        return false;
    }

    // Check if estimated size fits within memory limits
    if (task.estimated_size_mb > config_.max_memory_usage_mb) {
        return false;
    }

    // Check if estimated time is reasonable
    if (task.estimated_time_ms > config_.max_warming_time_seconds * 1000.0) {
        return false;
    }

    return true;
}

void CacheWarmer::update_statistics(const WarmUpTask& task, bool success, double execution_time_ms) {
    std::lock_guard<std::mutex> lock(warming_mutex_);

    if (success) {
        statistics_.total_data_warmed_mb += task.estimated_size_mb;
        statistics_.total_warming_time_ms += execution_time_ms;
    }

    statistics_.average_warming_time_ms = statistics_.total_warming_time_ms / std::max(statistics_.tasks_completed, size_t(1));
}

std::vector<WarmUpTask> CacheWarmer::generate_frequent_access_tasks() const {
    // This is a placeholder implementation
    // In a real implementation, you'd query actual access patterns
    std::vector<WarmUpTask> tasks;

    // Generate some sample tasks for demonstration
    WarmUpTask sample_task;
    sample_task.task_id = "frequent_mesh_1";
    sample_task.key = "mesh_3d_benchy";
    sample_task.description = "Frequently accessed mesh: 3D Benchy";
    sample_task.priority = WarmingPriority::HIGH;
    sample_task.estimated_size_mb = 25.0;
    sample_task.estimated_time_ms = 500.0;
    sample_task.metadata.content_type = CacheContentType::MESH_DATA;
    sample_task.is_background = false;

    tasks.push_back(sample_task);
    return tasks;
}

std::vector<WarmUpTask> CacheWarmer::generate_predicted_access_tasks() const {
    // This is a placeholder implementation
    // In a real implementation, you'd use ML or pattern analysis
    std::vector<WarmUpTask> tasks;

    // Generate some sample tasks for demonstration
    WarmUpTask sample_task;
    sample_task.task_id = "predicted_slice_1";
    sample_task.key = "slice_calibration_cube";
    sample_task.description = "Predicted slice access: Calibration Cube";
    sample_task.priority = WarmingPriority::MEDIUM;
    sample_task.estimated_size_mb = 5.0;
    sample_task.estimated_time_ms = 200.0;
    sample_task.metadata.content_type = CacheContentType::SLICING_RESULTS;
    sample_task.is_background = true;

    tasks.push_back(sample_task);
    return tasks;
}

std::vector<WarmUpTask> CacheWarmer::generate_content_type_tasks(CacheContentType content_type) const {
    // This is a placeholder implementation
    std::vector<WarmUpTask> tasks;

    WarmUpTask sample_task;
    sample_task.task_id = "content_" + std::to_string(static_cast<int>(content_type)) + "_1";
    sample_task.key = "content_" + std::to_string(static_cast<int>(content_type));
    sample_task.description = "Content type task: " + std::to_string(static_cast<int>(content_type));
    sample_task.priority = WarmingPriority::MEDIUM;
    sample_task.estimated_size_mb = 10.0;
    sample_task.estimated_time_ms = 300.0;
    sample_task.metadata.content_type = content_type;
    sample_task.is_background = true;

    tasks.push_back(sample_task);
    return tasks;
}

bool CacheWarmer::check_resources_available(const WarmUpTask& task) const {
    return resource_monitor_->can_start_warming_task();
}

void CacheWarmer::wait_for_resources() {
    while (!resource_monitor_->can_start_warming_task()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void CacheWarmer::log_resource_usage() {
    double cpu_usage = resource_monitor_->get_cpu_usage();
    double memory_usage = resource_monitor_->get_memory_usage();

    utils::Logger::instance().debug("Resource usage: CPU {:.1f}%, Memory {:.1f}%",
                                   cpu_usage, memory_usage);
}

// Factory function implementation
std::unique_ptr<CacheWarmer> create_cache_warmer(const WarmUpConfig& config) {
    return std::make_unique<CacheWarmer>(config);
}

} // namespace cache
} // namespace turbo_snail