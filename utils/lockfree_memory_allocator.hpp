/**
 * @file lockfree_memory_allocator.hpp
 * @brief Lock-free memory allocator for high-performance multi-threaded applications
 *
 * This file provides a highly optimized lock-free memory allocator designed for
 * multi-threaded 3D slicing operations, minimizing contention and maximizing throughput.
 */

#pragma once

#include "advanced_memory_allocator.hpp"
#include <atomic>
#include <array>
#include <thread>
#include <new>
#include <bit>

namespace turbo_snail {
namespace memory {

// Constants for lock-free allocator
constexpr size_t LOCKFREE_BUCKET_COUNT = 32;           // Number of size buckets
constexpr size_t LOCKFREE_MIN_BLOCK_SIZE = 8;          // Minimum block size (8 bytes)
constexpr size_t LOCKFREE_MAX_BLOCK_SIZE = 8192;       // Maximum block size (8KB)
constexpr size_t LOCKFREE_THREAD_CACHE_SIZE = 256;     // Per-thread cache size
constexpr size_t LOCKFREE_SPIN_COUNT = 100;           // Spin attempts before yielding
constexpr size_t LOCKFREE_BACKOFF_MAX = 4096;         // Maximum backoff time

/**
 * @brief Size class buckets for efficient allocation
 */
struct SizeClass {
    static constexpr size_t get_bucket(size_t size) {
        // Use bit manipulation to determine bucket
        if (size <= 16) return 0;
        if (size <= 32) return 1;
        if (size <= 64) return 2;
        if (size <= 128) return 3;
        if (size <= 256) return 4;
        if (size <= 512) return 5;
        if (size <= 1024) return 6;
        if (size <= 2048) return 7;
        if (size <= 4096) return 8;
        return 9; // Large allocations
    }

    static constexpr size_t get_block_size(size_t bucket) {
        static constexpr size_t block_sizes[] = {
            16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192
        };
        return (bucket < sizeof(block_sizes) / sizeof(block_sizes[0])) ?
               block_sizes[bucket] : LOCKFREE_MAX_BLOCK_SIZE;
    }
};

/**
 * @brief Lock-free memory block header
 */
struct alignas(16) LockFreeBlock {
    std::atomic<LockFreeBlock*> next{nullptr};
    std::atomic<uint32_t> version{0};
    uint32_t size : 24;
    uint32_t bucket : 5;
    uint32_t in_use : 1;
    uint32_t reserved : 2;

    // Data follows this header
    void* data() {
        return reinterpret_cast<void*>(this + 1);
    }

    const void* data() const {
        return reinterpret_cast<const void*>(this + 1);
    }

    static LockFreeBlock* from_data(void* ptr) {
        return reinterpret_cast<LockFreeBlock*>(static_cast<char*>(ptr) - sizeof(LockFreeBlock));
    }
};

/**
 * @brief Per-thread cache for lock-free allocations
 */
class ThreadCache {
public:
    struct CacheBucket {
        std::array<LockFreeBlock*, LOCKFREE_THREAD_CACHE_SIZE> blocks;
        std::atomic<size_t> count{0};

        CacheBucket() {
            blocks.fill(nullptr);
        }
    };

    ThreadCache() = default;
    ~ThreadCache() = default;

    /**
     * @brief Allocate from thread cache
     */
    LockFreeBlock* allocate(size_t bucket) {
        if (bucket >= LOCKFREE_BUCKET_COUNT) return nullptr;

        size_t current_count = cache_[bucket].count.load(std::memory_order_relaxed);
        if (current_count == 0) return nullptr;

        // Try to pop from cache
        if (cache_[bucket].count.compare_exchange_weak(
                current_count, current_count - 1,
                std::memory_order_acquire, std::memory_order_relaxed)) {
            return cache_[bucket].blocks[current_count - 1];
        }

        return nullptr;
    }

    /**
     * @brief Deallocate to thread cache
     */
    bool deallocate(LockFreeBlock* block, size_t bucket) {
        if (bucket >= LOCKFREE_BUCKET_COUNT) return false;

        size_t current_count = cache_[bucket].count.load(std::memory_order_relaxed);
        if (current_count >= LOCKFREE_THREAD_CACHE_SIZE) return false;

        // Try to push to cache
        if (cache_[bucket].count.compare_exchange_weak(
                current_count, current_count + 1,
                std::memory_order_release, std::memory_order_relaxed)) {
            cache_[bucket].blocks[current_count] = block;
            return true;
        }

        return false;
    }

    /**
     * @brief Get cache statistics
     */
    struct CacheStats {
        std::array<size_t, LOCKFREE_BUCKET_COUNT> bucket_counts;
        size_t total_cached;
    };

    CacheStats get_stats() const {
        CacheStats stats{};
        for (size_t i = 0; i < LOCKFREE_BUCKET_COUNT; ++i) {
            stats.bucket_counts[i] = cache_[i].count.load(std::memory_order_relaxed);
            stats.total_cached += stats.bucket_counts[i];
        }
        return stats;
    }

    /**
     * @brief Clear cache and return blocks to global pool
     */
    template<typename GlobalPool>
    void clear(GlobalPool& global_pool) {
        for (size_t bucket = 0; bucket < LOCKFREE_BUCKET_COUNT; ++bucket) {
            size_t count = cache_[bucket].count.exchange(0, std::memory_order_relaxed);
            for (size_t i = 0; i < count; ++i) {
                global_pool.deallocate_block(cache_[bucket].blocks[i], bucket);
            }
        }
    }

private:
    std::array<CacheBucket, LOCKFREE_BUCKET_COUNT> cache_;
};

/**
 * @brief Global memory pool with lock-free operations
 */
class LockFreeGlobalPool {
public:
    LockFreeGlobalPool();
    ~LockFreeGlobalPool();

    /**
     * @brief Allocate a block from global pool
     */
    LockFreeBlock* allocate_block(size_t bucket);

    /**
     * @brief Deallocate a block to global pool
     */
    void deallocate_block(LockFreeBlock* block, size_t bucket);

    /**
     * @brief Get pool statistics
     */
    struct PoolStats {
        std::array<size_t, LOCKFREE_BUCKET_COUNT> bucket_counts;
        std::array<size_t, LOCKFREE_BUCKET_COUNT> allocation_counts;
        std::array<size_t, LOCKFREE_BUCKET_COUNT> deallocation_counts;
        size_t total_blocks;
        size_t total_memory;
        size_t peak_memory;
    };

    PoolStats get_stats() const;

private:
    struct Bucket {
        std::atomic<LockFreeBlock*> head{nullptr};
        std::atomic<size_t> count{0};
        std::atomic<size_t> allocated{0};
        std::atomic<size_t> deallocated{0};
    };

    std::array<Bucket, LOCKFREE_BUCKET_COUNT> buckets_;
    std::atomic<size_t> total_blocks_{0};
    std::atomic<size_t> total_memory_{0};
    std::atomic<size_t> peak_memory_{0};

    // Expand pool if needed
    void expand_bucket(size_t bucket);
};

/**
 * @brief Backoff strategy for reducing contention
 */
class ExponentialBackoff {
public:
    ExponentialBackoff() : iteration_(0) {}

    void wait() {
        if (iteration_ < LOCKFREE_SPIN_COUNT) {
            // Spin for small iterations
            for (volatile int i = 0; i < (1 << iteration_); ++i) {
                __builtin_ia32_pause();
            }
        } else {
            // Yield for larger iterations
            std::this_thread::yield();
        }

        iteration_ = std::min(iteration_ + 1, 15); // Cap at 15 (max backoff)
    }

    void reset() {
        iteration_ = 0;
    }

private:
    int iteration_;
};

/**
 * @brief Lock-free memory allocator
 */
class LockFreeMemoryAllocator {
public:
    LockFreeMemoryAllocator();
    ~LockFreeMemoryAllocator();

    /**
     * @brief Allocate memory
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
        size_t total_allocations;
        size_t total_deallocations;
        size_t current_usage;
        size_t peak_usage;
        size_t cache_hits;
        size_t cache_misses;
        double hit_rate;
        ThreadCache::CacheStats cache_stats;
        LockFreeGlobalPool::PoolStats pool_stats;
    };

    AllocatorStats get_stats() const;

    /**
     * @brief Clear all thread caches
     */
    void clear_all_caches();

    /**
     * @brief Enable/disable statistics collection
     */
    void enable_stats(bool enable) { collect_stats_ = enable; }

private:
    // Thread-local storage
    thread_local static ThreadCache thread_cache_;
    thread_local static bool cache_initialized_;

    // Global pool
    LockFreeGlobalPool global_pool_;

    // Statistics
    std::atomic<size_t> total_allocations_{0};
    std::atomic<size_t> total_deallocations_{0};
    std::atomic<size_t> cache_hits_{0};
    std::atomic<size_t> cache_misses_{0};
    std::atomic<bool> collect_stats_{true};

    // Helper methods
    ThreadCache& get_thread_cache();
    size_t get_aligned_size(size_t size, size_t alignment);
    void* allocate_large(size_t size, size_t alignment);
    void deallocate_large(void* ptr);
};

/**
 * @brief STL-compatible lock-free allocator
 */
template<typename T>
class LockFreeAllocator {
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
        using other = LockFreeAllocator<U>;
    };

    LockFreeAllocator() noexcept = default;

    template<typename U>
    LockFreeAllocator(const LockFreeAllocator<U>&) noexcept {}

    pointer allocate(size_type n) {
        if (n == 0) return nullptr;

        size_t bytes_needed = n * sizeof(T);
        void* ptr = LockFreeMemoryAllocator::instance().allocate(bytes_needed, alignof(T));

        if (!ptr) {
            throw std::bad_alloc();
        }

        return static_cast<pointer>(ptr);
    }

    void deallocate(pointer p, size_type n) {
        if (p) {
            LockFreeMemoryAllocator::instance().deallocate(p);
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

    // Get underlying allocator instance
    static LockFreeMemoryAllocator& get_allocator() {
        return LockFreeMemoryAllocator::instance();
    }
};

template<typename T, typename U>
bool operator==(const LockFreeAllocator<T>&, const LockFreeAllocator<U>&) {
    return true;
}

template<typename T, typename U>
bool operator!=(const LockFreeAllocator<T>&, const LockFreeAllocator<U>&) {
    return false;
}

/**
 * @brief Type aliases for lock-free containers
 */
template<typename T>
using LockFreeVector = std::vector<T, LockFreeAllocator<T>>;

template<typename T>
using LockFreeList = std::list<T, LockFreeAllocator<T>>;

template<typename K, typename V, typename H = std::hash<K>, typename E = std::equal_to<K>>
using LockFreeUnorderedMap = std::unordered_map<K, V, H, E, LockFreeAllocator<std::pair<const K, V>>>;

/**
 * @brief High-performance atomic operations for memory management
 */
class AtomicMemoryOps {
public:
    /**
     * @brief Compare-and-swap with backoff
     */
    template<typename T>
    static bool cas_with_backoff(std::atomic<T>& target, T& expected, T desired) {
        ExponentialBackoff backoff;

        while (true) {
            if (target.compare_exchange_weak(expected, desired,
                                            std::memory_order_acquire,
                                            std::memory_order_relaxed)) {
                return true;
            }

            backoff.wait();

            // Check if we should abort
            if (expected != target.load(std::memory_order_relaxed)) {
                return false;
            }
        }
    }

    /**
     * @brief Atomic linked list push
     */
    template<typename Node>
    static bool atomic_push(std::atomic<Node*>& head, Node* node) {
        Node* current = head.load(std::memory_order_relaxed);

        do {
            node->next.store(current, std::memory_order_relaxed);
        } while (!head.compare_exchange_weak(current, node,
                                             std::memory_order_release,
                                             std::memory_order_relaxed));

        return true;
    }

    /**
     * @brief Atomic linked list pop
     */
    template<typename Node>
    static Node* atomic_pop(std::atomic<Node*>& head) {
        Node* current = head.load(std::memory_order_relaxed);

        while (current != nullptr) {
            Node* next = current->next.load(std::memory_order_relaxed);

            if (head.compare_exchange_weak(current, next,
                                         std::memory_order_acquire,
                                         std::memory_order_relaxed)) {
                return current;
            }
        }

        return nullptr;
    }

    /**
     * @brief Fetch-and-add with backoff
     */
    template<typename T>
    static T fetch_add_with_backoff(std::atomic<T>& target, T value) {
        ExponentialBackoff backoff;
        T current = target.load(std::memory_order_relaxed);

        while (!target.compare_exchange_weak(current, current + value,
                                           std::memory_order_release,
                                           std::memory_order_relaxed)) {
            backoff.wait();
        }

        return current;
    }
};

/**
 * @brief Lock-free memory pool for specific object types
 */
template<typename T, size_t Capacity = 1024>
class LockFreeObjectPool {
public:
    LockFreeObjectPool() = default;
    ~LockFreeObjectPool() = default;

    /**
     * @brief Allocate object from pool
     */
    template<typename... Args>
    T* allocate(Args&&... args) {
        void* memory = allocate_raw();
        if (!memory) {
            throw std::bad_alloc();
        }

        return new (memory) T(std::forward<Args>(args)...);
    }

    /**
     * @brief Deallocate object to pool
     */
    void deallocate(T* obj) {
        if (obj) {
            obj->~T();
            deallocate_raw(obj);
        }
    }

    /**
     * @brief Get pool statistics
     */
    struct PoolStats {
        size_t total_objects;
        size_t free_objects;
        size_t allocated_objects;
        size_t memory_bytes;
    };

    PoolStats get_stats() const {
        size_t total = storage_.size();
        size_t allocated = allocated_count_.load(std::memory_order_relaxed);

        return PoolStats{
            total,
            total - allocated,
            allocated,
            total * sizeof(T)
        };
    }

private:
    struct alignas(alignof(T)) ObjectSlot {
        alignas(alignof(T)) std::array<char, sizeof(T)> storage;
        std::atomic<ObjectSlot*> next{nullptr};
        std::atomic<bool> allocated{false};
    };

    void* allocate_raw() {
        // Try to get from free list first
        ObjectSlot* slot = AtomicMemoryOps::atomic_pop(free_head_);
        if (slot) {
            slot->allocated.store(true, std::memory_order_release);
            allocated_count_.fetch_add(1, std::memory_order_relaxed);
            return static_cast<void*>(slot->storage.data());
        }

        // Allocate new slot
        size_t index = next_index_.fetch_add(1, std::memory_order_relaxed);
        if (index >= storage_.size()) {
            // Expand storage
            std::lock_guard<std::mutex> lock(expansion_mutex_);
            if (index >= storage_.size()) {
                size_t new_size = storage_.size() * 2;
                storage_.resize(new_size);
            }
        }

        ObjectSlot& slot = storage_[index];
        if (slot.allocated.exchange(true, std::memory_order_acquire)) {
            // Slot was already allocated, race condition
            allocated_count_.fetch_sub(1, std::memory_order_relaxed);
            return nullptr;
        }

        allocated_count_.fetch_add(1, std::memory_order_relaxed);
        return static_cast<void*>(slot.storage.data());
    }

    void deallocate_raw(void* ptr) {
        if (!ptr) return;

        ObjectSlot* slot = reinterpret_cast<ObjectSlot*>(
            reinterpret_cast<char*>(ptr) - offsetof(ObjectSlot, storage));

        if (!slot->allocated.exchange(false, std::memory_order_release)) {
            // Slot was already deallocated
            return;
        }

        allocated_count_.fetch_sub(1, std::memory_order_relaxed);
        AtomicMemoryOps::atomic_push(free_head_, slot);
    }

    std::vector<ObjectSlot> storage_{Capacity};
    std::atomic<ObjectSlot*> free_head_{nullptr};
    std::atomic<size_t> next_index_{0};
    std::atomic<size_t> allocated_count_{0};
    std::mutex expansion_mutex_;
};

// Convenience macros
#define LOCKFREE_NEW(Type, ...) \
    turbo_snail::memory::LockFreeMemoryAllocator::instance().allocate_object<Type>(__VA_ARGS__)

#define LOCKFREE_DELETE(ptr) \
    do { \
        if (ptr) { \
            turbo_snail::memory::LockFreeMemoryAllocator::instance().deallocate(ptr); \
            ptr = nullptr; \
        } \
    } while(0)

} // namespace memory
} // namespace turbo_snail