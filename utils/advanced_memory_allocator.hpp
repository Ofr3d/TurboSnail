/**
 * @file advanced_memory_allocator.hpp
 * @brief Advanced memory allocation system with custom allocators and optimization
 *
 * This file provides a comprehensive memory management system including:
 * - Custom allocators for different object types
 * - Object pools for frequently allocated/deallocated objects
 * - Memory arena system for temporary allocations
 * - Memory alignment optimization for SIMD operations
 * - Thread-local storage and thread-safe allocators
 * - Memory tracking and leak detection
 * - Memory compaction and defragmentation
 */

#pragma once

#include <memory>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <thread>
#include <array>
#include <bitset>
#include <type_traits>
#include <cassert>
#include <cstring>
#include <immintrin.h> // For SIMD operations

namespace turbo_snail {
namespace memory {

// Forward declarations
template<typename T, size_t Alignment = 64> class AlignedAllocator;
template<typename T, size_t PoolSize = 1024> class ThreadLocalPool;
class MemoryArena;
class ThreadSafeAllocator;
class MemoryTracker;

// Constants for memory management
constexpr size_t CACHE_LINE_SIZE = 64;
constexpr size_t PAGE_SIZE = 4096;
constexpr size_t SIMD_ALIGNMENT = 64;
constexpr size_t MAX_THREAD_LOCAL_POOLS = 32;
constexpr size_t ARENA_DEFAULT_SIZE = 16 * 1024 * 1024; // 16MB default arena size

/**
 * @brief Memory alignment utilities
 */
struct AlignmentUtils {
    /**
     * @brief Check if pointer is aligned to specified boundary
     */
    static bool is_aligned(const void* ptr, size_t alignment) {
        return (reinterpret_cast<uintptr_t>(ptr) & (alignment - 1)) == 0;
    }

    /**
     * @brief Align pointer to specified boundary
     */
    static void* align_pointer(void* ptr, size_t alignment) {
        uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
        uintptr_t aligned_addr = (addr + alignment - 1) & ~(alignment - 1);
        return reinterpret_cast<void*>(aligned_addr);
    }

    /**
     * @brief Calculate aligned size
     */
    static constexpr size_t align_size(size_t size, size_t alignment) {
        return (size + alignment - 1) & ~(alignment - 1);
    }

    /**
     * @brief Get next power of two
     */
    static constexpr size_t next_power_of_two(size_t size) {
        size--;
        size |= size >> 1;
        size |= size >> 2;
        size |= size >> 4;
        size |= size >> 8;
        size |= size >> 16;
        size |= size >> 32;
        size++;
        return size;
    }
};

/**
 * @brief SIMD-aligned memory allocator
 */
template<typename T, size_t Alignment>
class AlignedAllocator {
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
        using other = AlignedAllocator<U, Alignment>;
    };

    AlignedAllocator() noexcept = default;

    template<typename U>
    AlignedAllocator(const AlignedAllocator<U, Alignment>&) noexcept {}

    pointer allocate(size_type n) {
        if (n == 0) return nullptr;

        size_t bytes_needed = n * sizeof(T);
        void* ptr = _aligned_malloc(bytes_needed, Alignment);

        if (!ptr) {
            throw std::bad_alloc();
        }

        // Track allocation if memory tracker is available
        if (MemoryTracker::instance().is_enabled()) {
            MemoryTracker::instance().track_allocation(ptr, bytes_needed, "aligned_allocator");
        }

        return static_cast<pointer>(ptr);
    }

    void deallocate(pointer p, size_type n) {
        if (p) {
            size_t bytes_freed = n * sizeof(T);

            // Track deallocation if memory tracker is available
            if (MemoryTracker::instance().is_enabled()) {
                MemoryTracker::instance().track_deallocation(p, bytes_freed);
            }

            _aligned_free(p);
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

    // Equality operators
    template<typename U, size_t A>
    bool operator==(const AlignedAllocator<U, A>&) const { return true; }

    template<typename U, size_t A>
    bool operator!=(const AlignedAllocator<U, A>&) const { return false; }
};

/**
 * @brief Thread-local memory pool for frequently allocated objects
 */
template<typename T, size_t PoolSize>
class ThreadLocalPool {
public:
    static_assert(std::is_trivially_destructible_v<T> ||
                 std::is_destructible_v<T>, "T must be destructible");

    ThreadLocalPool() : free_list_(nullptr), used_count_(0) {
        expand_pool();
    }

    ~ThreadLocalPool() {
        // Cleanup all allocated objects
        while (free_list_) {
            Node* next = free_list_->next;
            free_list_->~Node();
            std::free(free_list_);
            free_list_ = next;
        }
    }

    // Non-copyable
    ThreadLocalPool(const ThreadLocalPool&) = delete;
    ThreadLocalPool& operator=(const ThreadLocalPool&) = delete;

    /**
     * @brief Allocate an object from the pool
     */
    template<typename... Args>
    T* allocate(Args&&... args) {
        if (!free_list_) {
            expand_pool();
        }

        Node* node = free_list_;
        free_list_ = free_list_->next;
        used_count_++;

        // Construct in place
        T* obj = new (&node->data) T(std::forward<Args>(args)...);
        return obj;
    }

    /**
     * @brief Allocate uninitialized object
     */
    T* allocate_uninitialized() {
        if (!free_list_) {
            expand_pool();
        }

        Node* node = free_list_;
        free_list_ = free_list_->next;
        used_count_++;

        return reinterpret_cast<T*>(&node->data);
    }

    /**
     * @brief Deallocate object back to pool
     */
    void deallocate(T* obj) {
        if (!obj) return;

        obj->~T();

        Node* node = reinterpret_cast<Node*>(obj);
        node->next = free_list_;
        free_list_ = node;
        used_count_--;
    }

    /**
     * @brief Get pool statistics
     */
    struct PoolStats {
        size_t total_capacity;
        size_t used_objects;
        size_t free_objects;
        size_t memory_bytes;
    };

    PoolStats get_stats() const {
        size_t free_count = 0;
        Node* current = free_list_;
        while (current) {
            free_count++;
            current = current->next;
        }

        return PoolStats{
            total_capacity_,
            used_count_,
            free_count,
            total_capacity_ * sizeof(Node)
        };
    }

    /**
     * @brief Clear all allocations and reset pool
     */
    void clear() {
        while (free_list_) {
            Node* next = free_list_->next;
            free_list_->~Node();
            std::free(free_list_);
            free_list_ = next;
        }
        free_list_ = nullptr;
        used_count_ = 0;
        total_capacity_ = 0;
    }

private:
    struct Node {
        T data;
        Node* next;
    };

    void expand_pool() {
        constexpr size_t expand_size = PoolSize;

        for (size_t i = 0; i < expand_size; ++i) {
            void* memory = std::malloc(sizeof(Node));
            if (!memory) {
                throw std::bad_alloc();
            }

            Node* node = new (memory) Node();
            node->next = free_list_;
            free_list_ = node;
        }

        total_capacity_ += expand_size;
    }

    Node* free_list_;
    size_t used_count_;
    size_t total_capacity_ = 0;
};

/**
 * @brief Memory arena for temporary allocations
 */
class MemoryArena {
public:
    explicit MemoryArena(size_t initial_size = ARENA_DEFAULT_SIZE)
        : current_block_(nullptr), position_(0), block_size_(initial_size) {
        expand_arena();
    }

    ~MemoryArena() {
        reset();
    }

    // Non-copyable
    MemoryArena(const MemoryArena&) = delete;
    MemoryArena& operator=(const MemoryArena&) = delete;

    /**
     * @brief Allocate memory from arena
     */
    void* allocate(size_t size, size_t alignment = SIMD_ALIGNMENT) {
        size_t aligned_pos = AlignmentUtils::align_size(position_, alignment);

        if (aligned_pos + size > block_size_) {
            // Allocate new block if needed
            size_t new_block_size = std::max(block_size_ * 2, size + alignment);
            allocate_new_block(new_block_size);
            aligned_pos = 0; // Start at beginning of new block
        }

        void* ptr = static_cast<char*>(current_block_) + aligned_pos;
        position_ = aligned_pos + size;

        return ptr;
    }

    /**
     * @brief Allocate aligned object from arena
     */
    template<typename T, typename... Args>
    T* allocate_object(Args&&... args) {
        void* memory = allocate(sizeof(T), alignof(T));
        return new (memory) T(std::forward<Args>(args)...);
    }

    /**
     * @brief Allocate array from arena
     */
    template<typename T>
    T* allocate_array(size_t count) {
        void* memory = allocate(count * sizeof(T), alignof(T));
        return static_cast<T*>(memory);
    }

    /**
     * @brief Reset arena (reclaim all memory)
     */
    void reset() {
        position_ = 0;
        // Don't deallocate blocks, just reset position for reuse
    }

    /**
     * @brief Get arena statistics
     */
    struct ArenaStats {
        size_t total_blocks;
        size_t current_block_size;
        size_t used_bytes;
        size_t total_capacity;
    };

    ArenaStats get_stats() const {
        size_t total_blocks = blocks_.size();
        size_t total_capacity = total_blocks * block_size_;

        return ArenaStats{
            total_blocks,
            block_size_,
            position_,
            total_capacity
        };
    }

private:
    struct Block {
        void* memory;
        size_t size;
    };

    void allocate_new_block(size_t size) {
        void* memory = std::malloc(size);
        if (!memory) {
            throw std::bad_alloc();
        }

        blocks_.push_back({memory, size});
        current_block_ = memory;
        position_ = 0;
    }

    void expand_arena() {
        allocate_new_block(block_size_);
    }

    std::vector<Block> blocks_;
    void* current_block_;
    size_t position_;
    size_t block_size_;
};

/**
 * @brief Thread-safe memory allocator with lock-free techniques
 */
class ThreadSafeAllocator {
public:
    ThreadSafeAllocator(size_t initial_capacity = PAGE_SIZE * 16);
    ~ThreadSafeAllocator();

    /**
     * @brief Allocate memory with alignment
     */
    void* allocate(size_t size, size_t alignment = SIMD_ALIGNMENT);

    /**
     * @brief Deallocate memory
     */
    void deallocate(void* ptr);

    /**
     * @brief Get allocator statistics
     */
    struct AllocatorStats {
        size_t total_allocated;
        size_t total_freed;
        size_t current_used;
        size_t peak_usage;
        size_t allocation_count;
        size_t deallocation_count;
    };

    AllocatorStats get_stats() const;

    /**
     * @brief Enable/disable memory tracking
     */
    void enable_tracking(bool enable) { tracking_enabled_ = enable; }

private:
    struct MemoryBlock {
        void* ptr;
        size_t size;
        std::atomic<MemoryBlock*> next;
        bool in_use;
        std::atomic_flag lock;
    };

    // Lock-free allocation using atomic operations
    MemoryBlock* allocate_block(size_t size);
    void free_block(MemoryBlock* block);

    // Memory management
    void expand_pool(size_t required_size);
    MemoryBlock* find_free_block(size_t size);

    std::vector<MemoryBlock*> blocks_;
    std::atomic<MemoryBlock*> free_list_{nullptr};
    std::atomic<size_t> total_allocated_{0};
    std::atomic<size_t> total_freed_{0};
    std::atomic<size_t> allocation_count_{0};
    std::atomic<size_t> deallocation_count_{0};
    std::atomic<size_t> peak_usage_{0};
    std::atomic<bool> tracking_enabled_{false};

    mutable std::mutex stats_mutex_;
};

/**
 * @brief Memory tracking and leak detection system
 */
class MemoryTracker {
public:
    static MemoryTracker& instance();

    /**
     * @brief Enable/disable tracking
     */
    void enable(bool enable = true) { enabled_ = enable; }
    bool is_enabled() const { return enabled_; }

    /**
     * @brief Track memory allocation
     */
    void track_allocation(void* ptr, size_t size, const std::string& type = "unknown");

    /**
     * @brief Track memory deallocation
     */
    void track_deallocation(void* ptr, size_t size);

    /**
     * @brief Get memory statistics
     */
    struct MemoryStats {
        size_t total_allocations;
        size_t total_deallocations;
        size_t current_usage;
        size_t peak_usage;
        size_t leaked_bytes;
        double allocation_rate;
        std::chrono::steady_clock::time_point start_time;
    };

    MemoryStats get_stats() const;

    /**
     * @brief Generate leak report
     */
    std::string generate_leak_report() const;

    /**
     * @brief Reset statistics
     */
    void reset();

private:
    MemoryTracker() : enabled_(false) {
        stats_.start_time = std::chrono::steady_clock::now();
    }

    struct AllocationRecord {
        void* ptr;
        size_t size;
        std::string type;
        std::chrono::steady_clock::time_point timestamp;
        bool is_freed;
    };

    std::mutex mutex_;
    std::unordered_map<void*, AllocationRecord> allocations_;
    MemoryStats stats_;
    bool enabled_;
};

/**
 * @brief Memory compaction and defragmentation system
 */
class MemoryCompactor {
public:
    /**
     * @brief Compact memory pools
     */
    static void compact_pools();

    /**
     * @brief Defragment memory blocks
     */
    static void defragment_blocks();

    /**
     * @brief Optimize memory layout for cache efficiency
     */
    static void optimize_cache_layout();

    /**
     * @brief Get compaction statistics
     */
    struct CompactionStats {
        size_t blocks_compacted;
        size_t bytes_saved;
        double fragmentation_ratio_before;
        double fragmentation_ratio_after;
        std::chrono::milliseconds time_taken;
    };

    static CompactionStats get_last_compaction_stats();

private:
    static CompactionStats last_stats_;
};

/**
 * @brief Type aliases for optimized containers
 */
template<typename T>
using AlignedVector = std::vector<T, AlignedAllocator<T, SIMD_ALIGNMENT>>;

template<typename T, size_t PoolSize = 1024>
using PooledVector = std::vector<T, ThreadLocalPool<T, PoolSize>>;

// RAII wrappers for automatic memory management

/**
 * @brief RAII wrapper for arena allocations
 */
template<typename T>
class ArenaPtr {
public:
    ArenaPtr(T* ptr, MemoryArena& arena) : ptr_(ptr), arena_(arena) {}

    ~ArenaPtr() {
        if (ptr_) {
            ptr_->~T();
            // Memory will be reclaimed when arena is reset
        }
    }

    T& operator*() const { return *ptr_; }
    T* operator->() const { return ptr_; }
    T* get() const { return ptr_; }

    // Delete copy operations
    ArenaPtr(const ArenaPtr&) = delete;
    ArenaPtr& operator=(const ArenaPtr&) = delete;

    // Allow move operations
    ArenaPtr(ArenaPtr&& other) noexcept : ptr_(other.ptr_), arena_(other.arena_) {
        other.ptr_ = nullptr;
    }

    ArenaPtr& operator=(ArenaPtr&& other) noexcept {
        if (this != &other) {
            if (ptr_) {
                ptr_->~T();
            }
            ptr_ = other.ptr_;
            arena_ = other.arena_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

private:
    T* ptr_;
    MemoryArena& arena_;
};

// Convenience macros for memory management
#define ALIGNED_NEW(Type, ...) \
    new (AlignedAllocator<Type, SIMD_ALIGNMENT>().allocate(1)) Type(__VA_ARGS__)

#define ALIGNED_DELETE(ptr) \
    do { \
        if (ptr) { \
            ptr->~Type(); \
            AlignedAllocator<Type, SIMD_ALIGNMENT>().deallocate(ptr, 1); \
        } \
    } while(0)

#define ARENA_NEW(Type, arena, ...) \
    arena.allocate_object<Type>(__VA_ARGS__)

#define TRACK_MEMORY_ALLOCATION(ptr, size, type) \
    do { \
        if (turbo_snail::memory::MemoryTracker::instance().is_enabled()) { \
            turbo_snail::memory::MemoryTracker::instance().track_allocation(ptr, size, type); \
        } \
    } while(0)

#define TRACK_MEMORY_DEALLOCATION(ptr, size) \
    do { \
        if (turbo_snail::memory::MemoryTracker::instance().is_enabled()) { \
            turbo_snail::memory::MemoryTracker::instance().track_deallocation(ptr, size); \
        } \
    } while(0)

} // namespace memory
} // namespace turbo_snail