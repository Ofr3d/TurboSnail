/**
 * @file memory_integration.hpp
 * @brief Integration layer for replacing standard malloc/free with custom allocators
 *
 * This file provides integration utilities to replace standard memory allocation
 * functions with custom high-performance allocators in performance-critical paths.
 */

#pragma once

#include "advanced_memory_allocator.hpp"
#include "lockfree_memory_allocator.hpp"
#include "simd_memory_alignment.hpp"
#include "geometric_memory_pools_optimized.hpp"
#include "memory_compaction.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <atomic>

namespace turbo_snail {
namespace memory {

/**
 * @brief Memory allocation strategy for different operation types
 */
enum class AllocationStrategy {
    STANDARD,       // Use standard allocator
    ARENA,          // Use arena allocator for temporary allocations
    POOLED,         // Use object pools for frequently created objects
    LOCKFREE,       // Use lock-free allocator for multi-threaded operations
    SIMD_ALIGNED,   // Use SIMD-aligned allocator for vector operations
    GEOMETRIC,      // Use specialized geometric object pools
    NUMA_AWARE      // Use NUMA-aware allocation for large datasets
};

/**
 * @brief Memory allocation context
 */
struct AllocationContext {
    AllocationStrategy strategy;
    std::string operation_type;
    size_t expected_size;
    size_t alignment;
    bool is_temporary;
    bool is_thread_local;
    bool is_performance_critical;
    uint32_t thread_id;
};

/**
 * @brief Memory integration manager
 */
class MemoryIntegrationManager {
public:
    static MemoryIntegrationManager& instance();

    /**
     * @brief Initialize memory integration system
     */
    void initialize();

    /**
     * @brief Shutdown and cleanup
     */
    void shutdown();

    /**
     * @brief Allocate memory using optimal strategy
     */
    void* allocate(size_t size, size_t alignment = alignof(std::max_align_t),
                  AllocationStrategy strategy = AllocationStrategy::STANDARD,
                  const std::string& operation_type = "");

    /**
     * @brief Deallocate memory
     */
    void deallocate(void* ptr, AllocationStrategy strategy = AllocationStrategy::STANDARD);

    /**
     * @brief Get optimal allocation strategy for operation type
     */
    AllocationStrategy get_optimal_strategy(const std::string& operation_type,
                                          size_t size, bool is_temporary = false);

    /**
     * @brief Replace standard operators with custom allocators
     */
    void enable_memory_replacement(bool enable) { replacement_enabled_ = enable; }

    /**
     * @brief Set allocation strategy for specific operation types
     */
    void set_strategy_for_type(const std::string& operation_type, AllocationStrategy strategy);

    /**
     * @brief Get memory allocation statistics
     */
    struct IntegrationStats {
        size_t total_allocations = 0;
        size_t total_deallocations = 0;
        size_t bytes_allocated = 0;
        size_t bytes_freed = 0;
        double allocation_overhead_ratio = 0.0;
        std::unordered_map<AllocationStrategy, size_t> strategy_usage;
        std::unordered_map<std::string, size_t> operation_counts;
    };

    IntegrationStats get_stats() const { return stats_; }

    /**
     * @brief Reset statistics
     */
    void reset_stats();

private:
    MemoryIntegrationManager() = default;
    ~MemoryIntegrationManager() = default;

    std::mutex initialization_mutex_;
    bool initialized_ = false;
    bool replacement_enabled_ = false;
    std::atomic<bool> shutdown_requested_{false};

    // Allocator instances
    std::unique_ptr<ThreadLocalPool> thread_local_pool_;
    std::unique_ptr<MemoryArena> slicing_arena_;
    std::unique_ptr<LockFreeMemoryAllocator> lockfree_allocator_;
    std::unique_ptr<OptimizedGeometryFactory> geometry_factory_;
    std::unique_ptr<MemoryCompactionManager> compaction_manager_;

    // Strategy mapping
    std::unordered_map<std::string, AllocationStrategy> strategy_map_;
    mutable std::mutex strategy_mutex_;

    // Statistics
    mutable std::mutex stats_mutex_;
    IntegrationStats stats_;

    // Thread-local arenas
    thread_local static std::unique_ptr<MemoryArena> thread_arena_;

    // Helper methods
    void* allocate_standard(size_t size, size_t alignment);
    void* allocate_arena(size_t size, size_t alignment);
    void* allocate_pooled(size_t size, size_t alignment, const std::string& type);
    void* allocate_lockfree(size_t size, size_t alignment);
    void* allocate_simd_aligned(size_t size, size_t alignment);
    void* allocate_geometric(size_t size, size_t alignment, const std::string& type);
    void* allocate_numa_aware(size_t size, size_t alignment);

    void deallocate_standard(void* ptr);
    void deallocate_arena(void* ptr);
    void deallocate_pooled(void* ptr);
    void deallocate_lockfree(void* ptr);
    void deallocate_simd_aligned(void* ptr);
    void deallocate_geometric(void* ptr);
    void deallocate_numa_aware(void* ptr);

    void initialize_default_strategies();
    void setup_auto_compaction();
};

/**
 * @brief Smart pointer with custom allocator support
 */
template<typename T, AllocationStrategy Strategy = AllocationStrategy::STANDARD>
class CustomAllocatedPtr {
public:
    using element_type = T;
    using pointer = T*;
    using const_pointer = const T*;

    CustomAllocatedPtr() noexcept : ptr_(nullptr) {}

    explicit CustomAllocatedPtr(pointer p) noexcept : ptr_(p) {}

    template<typename... Args>
    static CustomAllocatedPtr make(Args&&... args) {
        void* memory = MemoryIntegrationManager::instance().allocate(
            sizeof(T), alignof(T), Strategy, typeid(T).name());

        if (!memory) {
            throw std::bad_alloc();
        }

        T* obj = new (memory) T(std::forward<Args>(args)...);
        return CustomAllocatedPtr(obj);
    }

    ~CustomAllocatedPtr() {
        if (ptr_) {
            ptr_->~T();
            MemoryIntegrationManager::instance().deallocate(ptr_, Strategy);
        }
    }

    // Copy and move operations
    CustomAllocatedPtr(const CustomAllocatedPtr&) = delete;
    CustomAllocatedPtr& operator=(const CustomAllocatedPtr&) = delete;

    CustomAllocatedPtr(CustomAllocatedPtr&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    CustomAllocatedPtr& operator=(CustomAllocatedPtr&& other) noexcept {
        if (this != &other) {
            reset();
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    // Pointer operations
    pointer get() const noexcept { return ptr_; }
    pointer operator->() const noexcept { return ptr_; }
    typename std::add_lvalue_reference<T>::type operator*() const noexcept { return *ptr_; }

    explicit operator bool() const noexcept { return ptr_ != nullptr; }

    pointer release() noexcept {
        pointer tmp = ptr_;
        ptr_ = nullptr;
        return tmp;
    }

    void reset(pointer p = pointer()) {
        if (ptr_ != p) {
            if (ptr_) {
                ptr_->~T();
                MemoryIntegrationManager::instance().deallocate(ptr_, Strategy);
            }
            ptr_ = p;
        }
    }

private:
    pointer ptr_;
};

/**
 * @brief STL-compatible allocator with integration support
 */
template<typename T, AllocationStrategy Strategy = AllocationStrategy::STANDARD>
class IntegratedAllocator {
public:
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;

    template<typename U>
    struct rebind {
        using other = IntegratedAllocator<U, Strategy>;
    };

    IntegratedAllocator() noexcept = default;

    template<typename U>
    IntegratedAllocator(const IntegratedAllocator<U, Strategy>&) noexcept {}

    pointer allocate(size_type n) {
        size_t bytes_needed = n * sizeof(T);
        void* ptr = MemoryIntegrationManager::instance().allocate(
            bytes_needed, alignof(T), Strategy, typeid(T).name());

        if (!ptr) {
            throw std::bad_alloc();
        }

        return static_cast<pointer>(ptr);
    }

    void deallocate(pointer p, size_type n) {
        if (p) {
            MemoryIntegrationManager::instance().deallocate(p, Strategy);
        }
    }

    template<typename U, typename... Args>
    void construct(U* p, Args&&... args) {
        new (p) U(std::forward<Args>(args)...);
    }

    template<typename U>
    void destroy(U* p) {
        p->~U();
    }
};

template<typename T, typename U, AllocationStrategy S>
bool operator==(const IntegratedAllocator<T, S>&, const IntegratedAllocator<U, S>&) {
    return true;
}

template<typename T, typename U, AllocationStrategy S>
bool operator!=(const IntegratedAllocator<T, S>&, const IntegratedAllocator<U, S>&) {
    return false;
}

/**
 * @brief Type aliases for integrated containers
 */
template<typename T>
using ArenaVector = std::vector<T, IntegratedAllocator<T, AllocationStrategy::ARENA>>;

template<typename T>
using LockFreeVector = std::vector<T, IntegratedAllocator<T, AllocationStrategy::LOCKFREE>>;

template<typename T>
using SIMDVector = std::vector<T, IntegratedAllocator<T, AllocationStrategy::SIMD_ALIGNED>>;

template<typename T>
using GeometricVector = std::vector<T, IntegratedAllocator<T, AllocationStrategy::GEOMETRIC>>;

template<typename K, typename V, typename H = std::hash<K>, typename E = std::equal_to<K>>
using ArenaUnorderedMap = std::unordered_map<K, V, H, E,
    IntegratedAllocator<std::pair<const K, V>, AllocationStrategy::ARENA>>;

/**
 * @brief Memory allocation guard for RAII-style management
 */
template<AllocationStrategy Strategy = AllocationStrategy::ARENA>
class MemoryAllocationGuard {
public:
    MemoryAllocationGuard(size_t size, size_t alignment = alignof(std::max_align_t))
        : size_(size), alignment_(alignment) {
        ptr_ = MemoryIntegrationManager::instance().allocate(size, alignment, Strategy);
    }

    ~MemoryAllocationGuard() {
        if (ptr_) {
            MemoryIntegrationManager::instance().deallocate(ptr_, Strategy);
        }
    }

    void* get() const noexcept { return ptr_; }
    void* release() noexcept {
        void* tmp = ptr_;
        ptr_ = nullptr;
        return tmp;
    }

    // Prevent copying
    MemoryAllocationGuard(const MemoryAllocationGuard&) = delete;
    MemoryAllocationGuard& operator=(const MemoryAllocationGuard&) = delete;

private:
    void* ptr_;
    size_t size_;
    size_t alignment_;
};

/**
 * @brief Scoped arena allocation for temporary operations
 */
class ScopedArenaAllocation {
public:
    ScopedArenaAllocation(size_t size, size_t alignment = alignof(std::max_align_t));
    ~ScopedArenaAllocation();

    void* get() const noexcept { return memory_; }
    void* release() noexcept {
        void* tmp = memory_;
        memory_ = nullptr;
        return tmp;
    }

private:
    void* memory_;
    size_t size_;
};

/**
 * @brief Memory allocation profiler for optimization analysis
 */
class MemoryAllocationProfiler {
public:
    struct AllocationRecord {
        std::string operation_type;
        AllocationStrategy strategy;
        size_t size;
        size_t alignment;
        uint64_t timestamp;
        uint64_t duration_ns;
        bool success;
    };

    /**
     * @brief Start profiling an allocation
     */
    void start_allocation(const std::string& operation_type, AllocationStrategy strategy);

    /**
     * @brief End profiling an allocation
     */
    void end_allocation(size_t size, bool success);

    /**
     * @brief Get profiling statistics
     */
    struct ProfilerStats {
        size_t total_allocations = 0;
        size_t failed_allocations = 0;
        uint64_t total_time_ns = 0;
        uint64_t average_time_ns = 0;
        std::unordered_map<std::string, size_t> operation_counts;
        std::unordered_map<AllocationStrategy, size_t> strategy_counts;
        std::vector<AllocationRecord> recent_records;
    };

    ProfilerStats get_stats() const;

    /**
     * @brief Enable/disable profiling
     */
    void enable_profiling(bool enable) { profiling_enabled_ = enable; }

private:
    std::mutex profiler_mutex_;
    bool profiling_enabled_ = false;
    std::vector<AllocationRecord> records_;
    std::unordered_map<std::string, uint64_t> start_times_;
};

// Convenience functions and macros

/**
 * @brief Allocate memory using optimal strategy
 */
inline void* integrated_allocate(size_t size, size_t alignment = alignof(std::max_align_t),
                               const std::string& operation_type = "") {
    return MemoryIntegrationManager::instance().allocate(size, alignment,
        MemoryIntegrationManager::instance().get_optimal_strategy(operation_type, size, false),
        operation_type);
}

/**
 * @brief Deallocate memory
 */
inline void integrated_deallocate(void* ptr) {
    MemoryIntegrationManager::instance().deallocate(ptr);
}

/**
 * @brief Make unique pointer with custom allocator
 */
template<typename T, AllocationStrategy Strategy = AllocationStrategy::STANDARD, typename... Args>
inline CustomAllocatedPtr<T, Strategy> make_integrated(Args&&... args) {
    return CustomAllocatedPtr<T, Strategy>::make(std::forward<Args>(args)...);
}

/**
 * @brief Scoped arena allocation macro
 */
#define SCOPED_ARENA_ALLOCATION(var_name, size, alignment) \
    auto var_name = turbo_snail::memory::ScopedArenaAllocation(size, alignment)

/**
 * @brief Memory allocation guard macro
 */
#define MEMORY_GUARD(var_name, size, strategy) \
    auto var_name = turbo_snail::memory::MemoryAllocationGuard<strategy>(size)

/**
 * @brief Custom allocation macros for common patterns
 */
#define ARENA_ALLOCATE(T, count) \
    turbo_snail::memory::ArenaVector<T>(count)

#define SIMD_ALLOCATE(T, count) \
    turbo_snail::memory::SIMDVector<T>(count)

#define GEOMETRIC_ALLOCATE(T, count) \
    turbo_snail::memory::GeometricVector<T>(count)

} // namespace memory
} // namespace turbo_snail