/**
 * @file thread_safety_validation.hpp
 * @brief Thread safety validation system for TurboSnail
 *
 * This module provides comprehensive thread safety validation including:
 * - Race condition detection
 * - Deadlock detection
 * - Atomic operation validation
 * - Concurrent access pattern analysis
 * - Thread synchronization verification
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <map>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <unordered_map>

namespace turbo_snail {
namespace qa {

/**
 * @struct ThreadSafetyViolation
 * @brief Thread safety violation information
 */
struct ThreadSafetyViolation {
    std::string violation_type;
    std::string resource_name;
    std::string thread_id_1;
    std::string thread_id_2;
    std::string location;
    std::string description;
    std::string severity;
    std::chrono::system_clock::time_point timestamp;
    
    ThreadSafetyViolation() : violation_type("Unknown"), severity("Medium") {}
};

/**
 * @struct MutexTrackingInfo
 * @brief Mutex tracking information
 */
struct MutexTrackingInfo {
    std::string mutex_name;
    std::string owner_thread;
    std::chrono::system_clock::time_point lock_time;
    size_t lock_count;
    std::vector<std::string> waiting_threads;
    
    MutexTrackingInfo() : lock_count(0) {}
};

/**
 * @struct ThreadSafetyReport
 * @brief Thread safety validation results
 */
struct ThreadSafetyReport {
    bool thread_safe;
    std::vector<ThreadSafetyViolation> violations;
    std::map<std::string, size_t> violations_by_type;
    std::map<std::string, size_t> violations_by_thread;
    
    ThreadSafetyReport() : thread_safe(true) {}
};

/**
 * @class ThreadSafetyValidator
 * @brief Comprehensive thread safety validation system
 */
class ThreadSafetyValidator {
public:
    ThreadSafetyValidator();
    ~ThreadSafetyValidator();
    
    // Thread safety monitoring
    void monitor_mutex_lock(const std::string& mutex_name, const std::string& thread_id);
    void monitor_mutex_unlock(const std::string& mutex_name, const std::string& thread_id);
    void monitor_shared_resource_access(const std::string& resource_name, const std::string& thread_id, bool is_write);
    void monitor_atomic_operation(const std::string& operation, const std::string& thread_id);
    
    // Validation
    ThreadSafetyReport validate_thread_safety();
    bool has_race_conditions() const;
    bool has_deadlocks() const;
    bool has_data_races() const;
    std::vector<ThreadSafetyViolation> get_critical_violations() const;
    
    // Deadlock detection
    bool detect_deadlocks();
    std::vector<std::vector<std::string>> find_deadlock_cycles();
    bool is_potential_deadlock(const std::string& mutex1, const std::string& mutex2);
    
    // Race condition detection
    bool detect_race_conditions();
    std::vector<ThreadSafetyViolation> find_race_conditions();
    bool is_unsafe_concurrent_access(const std::string& resource, const std::string& thread1, const std::string& thread2);
    
    // Concurrent testing
    void run_concurrent_test(std::function<void()> test_func, size_t thread_count, size_t iterations);
    void run_stress_test(std::function<void()> test_func, size_t duration_seconds);
    void run_contention_test(std::function<void()> test_func, size_t thread_count);
    
    // Reporting
    std::string generate_thread_safety_report() const;
    std::string generate_deadlock_report() const;
    std::string generate_race_condition_report() const;
    bool save_thread_safety_report(const std::string& filename) const;
    
    // Configuration
    void enable_detailed_tracking(bool enable);
    void set_violation_threshold(const std::string& violation_type, size_t threshold);
    void enable_deadlock_detection(bool enable);
    void enable_race_condition_detection(bool enable);
    
private:
    std::mutex tracking_mutex_;
    std::unordered_map<std::string, MutexTrackingInfo> mutex_tracking_;
    std::unordered_map<std::string, std::vector<std::string>> resource_access_patterns_;
    std::vector<ThreadSafetyViolation> violations_;
    
    bool detailed_tracking_enabled_;
    bool deadlock_detection_enabled_;
    bool race_condition_detection_enabled_;
    std::map<std::string, size_t> violation_thresholds_;
    
    // Thread safety validation methods
    void validate_mutex_usage();
    void validate_shared_resource_access();
    void validate_atomic_operations();
    void validate_thread_synchronization();
    
    // Deadlock detection algorithms
    bool build_dependency_graph(std::map<std::string, std::vector<std::string>>& graph);
    bool has_cycle(const std::map<std::string, std::vector<std::string>>& graph);
    std::vector<std::vector<std::string>> find_cycles(const std::map<std::string, std::vector<std::string>>& graph);
    
    // Race condition detection algorithms
    bool detect_data_race(const std::string& resource, const std::vector<std::string>& access_pattern);
    bool detect_unsafe_concurrent_modification(const std::string& resource);
    bool detect_lost_update(const std::string& resource);
    
    // Concurrent test execution
    void execute_concurrent_operations(std::function<void()> test_func, size_t thread_count, size_t iterations);
    void execute_stress_test(std::function<void()> test_func, size_t duration_seconds);
    void execute_contention_test(std::function<void()> test_func, size_t thread_count);
    
    // Utility methods
    void log_thread_safety_event(const std::string& event);
    void record_violation(const ThreadSafetyViolation& violation);
    std::string get_current_thread_id() const;
    bool is_critical_violation(const ThreadSafetyViolation& violation) const;
    std::string generate_thread_id() const;
};

/**
 * @brief Thread-safe wrapper for validation
 */
template<typename T>
class ThreadSafeWrapper {
public:
    ThreadSafeWrapper(T value, ThreadSafetyValidator* validator, const std::string& name)
        : value_(value), validator_(validator), name_(name) {}
    
    T get() {
        if (validator_) {
            validator_->monitor_shared_resource_access(name_, validator_->get_current_thread_id(), false);
        }
        return value_;
    }
    
    void set(T value) {
        if (validator_) {
            validator_->monitor_shared_resource_access(name_, validator_->get_current_thread_id(), true);
        }
        value_ = value;
    }
    
private:
    T value_;
    ThreadSafetyValidator* validator_;
    std::string name_;
};

/**
 * @brief Factory function to create thread safety validator
 */
std::unique_ptr<ThreadSafetyValidator> create_thread_safety_validator();

} // namespace qa
} // namespace turbo_snail