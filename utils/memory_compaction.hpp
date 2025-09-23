/**
 * @file memory_compaction.hpp
 * @brief Memory compaction and defragmentation utilities
 *
 * This file provides comprehensive memory compaction and defragmentation
 * utilities for optimizing memory layout and reducing fragmentation.
 */

#pragma once

#include "advanced_memory_allocator.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <algorithm>

namespace turbo_snail {
namespace memory {

/**
 * @brief Memory block information for compaction
 */
struct MemoryBlockInfo {
    void* address;
    size_t size;
    size_t alignment;
    bool is_allocated;
    bool can_move;
    uint32_t reference_count;
    std::string allocation_type;
};

/**
 * @brief Memory region information
 */
struct MemoryRegionInfo {
    void* base_address;
    size_t total_size;
    size_t used_size;
    size_t free_size;
    size_t block_count;
    double fragmentation_ratio;
    std::vector<MemoryBlockInfo> blocks;
};

/**
 * @brief Memory compaction strategy
 */
enum class CompactionStrategy {
    AGGRESSIVE,     // Move all movable blocks
    CONSERVATIVE,   // Only move blocks that won't cause performance issues
    SELECTIVE,      // Move only specific types of allocations
    BALANCED        // Balance between performance and compaction
};

/**
 * @brief Memory compaction options
 */
struct CompactionOptions {
    CompactionStrategy strategy = CompactionStrategy::BALANCED;
    size_t max_blocks_to_move = 1000;
    size_t min_compaction_size = 1024; // Minimum size to consider for compaction
    double max_fragmentation_ratio = 0.3; // Compact if fragmentation > 30%
    bool defrag_on_compaction = true;
    bool zero_freed_memory = false;
    bool verify_after_compaction = true;
    bool enable_progress_reporting = false;
};

/**
 * @brief Memory compaction statistics
 */
struct CompactionStats {
    size_t blocks_moved = 0;
    size_t bytes_moved = 0;
    size_t pages_compacted = 0;
    double fragmentation_before = 0.0;
    double fragmentation_after = 0.0;
    size_t memory_saved = 0;
    uint64_t compaction_time_ms = 0;
    std::vector<std::string> warnings;
};

/**
 * @brief Memory compaction and defragmentation engine
 */
class MemoryCompactor {
public:
    MemoryCompactor() = default;
    ~MemoryCompactor() = default;

    /**
     * @brief Analyze memory fragmentation
     */
    MemoryRegionInfo analyze_fragmentation(const MemoryArena& arena);

    /**
     * @brief Analyze memory fragmentation for a specific memory range
     */
    MemoryRegionInfo analyze_fragmentation(void* base_address, size_t size);

    /**
     * @brief Compact memory arena
     */
    CompactionStats compact_arena(MemoryArena& arena, const CompactionOptions& options = {});

    /**
     * @brief Defragment memory by moving blocks
     */
    CompactionStats defragment_memory(const std::vector<void*>& memory_regions,
                                    const CompactionOptions& options = {});

    /**
     * @brief Compact specific allocation types
     */
    CompactionStats compact_allocation_type(const std::string& allocation_type,
                                          const CompactionOptions& options = {});

    /**
     * @brief Get global memory fragmentation statistics
     */
    MemoryRegionInfo get_global_fragmentation_info();

    /**
     * @brief Enable/disable automatic compaction
     */
    void enable_auto_compaction(bool enable, const CompactionOptions& options = {}) {
        auto_compaction_enabled_ = enable;
        auto_compaction_options_ = options;
    }

    /**
     * @brief Set compaction trigger thresholds
     */
    void set_compaction_triggers(double fragmentation_threshold,
                                size_t memory_threshold_mb,
                                uint64_t time_interval_ms) {
        fragmentation_threshold_ = fragmentation_threshold;
        memory_threshold_mb_ = memory_threshold_mb;
        time_interval_ms_ = time_interval_ms;
    }

    /**
     * @brief Check if compaction is needed
     */
    bool should_compact() const;

    /**
     * @brief Perform automatic compaction if needed
     */
    CompactionStats auto_compact_if_needed();

    /**
     * @brief Get compaction statistics
     */
    CompactionStats get_last_compaction_stats() const {
        return last_compaction_stats_;
    }

private:
    std::mutex compaction_mutex_;
    bool auto_compaction_enabled_ = false;
    CompactionOptions auto_compaction_options_;
    double fragmentation_threshold_ = 0.4; // 40% fragmentation
    size_t memory_threshold_mb_ = 512; // 512MB
    uint64_t time_interval_ms_ = 300000; // 5 minutes
    uint64_t last_compaction_time_ = 0;
    CompactionStats last_compaction_stats_;

    // Helper methods
    std::vector<MemoryBlockInfo> collect_block_info(const MemoryArena& arena);
    bool can_move_block(const MemoryBlockInfo& block) const;
    void* move_block(void* source, void* destination, size_t size, size_t alignment);
    void update_references(void* old_address, void* new_address, size_t size);
    double calculate_fragmentation_ratio(const std::vector<MemoryBlockInfo>& blocks) const;
    MemoryRegionInfo analyze_block_layout(const std::vector<MemoryBlockInfo>& blocks,
                                         void* base_address, size_t total_size) const;
};

/**
 * @brief Memory defragmenter for specific allocator types
 */
template<typename Allocator>
class MemoryDefragmenter {
public:
    MemoryDefragmenter(Allocator& allocator) : allocator_(allocator) {}

    /**
     * @brief Defragment specific allocation type
     */
    template<typename T>
    size_t defragment_type() {
        std::lock_guard<std::mutex> lock(defrag_mutex_);

        auto stats = allocator_.get_stats();
        size_t moved_count = 0;

        // Implementation for defragmenting specific types
        // This would involve moving allocations to consolidate memory

        return moved_count;
    }

    /**
     * @brief Get defragmentation statistics
     */
    struct DefragStats {
        size_t objects_moved;
        size_t bytes_moved;
        size_t fragmentation_before;
        size_t fragmentation_after;
    };

    DefragStats get_stats() const { return defrag_stats_; }

private:
    Allocator& allocator_;
    std::mutex defrag_mutex_;
    DefragStats defrag_stats_;
};

/**
 * @brief Hot/cold memory segregation for better cache performance
 */
class HotColdMemorySeparator {
public:
    struct MemoryUsage {
        size_t access_count;
        uint64_t last_access_time;
        bool is_hot;
        void* address;
        size_t size;
    };

    /**
     * @brief Track memory access patterns
     */
    void track_access(void* address, size_t size);

    /**
     * @brief Separate hot and cold memory
     */
    void separate_hot_cold_memory();

    /**
     * @brief Move cold memory to less frequently accessed regions
     */
    size_t move_cold_memory();

    /**
     * @brief Get memory usage statistics
     */
    std::vector<MemoryUsage> get_memory_usage_stats() const;

    /**
     * @brief Enable/disable access tracking
     */
    void enable_tracking(bool enable) { tracking_enabled_ = enable; }

private:
    std::unordered_map<void*, MemoryUsage> memory_usage_;
    std::mutex usage_mutex_;
    bool tracking_enabled_ = false;
    std::atomic<size_t> total_accesses_{0};
    std::atomic<size_t> hot_threshold_{100}; // Accesses to be considered hot
};

/**
 * @brief Memory page compaction utilities
 */
class MemoryPageCompactor {
public:
    /**
     * @brief Compact memory pages by defragmenting within pages
     */
    size_t compact_pages();

    /**
     * @brief Merge adjacent free pages
     */
    size_t merge_free_pages();

    /**
     * @brief Reclaim empty pages
     */
    size_t reclaim_empty_pages();

    /**
     * @brief Get page statistics
     */
    struct PageStats {
        size_t total_pages;
        size_t used_pages;
        size_t free_pages;
        size_t compacted_pages;
        size_t merged_pages;
        size_t reclaimed_pages;
    };

    PageStats get_page_stats() const { return page_stats_; }

private:
    PageStats page_stats_;
    std::mutex page_mutex_;
};

/**
 * @brief Global memory compaction manager
 */
class MemoryCompactionManager {
public:
    static MemoryCompactionManager& instance();

    /**
     * @brief Initialize compaction system
     */
    void initialize(const CompactionOptions& options = {});

    /**
     * @brief Perform full memory compaction
     */
    CompactionStats full_compaction(const CompactionOptions& options = {});

    /**
     * @brief Perform quick compaction (only critical areas)
     */
    CompactionStats quick_compaction();

    /**
     * @brief Get global memory statistics
     */
    MemoryRegionInfo get_global_memory_info();

    /**
     * @brief Register memory arena for compaction
     */
    void register_arena(MemoryArena* arena);

    /**
     * @brief Unregister memory arena
     */
    void unregister_arena(MemoryArena* arena);

    /**
     * @brief Enable/disable automatic compaction
     */
    void enable_auto_compaction(bool enable);

    /**
     * @brief Set compaction schedule
     */
    void set_compaction_schedule(uint64_t interval_ms, double fragmentation_threshold);

private:
    MemoryCompactionManager() = default;
    ~MemoryCompactionManager() = default;

    std::vector<MemoryArena*> registered_arenas_;
    std::mutex arenas_mutex_;
    MemoryCompactor compactor_;
    HotColdMemorySeparator hot_cold_separator_;
    MemoryPageCompactor page_compactor_;
    bool initialized_ = false;
    CompactionOptions default_options_;
};

// Convenience functions

/**
 * @brief Quick memory compaction
 */
inline CompactionStats compact_memory() {
    return MemoryCompactionManager::instance().quick_compaction();
}

/**
 * @brief Full memory compaction
 */
inline CompactionStats full_compact_memory(const CompactionOptions& options = {}) {
    return MemoryCompactionManager::instance().full_compaction(options);
}

/**
 * @brief Get memory fragmentation info
 */
inline MemoryRegionInfo get_memory_fragmentation_info() {
    return MemoryCompactionManager::instance().get_global_memory_info();
}

/**
 * @brief Enable automatic memory compaction
 */
inline void enable_auto_memory_compaction(bool enable = true) {
    MemoryCompactionManager::instance().enable_auto_compaction(enable);
}

} // namespace memory
} // namespace turbo_snail