/**
 * @file comprehensive_memory_leak_detection.hpp
 * @brief Comprehensive memory leak detection system for TurboSnail
 *
 * This module provides advanced memory leak detection including:
 * - Runtime memory tracking
 * - Leak detection algorithms
 * - Memory pool validation
 * - Fragmentation analysis
 * - Comprehensive reporting
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <map>
#include <atomic>
#include <mutex>
#include <unordered_map>

namespace turbo_snail {
namespace qa {

/**
 * @struct MemoryAllocation
 * @brief Memory allocation tracking information
 */
struct MemoryAllocation {
    void* address;
    size_t size;
    std::string file;
    int line;
    std::string function;
    std::chrono::system_clock::time_point timestamp;
    std::string allocation_type;
    
    MemoryAllocation() : address(nullptr), size(0), line(0) {}
};

/**
 * @struct MemoryLeakReport
 * @brief Memory leak detection results
 */
struct MemoryLeakReport {
    size_t total_leaked_bytes;
    size_t leak_count;
    bool has_leaks;
    std::vector<MemoryAllocation> leaks;
    std::map<std::string, size_t> leaks_by_file;
    std::map<std::string, size_t> leaks_by_function;
    
    MemoryLeakReport() : total_leaked_bytes(0), leak_count(0), has_leaks(false) {}
};

/**
 * @struct MemoryPoolStats
 * @brief Memory pool statistics
 */
struct MemoryPoolStats {
    size_t total_allocated;
    size_t total_freed;
    size_t active_allocations;
    size_t peak_memory_usage;
    double fragmentation_ratio;
    std::map<size_t, size_t> allocation_sizes;
    
    MemoryPoolStats() : total_allocated(0), total_freed(0), active_allocations(0),
                      peak_memory_usage(0), fragmentation_ratio(0.0) {}
};

/**
 * @class ComprehensiveMemoryLeakDetector
 * @brief Advanced memory leak detection system
 */
class ComprehensiveMemoryLeakDetector {
public:
    ComprehensiveMemoryLeakDetector();
    ~ComprehensiveMemoryLeakDetector();
    
    // Memory tracking
    void track_allocation(void* ptr, size_t size, const char* file, int line, const char* function);
    void track_deallocation(void* ptr);
    void enable_tracking(bool enable);
    bool is_tracking_enabled() const;
    
    // Leak detection
    MemoryLeakReport detect_leaks();
    bool has_memory_leaks();
    std::vector<MemoryAllocation> get_active_allocations() const;
    MemoryLeakReport detect_leaks_in_component(const std::string& component_name);
    
    // Memory pool validation
    MemoryPoolStats get_memory_pool_stats() const;
    bool validate_memory_pool_integrity();
    double calculate_fragmentation_ratio() const;
    void reset_memory_pool_stats();
    
    // Advanced analysis
    std::map<std::string, size_t> analyze_allocation_patterns() const;
    std::vector<size_t> detect_memory_growth_trends() const;
    bool detect_memory_bloat() const;
    std::string generate_memory_usage_profile() const;
    
    // Reporting
    std::string generate_leak_report() const;
    std::string generate_memory_pool_report() const;
    std::string generate_allocation_summary() const;
    bool save_leak_report(const std::string& filename) const;
    
    // Configuration
    void set_allocation_threshold(size_t threshold);
    void enable_detailed_tracking(bool enable);
    void set_max_tracked_allocations(size_t max_allocations);
    void enable_stack_trace_capture(bool enable);
    
private:
    std::atomic<bool> tracking_enabled_;
    std::mutex allocations_mutex_;
    std::unordered_map<void*, MemoryAllocation> allocations_;
    std::map<std::string, std::vector<MemoryAllocation>> allocations_by_file_;
    std::map<std::string, std::vector<MemoryAllocation>> allocations_by_function_;
    
    MemoryPoolStats pool_stats_;
    size_t allocation_threshold_;
    bool detailed_tracking_enabled_;
    size_t max_tracked_allocations_;
    bool stack_trace_capture_enabled_;
    
    // Memory tracking methods
    void record_allocation_stats(const MemoryAllocation& alloc);
    void record_deallocation_stats(size_t size);
    void update_peak_memory_usage();
    bool is_allocation_tracked(void* ptr) const;
    
    // Leak detection algorithms
    std::vector<MemoryAllocation> find_leaked_allocations() const;
    std::map<std::string, size_t> group_leaks_by_context() const;
    bool is_suspicious_allocation(const MemoryAllocation& alloc) const;
    
    // Memory pool analysis
    void analyze_fragmentation();
    std::vector<size_t> get_allocation_size_distribution() const;
    size_t calculate_total_fragmented_memory() const;
    
    // Utility methods
    void cleanup_allocation_records();
    void validate_allocation_consistency();
    std::string format_size(size_t bytes) const;
    void log_memory_event(const std::string& event);
};

/**
 * @brief Global memory leak detector instance
 */
extern ComprehensiveMemoryLeakDetector* g_memory_leak_detector;

/**
 * @brief Initialize global memory leak detector
 */
void initialize_memory_leak_detector();

/**
 * @brief Shutdown global memory leak detector
 */
void shutdown_memory_leak_detector();

/**
 * @brief Factory function to create memory leak detector
 */
std::unique_ptr<ComprehensiveMemoryLeakDetector> create_memory_leak_detector();

} // namespace qa
} // namespace turbo_snail

// Memory tracking macros
#define MEMORY_TRACKING_ENABLED

#ifdef MEMORY_TRACKING_ENABLED
    #define TRACK_ALLOCATION(ptr, size) \
        if (turbo_snail::qa::g_memory_leak_detector) { \
            turbo_snail::qa::g_memory_leak_detector->track_allocation(ptr, size, __FILE__, __LINE__, __FUNCTION__); \
        }
    
    #define TRACK_DEALLOCATION(ptr) \
        if (turbo_snail::qa::g_memory_leak_detector) { \
            turbo_snail::qa::g_memory_leak_detector->track_deallocation(ptr); \
        }
#else
    #define TRACK_ALLOCATION(ptr, size)
    #define TRACK_DEALLOCATION(ptr)
#endif