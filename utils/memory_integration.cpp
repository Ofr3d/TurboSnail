/**
 * @file memory_integration.cpp
 * @brief Implementation of memory integration layer
 */

#include "memory_integration.hpp"
#include "logging.hpp"
#include <thread>
#include <chrono>

namespace turbo_snail {
namespace memory {

// Thread-local storage
thread_local std::unique_ptr<MemoryArena> MemoryIntegrationManager::thread_arena_;

MemoryIntegrationManager& MemoryIntegrationManager::instance() {
    static MemoryIntegrationManager instance;
    return instance;
}

void MemoryIntegrationManager::initialize() {
    std::lock_guard<std::mutex> lock(initialization_mutex_);

    if (initialized_) {
        return;
    }

    try {
        // Initialize core allocators
        thread_local_pool_ = std::make_unique<ThreadLocalPool>();
        slicing_arena_ = std::make_unique<MemoryArena>(1024 * 1024); // 1MB initial arena
        lockfree_allocator_ = std::make_unique<LockFreeMemoryAllocator>();
        geometry_factory_ = std::make_unique<OptimizedGeometryFactory>();
        compaction_manager_ = std::make_unique<MemoryCompactionManager>();

        // Initialize default strategies
        initialize_default_strategies();

        // Setup auto-compaction
        setup_auto_compaction();

        // Enable memory replacement
        replacement_enabled_ = true;

        initialized_ = true;
        shutdown_requested_.store(false);

        Logger::instance().info("Memory integration system initialized successfully");

    } catch (const std::exception& e) {
        Logger::instance().error("Failed to initialize memory integration system: {}", e.what());
        throw;
    }
}

void MemoryIntegrationManager::shutdown() {
    std::lock_guard<std::mutex> lock(initialization_mutex_);

    if (!initialized_) {
        return;
    }

    shutdown_requested_.store(true);

    // Perform final memory compaction
    if (compaction_manager_) {
        compaction_manager_->full_compaction();
    }

    // Shutdown allocators in reverse order
    if (compaction_manager_) {
        compaction_manager_.reset();
    }

    if (geometry_factory_) {
        geometry_factory_.reset();
    }

    if (lockfree_allocator_) {
        lockfree_allocator_.reset();
    }

    if (slicing_arena_) {
        slicing_arena_.reset();
    }

    if (thread_local_pool_) {
        thread_local_pool_.reset();
    }

    // Clear thread-local arena
    if (thread_arena_) {
        thread_arena_.reset();
    }

    initialized_ = false;
    replacement_enabled_ = false;

    Logger::instance().info("Memory integration system shutdown completed");
}

void* MemoryIntegrationManager::allocate(size_t size, size_t alignment,
                                       AllocationStrategy strategy,
                                       const std::string& operation_type) {
    if (!initialized_ || shutdown_requested_.load()) {
        // Fallback to standard allocation
        return allocate_standard(size, alignment);
    }

    // Update statistics
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.total_allocations++;
        stats_.bytes_allocated += size;
        stats_.strategy_usage[strategy]++;
        stats_.operation_counts[operation_type]++;
    }

    try {
        switch (strategy) {
            case AllocationStrategy::STANDARD:
                return allocate_standard(size, alignment);
            case AllocationStrategy::ARENA:
                return allocate_arena(size, alignment);
            case AllocationStrategy::POOLED:
                return allocate_pooled(size, alignment, operation_type);
            case AllocationStrategy::LOCKFREE:
                return allocate_lockfree(size, alignment);
            case AllocationStrategy::SIMD_ALIGNED:
                return allocate_simd_aligned(size, alignment);
            case AllocationStrategy::GEOMETRIC:
                return allocate_geometric(size, alignment, operation_type);
            case AllocationStrategy::NUMA_AWARE:
                return allocate_numa_aware(size, alignment);
            default:
                return allocate_standard(size, alignment);
        }
    } catch (const std::bad_alloc&) {
        // Track allocation failure
        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            stats_.allocation_overhead_ratio += 1.0;
        }
        throw;
    }
}

void MemoryIntegrationManager::deallocate(void* ptr, AllocationStrategy strategy) {
    if (!ptr) {
        return;
    }

    if (!initialized_ || shutdown_requested_.load()) {
        // Fallback to standard deallocation
        deallocate_standard(ptr);
        return;
    }

    // Update statistics
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.total_deallocations++;
        stats_.strategy_usage[strategy]--;
    }

    try {
        switch (strategy) {
            case AllocationStrategy::STANDARD:
                deallocate_standard(ptr);
                break;
            case AllocationStrategy::ARENA:
                deallocate_arena(ptr);
                break;
            case AllocationStrategy::POOLED:
                deallocate_pooled(ptr);
                break;
            case AllocationStrategy::LOCKFREE:
                deallocate_lockfree(ptr);
                break;
            case AllocationStrategy::SIMD_ALIGNED:
                deallocate_simd_aligned(ptr);
                break;
            case AllocationStrategy::GEOMETRIC:
                deallocate_geometric(ptr);
                break;
            case AllocationStrategy::NUMA_AWARE:
                deallocate_numa_aware(ptr);
                break;
            default:
                deallocate_standard(ptr);
                break;
        }
    } catch (const std::exception& e) {
        Logger::instance().warn("Exception during deallocation: {}", e.what());
    }
}

AllocationStrategy MemoryIntegrationManager::get_optimal_strategy(const std::string& operation_type,
                                                                  size_t size, bool is_temporary) {
    std::lock_guard<std::mutex> lock(strategy_mutex_);

    // Check if we have a predefined strategy for this operation type
    auto it = strategy_map_.find(operation_type);
    if (it != strategy_map_.end()) {
        return it->second;
    }

    // Use heuristics to determine optimal strategy
    if (operation_type.find("triangle") != std::string::npos ||
        operation_type.find("vertex") != std::string::npos ||
        operation_type.find("polygon") != std::string::npos) {
        return AllocationStrategy::GEOMETRIC;
    }

    if (operation_type.find("simd") != std::string::npos ||
        operation_type.find("vector") != std::string::npos ||
        operation_type.find("matrix") != std::string::npos) {
        return AllocationStrategy::SIMD_ALIGNED;
    }

    if (is_temporary || operation_type.find("temp") != std::string::npos) {
        return AllocationStrategy::ARENA;
    }

    if (size > 1024 * 1024) { // > 1MB
        return AllocationStrategy::NUMA_AWARE;
    }

    if (operation_type.find("thread") != std::string::npos ||
        operation_type.find("parallel") != std::string::npos) {
        return AllocationStrategy::LOCKFREE;
    }

    // Default to standard allocation for unknown types
    return AllocationStrategy::STANDARD;
}

void MemoryIntegrationManager::set_strategy_for_type(const std::string& operation_type,
                                                    AllocationStrategy strategy) {
    std::lock_guard<std::mutex> lock(strategy_mutex_);
    strategy_map_[operation_type] = strategy;
}

void MemoryIntegrationManager::reset_stats() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    stats_ = IntegrationStats{};
}

// Private allocation methods

void* MemoryIntegrationManager::allocate_standard(size_t size, size_t alignment) {
    if (alignment <= alignof(std::max_align_t)) {
        return std::malloc(size);
    } else {
        return _aligned_malloc(size, alignment);
    }
}

void* MemoryIntegrationManager::allocate_arena(size_t size, size_t alignment) {
    // Use thread-local arena if available, otherwise use global arena
    if (!thread_arena_) {
        thread_arena_ = std::make_unique<MemoryArena>(512 * 1024); // 512KB thread-local arena
    }

    try {
        return thread_arena_->allocate(size, alignment);
    } catch (const std::bad_alloc&) {
        // Fall back to global arena
        return slicing_arena_->allocate(size, alignment);
    }
}

void* MemoryIntegrationManager::allocate_pooled(size_t size, size_t alignment, const std::string& type) {
    // This would use specialized object pools
    // For now, fall back to standard allocation
    return allocate_standard(size, alignment);
}

void* MemoryIntegrationManager::allocate_lockfree(size_t size, size_t alignment) {
    return lockfree_allocator_->allocate(size, alignment);
}

void* MemoryIntegrationManager::allocate_simd_aligned(size_t size, size_t alignment) {
    // Use SIMD alignment
    size_t simd_alignment = std::max(alignment, static_cast<size_t>(32)); // AVX alignment
    return allocate_standard(size, simd_alignment);
}

void* MemoryIntegrationManager::allocate_geometric(size_t size, size_t alignment, const std::string& type) {
    // Use geometric object pools
    if (type.find("triangle") != std::string::npos) {
        return geometry_factory_->create_triangle_pool(size / sizeof(geometry::Triangle))->allocate();
    } else if (type.find("point") != std::string::npos) {
        return geometry_factory_->create_point_pool(size / sizeof(geometry::Point3D))->allocate();
    }

    // Fall back to standard allocation
    return allocate_standard(size, alignment);
}

void* MemoryIntegrationManager::allocate_numa_aware(size_t size, size_t alignment) {
    // For now, use standard allocation
    // In a real implementation, this would use NUMA-aware allocation
    return allocate_standard(size, alignment);
}

// Private deallocation methods

void MemoryIntegrationManager::deallocate_standard(void* ptr) {
    std::free(ptr);
}

void MemoryIntegrationManager::deallocate_arena(void* ptr) {
    // Arena deallocation is typically done by resetting the arena
    // Individual deallocations are no-ops in most arena implementations
}

void MemoryIntegrationManager::deallocate_pooled(void* ptr) {
    // This would return objects to their respective pools
    // For now, use standard deallocation
    deallocate_standard(ptr);
}

void MemoryIntegrationManager::deallocate_lockfree(void* ptr) {
    lockfree_allocator_->deallocate(ptr);
}

void MemoryIntegrationManager::deallocate_simd_aligned(void* ptr) {
    deallocate_standard(ptr);
}

void MemoryIntegrationManager::deallocate_geometric(void* ptr) {
    // This would return geometric objects to their pools
    // For now, use standard deallocation
    deallocate_standard(ptr);
}

void MemoryIntegrationManager::deallocate_numa_aware(void* ptr) {
    deallocate_standard(ptr);
}

void MemoryIntegrationManager::initialize_default_strategies() {
    // Set default strategies for common operation types
    strategy_map_["slicing"] = AllocationStrategy::ARENA;
    strategy_map_["triangle_processing"] = AllocationStrategy::GEOMETRIC;
    strategy_map_["vertex_processing"] = AllocationStrategy::GEOMETRIC;
    strategy_map_["simd_operations"] = AllocationStrategy::SIMD_ALIGNED;
    strategy_map_["thread_local"] = AllocationStrategy::POOLED;
    strategy_map_["parallel_processing"] = AllocationStrategy::LOCKFREE;
    strategy_map_["large_dataset"] = AllocationStrategy::NUMA_AWARE;
    strategy_map_["temp_buffer"] = AllocationStrategy::ARENA;
    strategy_map_["vector_math"] = AllocationStrategy::SIMD_ALIGNED;
    strategy_map_["mesh_processing"] = AllocationStrategy::GEOMETRIC;
}

void MemoryIntegrationManager::setup_auto_compaction() {
    if (compaction_manager_) {
        CompactionOptions options;
        options.strategy = CompactionStrategy::BALANCED;
        options.max_blocks_to_move = 500;
        options.min_compaction_size = 2048;
        options.max_fragmentation_ratio = 0.3;
        options.defrag_on_compaction = true;
        options.verify_after_compaction = true;

        compaction_manager_->initialize(options);
        compaction_manager_->set_compaction_schedule(300000, 0.4); // 5 minutes, 40% fragmentation
        compaction_manager_->enable_auto_compaction(true);
    }
}

// ScopedArenaAllocation implementation

ScopedArenaAllocation::ScopedArenaAllocation(size_t size, size_t alignment)
    : size_(size) {
    auto& manager = MemoryIntegrationManager::instance();
    memory_ = manager.allocate(size, alignment, AllocationStrategy::ARENA, "scoped_arena");
}

ScopedArenaAllocation::~ScopedArenaAllocation() {
    if (memory_) {
        auto& manager = MemoryIntegrationManager::instance();
        manager.deallocate(memory_, AllocationStrategy::ARENA);
    }
}

// MemoryAllocationProfiler implementation

void MemoryAllocationProfiler::start_allocation(const std::string& operation_type,
                                              AllocationStrategy strategy) {
    if (!profiling_enabled_) {
        return;
    }

    std::lock_guard<std::mutex> lock(profiler_mutex_);

    auto timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();

    start_times_[operation_type + "_" + std::to_string(static_cast<int>(strategy))] = timestamp;
}

void MemoryAllocationProfiler::end_allocation(size_t size, bool success) {
    if (!profiling_enabled_) {
        return;
    }

    std::lock_guard<std::mutex> lock(profiler_mutex_);

    auto end_time = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::high_resolution_clock::now().time_since_epoch()).count();

    // Create record (simplified - in practice you'd need to match with start time)
    AllocationRecord record;
    record.size = size;
    record.timestamp = end_time;
    record.duration_ns = 0; // Would calculate from start time
    record.success = success;

    records_.push_back(record);

    // Keep only recent records
    if (records_.size() > 1000) {
        records_.erase(records_.begin(), records_.begin() + 100);
    }
}

MemoryAllocationProfiler::ProfilerStats MemoryAllocationProfiler::get_stats() const {
    std::lock_guard<std::mutex> lock(profiler_mutex_);

    ProfilerStats stats;
    stats.total_allocations = records_.size();
    stats.recent_records = records_;

    for (const auto& record : records_) {
        if (!record.success) {
            stats.failed_allocations++;
        }
        stats.total_time_ns += record.duration_ns;
    }

    stats.average_time_ns = stats.total_allocations > 0 ?
                           stats.total_time_ns / stats.total_allocations : 0;

    return stats;
}

} // namespace memory
} // namespace turbo_snail