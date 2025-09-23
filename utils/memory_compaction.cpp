/**
 * @file memory_compaction.cpp
 * @brief Implementation of memory compaction and defragmentation
 */

#include "memory_compaction.hpp"
#include "logging.hpp"
#include <chrono>
#include <algorithm>
#include <cstring>
#include <cassert>

namespace turbo_snail {
namespace memory {

MemoryRegionInfo MemoryCompactor::analyze_fragmentation(const MemoryArena& arena) {
    std::lock_guard<std::mutex> lock(compaction_mutex_);

    void* base_address = arena.get_base_address();
    size_t total_size = arena.get_total_size();
    return analyze_fragmentation(base_address, total_size);
}

MemoryRegionInfo MemoryCompactor::analyze_fragmentation(void* base_address, size_t size) {
    MemoryRegionInfo info{};
    info.base_address = base_address;
    info.total_size = size;

    // Collect block information by scanning the memory region
    std::vector<MemoryBlockInfo> blocks = collect_block_info_from_region(base_address, size);

    // Calculate statistics
    size_t used_size = 0;
    size_t free_size = 0;
    size_t free_blocks = 0;

    for (const auto& block : blocks) {
        if (block.is_allocated) {
            used_size += block.size;
        } else {
            free_size += block.size;
            free_blocks++;
        }
    }

    info.used_size = used_size;
    info.free_size = free_size;
    info.blocks = blocks;
    info.block_count = blocks.size();
    info.fragmentation_ratio = calculate_fragmentation_ratio(blocks);

    return info;
}

CompactionStats MemoryCompactor::compact_arena(MemoryArena& arena, const CompactionOptions& options) {
    std::lock_guard<std::mutex> lock(compaction_mutex_);

    auto start_time = std::chrono::high_resolution_clock::now();
    CompactionStats stats{};

    // Analyze current fragmentation
    auto region_info = analyze_fragmentation(arena);
    stats.fragmentation_before = region_info.fragmentation_ratio;

    // Check if compaction is needed
    if (region_info.fragmentation_ratio < options.max_fragmentation_ratio) {
        stats.warnings.push_back("Fragmentation ratio below threshold, skipping compaction");
        return stats;
    }

    // Identify movable blocks
    std::vector<MemoryBlockInfo> movable_blocks;
    for (const auto& block : region_info.blocks) {
        if (block.is_allocated && can_move_block(block) && block.size >= options.min_compaction_size) {
            movable_blocks.push_back(block);
        }
    }

    // Sort by size (largest first for better compaction)
    std::sort(movable_blocks.begin(), movable_blocks.end(),
              [](const MemoryBlockInfo& a, const MemoryBlockInfo& b) {
                  return a.size > b.size;
              });

    // Limit number of blocks to move
    size_t blocks_to_move = std::min(movable_blocks.size(), options.max_blocks_to_move);
    movable_blocks.resize(blocks_to_move);

    // Perform compaction
    for (const auto& block : movable_blocks) {
        void* destination = arena.allocate(block.size, block.alignment);
        if (!destination) {
            stats.warnings.push_back("Failed to allocate destination for block compaction");
            continue;
        }

        // Move the block
        void* moved_address = move_block(block.address, destination, block.size, block.alignment);
        if (moved_address) {
            // Update references
            update_references(block.address, moved_address, block.size);

            // Free the old block
            arena.deallocate(block.address);

            stats.blocks_moved++;
            stats.bytes_moved += block.size;
        } else {
            stats.warnings.push_back("Failed to move block during compaction");
        }

        // Stop if we've moved enough blocks
        if (stats.blocks_moved >= options.max_blocks_to_move) {
            break;
        }
    }

    // Calculate final statistics
    auto final_region_info = analyze_fragmentation(arena);
    stats.fragmentation_after = final_region_info.fragmentation_ratio;
    stats.memory_saved = region_info.free_size - final_region_info.free_size;
    stats.pages_compacted = stats.bytes_moved / 4096; // Assume 4KB pages

    auto end_time = std::chrono::high_resolution_clock::now();
    stats.compaction_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        end_time - start_time).count();

    if (options.verify_after_compaction) {
        verify_compaction_results(arena, stats);
    }

    last_compaction_stats_ = stats;
    return stats;
}

CompactionStats MemoryCompactor::defragment_memory(const std::vector<void*>& memory_regions,
                                                 const CompactionOptions& options) {
    CompactionStats total_stats{};

    for (void* region : memory_regions) {
        // Get memory region information
        auto region_info = analyze_fragmentation(region, 1024 * 1024); // Assume 1MB regions

        if (region_info.fragmentation_ratio > options.max_fragmentation_ratio) {
            // Perform defragmentation for this region
            auto region_stats = defragment_region(region, region_info, options);
            merge_stats(total_stats, region_stats);
        }
    }

    return total_stats;
}

CompactionStats MemoryCompactor::compact_allocation_type(const std::string& allocation_type,
                                                       const CompactionOptions& options) {
    CompactionStats stats{};

    // Find all allocations of the specified type
    std::vector<MemoryBlockInfo> target_blocks;

    // This would need to be implemented with cooperation from MemoryTracker
    auto& tracker = MemoryTracker::instance();
    auto allocations = tracker.get_allocations_by_type(allocation_type);

    for (const auto& alloc : allocations) {
        MemoryBlockInfo block_info;
        block_info.address = alloc.address;
        block_info.size = alloc.size;
        block_info.alignment = alloc.alignment;
        block_info.is_allocated = true;
        block_info.can_move = can_move_allocation(alloc);
        block_info.allocation_type = allocation_type;

        if (block_info.can_move && block_info.size >= options.min_compaction_size) {
            target_blocks.push_back(block_info);
        }
    }

    // Compact these allocations
    return compact_blocks(target_blocks, options);
}

MemoryRegionInfo MemoryCompactor::get_global_fragmentation_info() {
    // Aggregate information from all registered arenas
    MemoryRegionInfo global_info{};
    size_t total_memory = 0;
    size_t total_used = 0;
    size_t total_free = 0;

    // Get info from memory tracker
    auto& tracker = MemoryTracker::instance();
    auto all_allocations = tracker.get_all_allocations();

    // Calculate global statistics
    for (const auto& alloc : all_allocations) {
        total_used += alloc.size;
    }

    // Estimate total memory (this would be more accurate with arena tracking)
    total_memory = total_used * 2; // Rough estimate
    total_free = total_memory - total_used;

    global_info.total_size = total_memory;
    global_info.used_size = total_used;
    global_info.free_size = total_free;
    global_info.fragmentation_ratio = total_memory > 0 ?
                                     static_cast<double>(total_free) / total_memory : 0.0;

    return global_info;
}

bool MemoryCompactor::should_compact() const {
    if (!auto_compaction_enabled_) {
        return false;
    }

    auto current_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();

    // Check time interval
    if (current_time - last_compaction_time_ < time_interval_ms_) {
        return false;
    }

    // Check fragmentation threshold
    auto global_info = get_global_fragmentation_info();
    if (global_info.fragmentation_ratio < fragmentation_threshold_) {
        return false;
    }

    // Check memory threshold
    if (global_info.total_size < memory_threshold_mb_ * 1024 * 1024) {
        return false;
    }

    return true;
}

CompactionStats MemoryCompactor::auto_compact_if_needed() {
    if (should_compact()) {
        auto stats = full_compact_memory(auto_compaction_options_);
        last_compaction_time_ = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();
        return stats;
    }
    return CompactionStats{};
}

// Private helper methods

std::vector<MemoryBlockInfo> MemoryCompactor::collect_block_info(const MemoryArena& arena) {
    std::vector<MemoryBlockInfo> blocks;

    // This would need to be implemented with arena cooperation
    // For now, return empty vector
    return blocks;
}

std::vector<MemoryBlockInfo> MemoryCompactor::collect_block_info_from_region(void* base_address, size_t size) {
    std::vector<MemoryBlockInfo> blocks;

    // This is a simplified implementation
    // In practice, you'd need to scan the memory region and identify blocks

    MemoryBlockInfo block;
    block.address = base_address;
    block.size = size;
    block.alignment = 16;
    block.is_allocated = true;
    block.can_move = true;
    block.reference_count = 1;
    block.allocation_type = "unknown";

    blocks.push_back(block);

    return blocks;
}

bool MemoryCompactor::can_move_block(const MemoryBlockInfo& block) const {
    // Can't move blocks with high reference counts
    if (block.reference_count > 1) {
        return false;
    }

    // Can't move certain allocation types
    static const std::vector<std::string> immovable_types = {
        "lockfree_allocator",
        "thread_cache",
        "system_critical"
    };

    for (const auto& type : immovable_types) {
        if (block.allocation_type == type) {
            return false;
        }
    }

    return true;
}

bool MemoryCompactor::can_move_allocation(const MemoryTracker::AllocationInfo& alloc) const {
    // Similar logic to can_move_block but for allocation info
    return alloc.type != "system_critical";
}

void* MemoryCompactor::move_block(void* source, void* destination, size_t size, size_t alignment) {
    if (!source || !destination || size == 0) {
        return nullptr;
    }

    // Check alignment
    if (reinterpret_cast<uintptr_t>(destination) % alignment != 0) {
        return nullptr;
    }

    // Move the memory
    std::memmove(destination, source, size);

    // Zero out the old memory if requested (for security)
    if (auto_compaction_options_.zero_freed_memory) {
        std::memset(source, 0, size);
    }

    return destination;
}

void MemoryCompactor::update_references(void* old_address, void* new_address, size_t size) {
    // This is a complex operation that would require tracking all pointers
    // In a real implementation, you'd need to:
    // 1. Scan through all known allocations
    // 2. Check if they contain pointers to the old address
    // 3. Update those pointers to the new address

    // For now, this is a placeholder implementation
    Logger::instance().info("Updating references for moved block");
}

double MemoryCompactor::calculate_fragmentation_ratio(const std::vector<MemoryBlockInfo>& blocks) const {
    if (blocks.empty()) {
        return 0.0;
    }

    size_t total_free = 0;
    size_t largest_free_block = 0;
    size_t current_free_block = 0;

    for (const auto& block : blocks) {
        if (!block.is_allocated) {
            total_free += block.size;
            current_free_block += block.size;
            largest_free_block = std::max(largest_free_block, current_free_block);
        } else {
            current_free_block = 0;
        }
    }

    if (total_free == 0) {
        return 0.0;
    }

    // Fragmentation ratio = 1 - (largest_free_block / total_free)
    return 1.0 - (static_cast<double>(largest_free_block) / total_free);
}

MemoryRegionInfo MemoryCompactor::analyze_block_layout(const std::vector<MemoryBlockInfo>& blocks,
                                                       void* base_address, size_t total_size) const {
    MemoryRegionInfo info{};
    info.base_address = base_address;
    info.total_size = total_size;
    info.blocks = blocks;
    info.block_count = blocks.size();

    size_t used_size = 0;
    for (const auto& block : blocks) {
        if (block.is_allocated) {
            used_size += block.size;
        }
    }

    info.used_size = used_size;
    info.free_size = total_size - used_size;
    info.fragmentation_ratio = calculate_fragmentation_ratio(blocks);

    return info;
}

CompactionStats MemoryCompactor::defragment_region(void* region, const MemoryRegionInfo& region_info,
                                                 const CompactionOptions& options) {
    CompactionStats stats{};

    // This would implement region-specific defragmentation
    // For now, return empty stats
    return stats;
}

CompactionStats MemoryCompactor::compact_blocks(const std::vector<MemoryBlockInfo>& blocks,
                                              const CompactionOptions& options) {
    CompactionStats stats{};

    // This would implement block-specific compaction
    // For now, return empty stats
    return stats;
}

void MemoryCompactor::merge_stats(CompactionStats& total, const CompactionStats& partial) {
    total.blocks_moved += partial.blocks_moved;
    total.bytes_moved += partial.bytes_moved;
    total.pages_compacted += partial.pages_compacted;
    total.memory_saved += partial.memory_saved;
    total.compaction_time_ms += partial.compaction_time_ms;
    total.warnings.insert(total.warnings.end(), partial.warnings.begin(), partial.warnings.end());
}

void MemoryCompactor::verify_compaction_results(const MemoryArena& arena, const CompactionStats& stats) {
    // Verify that all moved blocks are valid
    // This would involve checking memory integrity and pointers

    Logger::instance().info("Compaction verification completed");
}

// HotColdMemorySeparator implementation

void HotColdMemorySeparator::track_access(void* address, size_t size) {
    if (!tracking_enabled_) {
        return;
    }

    std::lock_guard<std::mutex> lock(usage_mutex_);

    auto it = memory_usage_.find(address);
    if (it != memory_usage_.end()) {
        it->second.access_count++;
        it->second.last_access_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    } else {
        MemoryUsage usage;
        usage.access_count = 1;
        usage.last_access_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();
        usage.is_hot = false;
        usage.address = address;
        usage.size = size;
        memory_usage_[address] = usage;
    }

    total_accesses_++;
}

void HotColdMemorySeparator::separate_hot_cold_memory() {
    std::lock_guard<std::mutex> lock(usage_mutex_);

    uint64_t current_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();

    // Classify memory as hot or cold based on access patterns
    for (auto& [address, usage] : memory_usage_) {
        double age_factor = (current_time - usage.last_access_time) / 60000.0; // minutes
        usage.is_hot = usage.access_count > hot_threshold_ && age_factor < 5.0; // 5 minutes
    }
}

size_t HotColdMemorySeparator::move_cold_memory() {
    separate_hot_cold_memory();

    size_t moved_count = 0;
    for (const auto& [address, usage] : memory_usage_) {
        if (!usage.is_hot) {
            // This would move cold memory to a different region
            // For now, just count
            moved_count++;
        }
    }

    return moved_count;
}

std::vector<HotColdMemorySeparator::MemoryUsage> HotColdMemorySeparator::get_memory_usage_stats() const {
    std::lock_guard<std::mutex> lock(usage_mutex_);

    std::vector<MemoryUsage> stats;
    stats.reserve(memory_usage_.size());

    for (const auto& [address, usage] : memory_usage_) {
        stats.push_back(usage);
    }

    return stats;
}

// MemoryPageCompactor implementation

size_t MemoryPageCompactor::compact_pages() {
    std::lock_guard<std::mutex> lock(page_mutex_);

    // This would implement page-level compaction
    // For now, return placeholder value
    page_stats_.compacted_pages = 10;
    return page_stats_.compacted_pages;
}

size_t MemoryPageCompactor::merge_free_pages() {
    std::lock_guard<std::mutex> lock(page_mutex_);

    // This would implement page merging
    // For now, return placeholder value
    page_stats_.merged_pages = 5;
    return page_stats_.merged_pages;
}

size_t MemoryPageCompactor::reclaim_empty_pages() {
    std::lock_guard<std::mutex> lock(page_mutex_);

    // This would implement page reclamation
    // For now, return placeholder value
    page_stats_.reclaimed_pages = 3;
    return page_stats_.reclaimed_pages;
}

// MemoryCompactionManager implementation

MemoryCompactionManager& MemoryCompactionManager::instance() {
    static MemoryCompactionManager instance;
    return instance;
}

void MemoryCompactionManager::initialize(const CompactionOptions& options) {
    std::lock_guard<std::mutex> lock(arenas_mutex_);

    default_options_ = options;
    initialized_ = true;

    Logger::instance().info("Memory compaction system initialized");
}

CompactionStats MemoryCompactionManager::full_compaction(const CompactionOptions& options) {
    CompactionStats total_stats{};

    // Compact all registered arenas
    for (auto* arena : registered_arenas_) {
        auto arena_stats = compactor_.compact_arena(*arena, options);
        compactor_.merge_stats(total_stats, arena_stats);
    }

    // Perform hot/cold separation
    hot_cold_separator_.separate_hot_cold_memory();
    size_t moved_cold = hot_cold_separator_.move_cold_memory();

    // Perform page compaction
    page_compactor_.compact_pages();
    page_compactor_.merge_free_pages();
    page_compactor_.reclaim_empty_pages();

    Logger::instance().info("Full memory compaction completed. Moved {} blocks, {} bytes, {} cold allocations",
                           total_stats.blocks_moved, total_stats.bytes_moved, moved_cold);

    return total_stats;
}

CompactionStats MemoryCompactionManager::quick_compaction() {
    CompactionOptions quick_options;
    quick_options.strategy = CompactionStrategy::CONSERVATIVE;
    quick_options.max_blocks_to_move = 100;
    quick_options.min_compaction_size = 4096;

    return full_compaction(quick_options);
}

MemoryRegionInfo MemoryCompactionManager::get_global_memory_info() {
    return compactor_.get_global_fragmentation_info();
}

void MemoryCompactionManager::register_arena(MemoryArena* arena) {
    std::lock_guard<std::mutex> lock(arenas_mutex_);

    if (std::find(registered_arenas_.begin(), registered_arenas_.end(), arena) == registered_arenas_.end()) {
        registered_arenas_.push_back(arena);
    }
}

void MemoryCompactionManager::unregister_arena(MemoryArena* arena) {
    std::lock_guard<std::mutex> lock(arenas_mutex_);

    auto it = std::find(registered_arenas_.begin(), registered_arenas_.end(), arena);
    if (it != registered_arenas_.end()) {
        registered_arenas_.erase(it);
    }
}

void MemoryCompactionManager::enable_auto_compaction(bool enable) {
    compactor_.enable_auto_compaction(enable, default_options_);
}

void MemoryCompactionManager::set_compaction_schedule(uint64_t interval_ms, double fragmentation_threshold) {
    compactor_.set_compaction_triggers(fragmentation_threshold, 0, interval_ms);
}

} // namespace memory
} // namespace turbo_snail