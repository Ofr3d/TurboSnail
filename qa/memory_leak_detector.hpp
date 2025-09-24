/**
 * @file memory_leak_detector.hpp
 * @brief Advanced memory leak detection and analysis system
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <atomic>
#include <mutex>
#include <fstream>
#include <sstream>

namespace turbo_snail {
namespace qa {

/**
 * @brief Memory allocation record
 */
struct MemoryAllocation {
    void* address;
    size_t size;
    std::string allocation_type;
    std::string file_name;
    int line_number;
    std::string function_name;
    std::thread::id thread_id;
    std::chrono::steady_clock::time_point timestamp;
    std::string stack_trace;
    std::unordered_map<std::string, std::string> tags;
    bool freed;
    std::chrono::steady_clock::time_point freed_time;
};

/**
 * @brief Memory operation types
 */
enum class MemoryOperationType {
    ALLOCATION,      // Memory allocation
    DEALLOCATION,    // Memory deallocation
    REALLOCATION,    // Memory reallocation
    ACCESS,          // Memory access
    LEAK_DETECTED,   // Memory leak detected
    BUFFER_OVERFLOW, // Buffer overflow detected
    INVALID_ACCESS   // Invalid memory access detected
};

/**
 * @brief Memory operation event
 */
struct MemoryOperation {
    MemoryOperationType type;
    void* address;
    size_t size;
    std::string operation;
    std::string file_name;
    int line_number;
    std::string function_name;
    std::thread::id thread_id;
    std::chrono::steady_clock::time_point timestamp;
    std::string stack_trace;
    bool success;
    std::string error_message;
};

/**
 * @brief Memory leak analysis result
 */
struct MemoryLeakAnalysis {
    std::string analysis_id;
    std::chrono::steady_clock::time_point analysis_time;
    bool has_leaks;
    size_t total_leaked_bytes;
    size_t total_leaked_allocations;
    double leak_percentage;

    // Leak details
    std::vector<MemoryAllocation> detected_leaks;
    std::unordered_map<std::string, size_t> leaks_by_file;
    std::unordered_map<std::string, size_t> leaks_by_function;
    std::unordered_map<std::thread::id, size_t> leaks_by_thread;

    // Memory pool analysis
    size_t pool_allocated_bytes;
    size_t pool_freed_bytes;
    size_t pool_leaked_bytes;
    double pool_efficiency;

    // Recommendations
    std::vector<std::string> recommendations;
    std::vector<std::string> critical_issues;

    // Performance impact
    double performance_impact_score;
    std::string severity_level;
};

/**
 * @brief Memory pool statistics
 */
struct MemoryPoolStats {
    std::string pool_name;
    size_t total_allocated;
    size_t total_freed;
    size_t current_usage;
    size_t peak_usage;
    size_t allocation_count;
    size_t deallocation_count;
    double fragmentation_ratio;
    double efficiency_score;
    std::chrono::steady_clock::time_point last_activity;
};

/**
 * @brief Memory leak detector interface
 */
class MemoryLeakDetector {
public:
    virtual ~MemoryLeakDetector() = default;

    // Detection control
    virtual bool start_detection() = 0;
    virtual bool stop_detection() = 0;
    virtual bool is_detecting() const = 0;

    // Allocation tracking
    virtual void track_allocation(void* ptr, size_t size, const char* file, int line,
                                 const char* function, const std::string& type = "unknown") = 0;
    virtual void track_deallocation(void* ptr, const char* file, int line,
                                   const char* function) = 0;
    virtual void track_reallocation(void* old_ptr, void* new_ptr, size_t new_size,
                                   const char* file, int line, const char* function) = 0;

    // Analysis
    virtual MemoryLeakAnalysis analyze_leaks() = 0;
    virtual std::vector<MemoryAllocation> get_live_allocations() const = 0;
    virtual std::vector<MemoryAllocation> get_leaked_allocations() const = 0;

    // Memory pool monitoring
    virtual void register_memory_pool(const std::string& name, size_t size) = 0;
    virtual void update_pool_stats(const std::string& name, const MemoryPoolStats& stats) = 0;
    virtual MemoryPoolStats get_pool_stats(const std::string& name) const = 0;

    // Reporting
    virtual std::string generate_leak_report() const = 0;
    virtual bool export_leak_data(const std::string& filename) const = 0;
    virtual bool import_leak_data(const std::string& filename) = 0;

    // Configuration
    virtual void set_tracking_enabled(bool enabled) = 0;
    virtual void set_stack_trace_depth(int depth) = 0;
    virtual void set_allocation_threshold(size_t threshold_bytes) = 0;
    virtual void enable_memory_pool_monitoring(bool enabled) = 0;
};

/**
 * @brief Advanced memory leak detector implementation
 */
class AdvancedMemoryLeakDetector : public MemoryLeakDetector {
public:
    AdvancedMemoryLeakDetector(size_t max_allocations = 100000);
    ~AdvancedMemoryLeakDetector() override;

    // MemoryLeakDetector implementation
    bool start_detection() override;
    bool stop_detection() override;
    bool is_detecting() const override;

    void track_allocation(void* ptr, size_t size, const char* file, int line,
                         const char* function, const std::string& type = "unknown") override;
    void track_deallocation(void* ptr, const char* file, int line,
                           const char* function) override;
    void track_reallocation(void* old_ptr, void* new_ptr, size_t new_size,
                           const char* file, int line, const char* function) override;

    MemoryLeakAnalysis analyze_leaks() override;
    std::vector<MemoryAllocation> get_live_allocations() const override;
    std::vector<MemoryAllocation> get_leaked_allocations() const override;

    void register_memory_pool(const std::string& name, size_t size) override;
    void update_pool_stats(const std::string& name, const MemoryPoolStats& stats) override;
    MemoryPoolStats get_pool_stats(const std::string& name) const override;

    std::string generate_leak_report() const override;
    bool export_leak_data(const std::string& filename) const override;
    bool import_leak_data(const std::string& filename) override;

    void set_tracking_enabled(bool enabled) override;
    void set_stack_trace_depth(int depth) override;
    void set_allocation_threshold(size_t threshold_bytes) override;
    void enable_memory_pool_monitoring(bool enabled) override;

    // Advanced features
    void set_allocation_callback(std::function<void(const MemoryAllocation&)> callback);
    void set_leak_callback(std::function<void(const MemoryAllocation&)> callback);
    void enable_buffer_overflow_detection(bool enabled);
    std::vector<std::string> detect_buffer_overflows();
    std::vector<std::string> detect_memory_corruption();

    // Memory usage analysis
    size_t get_total_allocated_memory() const;
    size_t get_total_leaked_memory() const;
    size_t get_peak_memory_usage() const;
    std::unordered_map<std::string, size_t> get_memory_usage_by_type() const;

    // Pattern analysis
    std::vector<std::string> find_allocation_patterns();
    std::vector<std::string> find_leak_patterns();
    std::vector<std::string> identify_high_frequency_allocations();

private:
    // Implementation details
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Memory usage profiler
 */
class MemoryProfiler {
public:
    MemoryProfiler();
    ~MemoryProfiler();

    // Profiling control
    bool start_profiling();
    bool stop_profiling();
    bool is_profiling() const;

    // Memory snapshots
    struct MemorySnapshot {
        std::chrono::steady_clock::time_point timestamp;
        size_t total_memory_usage;
        size_t working_set_size;
        size_t private_memory;
        size_t shared_memory;
        size_t virtual_memory;
        size_t page_file_usage;
        size_t handle_count;
        size_t thread_count;
        size_t allocation_count;
        std::unordered_map<std::string, size_t> memory_by_type;
    };

    MemorySnapshot take_snapshot();
    std::vector<MemorySnapshot> get_snapshot_history() const;
    std::vector<MemorySnapshot> get_snapshots_in_range(
        std::chrono::steady_clock::time_point start,
        std::chrono::steady_clock::time_point end) const;

    // Analysis
    std::vector<std::string> analyze_memory_growth();
    std::vector<std::string> find_memory_spikes();
    std::vector<std::string> identify_memory_patterns();
    double calculate_memory_efficiency() const;

    // Reporting
    std::string generate_memory_profile_report() const;
    bool export_profile_data(const std::string& filename) const;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Memory stress testing
 */
class MemoryStressTester {
public:
    MemoryStressTester();
    ~MemoryStressTester();

    // Stress test configuration
    struct StressTestConfig {
        size_t max_memory_mb = 1024;        // Maximum memory to allocate
        size_t allocation_size = 1024;       // Size of each allocation
        size_t allocation_count = 1000;      // Number of allocations
        std::chrono::seconds duration{60};  // Test duration
        bool random_allocation_sizes = false;
        bool concurrent_access = true;
        int thread_count = 4;
    };

    // Test execution
    struct StressTestResult {
        bool success;
        std::string error_message;
        size_t total_allocated_mb;
        size_t peak_memory_usage_mb;
        double average_allocation_time_ms;
        double average_deallocation_time_ms;
        size_t failed_allocations;
        size_t failed_deallocations;
        std::vector<std::string> issues_detected;
    };

    StressTestResult run_stress_test(const StressTestConfig& config);
    StressTestResult run_memory_fragmentation_test(const StressTestConfig& config);
    StressTestResult run_concurrent_access_test(const StressTestConfig& config);

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

/**
 * @brief Smart pointers with leak detection
 */
template<typename T>
class LeakDetectingUniquePtr {
public:
    explicit LeakDetectingUniquePtr(T* ptr = nullptr, const char* file = "", int line = 0, const char* function = "")
        : ptr_(ptr), file_(file), line_(line), function_(function) {
        if (ptr_) {
            track_allocation();
        }
    }

    ~LeakDetectingUniquePtr() {
        if (ptr_) {
            track_deallocation();
            delete ptr_;
        }
    }

    // Move semantics
    LeakDetectingUniquePtr(LeakDetectingUniquePtr&& other) noexcept
        : ptr_(other.ptr_), file_(other.file_), line_(other.line_), function_(other.function_) {
        other.ptr_ = nullptr;
    }

    LeakDetectingUniquePtr& operator=(LeakDetectingUniquePtr&& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                track_deallocation();
                delete ptr_;
            }
            ptr_ = other.ptr_;
            file_ = other.file_;
            line_ = other.line_;
            function_ = other.function_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    // Disable copying
    LeakDetectingUniquePtr(const LeakDetectingUniquePtr&) = delete;
    LeakDetectingUniquePtr& operator=(const LeakDetectingUniquePtr&) = delete;

    // Pointer operations
    T& operator*() const { return *ptr_; }
    T* operator->() const { return ptr_; }
    T* get() const { return ptr_; }

    explicit operator bool() const { return ptr_ != nullptr; }

    void reset(T* ptr = nullptr) {
        if (ptr_ != ptr) {
            if (ptr_) {
                track_deallocation();
                delete ptr_;
            }
            ptr_ = ptr;
            if (ptr_) {
                track_allocation();
            }
        }
    }

    T* release() {
        T* temp = ptr_;
        ptr_ = nullptr;
        return temp;
    }

private:
    T* ptr_;
    const char* file_;
    int line_;
    const char* function_;

    void track_allocation() {
        if (auto detector = get_detector()) {
            detector->track_allocation(ptr_, sizeof(T), file_, line_, function_, "unique_ptr");
        }
    }

    void track_deallocation() {
        if (auto detector = get_detector()) {
            detector->track_deallocation(ptr_, file_, line_, function_);
        }
    }

    static AdvancedMemoryLeakDetector* get_detector();
};

/**
 * @brief Convenience macros for memory leak detection
 */
#define TURBOSNAIL_TRACK_ALLOCATION(ptr, size) \
    if (turbo_snail::qa::g_memory_detector) { \
        turbo_snail::qa::g_memory_detector->track_allocation(ptr, size, __FILE__, __LINE__, __FUNCTION__); \
    }

#define TURBOSNAIL_TRACK_DEALLOCATION(ptr) \
    if (turbo_snail::qa::g_memory_detector) { \
        turbo_snail::qa::g_memory_detector->track_deallocation(ptr, __FILE__, __LINE__, __FUNCTION__); \
    }

#define TURBOSNAIL_LEAK_DETECTING_UNIQUE_PTR(T) \
    turbo_snail::qa::LeakDetectingUniquePtr<T>

#define TURBOSNAIL_MAKE_LEAK_DETECTING_UNIQUE_PTR(T, ...) \
    turbo_snail::qa::LeakDetectingUniquePtr<T>(new T(__VA_ARGS__), __FILE__, __LINE__, __FUNCTION__)

// Global memory leak detector instance
extern AdvancedMemoryLeakDetector* g_memory_detector;

} // namespace qa
} // namespace turbo_snail