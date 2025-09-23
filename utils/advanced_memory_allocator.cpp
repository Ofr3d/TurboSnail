/**
 * @file advanced_memory_allocator.cpp
 * @brief Implementation of advanced memory allocation system
 */

#include "advanced_memory_allocator.hpp"
#include "logging.hpp"
#include <algorithm>
#include <numeric>

namespace turbo_snail {
namespace memory {

// MemoryTracker implementation
MemoryTracker& MemoryTracker::instance() {
    static MemoryTracker instance;
    return instance;
}

void MemoryTracker::track_allocation(void* ptr, size_t size, const std::string& type) {
    if (!enabled_ || !ptr) return;

    std::lock_guard<std::mutex> lock(mutex_);

    allocations_[ptr] = AllocationRecord{
        ptr, size, type, std::chrono::steady_clock::now(), false
    };

    stats_.total_allocations++;
    stats_.current_usage += size;
    stats_.peak_usage = std::max(stats_.peak_usage, stats_.current_usage);
}

void MemoryTracker::track_deallocation(void* ptr, size_t size) {
    if (!enabled_ || !ptr) return;

    std::lock_guard<std::mutex> lock(mutex_);

    auto it = allocations_.find(ptr);
    if (it != allocations_.end()) {
        it->second.is_freed = true;
        stats_.total_deallocations++;
        stats_.current_usage -= size;
    }
}

MemoryTracker::MemoryStats MemoryTracker::get_stats() const {
    std::lock_guard<std::mutex> lock(mutex_);

    MemoryStats stats = stats_;

    // Calculate allocation rate
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - stats.start_time);
    if (elapsed.count() > 0) {
        stats.allocation_rate = static_cast<double>(stats.total_allocations) / elapsed.count();
    }

    // Calculate leaked bytes
    stats.leaked_bytes = 0;
    for (const auto& [ptr, record] : allocations_) {
        if (!record.is_freed) {
            stats.leaked_bytes += record.size;
        }
    }

    return stats;
}

std::string MemoryTracker::generate_leak_report() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::stringstream report;
    report << "=== Memory Leak Report ===\n";
    report << "Total allocations: " << stats_.total_allocations << "\n";
    report << "Total deallocations: " << stats_.total_deallocations << "\n";
    report << "Current usage: " << stats_.current_usage << " bytes\n";
    report << "Peak usage: " << stats_.peak_usage << " bytes\n";

    size_t leaked_count = 0;
    size_t leaked_bytes = 0;

    report << "\n=== Leaked Allocations ===\n";
    for (const auto& [ptr, record] : allocations_) {
        if (!record.is_freed) {
            leaked_count++;
            leaked_bytes += record.size;
            report << "Leak " << leaked_count << ": " << ptr << " ("
                   << record.size << " bytes, type: " << record.type << ")\n";
        }
    }

    report << "\nSummary: " << leaked_count << " leaked allocations, "
           << leaked_bytes << " leaked bytes\n";

    return report.str();
}

void MemoryTracker::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    allocations_.clear();
    stats_ = MemoryStats{};
    stats_.start_time = std::chrono::steady_clock::now();
}

// ThreadSafeAllocator implementation
ThreadSafeAllocator::ThreadSafeAllocator(size_t initial_capacity) {
    expand_pool(initial_capacity);
}

ThreadSafeAllocator::~ThreadSafeAllocator() {
    // Cleanup all blocks
    for (auto* block : blocks_) {
        std::free(block->ptr);
        delete block;
    }
}

void* ThreadSafeAllocator::allocate(size_t size, size_t alignment) {
    // Try to find a free block first
    MemoryBlock* block = find_free_block(size);

    if (!block) {
        // No free block found, allocate new one
        block = allocate_block(size);
    }

    if (!block) {
        throw std::bad_alloc();
    }

    // Mark block as in use
    block->in_use = true;

    // Update statistics
    size_t actual_size = AlignmentUtils::align_size(size, alignment);
    total_allocated_.fetch_add(actual_size);
    allocation_count_.fetch_add(1);

    size_t current_usage = total_allocated_.load() - total_freed_.load();
    size_t peak = peak_usage_.load();
    while (current_usage > peak && !peak_usage_.compare_exchange_weak(peak, current_usage)) {
        peak = peak_usage_.load();
    }

    // Track allocation if enabled
    if (tracking_enabled_.load()) {
        MemoryTracker::instance().track_allocation(block->ptr, actual_size, "thread_safe_allocator");
    }

    return block->ptr;
}

void ThreadSafeAllocator::deallocate(void* ptr) {
    if (!ptr) return;

    // Find the block containing this pointer
    MemoryBlock* block_to_free = nullptr;
    for (auto* block : blocks_) {
        if (block->ptr == ptr) {
            block_to_free = block;
            break;
        }
    }

    if (block_to_free) {
        // Update statistics
        total_freed_.fetch_add(block_to_free->size);
        deallocation_count_.fetch_add(1);

        // Track deallocation if enabled
        if (tracking_enabled_.load()) {
            MemoryTracker::instance().track_deallocation(block_to_free->ptr, block_to_free->size);
        }

        // Return block to free list
        free_block(block_to_free);
    }
}

ThreadSafeAllocator::AllocatorStats ThreadSafeAllocator::get_stats() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);

    return AllocatorStats{
        total_allocated_.load(),
        total_freed_.load(),
        total_allocated_.load() - total_freed_.load(),
        peak_usage_.load(),
        allocation_count_.load(),
        deallocation_count_.load()
    };
}

ThreadSafeAllocator::MemoryBlock* ThreadSafeAllocator::allocate_block(size_t size) {
    size_t aligned_size = AlignmentUtils::align_size(size, SIMD_ALIGNMENT);

    void* memory = std::malloc(aligned_size);
    if (!memory) {
        return nullptr;
    }

    MemoryBlock* block = new MemoryBlock();
    block->ptr = memory;
    block->size = aligned_size;
    block->next.store(nullptr);
    block->in_use = false;
    block->lock.clear();

    blocks_.push_back(block);
    return block;
}

void ThreadSafeAllocator::free_block(MemoryBlock* block) {
    // Spin-lock to ensure atomic access
    while (block->lock.test_and_set(std::memory_order_acquire)) {
        // Wait for lock
    }

    block->in_use = false;

    // Add to free list
    MemoryBlock* expected = free_list_.load();
    do {
        block->next.store(expected);
    } while (!free_list_.compare_exchange_weak(expected, block,
                                                  std::memory_order_release,
                                                  std::memory_order_relaxed));

    block->lock.clear(std::memory_order_release);
}

void ThreadSafeAllocator::expand_pool(size_t required_size) {
    size_t block_size = std::max(PAGE_SIZE, required_size);
    size_t num_blocks = (required_size + block_size - 1) / block_size;

    for (size_t i = 0; i < num_blocks; ++i) {
        MemoryBlock* block = allocate_block(block_size);
        if (block) {
            free_block(block); // Add to free list
        }
    }
}

ThreadSafeAllocator::MemoryBlock* ThreadSafeAllocator::find_free_block(size_t size) {
    MemoryBlock* current = free_list_.load();
    MemoryBlock* prev = nullptr;

    while (current) {
        // Try to acquire lock on this block
        if (!current->lock.test_and_set(std::memory_order_acquire)) {
            if (!current->in_use && current->size >= size) {
                // Found suitable block
                if (prev) {
                    // Remove from free list
                    prev->next.store(current->next.load());
                } else {
                    // Update head of free list
                    free_list_.compare_exchange_weak(current, current->next.load(),
                                                      std::memory_order_release,
                                                      std::memory_order_relaxed);
                }

                current->lock.clear(std::memory_order_release);
                return current;
            }
            current->lock.clear(std::memory_order_release);
        }

        prev = current;
        current = current->next.load();
    }

    return nullptr;
}

// MemoryCompactor implementation
MemoryCompactor::CompactionStats MemoryCompactor::last_stats_;

void MemoryCompactor::compact_pools() {
    auto start_time = std::chrono::steady_clock::now();

    // Implement pool compaction logic here
    // This would involve consolidating fragmented memory blocks

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    last_stats_ = CompactionStats{
        0, // blocks_compacted
        0, // bytes_saved
        0.0, // fragmentation_ratio_before
        0.0, // fragmentation_ratio_after
        duration
    };
}

void MemoryCompactor::defragment_blocks() {
    auto start_time = std::chrono::steady_clock::now();

    // Implement defragmentation logic here
    // This would involve moving memory blocks to reduce fragmentation

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Update last_stats_
    last_stats_.time_taken = duration;
}

void MemoryCompactor::optimize_cache_layout() {
    auto start_time = std::chrono::steady_clock::now();

    // Implement cache layout optimization here
    // This would involve reorganizing memory for better cache locality

    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    // Update last_stats_
    last_stats_.time_taken = duration;
}

MemoryCompactor::CompactionStats MemoryCompactor::get_last_compaction_stats() {
    return last_stats_;
}

} // namespace memory
} // namespace turbo_snail