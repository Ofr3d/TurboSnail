/**
 * @file performance_profiler.cpp
 * @brief Implementation of performance profiling system
 */

#include "performance_profiler.hpp"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <thread>
#include <filesystem>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace performance {

// PerformanceProfiler Implementation
PerformanceProfiler& PerformanceProfiler::instance() {
    static PerformanceProfiler instance;
    return instance;
}

PerformanceProfiler::PerformanceProfiler() = default;
PerformanceProfiler::~PerformanceProfiler() {
    if (profiling_active_) {
        stop_profiling();
    }
}

void PerformanceProfiler::start_profiling() {
    if (!enabled_) return;

    std::lock_guard<std::mutex> lock(memory_mutex_);
    profiling_active_ = true;
    session_start_time_ = std::chrono::high_resolution_clock::now();

    // Reset counters
    total_allocated_.store(0);
    total_freed_.store(0);
    current_memory_usage_.store(0);
    peak_memory_usage_.store(0);

    // Clear old data
    memory_events_.clear();
    operation_metrics_.clear();
    cache_stats_.clear();
    pool_stats_.clear();

    std::cout << "[PROFILER] Profiling session started" << std::endl;
}

void PerformanceProfiler::stop_profiling() {
    if (!profiling_active_) return;

    profiling_active_ = false;

    auto session_end_time = std::chrono::high_resolution_clock::now();
    auto session_duration = std::chrono::duration_cast<std::chrono::milliseconds>(
        session_end_time - session_start_time_);

    generate_performance_report();

    std::cout << "[PROFILER] Profiling session ended. Duration: "
              << session_duration.count() << "ms" << std::endl;
}

void PerformanceProfiler::track_allocation(const MemoryEvent& event) {
    if (!enabled_ || !profiling_active_) return;

    std::lock_guard<std::mutex> lock(memory_mutex_);
    memory_events_.push_back(event);

    if (event.type == MemoryEvent::Type::ALLOCATE ||
        event.type == MemoryEvent::Type::POOL_ALLOCATE) {
        total_allocated_.fetch_add(event.size);
        current_memory_usage_.fetch_add(event.size);
        update_peak_memory();
    } else if (event.type == MemoryEvent::Type::DEALLOCATE ||
               event.type == MemoryEvent::Type::POOL_DEALLOCATE) {
        total_freed_.fetch_add(event.size);
        current_memory_usage_.fetch_sub(event.size);
    }

    // Cleanup old events periodically
    if (memory_events_.size() > 100000) {
        cleanup_old_events();
    }
}

void PerformanceProfiler::begin_operation(const std::string& operation_name) {
    if (!enabled_ || !profiling_active_) return;

    std::lock_guard<std::mutex> lock(operations_mutex_);
    operation_start_times_[operation_name] = std::chrono::high_resolution_clock::now();
}

void PerformanceProfiler::end_operation(const std::string& operation_name) {
    if (!enabled_ || !profiling_active_) return;

    auto end_time = std::chrono::high_resolution_clock::now();

    std::lock_guard<std::mutex> lock(operations_mutex_);
    auto it = operation_start_times_.find(operation_name);
    if (it != operation_start_times_.end()) {
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
            end_time - it->second);

        double duration_ms = duration.count() / 1000.0;

        auto& metrics = operation_metrics_[operation_name];
        metrics.operation_name = operation_name;
        metrics.duration_ms += duration_ms;
        metrics.operations_count++;

        if (metrics.operations_count == 1) {
            metrics.duration_ms = duration_ms;
        } else {
            // Update average
            metrics.duration_ms = (metrics.duration_ms * (metrics.operations_count - 1) + duration_ms) / metrics.operations_count;
        }

        operation_start_times_.erase(it);
    }
}

void PerformanceProfiler::record_cache_event(const std::string& cache_name, bool hit) {
    if (!enabled_ || !profiling_active_) return;

    std::lock_guard<std::mutex> lock(cache_mutex_);
    auto& stats = cache_stats_[cache_name];
    if (hit) {
        stats.hits++;
    } else {
        stats.misses++;
    }
}

void PerformanceProfiler::update_pool_stats(const std::string& pool_name, const PoolStats& stats) {
    if (!enabled_ || !profiling_active_) return;

    std::lock_guard<std::mutex> lock(pool_mutex_);
    pool_stats_[pool_name] = stats;
}

PerformanceProfiler::MemorySummary PerformanceProfiler::get_memory_summary() const {
    MemorySummary summary;

    summary.total_allocated = total_allocated_.load();
    summary.total_freed = total_freed_.load();
    summary.current_usage = current_memory_usage_.load();
    summary.peak_usage = peak_memory_usage_.load();

    std::lock_guard<std::mutex> lock(memory_mutex_);
    summary.allocation_count = std::count_if(memory_events_.begin(), memory_events_.end(),
        [](const MemoryEvent& e) {
            return e.type == MemoryEvent::Type::ALLOCATE ||
                   e.type == MemoryEvent::Type::POOL_ALLOCATE;
        });
    summary.deallocation_count = std::count_if(memory_events_.begin(), memory_events_.end(),
        [](const MemoryEvent& e) {
            return e.type == MemoryEvent::Type::DEALLOCATE ||
                   e.type == MemoryEvent::Type::POOL_DEALLOCATE;
        });

    if (summary.allocation_count > 0) {
        summary.average_allocation_size = static_cast<double>(summary.total_allocated) / summary.allocation_count;
    }

    std::lock_guard<std::mutex> pool_lock(pool_mutex_);
    summary.active_pools = pool_stats_.size();
    for (const auto& [name, stats] : pool_stats_) {
        summary.total_pool_memory += stats.total_memory_bytes;
    }

    return summary;
}

OperationMetrics PerformanceProfiler::get_operation_metrics(const std::string& operation_name) const {
    std::lock_guard<std::mutex> lock(operations_mutex_);
    auto it = operation_metrics_.find(operation_name);
    if (it != operation_metrics_.end()) {
        return it->second;
    }
    return OperationMetrics{operation_name};
}

std::vector<OperationMetrics> PerformanceProfiler::get_bottlenecks(size_t limit) const {
    std::lock_guard<std::mutex> lock(operations_mutex_);
    std::vector<OperationMetrics> metrics;

    for (const auto& [name, op_metrics] : operation_metrics_) {
        metrics.push_back(op_metrics);
    }

    std::sort(metrics.begin(), metrics.end(),
        [](const OperationMetrics& a, const OperationMetrics& b) {
            return a.duration_ms > b.duration_ms;
        });

    if (metrics.size() > limit) {
        metrics.resize(limit);
    }

    return metrics;
}

void PerformanceProfiler::export_profile_data(const std::string& filename) const {
    json profile_data;

    // Memory summary
    auto mem_summary = get_memory_summary();
    profile_data["memory_summary"] = {
        {"total_allocated_bytes", mem_summary.total_allocated},
        {"current_usage_bytes", mem_summary.current_usage},
        {"peak_usage_bytes", mem_summary.peak_usage},
        {"allocation_count", mem_summary.allocation_count},
        {"average_allocation_size", mem_summary.average_allocation_size},
        {"active_pools", mem_summary.active_pools}
    };

    // Operation metrics
    json operations_json = json::array();
    {
        std::lock_guard<std::mutex> lock(operations_mutex_);
        for (const auto& [name, metrics] : operation_metrics_) {
            operations_json.push_back({
                {"operation_name", metrics.operation_name},
                {"duration_ms", metrics.duration_ms},
                {"operations_count", metrics.operations_count},
                {"memory_allocated", metrics.memory_allocated},
                {"cache_hits", metrics.cache_hits},
                {"cache_misses", metrics.cache_misses}
            });
        }
    }
    profile_data["operations"] = operations_json;

    // Cache statistics
    json cache_json = json::array();
    {
        std::lock_guard<std::mutex> lock(cache_mutex_);
        for (const auto& [name, stats] : cache_stats_) {
            cache_json.push_back({
                {"cache_name", name},
                {"hits", stats.hits},
                {"misses", stats.misses},
                {"hit_rate", stats.hit_rate()}
            });
        }
    }
    profile_data["cache_stats"] = cache_json;

    // Write to file
    std::ofstream file(filename);
    if (file.is_open()) {
        file << profile_data.dump(2);
        file.close();
        std::cout << "[PROFILER] Profile data exported to " << filename << std::endl;
    }
}

void PerformanceProfiler::analyze_memory_patterns() {
    std::lock_guard<std::mutex> lock(memory_mutex_);

    // Analyze allocation patterns
    std::unordered_map<std::string, size_t> site_allocations;
    std::unordered_map<size_t, size_t> size_frequency;

    for (const auto& event : memory_events_) {
        if (event.type == MemoryEvent::Type::ALLOCATE) {
            site_allocations[event.allocation_site]++;
            size_frequency[event.size]++;
        }
    }

    // Find most frequent allocation sites
    std::vector<std::pair<std::string, size_t>> sorted_sites(site_allocations.begin(), site_allocations.end());
    std::sort(sorted_sites.begin(), sorted_sites.end(),
        [](const auto& a, const auto& b) { return a.second > b.second; });

    std::cout << "[PROFILER] Top allocation sites:" << std::endl;
    for (size_t i = 0; i < std::min(size_t(5), sorted_sites.size()); ++i) {
        std::cout << "  " << sorted_sites[i].first << ": " << sorted_sites[i].second << " allocations" << std::endl;
    }
}

void PerformanceProfiler::detect_memory_leaks() {
    std::lock_guard<std::mutex> lock(memory_mutex_);

    std::unordered_map<void*, MemoryEvent> active_allocations;

    for (const auto& event : memory_events_) {
        if (event.type == MemoryEvent::Type::ALLOCATE) {
            active_allocations[event.pointer] = event;
        } else if (event.type == MemoryEvent::Type::DEALLOCATE) {
            active_allocations.erase(event.pointer);
        }
    }

    if (!active_allocations.empty()) {
        std::cout << "[PROFILER] Potential memory leaks detected: " << active_allocations.size() << " allocations" << std::endl;
        for (const auto& [ptr, event] : active_allocations) {
            std::cout << "  Leaked " << event.size << " bytes at " << event.allocation_site << std::endl;
        }
    }
}

void PerformanceProfiler::identify_fragmentation() {
    std::lock_guard<std::mutex> lock(pool_mutex_);

    for (const auto& [name, stats] : pool_stats_) {
        if (stats.fragmentation_ratio > 0.3) { // 30% fragmentation threshold
            std::cout << "[PROFILER] High fragmentation in pool '" << name << "': "
                      << (stats.fragmentation_ratio * 100) << "%" << std::endl;
        }
    }
}

void PerformanceProfiler::generate_performance_report() {
    std::cout << "\n=== PERFORMANCE REPORT ===" << std::endl;

    // Memory summary
    auto mem_summary = get_memory_summary();
    std::cout << "Memory Usage:" << std::endl;
    std::cout << "  Total Allocated: " << (mem_summary.total_allocated / 1024 / 1024) << " MB" << std::endl;
    std::cout << "  Current Usage: " << (mem_summary.current_usage / 1024 / 1024) << " MB" << std::endl;
    std::cout << "  Peak Usage: " << (mem_summary.peak_usage / 1024 / 1024) << " MB" << std::endl;
    std::cout << "  Allocations: " << mem_summary.allocation_count << std::endl;
    std::cout << "  Average Size: " << mem_summary.average_allocation_size << " bytes" << std::endl;

    // Top operations
    auto bottlenecks = get_bottlenecks(5);
    std::cout << "\nTop Operations by Duration:" << std::endl;
    for (const auto& metrics : bottlenecks) {
        std::cout << "  " << metrics.operation_name << ": " << metrics.duration_ms << " ms ("
                  << metrics.operations_count << " calls)" << std::endl;
    }

    // Cache performance
    std::cout << "\nCache Performance:" << std::endl;
    std::lock_guard<std::mutex> lock(cache_mutex_);
    for (const auto& [name, stats] : cache_stats_) {
        std::cout << "  " << name << ": " << stats.hits << " hits, " << stats.misses << " misses ("
                  << (stats.hit_rate() * 100) << "% hit rate)" << std::endl;
    }

    // Analyze patterns
    analyze_memory_patterns();
    detect_memory_leaks();
    identify_fragmentation();

    std::cout << "============================" << std::endl;
}

std::string PerformanceProfiler::get_allocation_site_info() const {
    // This would typically use stack walking or source location tracking
    // For now, return a placeholder
    return "unknown";
}

void PerformanceProfiler::cleanup_old_events() {
    if (memory_events_.size() > 50000) {
        // Keep only recent events (last 50000)
        memory_events_.erase(memory_events_.begin(), memory_events_.begin() + memory_events_.size() - 50000);
    }
}

void PerformanceProfiler::update_peak_memory() {
    size_t current = current_memory_usage_.load();
    size_t peak = peak_memory_usage_.load();
    while (current > peak && !peak_memory_usage_.compare_exchange_weak(peak, current)) {
        current = current_memory_usage_.load();
    }
}

// ScopedOperationTimer Implementation
ScopedOperationTimer::ScopedOperationTimer(const std::string& operation_name)
    : operation_name_(operation_name) {
    start_time_ = std::chrono::high_resolution_clock::now();
    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        profiler.begin_operation(operation_name);
    }
}

ScopedOperationTimer::~ScopedOperationTimer() {
    auto end_time = std::chrono::high_resolution_clock::now();
    auto& profiler = PerformanceProfiler::instance();
    if (profiler.is_enabled()) {
        profiler.end_operation(operation_name_);
    }
}

// MemoryTracker Implementation
std::unordered_map<void*, MemoryEvent> MemoryTracker::active_allocations_;
std::mutex MemoryTracker::allocation_mutex_;

void* MemoryTracker::track_allocation(size_t size, const std::string& pool_name) {
    void* ptr = std::malloc(size);
    if (ptr) {
        std::lock_guard<std::mutex> lock(allocation_mutex_);
        MemoryEvent event;
        event.type = MemoryEvent::Type::ALLOCATE;
        event.size = size;
        event.pointer = ptr;
        event.pool_name = pool_name;
        event.timestamp = std::chrono::high_resolution_clock::now();
        event.thread_id = std::this_thread::get_id();

        active_allocations_[ptr] = event;

        auto& profiler = PerformanceProfiler::instance();
        if (profiler.is_enabled()) {
            profiler.track_allocation(event);
        }
    }
    return ptr;
}

void MemoryTracker::track_deallocation(void* ptr, const std::string& pool_name) {
    if (ptr) {
        std::lock_guard<std::mutex> lock(allocation_mutex_);
        auto it = active_allocations_.find(ptr);
        if (it != active_allocations_.end()) {
            MemoryEvent event;
            event.type = MemoryEvent::Type::DEALLOCATE;
            event.size = it->second.size;
            event.pointer = ptr;
            event.pool_name = pool_name;
            event.timestamp = std::chrono::high_resolution_clock::now();
            event.thread_id = std::this_thread::get_id();

            active_allocations_.erase(it);

            auto& profiler = PerformanceProfiler::instance();
            if (profiler.is_enabled()) {
                profiler.track_allocation(event);
            }
        }
        std::free(ptr);
    }
}

void* MemoryTracker::track_reallocation(void* ptr, size_t new_size, const std::string& pool_name) {
    if (ptr) {
        track_deallocation(ptr, pool_name);
    }
    return track_allocation(new_size, pool_name);
}

// MemoryLeakDetector Implementation
bool MemoryLeakDetector::leak_detection_enabled_ = false;
size_t MemoryLeakDetector::leak_threshold_ = 1024 * 1024; // 1MB default

void MemoryLeakDetector::enable_leak_detection() {
    leak_detection_enabled_ = true;
    std::cout << "[LEAK_DETECTOR] Memory leak detection enabled" << std::endl;
}

void MemoryLeakDetector::disable_leak_detection() {
    leak_detection_enabled_ = false;
    std::cout << "[LEAK_DETECTOR] Memory leak detection disabled" << std::endl;
}

void MemoryLeakDetector::dump_leak_report() {
    if (!leak_detection_enabled_) return;

    auto& profiler = PerformanceProfiler::instance();
    auto mem_summary = profiler.get_memory_summary();

    if (mem_summary.current_usage > leak_threshold_) {
        std::cout << "[LEAK_DETECTOR] Memory leak detected: "
                  << (mem_summary.current_usage / 1024 / 1024) << " MB allocated but not freed" << std::endl;
    }
}

void MemoryLeakDetector::set_leak_threshold(size_t threshold_bytes) {
    leak_threshold_ = threshold_bytes;
}

// PerformanceRegressionDetector Implementation
std::unordered_map<std::string, PerformanceRegressionDetector::BaselineMetrics>
    PerformanceRegressionDetector::baselines_;
double PerformanceRegressionDetector::regression_threshold_ = 0.15; // 15% default
std::mutex PerformanceRegressionDetector::baselines_mutex_;

void PerformanceRegressionDetector::record_baseline(const std::string& operation_name,
                                                   const OperationMetrics& metrics) {
    std::lock_guard<std::mutex> lock(baselines_mutex_);

    auto& baseline = baselines_[operation_name];
    baseline.operation_name = operation_name;
    baseline.baseline_time = std::chrono::system_clock::now();

    if (baseline.sample_count == 0) {
        baseline.average_duration_ms = metrics.duration_ms;
        baseline.standard_deviation_ms = 0.0;
    } else {
        // Update running average and standard deviation
        double new_avg = (baseline.average_duration_ms * baseline.sample_count + metrics.duration_ms) /
                        (baseline.sample_count + 1);
        baseline.standard_deviation_ms = std::sqrt(
            (baseline.standard_deviation_ms * baseline.standard_deviation_ms * baseline.sample_count +
             std::pow(metrics.duration_ms - baseline.average_duration_ms, 2)) / (baseline.sample_count + 1));
        baseline.average_duration_ms = new_avg;
    }

    baseline.sample_count++;
}

bool PerformanceRegressionDetector::check_regression(const std::string& operation_name,
                                                      const OperationMetrics& current_metrics) {
    std::lock_guard<std::mutex> lock(baselines_mutex_);
    auto it = baselines_.find(operation_name);
    if (it == baselines_.end()) {
        return false; // No baseline to compare against
    }

    const auto& baseline = it->second;
    double percent_increase = (current_metrics.duration_ms - baseline.average_duration_ms) /
                            baseline.average_duration_ms;

    return percent_increase > regression_threshold_;
}

void PerformanceRegressionDetector::set_regression_threshold(double threshold_percent) {
    regression_threshold_ = threshold_percent;
}

std::vector<std::string> PerformanceRegressionDetector::get_regressed_operations() {
    std::lock_guard<std::mutex> lock(baselines_mutex_);
    std::vector<std::string> regressed;

    for (const auto& [name, baseline] : baselines_) {
        auto current_metrics = PerformanceProfiler::instance().get_operation_metrics(name);
        if (check_regression(name, current_metrics)) {
            regressed.push_back(name);
        }
    }

    return regressed;
}

} // namespace performance
} // namespace turbo_snail