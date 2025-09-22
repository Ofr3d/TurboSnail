#pragma once

#include <chrono>
#include <string>
#include <unordered_map>
#include <vector>
#include <mutex>

namespace turbo_snail::utils {

class PerformanceTimer {
public:
    using Clock = std::chrono::high_resolution_clock;
    using TimePoint = Clock::time_point;
    using Duration = std::chrono::duration<double, std::milli>;
    
    // Start timing an operation
    void start(const std::string& name) {
        std::lock_guard<std::mutex> lock(mutex_);
        start_times_[name] = Clock::now();
    }
    
    // End timing an operation and return duration in milliseconds
    double end(const std::string& name) {
        auto end_time = Clock::now();
        
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = start_times_.find(name);
        if (it == start_times_.end()) {
            return -1.0; // Timer not found
        }
        
        Duration duration = end_time - it->second;
        double ms = duration.count();
        
        // Store result
        results_[name].push_back(ms);
        
        // Remove from active timers
        start_times_.erase(it);
        
        return ms;
    }
    
    // Get average time for an operation
    double get_average(const std::string& name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = results_.find(name);
        if (it == results_.end() || it->second.empty()) {
            return -1.0;
        }
        
        double sum = 0.0;
        for (double time : it->second) {
            sum += time;
        }
        return sum / it->second.size();
    }
    
    // Get total time for an operation
    double get_total(const std::string& name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = results_.find(name);
        if (it == results_.end()) {
            return -1.0;
        }
        
        double sum = 0.0;
        for (double time : it->second) {
            sum += time;
        }
        return sum;
    }
    
    // Get number of measurements
    size_t get_count(const std::string& name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = results_.find(name);
        if (it == results_.end()) {
            return 0;
        }
        return it->second.size();
    }
    
    // Clear all results
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        results_.clear();
        start_times_.clear();
    }
    
    // Get all operation names
    std::vector<std::string> get_operation_names() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::string> names;
        for (const auto& pair : results_) {
            names.push_back(pair.first);
        }
        return names;
    }
    
private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, TimePoint> start_times_;
    std::unordered_map<std::string, std::vector<double>> results_;
};

// RAII timer class for automatic timing
class ScopedTimer {
public:
    ScopedTimer(PerformanceTimer& timer, const std::string& name)
        : timer_(timer), name_(name) {
        timer_.start(name_);
    }
    
    ~ScopedTimer() {
        timer_.end(name_);
    }
    
private:
    PerformanceTimer& timer_;
    std::string name_;
};

// Macro for easy scoped timing
#define TURBO_TIME_SCOPE(timer, name) \
    turbo_snail::utils::ScopedTimer _scoped_timer(timer, name)

} // namespace turbo_snail::utils