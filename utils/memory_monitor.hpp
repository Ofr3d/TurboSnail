#pragma once

#include <cstddef>
#include <memory>
#include <chrono>
#include <atomic>

namespace turbo_snail {
namespace utils {

/**
 * @brief Memory usage monitoring and safety limits
 * Prevents memory crashes by monitoring usage and enforcing limits
 */
class MemoryMonitor {
public:
    struct MemoryStats {
        size_t current_usage_mb = 0;
        size_t peak_usage_mb = 0;
        size_t limit_mb = 2048;  // Default 2GB limit
        bool limit_exceeded = false;
        std::chrono::time_point<std::chrono::steady_clock> last_check;
    };

    static MemoryMonitor& instance() {
        static MemoryMonitor instance;
        return instance;
    }

    // Set memory usage limit in MB
    void set_memory_limit(size_t limit_mb) {
        stats_.limit_mb = limit_mb;
    }

    // Check if operation would exceed memory limit
    bool can_allocate(size_t additional_mb) {
        update_memory_usage();
        return (stats_.current_usage_mb + additional_mb) < stats_.limit_mb;
    }

    // Estimate memory needed for vector allocation
    template<typename T>
    size_t estimate_vector_memory_mb(size_t element_count) {
        return (element_count * sizeof(T)) / (1024 * 1024);
    }

    // Safe vector resize with memory checking
    template<typename T>
    bool safe_vector_resize(std::vector<T>& vec, size_t new_size) {
        size_t required_mb = estimate_vector_memory_mb<T>(new_size);
        
        if (!can_allocate(required_mb)) {
            return false;
        }
        
        try {
            vec.resize(new_size);
            return true;
        } catch (const std::bad_alloc&) {
            return false;
        } catch (const std::length_error&) {
            return false;
        }
    }

    // Safe vector reserve with memory checking
    template<typename T>
    bool safe_vector_reserve(std::vector<T>& vec, size_t capacity) {
        size_t required_mb = estimate_vector_memory_mb<T>(capacity);
        
        if (!can_allocate(required_mb)) {
            return false;
        }
        
        try {
            vec.reserve(capacity);
            return true;
        } catch (const std::bad_alloc&) {
            return false;
        } catch (const std::length_error&) {
            return false;
        }
    }

    // Get current memory statistics
    const MemoryStats& get_stats() {
        update_memory_usage();
        return stats_;
    }

    // Update memory usage (platform-specific implementation)
    void update_memory_usage();

private:
    MemoryStats stats_;
    std::atomic<bool> updating_{false};

    MemoryMonitor() {
        stats_.last_check = std::chrono::steady_clock::now();
    }
};

} // namespace utils
} // namespace turbo_snail