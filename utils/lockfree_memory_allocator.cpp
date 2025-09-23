/**
 * @file lockfree_memory_allocator.cpp
 * @brief Implementation of lock-free memory allocator
 */

#include "lockfree_memory_allocator.hpp"
#include "logging.hpp"
#include <algorithm>
#include <cstring>

namespace turbo_snail {
namespace memory {

// LockFreeGlobalPool implementation
LockFreeGlobalPool::LockFreeGlobalPool() {
    // Initialize each bucket with some initial blocks
    for (size_t bucket = 0; bucket < LOCKFREE_BUCKET_COUNT; ++bucket) {
        expand_bucket(bucket);
    }
}

LockFreeGlobalPool::~LockFreeGlobalPool() {
    // Cleanup all blocks in all buckets
    for (size_t bucket = 0; bucket < LOCKFREE_BUCKET_COUNT; ++bucket) {
        LockFreeBlock* current = buckets_[bucket].head.load(std::memory_order_relaxed);
        while (current) {
            LockFreeBlock* next = current->next.load(std::memory_order_relaxed);
            // Free the actual memory (block header + data)
            void* memory_to_free = reinterpret_cast<void*>(current);
            std::free(memory_to_free);
            current = next;
        }
    }
}

LockFreeBlock* LockFreeGlobalPool::allocate_block(size_t bucket) {
    if (bucket >= LOCKFREE_BUCKET_COUNT) return nullptr;

    // Try to pop from free list
    LockFreeBlock* block = AtomicMemoryOps::atomic_pop(buckets_[bucket].head);
    if (block) {
        buckets_[bucket].count.fetch_sub(1, std::memory_order_relaxed);
        buckets_[bucket].allocated.fetch_add(1, std::memory_order_relaxed);
        return block;
    }

    // No blocks available, expand pool
    expand_bucket(bucket);

    // Try again
    block = AtomicMemoryOps::atomic_pop(buckets_[bucket].head);
    if (block) {
        buckets_[bucket].count.fetch_sub(1, std::memory_order_relaxed);
        buckets_[bucket].allocated.fetch_add(1, std::memory_order_relaxed);
        return block;
    }

    return nullptr;
}

void LockFreeGlobalPool::deallocate_block(LockFreeBlock* block, size_t bucket) {
    if (!block || bucket >= LOCKFREE_BUCKET_COUNT) return;

    // Reset block state
    block->next.store(nullptr, std::memory_order_relaxed);
    block->version.store(0, std::memory_order_relaxed);
    block->in_use = false;

    // Push back to free list
    AtomicMemoryOps::atomic_push(buckets_[bucket].head, block);
    buckets_[bucket].count.fetch_add(1, std::memory_order_relaxed);
    buckets_[bucket].deallocated.fetch_add(1, std::memory_order_relaxed);
}

LockFreeGlobalPool::PoolStats LockFreeGlobalPool::get_stats() const {
    PoolStats stats{};

    for (size_t bucket = 0; bucket < LOCKFREE_BUCKET_COUNT; ++bucket) {
        stats.bucket_counts[bucket] = buckets_[bucket].count.load(std::memory_order_relaxed);
        stats.allocation_counts[bucket] = buckets_[bucket].allocated.load(std::memory_order_relaxed);
        stats.deallocation_counts[bucket] = buckets_[bucket].deallocated.load(std::memory_order_relaxed);

        size_t block_size = SizeClass::get_block_size(bucket);
        size_t block_count = stats.bucket_counts[bucket];
        stats.total_blocks += block_count;
        stats.total_memory += block_count * (sizeof(LockFreeBlock) + block_size);
    }

    stats.peak_memory = total_memory_.load(std::memory_order_relaxed);

    return stats;
}

void LockFreeGlobalPool::expand_bucket(size_t bucket) {
    size_t block_size = SizeClass::get_block_size(bucket);
    size_t total_size = sizeof(LockFreeBlock) + block_size;
    size_t expand_count = 64; // Expand by 64 blocks at a time

    for (size_t i = 0; i < expand_count; ++i) {
        void* memory = std::malloc(total_size);
        if (!memory) {
            Logger::instance().error("Failed to allocate memory for lock-free pool expansion");
            break;
        }

        // Initialize block header
        LockFreeBlock* block = new (memory) LockFreeBlock();
        block->size = block_size;
        block->bucket = bucket;
        block->in_use = false;

        // Add to free list
        AtomicMemoryOps::atomic_push(buckets_[bucket].head, block);
        buckets_[bucket].count.fetch_add(1, std::memory_order_relaxed);
    }

    total_blocks_.fetch_add(expand_count, std::memory_order_relaxed);
    total_memory_.fetch_add(expand_count * total_size, std::memory_order_relaxed);

    // Update peak memory
    size_t current_total = total_memory_.load(std::memory_order_relaxed);
    size_t peak = peak_memory_.load(std::memory_order_relaxed);
    while (current_total > peak && !peak_memory_.compare_exchange_weak(peak, current_total)) {
        peak = peak_memory_.load();
    }
}

// LockFreeMemoryAllocator implementation
thread_local ThreadCache LockFreeMemoryAllocator::thread_cache_;
thread_local bool LockFreeMemoryAllocator::cache_initialized_ = false;

LockFreeMemoryAllocator::LockFreeMemoryAllocator() {
    // Initialize is done in get_thread_cache()
}

LockFreeMemoryAllocator::~LockFreeMemoryAllocator() {
    // Cleanup is handled by thread-local destructors
}

LockFreeMemoryAllocator& LockFreeMemoryAllocator::instance() {
    static LockFreeMemoryAllocator instance;
    return instance;
}

void* LockFreeMemoryAllocator::allocate(size_t size, size_t alignment) {
    if (size == 0) return nullptr;

    size_t aligned_size = get_aligned_size(size, alignment);

    // Handle large allocations separately
    if (aligned_size > LOCKFREE_MAX_BLOCK_SIZE) {
        return allocate_large(aligned_size, alignment);
    }

    // Determine size bucket
    size_t bucket = SizeClass::get_bucket(aligned_size);

    // Try thread cache first
    ThreadCache& cache = get_thread_cache();
    LockFreeBlock* block = cache.allocate(bucket);

    if (block) {
        if (collect_stats_.load()) {
            cache_hits_.fetch_add(1, std::memory_order_relaxed);
        }
    } else {
        // Cache miss, try global pool
        block = global_pool_.allocate_block(bucket);
        if (!block) {
            throw std::bad_alloc();
        }

        if (collect_stats_.load()) {
            cache_misses_.fetch_add(1, std::memory_order_relaxed);
        }
    }

    // Initialize block
    block->in_use = true;
    block->bucket = bucket;
    block->size = aligned_size;

    if (collect_stats_.load()) {
        total_allocations_.fetch_add(1, std::memory_order_relaxed);
    }

    // Track allocation if memory tracker is enabled
    if (MemoryTracker::instance().is_enabled()) {
        MemoryTracker::instance().track_allocation(block->data(), aligned_size, "lockfree_allocator");
    }

    return block->data();
}

void LockFreeMemoryAllocator::deallocate(void* ptr) {
    if (!ptr) return;

    // Check if this is a large allocation
    if (reinterpret_cast<uintptr_t>(ptr) & 0x1) {
        // Large allocations have the least significant bit set
        deallocate_large(ptr);
        return;
    }

    // Get block header
    LockFreeBlock* block = LockFreeBlock::from_data(ptr);
    if (!block || !block->in_use) {
        Logger::instance().warn("Invalid deallocation detected in lock-free allocator");
        return;
    }

    size_t bucket = block->bucket;

    // Track deallocation if memory tracker is enabled
    if (MemoryTracker::instance().is_enabled()) {
        MemoryTracker::instance().track_deallocation(ptr, block->size);
    }

    // Try to return to thread cache first
    ThreadCache& cache = get_thread_cache();
    if (!cache.deallocate(block, bucket)) {
        // Thread cache full, return to global pool
        global_pool_.deallocate_block(block, bucket);
    }

    if (collect_stats_.load()) {
        total_deallocations_.fetch_add(1, std::memory_order_relaxed);
    }
}

LockFreeMemoryAllocator::AllocatorStats LockFreeMemoryAllocator::get_stats() const {
    AllocatorStats stats{};

    stats.total_allocations = total_allocations_.load(std::memory_order_relaxed);
    stats.total_deallocations = total_deallocations_.load(std::memory_order_relaxed);
    stats.current_usage = stats.total_allocations - stats.total_deallocations;
    stats.peak_usage = stats.current_usage; // Simplified for now
    stats.cache_hits = cache_hits_.load(std::memory_order_relaxed);
    stats.cache_misses = cache_misses_.load(std::memory_order_relaxed);
    stats.hit_rate = (stats.cache_hits + stats.cache_misses) > 0 ?
                     static_cast<double>(stats.cache_hits) / (stats.cache_hits + stats.cache_misses) : 0.0;

    // Get thread cache stats
    ThreadCache& cache = const_cast<ThreadCache&>(get_thread_cache());
    stats.cache_stats = cache.get_stats();

    // Get global pool stats
    stats.pool_stats = global_pool_.get_stats();

    return stats;
}

void LockFreeMemoryAllocator::clear_all_caches() {
    // This is a simplified implementation - in practice, you'd need to
    // track all thread caches and clear them
    ThreadCache& cache = get_thread_cache();
    cache.clear(global_pool_);
}

ThreadCache& LockFreeMemoryAllocator::get_thread_cache() {
    if (!cache_initialized_) {
        cache_initialized_ = true;
    }
    return thread_cache_;
}

size_t LockFreeMemoryAllocator::get_aligned_size(size_t size, size_t alignment) {
    size_t aligned_size = AlignmentUtils::align_size(size, alignment);
    return std::max(aligned_size, LOCKFREE_MIN_BLOCK_SIZE);
}

void* LockFreeMemoryAllocator::allocate_large(size_t size, size_t alignment) {
    // For large allocations, use system allocator with alignment
    void* ptr = _aligned_malloc(size, alignment);
    if (!ptr) {
        throw std::bad_alloc();
    }

    // Mark as large allocation by setting least significant bit
    void* marked_ptr = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(ptr) | 0x1);

    // Store size before the allocated memory for deallocation
    size_t* size_ptr = static_cast<size_t*>(ptr);
    *size_ptr = size;

    if (collect_stats_.load()) {
        total_allocations_.fetch_add(1, std::memory_order_relaxed);
    }

    if (MemoryTracker::instance().is_enabled()) {
        MemoryTracker::instance().track_allocation(ptr, size, "lockfree_large_allocator");
    }

    return marked_ptr;
}

void LockFreeMemoryAllocator::deallocate_large(void* ptr) {
    // Clear the marker bit
    void* actual_ptr = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(ptr) & ~0x1);

    // Get size from stored location
    size_t* size_ptr = static_cast<size_t*>(actual_ptr);
    size_t size = *size_ptr;

    if (MemoryTracker::instance().is_enabled()) {
        MemoryTracker::instance().track_deallocation(actual_ptr, size);
    }

    _aligned_free(actual_ptr);

    if (collect_stats_.load()) {
        total_deallocations_.fetch_add(1, std::memory_order_relaxed);
    }
}

} // namespace memory
} // namespace turbo_snail